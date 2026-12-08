#include "dati/archiviosqlite.h"

#include "dati/migrazioni.h"
#include "dati/repositorysqlite.h"
#include "dati/utilsql.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QTemporaryFile>

#include <array>

namespace bilancio {

namespace {

QSqlDatabase connessione(const QString &nome)
{
    return QSqlDatabase::database(nome, false);
}

void verificaBackup(const QString &percorso)
{
    const QFileInfo info(percorso);
    if (!info.exists() || !info.isFile() || info.size() == 0)
        throw ErroreDati("Il file selezionato non è un database valido.");

    const QString nomeConnessione = QStringLiteral("verifica-backup-") + sql::nuovoUuid();
    QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), nomeConnessione);
    db.setConnectOptions(QStringLiteral("QSQLITE_OPEN_READONLY"));
    db.setDatabaseName(info.absoluteFilePath());
    if (!db.open()) {
        const QString errore = db.lastError().text();
        db = QSqlDatabase();
        QSqlDatabase::removeDatabase(nomeConnessione);
        throw ErroreDati("Impossibile aprire il backup: " + errore.toStdString());
    }

    QString errore;
    {
        QSqlQuery query(db);
        if (!query.exec(QStringLiteral("PRAGMA integrity_check")) || !query.next()
            || query.value(0).toString() != QStringLiteral("ok")) {
            errore = QStringLiteral("Il database di backup è danneggiato o incompleto.");
        } else {
            const int versione = versioneSchema(db);
            if (versione < 1 || versione > versioneSchemaAttesa())
                errore = QStringLiteral("La versione del database selezionato non è compatibile con questa app.");
        }

        if (errore.isEmpty()) {
            constexpr std::array<const char *, 10> tabelle{
                "conto", "categoria", "strumento", "valutazione", "regola_ricorrente",
                "movimento", "occorrenza_ricorrente", "riconciliazione", "rifornimento", "meta_app"};
            QSqlQuery tabella(db);
            tabella.prepare(QStringLiteral("SELECT 1 FROM sqlite_master WHERE type = 'table' AND name = ?"));
            for (const char *nome : tabelle) {
                tabella.bindValue(0, QString::fromLatin1(nome));
                if (!tabella.exec() || !tabella.next()) {
                    errore = QStringLiteral("Il file non contiene tutte le tabelle di Bilancio.");
                    break;
                }
                tabella.finish();
            }
        }
    }
    db.close();
    db = QSqlDatabase();
    QSqlDatabase::removeDatabase(nomeConnessione);

    if (!errore.isEmpty())
        throw ErroreDati(errore.toStdString());
}

void copiaFileAtomica(const QString &sorgente, const QString &destinazione, const QString &messaggioErrore)
{
    QFile fileSorgente(sorgente);
    if (!fileSorgente.open(QIODevice::ReadOnly))
        throw ErroreDati((messaggioErrore + fileSorgente.errorString()).toStdString());

    QSaveFile fileDestinazione(destinazione);
    if (!fileDestinazione.open(QIODevice::WriteOnly))
        throw ErroreDati((messaggioErrore + fileDestinazione.errorString()).toStdString());
    while (!fileSorgente.atEnd()) {
        const QByteArray blocco = fileSorgente.read(1024 * 1024);
        if (blocco.isEmpty() && fileSorgente.error() != QFileDevice::NoError)
            throw ErroreDati((messaggioErrore + fileSorgente.errorString()).toStdString());
        if (!blocco.isEmpty() && fileDestinazione.write(blocco) != blocco.size())
            throw ErroreDati((messaggioErrore + fileDestinazione.errorString()).toStdString());
    }
    if (!fileDestinazione.commit())
        throw ErroreDati((messaggioErrore + fileDestinazione.errorString()).toStdString());
}

} // namespace

bool ArchivioSqlite::applicaRipristinoPendente(const QString &percorsoDatabase, QString *errore)
{
    const QString percorsoPendente = percorsoDatabase + QStringLiteral(".ripristino-pendente");
    if (!QFileInfo::exists(percorsoPendente))
        return false;

    try {
        verificaBackup(percorsoPendente);
        copiaFileAtomica(percorsoPendente, percorsoDatabase,
                         QStringLiteral("Impossibile applicare il backup: "));
        if (!QFile::remove(percorsoPendente))
            throw ErroreDati("Database ripristinato, ma non è stato possibile rimuovere il file temporaneo.");
        return true;
    } catch (const std::exception &eccezione) {
        if (errore)
            *errore = QString::fromUtf8(eccezione.what());
        return false;
    }
}

