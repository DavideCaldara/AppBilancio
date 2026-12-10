#include "viewmodel/statoviewmodel.h"

#include "dominio/orologio.h"
#include "servizi/serviziodatiesempio.h"
#include "servizi/serviziobackup.h"
#include "servizi/servizioesportazionecsv.h"
#include "servizi/servizioprovacalcoli.h"
#include "servizi/serviziostato.h"
#include "viewmodel/formato.h"
#include "viewmodel/preferenze.h"

#include <QDir>
#include <QDate>
#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>
#include <QSaveFile>
#include <QStringList>

#ifdef Q_OS_ANDROID
#include <QJniObject>
#include <QtCore/qcoreapplication_platform.h>
#endif

#include <exception>
#include <stdexcept>

namespace bilancio {

namespace {

// Chiavi delle preferenze del promemoria di backup (date ISO).
const QString chiaveUltimoBackup = QStringLiteral("backup/ultimo");
const QString chiaveRiferimentoBackup = QStringLiteral("backup/riferimento"); // da quando si conta senza backup
const QString chiaveRinvioBackup = QStringLiteral("backup/rinviatoFino");

QDate dataDaPreferenze(const QSettings &impostazioni, const QString &chiave)
{
    return QDate::fromString(impostazioni.value(chiave).toString(), Qt::ISODate);
}

QString percorsoCondivisione(const QString &nome)
{
    const QString cartella = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
                             + QStringLiteral("/condivisione");
    if (!QDir().mkpath(cartella))
        throw std::runtime_error("Impossibile creare la cartella temporanea per la condivisione.");
    return cartella + QLatin1Char('/') + QDateTime::currentDateTimeUtc().toString("yyyyMMdd-HHmmss-zzz-") + nome;
}

// Backup e CSV condivisi restano nella cartella privata finché l'app di destinazione
// li legge: all'avvio si tolgono quelli più vecchi di un giorno.
void ripulisciCondivisione()
{
    const QDir cartella(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
                        + QStringLiteral("/condivisione"));
    if (!cartella.exists())
        return;
    const QDateTime limite = QDateTime::currentDateTime().addDays(-1);
    for (const QFileInfo &info : cartella.entryInfoList(QDir::Files | QDir::NoDotAndDotDot))
        if (info.lastModified() < limite)
            QFile::remove(info.absoluteFilePath());
}

#ifdef Q_OS_ANDROID
bool condividiFileAndroid(const QString &percorso, const char *tipo, const QString &titolo)
{
    const auto context = QNativeInterface::QAndroidApplication::context();
    const QJniObject tipoJni = QJniObject::fromString(QString::fromLatin1(tipo));
    const QJniObject titoloJni = QJniObject::fromString(titolo);
    const QJniObject percorsoJni = QJniObject::fromString(percorso);
    return QJniObject::callStaticMethod<jboolean>(
               "it/personale/bilancio/CondivisioneFile", "condividi",
               "(Landroid/content/Context;Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;)Z",
               context.object<jobject>(), percorsoJni.object<jstring>(), tipoJni.object<jstring>(),
               titoloJni.object<jstring>()) == JNI_TRUE;
}

bool copiaUriAndroid(const QUrl &uri, const QString &destinazione)
{
    const auto context = QNativeInterface::QAndroidApplication::context();
    const QJniObject uriJni = QJniObject::fromString(uri.toString());
    const QJniObject destinazioneJni = QJniObject::fromString(destinazione);
    return QJniObject::callStaticMethod<jboolean>(
               "it/personale/bilancio/CondivisioneFile", "copiaUri",
               "(Landroid/content/Context;Ljava/lang/String;Ljava/lang/String;)Z",
               context.object<jobject>(), uriJni.object<jstring>(), destinazioneJni.object<jstring>()) == JNI_TRUE;
}
#endif

} // namespace

StatoViewModel::StatoViewModel(ServizioStato *stato, ServizioDatiEsempio *datiEsempio, ServizioProvaCalcoli *prova,
                               ServizioBackup *backup,
                               ServizioEsportazioneCsv *esportazioneCsv, const Orologio &orologio,
                               QString erroreAvvio, QObject *parent)
    : QObject(parent)
    , m_servizioStato(stato)
    , m_servizioDatiEsempio(datiEsempio)
    , m_servizioProva(prova)
    , m_servizioBackup(backup)
    , m_servizioEsportazioneCsv(esportazioneCsv)
    , m_orologio(orologio)
    , m_erroreAvvio(std::move(erroreAvvio))
{
    ripulisciCondivisione();
    aggiorna();
    aggiornaPromemoriaBackup();
}

QDate StatoViewModel::dataOggi() const
{
    return formato::data(m_orologio.oggi());
}

void StatoViewModel::registraBackup()
{
    QSettings impostazioni = preferenze::apri();
    impostazioni.setValue(chiaveUltimoBackup, dataOggi().toString(Qt::ISODate));
    impostazioni.remove(chiaveRinvioBackup);
    impostazioni.sync();
    aggiornaPromemoriaBackup();
}

void StatoViewModel::rimandaPromemoriaBackup()
{
    QSettings impostazioni = preferenze::apri();
    impostazioni.setValue(chiaveRinvioBackup,
                          dataOggi().addDays(giorniRinvioBackup).toString(Qt::ISODate));
    impostazioni.sync();
    aggiornaPromemoriaBackup();
}

void StatoViewModel::aggiornaPromemoriaBackup()
{
    m_promemoriaBackup = false;
    m_testoPromemoriaBackup.clear();
    m_ultimoBackup.clear();
    if (!m_servizioBackup) {
        emit backupCambiato();
        return;
    }

    QSettings impostazioni = preferenze::apri();
    const QDate oggi = dataOggi();
    const QDate ultimo = dataDaPreferenze(impostazioni, chiaveUltimoBackup);
    QDate riferimento = ultimo;
    if (!riferimento.isValid()) {
        // Mai fatto un backup: si conta dal primo avvio con il promemoria.
        riferimento = dataDaPreferenze(impostazioni, chiaveRiferimentoBackup);
        if (!riferimento.isValid()) {
            riferimento = oggi;
            impostazioni.setValue(chiaveRiferimentoBackup, oggi.toString(Qt::ISODate));
            impostazioni.sync();
        }
    }

    const qint64 giorni = qMax<qint64>(0, riferimento.daysTo(oggi));
    if (!ultimo.isValid())
        m_ultimoBackup = tr("Non hai ancora fatto un backup.");
    else if (giorni == 0)
        m_ultimoBackup = tr("Ultimo backup: oggi.");
    else if (giorni == 1)
        m_ultimoBackup = tr("Ultimo backup: ieri.");
    else
        m_ultimoBackup = tr("Ultimo backup: %1 giorni fa.").arg(giorni);

    const QDate rinvio = dataDaPreferenze(impostazioni, chiaveRinvioBackup);
    m_promemoriaBackup = giorni >= giorniPromemoriaBackup && (!rinvio.isValid() || oggi >= rinvio);
    if (m_promemoriaBackup) {
        m_testoPromemoriaBackup = ultimo.isValid()
            ? tr("L'ultimo backup è di %1 giorni fa: conviene farne uno nuovo.").arg(giorni)
            : tr("Non hai ancora fatto un backup dei dati: conviene farne uno.");
    }
    emit backupCambiato();
}

void StatoViewModel::aggiorna()
{
    if (!m_servizioStato)
        return;

    try {
        const StatoArchivio stato = m_servizioStato->stato();
        m_percorsoDatabase = QString::fromStdString(stato.informazioni.percorso);
        m_versioneSchema = stato.informazioni.versioneSchema;
        m_idDispositivo = QString::fromStdString(stato.informazioni.idDispositivo);

        QStringList conti;
        for (const Conto &conto : stato.conti) {
            QString descrizione = QString::fromStdString(conto.nome);
            if (conto.principale)
                descrizione += tr(" (principale)");
            conti << descrizione;
        }
        m_conti = conti.join(QStringLiteral(", "));
        m_riepilogoCategorie = tr("%1 gruppi e %2 categorie, di cui archiviati %3 gruppi e %4 categorie")
                                   .arg(stato.gruppi).arg(stato.categorie)
                                   .arg(stato.gruppiArchiviati).arg(stato.categorieArchiviate);
        m_datiEsempioDisponibili = m_servizioDatiEsempio && m_servizioDatiEsempio->disponibile();
    } catch (const std::exception &errore) {
        m_erroreAvvio = tr("Errore nella lettura del database: %1").arg(QString::fromUtf8(errore.what()));
    }
    emit statoCambiato();
}

void StatoViewModel::generaDatiEsempio()
{
    if (!m_servizioDatiEsempio)
        return;
    const ServizioDatiEsempio::Esito esito = m_servizioDatiEsempio->genera();
    m_esitoDatiEsempio = esito.errore.empty()
        ? tr("Creati %1 movimenti di esempio.").arg(esito.movimenti)
        : QString::fromStdString(esito.errore);
    aggiorna();
    if (esito.movimenti > 0)
        emit movimentiCambiati();
}

void StatoViewModel::eseguiProvaCalcoli()
{
    if (!m_servizioProva)
        return;
    m_resocontoProva = QString::fromStdString(m_servizioProva->esegui());
    emit resocontoProvaCambiato();
}

void StatoViewModel::creaBackup(const QUrl &urlDestinazione)
{
    if (!m_servizioBackup)
        return;

    const QString percorsoDestinazione = urlDestinazione.toLocalFile();
    if (percorsoDestinazione.isEmpty()) {
        m_esitoBackup = tr("Il percorso selezionato non è un file locale.");
        emit statoCambiato();
        return;
    }

    try {
        m_servizioBackup->creaBackup(percorsoDestinazione.toUtf8().toStdString());
        m_esitoBackup = tr("Backup creato: %1").arg(QFileInfo(percorsoDestinazione).fileName());
        registraBackup();
    } catch (const std::exception &errore) {
        m_esitoBackup = tr("Backup non riuscito: %1").arg(QString::fromUtf8(errore.what()));
    }
    emit statoCambiato();
}

void StatoViewModel::ripristinaBackup(const QUrl &urlBackup)
{
    if (!m_servizioBackup)
        return;

    QString percorsoBackup = urlBackup.toLocalFile();
#ifdef Q_OS_ANDROID
    bool backupTemporaneo = false;
    if (urlBackup.scheme() == QStringLiteral("content")) {
        try {
            percorsoBackup = percorsoCondivisione(QStringLiteral("ripristino.db"));
            backupTemporaneo = true;
            if (!copiaUriAndroid(urlBackup, percorsoBackup))
                throw std::runtime_error("Impossibile leggere il file selezionato dal telefono.");
        } catch (const std::exception &errore) {
            m_esitoRipristino = tr("Ripristino non riuscito: %1").arg(QString::fromUtf8(errore.what()));
            m_ripristinoPronto = false;
            emit statoCambiato();
            return;
        }
    }
#endif
    if (percorsoBackup.isEmpty()) {
        m_esitoRipristino = tr("Il percorso selezionato non è un file locale.");
        m_ripristinoPronto = false;
        emit statoCambiato();
        return;
    }

    try {
        m_servizioBackup->ripristinaBackup(percorsoBackup.toUtf8().toStdString());
        m_esitoRipristino = tr("Backup verificato. Chiudi l'app e riaprila per applicare il ripristino.");
        m_ripristinoPronto = true;
    } catch (const std::exception &errore) {
        m_esitoRipristino = tr("Ripristino non riuscito: %1").arg(QString::fromUtf8(errore.what()));
        m_ripristinoPronto = false;
    }
#ifdef Q_OS_ANDROID
    if (backupTemporaneo)
        QFile::remove(percorsoBackup);
#endif
    emit statoCambiato();
}

void StatoViewModel::esportaCsv(const QUrl &urlDestinazione)
{
    if (!m_servizioEsportazioneCsv)
        return;

    const QString percorsoDestinazione = urlDestinazione.toLocalFile();
    if (percorsoDestinazione.isEmpty()) {
        m_esitoEsportazioneCsv = tr("Il percorso selezionato non è un file locale.");
        emit statoCambiato();
        return;
    }

    try {
        const std::string csv = m_servizioEsportazioneCsv->genera();
        QSaveFile file(percorsoDestinazione);
        if (!file.open(QIODevice::WriteOnly))
            throw std::runtime_error(file.errorString().toStdString());
        if (file.write("\xEF\xBB\xBF", 3) != 3
            || file.write(csv.data(), static_cast<qint64>(csv.size())) != static_cast<qint64>(csv.size()))
            throw std::runtime_error(file.errorString().toStdString());
        if (!file.commit())
            throw std::runtime_error(file.errorString().toStdString());
        m_esitoEsportazioneCsv = tr("Export CSV creato: %1").arg(QFileInfo(percorsoDestinazione).fileName());
    } catch (const std::exception &errore) {
        m_esitoEsportazioneCsv = tr("Export CSV non riuscito: %1").arg(QString::fromUtf8(errore.what()));
    }
    emit statoCambiato();
}

void StatoViewModel::condividiBackup()
{
#ifdef Q_OS_ANDROID
    if (!m_servizioBackup)
        return;
    QString percorso;
    try {
        percorso = percorsoCondivisione(QStringLiteral("backup.db"));
        m_servizioBackup->creaBackup(percorso.toUtf8().toStdString());
        if (!condividiFileAndroid(percorso, "application/octet-stream", tr("Condividi backup")))
            throw std::runtime_error("Android non è riuscito ad aprire il menu di condivisione.");
        m_esitoBackup = tr("Backup pronto per la condivisione.");
        registraBackup();
    } catch (const std::exception &errore) {
        if (!percorso.isEmpty()) QFile::remove(percorso);
        m_esitoBackup = tr("Backup non riuscito: %1").arg(QString::fromUtf8(errore.what()));
    }
    emit statoCambiato();
#endif
}

void StatoViewModel::condividiCsv()
{
#ifdef Q_OS_ANDROID
    if (!m_servizioEsportazioneCsv)
        return;
    QString percorso;
    try {
        percorso = percorsoCondivisione(QStringLiteral("movimenti.csv"));
        const std::string csv = m_servizioEsportazioneCsv->genera();
        QSaveFile file(percorso);
        if (!file.open(QIODevice::WriteOnly))
            throw std::runtime_error(file.errorString().toStdString());
        if (file.write("\xEF\xBB\xBF", 3) != 3
            || file.write(csv.data(), static_cast<qint64>(csv.size())) != static_cast<qint64>(csv.size()))
            throw std::runtime_error(file.errorString().toStdString());
        if (!file.commit())
            throw std::runtime_error(file.errorString().toStdString());
        if (!condividiFileAndroid(percorso, "text/csv", tr("Condividi CSV")))
            throw std::runtime_error("Android non è riuscito ad aprire il menu di condivisione.");
        m_esitoEsportazioneCsv = tr("CSV pronto per la condivisione.");
    } catch (const std::exception &errore) {
        if (!percorso.isEmpty()) QFile::remove(percorso);
        m_esitoEsportazioneCsv = tr("Export CSV non riuscito: %1").arg(QString::fromUtf8(errore.what()));
    }
    emit statoCambiato();
#endif
}

bool StatoViewModel::azzeraTutto()
{
    if (!m_servizioBackup)
        return false;
    try {
        m_servizioBackup->preparaAzzeramento();
        m_esitoAzzeramento.clear();
        emit statoCambiato();
        return true;
    } catch (const std::exception &errore) {
        m_esitoAzzeramento = tr("Azzeramento non riuscito: %1").arg(QString::fromUtf8(errore.what()));
        emit statoCambiato();
        return false;
    }
}

} // namespace bilancio
