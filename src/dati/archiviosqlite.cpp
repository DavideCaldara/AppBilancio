#include "dati/archiviosqlite.h"

#include "dati/migrazioni.h"
#include "dati/repositorysqlite.h"
#include "dati/utilsql.h"

#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>

namespace bilancio {

namespace {

QSqlDatabase connessione(const QString &nome)
{
    return QSqlDatabase::database(nome, false);
}

} // namespace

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

void ArchivioSqlite::inTransazione(const std::function<void()> &operazione)
{
    QSqlDatabase db = connessione(m_nomeConnessione);
    if (!db.transaction())
        throw ErroreDati("Impossibile aprire la transazione: " + db.lastError().text().toStdString());
    try {
        operazione();
        if (!db.commit())
            throw ErroreDati("Commit non riuscito: " + db.lastError().text().toStdString());
    } catch (...) {
        db.rollback();
        throw;
    }
}

} // namespace bilancio