bool ArchivioSqlite::applicaAzzeramentoPendente(const QString &percorsoDatabase, QString *errore)
{
    const QString percorsoSegnale = percorsoDatabase + QStringLiteral(".azzeramento-pendente");
    if (!QFileInfo::exists(percorsoSegnale))
        return false;

    // Il database e i suoi file di appoggio di SQLite, poi un ripristino in attesa:
    // l'azzeramento vince su tutto.
    const QStringList daCancellare = {
        percorsoDatabase,
        percorsoDatabase + QStringLiteral("-journal"),
        percorsoDatabase + QStringLiteral("-wal"),
        percorsoDatabase + QStringLiteral("-shm"),
        percorsoDatabase + QStringLiteral(".ripristino-pendente"),
    };
    for (const QString &percorso : daCancellare) {
        if (QFileInfo::exists(percorso) && !QFile::remove(percorso)) {
            if (errore)
                *errore = QStringLiteral("Impossibile cancellare %1").arg(QDir::toNativeSeparators(percorso));
            return false;
        }
    }
    if (!QFile::remove(percorsoSegnale)) {
        if (errore)
            *errore = QStringLiteral("Database azzerato, ma non è stato possibile rimuovere il file di segnale.");
        return false;
    }
    return true;
}

std::unique_ptr<ArchivioSqlite> ArchivioSqlite::apri(const QString &percorso, const Orologio &orologio)
{
    const QString nome = QStringLiteral("bilancio-") + sql::nuovoUuid();
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), nome);
        db.setDatabaseName(percorso);
        if (!db.open()) {
            const std::string errore = db.lastError().text().toStdString();
            db = QSqlDatabase();
            QSqlDatabase::removeDatabase(nome);
            throw ErroreDati("Impossibile aprire il database «" + percorso.toStdString() + "»: " + errore);
        }
    }

    // Da qui in poi è l'archivio a chiudere e rimuovere la connessione.
    auto archivio = std::make_unique<ArchivioSqlite>(Chiave{}, nome, percorso, orologio);
    const QSqlDatabase db = connessione(nome);
    sql::eseguiDiretto(db, QStringLiteral("PRAGMA foreign_keys = ON"));
    applicaMigrazioni(db, orologio);
    return archivio;
}

ArchivioSqlite::ArchivioSqlite(Chiave, QString nomeConnessione, QString percorso, const Orologio &orologio)
    : m_nomeConnessione(std::move(nomeConnessione))
    , m_percorso(std::move(percorso))
    , m_orologio(orologio)
    , m_conti(std::make_unique<RepositorioContiSqlite>(connessione(m_nomeConnessione), m_orologio))
    , m_categorie(std::make_unique<RepositorioCategorieSqlite>(connessione(m_nomeConnessione), m_orologio))
    , m_movimenti(std::make_unique<RepositorioMovimentiSqlite>(connessione(m_nomeConnessione), m_orologio))
    , m_riconciliazioni(std::make_unique<RepositorioRiconciliazioniSqlite>(connessione(m_nomeConnessione), m_orologio))
    , m_regole(std::make_unique<RepositorioRegoleSqlite>(connessione(m_nomeConnessione), m_orologio))
    , m_occorrenze(std::make_unique<RepositorioOccorrenzeSqlite>(connessione(m_nomeConnessione), m_orologio))
    , m_strumenti(std::make_unique<RepositorioStrumentiSqlite>(connessione(m_nomeConnessione), m_orologio))
    , m_valutazioni(std::make_unique<RepositorioValutazioniSqlite>(connessione(m_nomeConnessione), m_orologio))
    , m_rifornimenti(std::make_unique<RepositorioRifornimentiSqlite>(connessione(m_nomeConnessione), m_orologio))
    , m_salvadanai(std::make_unique<RepositorioSalvadanaiSqlite>(connessione(m_nomeConnessione), m_orologio))
{
}

ArchivioSqlite::~ArchivioSqlite()
{
    // I repository tengono copie della connessione: vanno distrutti prima di rimuoverla.
    m_conti.reset();
    m_categorie.reset();
    m_movimenti.reset();
    m_riconciliazioni.reset();
    m_regole.reset();
    m_occorrenze.reset();
    m_strumenti.reset();
    m_valutazioni.reset();
    m_rifornimenti.reset();
    m_salvadanai.reset();
    {
        QSqlDatabase db = connessione(m_nomeConnessione);
        db.close();
    }
    QSqlDatabase::removeDatabase(m_nomeConnessione);
}

