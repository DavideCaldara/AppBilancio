#include "viewmodel/homeviewmodel.h"

#include "servizi/serviziocategorie.h"
#include "servizi/serviziomovimenti.h"
#include "servizi/serviziosaldi.h"
#include "viewmodel/formato.h"

namespace bilancio {

namespace {
constexpr int durataAnnullaMs = 6000;
}

HomeViewModel::HomeViewModel(ServizioMovimenti &movimenti, ServizioSaldi &saldi, ServizioCategorie &categorie,
                             QObject *parent)
    : QObject(parent)
    , m_servizioMovimenti(movimenti)
    , m_servizioSaldi(saldi)
    , m_servizioCategorie(categorie)
    , m_mese(Mese::di(movimenti.oggi()))
    , m_modello(this)
{
    m_scadenzaAnnulla.setSingleShot(true);
    m_scadenzaAnnulla.setInterval(durataAnnullaMs);
    connect(&m_scadenzaAnnulla, &QTimer::timeout, this, [this] { impostaAnnullabile(0); });
    aggiornaOpzioniFiltro();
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
    m_contoPrincipale = 0;
    leggi([this] {
        leggiRiepilogo();
        leggiLista();
    });
}

void HomeViewModel::aggiornaLista()
{
    // Se l'ultima lettura del riepilogo non è riuscita si riprova per intero.
    if (m_contoPrincipale == 0) {
        aggiorna();
        return;
    }
    m_errore.clear();
    leggi([this] { leggiLista(); });
}

template <typename Lettura>
void HomeViewModel::leggi(Lettura lettura)
{
    try {
        lettura();
    } catch (const std::exception &errore) {
        m_errore = tr("Impossibile leggere i movimenti: %1").arg(QString::fromUtf8(errore.what()));
        m_modello.imposta({}, 0);
    }
    emit datiCambiati();
}

void HomeViewModel::leggiRiepilogo()
{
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
    m_contoPrincipale = principale;
}

void HomeViewModel::leggiLista()
{
    FiltroMovimenti filtro;
    filtro.testo = m_testoRicerca.trimmed().toStdString();
    if (m_filtroCategoria == soloTrasferimenti)
        filtro.soloTrasferimenti = true;
    else if (m_filtroCategoria > 0)
        filtro.categoria = m_filtroCategoria;

    // La ricerca in tutti i mesi vale solo se c'è un testo da cercare.
    const bool ovunque = m_cercaInTuttiIMesi && !filtro.testo.empty();
    m_modello.imposta(ovunque
                          ? m_servizioMovimenti.nelPeriodo(*Data::crea(1, 1, 1), *Data::crea(9999, 12, 31), filtro)
                          : m_servizioMovimenti.delMese(m_mese, filtro),
                      m_contoPrincipale, ovunque);
    const int trovati = m_modello.rowCount();
    m_riepilogoFiltro.clear();
    if (filtro.attivo()) {
        const QString dove = ovunque ? tr(" in tutti i mesi") : QString();
        const QString totale = formato::importoConSegno(m_modello.totale());
        m_riepilogoFiltro = trovati == 1 ? tr("1 movimento trovato%1 · totale %2").arg(dove, totale)
                                         : tr("%1 movimenti trovati%2 · totale %3").arg(trovati).arg(dove, totale);
    }
}

bool HomeViewModel::filtroAttivo() const
{
    return !m_testoRicerca.trimmed().isEmpty() || m_filtroCategoria != tutteLeCategorie;
}

void HomeViewModel::setTestoRicerca(const QString &testo)
{
    if (testo == m_testoRicerca)
        return;
    m_testoRicerca = testo;
    emit filtriCambiati();
    aggiornaLista();
}

void HomeViewModel::setFiltroCategoria(qint64 id)
{
    if (id == m_filtroCategoria)
        return;
    m_filtroCategoria = id;
    emit filtriCambiati();
    aggiornaLista();
}

void HomeViewModel::setCercaInTuttiIMesi(bool ovunque)
{
    if (ovunque == m_cercaInTuttiIMesi)
        return;
    m_cercaInTuttiIMesi = ovunque;
    emit filtriCambiati();
    aggiornaLista();
}

void HomeViewModel::azzeraFiltri()
{
    m_testoRicerca.clear();
    m_filtroCategoria = tutteLeCategorie;
    m_cercaInTuttiIMesi = false;
    emit filtriCambiati();
    aggiornaLista();
}

void HomeViewModel::aggiornaOpzioniFiltro()
{
    QVariantList opzioni;
    // tipo: «tutte», «trasferimenti», «gruppo» o «categoria»; colore e icona per il cerchio nel menu.
    const auto aggiungi = [&opzioni](qint64 id, const QString &nome, const QString &tipo,
                                     const QString &colore, const QString &icona, bool archiviata) {
        opzioni.append(QVariantMap{{QStringLiteral("id"), id},
                                   {QStringLiteral("nome"), nome},
                                   {QStringLiteral("tipo"), tipo},
                                   {QStringLiteral("gruppo"), tipo != QLatin1String("categoria")},
                                   {QStringLiteral("colore"), colore},
                                   {QStringLiteral("icona"), icona},
                                   {QStringLiteral("archiviata"), archiviata}});
    };
    aggiungi(tutteLeCategorie, tr("Tutte le categorie"), QStringLiteral("tutte"), QString(), QString(), false);
    aggiungi(soloTrasferimenti, tr("Investimenti (trasferimenti)"), QStringLiteral("trasferimenti"), QString(),
             QString(), false);
    try {
        // Gruppi seguiti dalle loro categorie, comprese le archiviate (servono per cercare nel passato).
        // Le categorie usano il colore del gruppo, quindi quello della prima vale per il gruppo.
        std::optional<Id> gruppoCorrente;
        for (const VoceCategoria &voce : m_servizioCategorie.elenco(true)) {
            const QString colore = QString::fromStdString(voce.colore);
            if (voce.categoria.padreId != gruppoCorrente) {
                gruppoCorrente = voce.categoria.padreId;
                aggiungi(*gruppoCorrente, QString::fromStdString(voce.nomeGruppo), QStringLiteral("gruppo"), colore,
                         QString(), voce.gruppoArchiviato);
            }
            aggiungi(voce.categoria.id, QString::fromStdString(voce.categoria.nome), QStringLiteral("categoria"),
                     colore, QString::fromStdString(voce.categoria.icona.value_or(std::string())),
                     voce.categoria.archiviata || voce.gruppoArchiviato);
        }
    } catch (const std::exception &errore) {
        m_errore = tr("Impossibile leggere le categorie: %1").arg(QString::fromUtf8(errore.what()));
    }
    m_opzioniFiltro = opzioni;
    emit opzioniFiltroCambiate();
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
        m_eliminazione = m_servizioMovimenti.elimina(id);
        const auto scollegati = static_cast<int>(m_eliminazione.rimborsiScollegati.size());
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
        m_servizioMovimenti.ripristina(m_eliminazione);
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
        m_eliminazione = {};
    if (id != 0)
        m_scadenzaAnnulla.start();
    else
        m_scadenzaAnnulla.stop();
    emit annullabileCambiato();
}

} // namespace bilancio
