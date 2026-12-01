#include "viewmodel/homeviewmodel.h"

#include "servizi/serviziomovimenti.h"
#include "servizi/serviziosaldi.h"
#include "viewmodel/formato.h"

namespace bilancio {

namespace {
constexpr int durataAnnullaMs = 6000;
}

HomeViewModel::HomeViewModel(ServizioMovimenti &movimenti, ServizioSaldi &saldi, QObject *parent)
    : QObject(parent)
    , m_servizioMovimenti(movimenti)
    , m_servizioSaldi(saldi)
    , m_mese(Mese::di(movimenti.oggi()))
    , m_modello(this)
{
    m_scadenzaAnnulla.setSingleShot(true);
    m_scadenzaAnnulla.setInterval(durataAnnullaMs);
    connect(&m_scadenzaAnnulla, &QTimer::timeout, this, [this] { impostaAnnullabile(0); });
    aggiorna();
}

bool HomeViewModel::meseDiOggi() const
{
    return m_mese == Mese::di(m_servizioMovimenti.oggi());
}

void HomeViewModel::aggiorna()
{
    m_errore.clear();
    ricarica();
}

void HomeViewModel::ricarica()
{
    m_titoloMese = formato::titoloMese(m_mese);
    try {
        Id principale = 0;
        for (const Conto &conto : m_servizioMovimenti.conti())
            if (conto.principale)
                principale = conto.id;
        if (principale == 0)
            throw ErroreDati("Manca il conto corrente principale.");

        const RiepilogoMese riepilogo = m_servizioSaldi.riepilogoMese(principale, m_mese);
        m_liquidita = formato::importo(riepilogo.saldoFine);
        m_liquiditaNegativa = riepilogo.saldoFine.negativo();
        m_variazione = formato::importoConSegno(riepilogo.totali.variazione);
        m_segnoVariazione = riepilogo.totali.variazione.positivo() ? 1 : (riepilogo.totali.variazione.negativo() ? -1 : 0);
        m_entrate = formato::importo(riepilogo.totali.entrate);
        m_usciteEffettive = formato::importo(riepilogo.totali.usciteEffettive);
        m_versato = formato::importo(riepilogo.totali.trasferimentiInUscita);
        m_modello.imposta(m_servizioMovimenti.delMese(m_mese), principale);
    } catch (const std::exception &errore) {
        m_errore = tr("Impossibile leggere i movimenti: %1").arg(QString::fromUtf8(errore.what()));
        m_modello.imposta({}, 0);
    }
    emit datiCambiati();
}

void HomeViewModel::mesePrecedente()
{
    m_mese = m_mese.precedente();
    aggiorna();
}

void HomeViewModel::meseSuccessivo()
{
    m_mese = m_mese.successivo();
    aggiorna();
}

void HomeViewModel::tornaAOggi()
{
    m_mese = Mese::di(m_servizioMovimenti.oggi());
    aggiorna();
}

void HomeViewModel::mostraMeseDi(const QString &dataIso)
{
    const std::optional<Data> data = Data::daIso(dataIso.toStdString());
    if (data)
        m_mese = Mese::di(*data);
    aggiorna();
}

void HomeViewModel::elimina(qint64 id)
{
    m_errore.clear();
    try {
        m_rimborsiScollegati = m_servizioMovimenti.elimina(id);
        const auto scollegati = static_cast<int>(m_rimborsiScollegati.size());
        if (scollegati == 0)
            m_messaggioEliminazione = tr("Movimento eliminato");
        else if (scollegati == 1)
            m_messaggioEliminazione = tr("Movimento eliminato: il suo rimborso ora conta come entrata");
        else
            m_messaggioEliminazione = tr("Movimento eliminato: i suoi %1 rimborsi ora contano come entrate").arg(scollegati);
        impostaAnnullabile(id);
    } catch (const std::exception &errore) {
        m_errore = tr("Eliminazione non riuscita: %1").arg(QString::fromUtf8(errore.what()));
    }
    ricarica();
}

void HomeViewModel::annullaEliminazione()
{
    if (m_ultimoEliminato == 0)
        return;
    m_errore.clear();
    try {
        m_servizioMovimenti.ripristina(m_ultimoEliminato, m_rimborsiScollegati);
    } catch (const std::exception &errore) {
        m_errore = tr("Ripristino non riuscito: %1").arg(QString::fromUtf8(errore.what()));
    }
    impostaAnnullabile(0);
    ricarica();
}

void HomeViewModel::impostaAnnullabile(Id id)
{
    m_ultimoEliminato = id;
    if (id == 0)
        m_rimborsiScollegati.clear();
    if (id != 0)
        m_scadenzaAnnulla.start();
    else
        m_scadenzaAnnulla.stop();
    emit annullabileCambiato();
}

} // namespace bilancio