RepositorioConti &ArchivioSqlite::conti()
{
    return *m_conti;
}

RepositorioCategorie &ArchivioSqlite::categorie()
{
    return *m_categorie;
}

RepositorioMovimenti &ArchivioSqlite::movimenti()
{
    return *m_movimenti;
}

RepositorioRiconciliazioni &ArchivioSqlite::riconciliazioni()
{
    return *m_riconciliazioni;
}

RepositorioRegole &ArchivioSqlite::regole()
{
    return *m_regole;
}

RepositorioOccorrenze &ArchivioSqlite::occorrenze()
{
    return *m_occorrenze;
}

RepositorioStrumenti &ArchivioSqlite::strumenti()
{
    return *m_strumenti;
}

RepositorioValutazioni &ArchivioSqlite::valutazioni()
{
    return *m_valutazioni;
}

RepositorioRifornimenti &ArchivioSqlite::rifornimenti()
{
    return *m_rifornimenti;
}

RepositorioSalvadanai &ArchivioSqlite::salvadanai()
{
    return *m_salvadanai;
}

InformazioniArchivio ArchivioSqlite::informazioni()
{
    const QSqlDatabase db = connessione(m_nomeConnessione);
    InformazioniArchivio info;
    info.percorso = m_percorso.toStdString();
    info.versioneSchema = versioneSchema(db);
    QSqlQuery q = sql::prepara(db, QStringLiteral("SELECT valore FROM meta_app WHERE chiave = 'id_dispositivo'"));
    sql::esegui(q);
    if (q.next())
        info.idDispositivo = sql::stringa(q.value(0));
    return info;
}

void ArchivioSqlite::creaSnapshot(const std::string &percorsoDestinazione)
{
    if (m_percorso == inMemoria)
        throw ErroreDati("Non è possibile creare un backup di un database in memoria.");

    const QString destinazione = QString::fromUtf8(percorsoDestinazione.data(),
                                                   static_cast<qsizetype>(percorsoDestinazione.size()));
    if (destinazione.trimmed().isEmpty())
        throw ErroreDati("Il percorso del backup non è valido.");

    const QFileInfo infoSorgente(m_percorso);
    const QFileInfo infoDestinazione(destinazione);
    const QString percorsoSorgente = QDir::cleanPath(
        infoSorgente.canonicalFilePath().isEmpty() ? infoSorgente.absoluteFilePath() : infoSorgente.canonicalFilePath());
    const QString percorsoFinale = QDir::cleanPath(
        infoDestinazione.canonicalFilePath().isEmpty() ? infoDestinazione.absoluteFilePath()
                                                       : infoDestinazione.canonicalFilePath());
#ifdef Q_OS_WIN
    constexpr Qt::CaseSensitivity sensibilitaPercorso = Qt::CaseInsensitive;
#else
    constexpr Qt::CaseSensitivity sensibilitaPercorso = Qt::CaseSensitive;
#endif
    if (percorsoSorgente.compare(percorsoFinale, sensibilitaPercorso) == 0)
        throw ErroreDati("Il file di backup non può coincidere con il database attivo.");

    // Crea lo snapshot nella stessa cartella del file finale, così il successivo
    // salvataggio atomico resta sullo stesso volume e non danneggia un backup esistente.
    QTemporaryFile temporaneo(QDir(QFileInfo(percorsoFinale).absolutePath())
                                  .filePath(QStringLiteral(".bilancio-backup-XXXXXX")));
    if (!temporaneo.open())
        throw ErroreDati("Impossibile creare un file temporaneo per il backup: "
                         + temporaneo.errorString().toStdString());
    const QString percorsoTemporaneo = temporaneo.fileName();
    temporaneo.close();

    QSqlQuery query(connessione(m_nomeConnessione));
    if (!query.prepare(QStringLiteral("VACUUM INTO ?")))
        throw ErroreDati("Impossibile preparare lo snapshot SQLite: " + query.lastError().text().toStdString());
    query.addBindValue(percorsoTemporaneo);
    if (!query.exec())
        throw ErroreDati("Impossibile creare lo snapshot SQLite: " + query.lastError().text().toStdString());
    query.finish();

    QFile sorgente(percorsoTemporaneo);
    if (!sorgente.open(QIODevice::ReadOnly))
        throw ErroreDati("Impossibile leggere lo snapshot creato: " + sorgente.errorString().toStdString());

    QSaveFile finale(percorsoFinale);
    if (!finale.open(QIODevice::WriteOnly))
        throw ErroreDati("Impossibile salvare il backup: " + finale.errorString().toStdString());
    while (!sorgente.atEnd()) {
        const QByteArray blocco = sorgente.read(1024 * 1024);
        if (blocco.isEmpty() && sorgente.error() != QFileDevice::NoError)
            throw ErroreDati("Errore durante la lettura dello snapshot: " + sorgente.errorString().toStdString());
        if (!blocco.isEmpty() && finale.write(blocco) != blocco.size())
            throw ErroreDati("Errore durante la scrittura del backup: " + finale.errorString().toStdString());
    }
    if (!finale.commit())
        throw ErroreDati("Impossibile completare il backup: " + finale.errorString().toStdString());
}

