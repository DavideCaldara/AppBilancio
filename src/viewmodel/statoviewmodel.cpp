#include "viewmodel/statoviewmodel.h"

#include "servizi/serviziodatiesempio.h"
#include "servizi/serviziobackup.h"
#include "servizi/servizioesportazionecsv.h"
#include "servizi/servizioprovacalcoli.h"
#include "servizi/serviziostato.h"

#include <QFileInfo>
#include <QSaveFile>
#include <QStringList>

#include <exception>
#include <stdexcept>

namespace bilancio {

StatoViewModel::StatoViewModel(ServizioStato *stato, ServizioDatiEsempio *datiEsempio, ServizioProvaCalcoli *prova,
                               ServizioBackup *backup,
                               ServizioEsportazioneCsv *esportazioneCsv,
                               QString erroreAvvio, QObject *parent)
    : QObject(parent)
    , m_servizioStato(stato)
    , m_servizioDatiEsempio(datiEsempio)
    , m_servizioProva(prova)
    , m_servizioBackup(backup)
    , m_servizioEsportazioneCsv(esportazioneCsv)
    , m_erroreAvvio(std::move(erroreAvvio))
{
    aggiorna();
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
    } catch (const std::exception &errore) {
        m_esitoBackup = tr("Backup non riuscito: %1").arg(QString::fromUtf8(errore.what()));
    }
    emit statoCambiato();
}

void StatoViewModel::ripristinaBackup(const QUrl &urlBackup)
{
    if (!m_servizioBackup)
        return;

    const QString percorsoBackup = urlBackup.toLocalFile();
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

} // namespace bilancio