void ArchivioSqlite::preparaRipristino(const std::string &percorsoBackup)
{
    const QString backup = QString::fromUtf8(percorsoBackup.data(), static_cast<qsizetype>(percorsoBackup.size()));
    if (backup.trimmed().isEmpty())
        throw ErroreDati("Il percorso del backup non è valido.");

    const QString percorsoBackupAssoluto = QDir::cleanPath(QFileInfo(backup).absoluteFilePath());
    const QString percorsoDatabaseAssoluto = QDir::cleanPath(QFileInfo(m_percorso).absoluteFilePath());
#ifdef Q_OS_WIN
    constexpr Qt::CaseSensitivity sensibilitaPercorso = Qt::CaseInsensitive;
#else
    constexpr Qt::CaseSensitivity sensibilitaPercorso = Qt::CaseSensitive;
#endif
    if (percorsoBackupAssoluto.compare(percorsoDatabaseAssoluto, sensibilitaPercorso) == 0)
        throw ErroreDati("Seleziona un file di backup diverso dal database attivo.");

    verificaBackup(percorsoBackupAssoluto);
    const QString percorsoPendente = m_percorso + QStringLiteral(".ripristino-pendente");
    copiaFileAtomica(percorsoBackupAssoluto, percorsoPendente,
                     QStringLiteral("Impossibile preparare il ripristino: "));
}

void ArchivioSqlite::preparaAzzeramento()
{
    if (m_percorso == inMemoria)
        throw ErroreDati("Non è possibile azzerare un database in memoria.");
    QSaveFile segnale(m_percorso + QStringLiteral(".azzeramento-pendente"));
    if (!segnale.open(QIODevice::WriteOnly) || segnale.write("azzeramento richiesto\n") < 0 || !segnale.commit())
        throw ErroreDati("Impossibile preparare l'azzeramento: " + segnale.errorString().toStdString());
}

void ArchivioSqlite::inTransazione(const std::function<void()> &operazione)
{
    QSqlDatabase db = connessione(m_nomeConnessione);

    // Già dentro una transazione: un SAVEPOINT, annullabile da solo senza
    // toccare quella esterna.
    if (m_profonditaTransazione > 0) {
        const QString nome = QStringLiteral("annidata_%1").arg(m_profonditaTransazione);
        sql::eseguiDiretto(db, QStringLiteral("SAVEPOINT ") + nome);
        ++m_profonditaTransazione;
        try {
            operazione();
        } catch (...) {
            --m_profonditaTransazione;
            QSqlQuery annulla(db);
            annulla.exec(QStringLiteral("ROLLBACK TO ") + nome);
            annulla.exec(QStringLiteral("RELEASE ") + nome);
            throw;
        }
        --m_profonditaTransazione;
        sql::eseguiDiretto(db, QStringLiteral("RELEASE ") + nome);
        return;
    }

    if (!db.transaction())
        throw ErroreDati("Impossibile aprire la transazione: " + db.lastError().text().toStdString());
    m_profonditaTransazione = 1;
    try {
        operazione();
        if (!db.commit())
            throw ErroreDati("Commit non riuscito: " + db.lastError().text().toStdString());
    } catch (...) {
        m_profonditaTransazione = 0;
        db.rollback();
        throw;
    }
    m_profonditaTransazione = 0;
}

} // namespace bilancio
