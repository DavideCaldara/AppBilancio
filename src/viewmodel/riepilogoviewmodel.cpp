#include "viewmodel/riepilogoviewmodel.h"

#include "servizi/serviziomovimenti.h"
#include "viewmodel/formato.h"

#include <algorithm>

namespace bilancio {

// --- ModelloRiepilogo -------------------------------------------------------------

ModelloRiepilogo::ModelloRiepilogo(QObject *parent)
    : QAbstractListModel(parent)
{
}

void ModelloRiepilogo::imposta(std::vector<Riga> righe)
{
    beginResetModel();
    m_righe = std::move(righe);
    endResetModel();
}

int ModelloRiepilogo::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_righe.size());
}

QVariant ModelloRiepilogo::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= rowCount())
        return {};
    const Riga &riga = m_righe[static_cast<std::size_t>(index.row())];
    switch (role) {
    case RuoloLivello: return riga.livello;
    case Qt::DisplayRole:
    case RuoloNome: return riga.nome;
    case RuoloColore: return riga.colore;
    case RuoloImporto: return riga.importo;
    case RuoloPercentuale: return riga.percentuale;
    case RuoloFrazione: return riga.frazione;
    case RuoloDettaglio: return riga.dettaglio;
    case RuoloUscita: return riga.uscita;
    case RuoloGruppo: return riga.gruppo;
    default: return {};
    }
}

QHash<int, QByteArray> ModelloRiepilogo::roleNames() const
{
    return {
        {RuoloLivello, "livello"},
        {RuoloNome, "nome"},
        {RuoloColore, "colore"},
        {RuoloImporto, "importo"},
        {RuoloPercentuale, "percentuale"},
        {RuoloFrazione, "frazione"},
        {RuoloDettaglio, "dettaglio"},
        {RuoloUscita, "uscita"},
        {RuoloGruppo, "gruppo"},
    };
}

// --- RiepilogoViewModel -------------------------------------------------------------

namespace {

// Percentuale intera arrotondata, calcolata sui centesimi (niente virgola mobile sugli importi).
QString percentuale(Denaro parte, Denaro totale)
{
    if (!totale.positivo())
        return QString();
    const std::int64_t p = (parte.centesimi() * 100 + totale.centesimi() / 2) / totale.centesimi();
    return QStringLiteral("%1 %").arg(p);
}

double frazione(Denaro parte, Denaro totale)
{
    if (!totale.positivo() || !parte.positivo())
        return 0.0;
    return std::min(1.0, static_cast<double>(parte.centesimi()) / static_cast<double>(totale.centesimi()));
}

QString dettaglioCategoria(const VoceRiepilogoCategoria &voce)
{
    QString testo = voce.movimenti == 1 ? QObject::tr("1 movimento") : QObject::tr("%1 movimenti").arg(voce.movimenti);
    if (!voce.rimborsi.zero())
        testo += QObject::tr(" · %1 meno %2 di rimborsi").arg(formato::importo(voce.lordo), formato::importo(voce.rimborsi));
    return testo;
}

void aggiungiSezione(std::vector<ModelloRiepilogo::Riga> &righe, const QString &titolo, bool uscita,
                     const std::vector<GruppoRiepilogo> &gruppi, Denaro totale)
{
    righe.push_back({0, titolo, QString(), formato::importo(totale), QString(), 0.0, QString(), uscita, -1});
    int indice = 0;
    for (const GruppoRiepilogo &gruppo : gruppi) {
        const QString colore = QString::fromStdString(gruppo.colore);
        righe.push_back({1, QString::fromStdString(gruppo.nome), colore, formato::importo(gruppo.totale),
                         percentuale(gruppo.totale, totale), frazione(gruppo.totale, totale), QString(), uscita, indice});
        for (const VoceRiepilogoCategoria &categoria : gruppo.categorie)
            righe.push_back({2, QString::fromStdString(categoria.nome), colore, formato::importo(categoria.netto),
                             percentuale(categoria.netto, totale), frazione(categoria.netto, totale),
                             dettaglioCategoria(categoria), uscita, indice});
        ++indice;
    }
}

} // namespace

RiepilogoViewModel::RiepilogoViewModel(ServizioSaldi &saldi, ServizioMovimenti &movimenti, QObject *parent)
    : QObject(parent)
    , m_servizioSaldi(saldi)
    , m_servizioMovimenti(movimenti)
    , m_mese(Mese::di(movimenti.oggi()))
    , m_righe(this)
{
}

void RiepilogoViewModel::mostraMese(const QString &dataIso)
{
    if (const std::optional<Data> data = Data::daIso(dataIso.toStdString()))
        m_mese = Mese::di(*data);
    aggiorna();
}

void RiepilogoViewModel::mesePrecedente()
{
    m_mese = m_mese.precedente();
    aggiorna();
}

void RiepilogoViewModel::meseSuccessivo()
{
    m_mese = m_mese.successivo();
    aggiorna();
}

void RiepilogoViewModel::aggiorna()
{
    m_titoloMese = formato::titoloMese(m_mese);
    try {
        Id principale = 0;
        for (const Conto &conto : m_servizioMovimenti.conti())
            if (conto.principale)
                principale = conto.id;
        const RiepilogoCategorie r = m_servizioSaldi.riepilogoCategorie(principale, m_mese);

        m_entrate = formato::importo(r.totali.entrate);
        m_usciteEffettive = formato::importo(r.totali.usciteEffettive);
        m_variazione = formato::importoConSegno(r.totali.variazione);
        m_segnoVariazione = r.totali.variazione.positivo() ? 1 : (r.totali.variazione.negativo() ? -1 : 0);

        // Controllo di coerenza visibile: le categorie devono sommare ai totali della home.
        m_controlloOk = r.totaleUscite == r.totali.usciteEffettive && r.totaleEntrate == r.totali.entrate;
        m_controllo = m_controlloOk
            ? tr("La somma delle categorie coincide con entrate e uscite effettive del mese.")
            : tr("Attenzione: la somma delle categorie (%1 di uscite, %2 di entrate) non coincide con i totali del mese.")
                  .arg(formato::importo(r.totaleUscite), formato::importo(r.totaleEntrate));

        std::vector<ModelloRiepilogo::Riga> righe;
        aggiungiSezione(righe, tr("Uscite effettive"), true, r.uscite, r.totaleUscite);
        aggiungiSezione(righe, tr("Entrate"), false, r.entrate, r.totaleEntrate);
        m_righe.imposta(std::move(righe));

        // Torta: solo i gruppi con totale positivo (un gruppo può andare sotto zero
        // se i rimborsi superano le spese).
        Denaro sommaPositivi;
        for (const GruppoRiepilogo &gruppo : r.uscite)
            if (gruppo.totale.positivo())
                sommaPositivi += gruppo.totale;
        m_fette.clear();
        for (std::size_t i = 0; i < r.uscite.size(); ++i) {
            const GruppoRiepilogo &gruppo = r.uscite[i];
            if (!gruppo.totale.positivo())
                continue;
            m_fette.append(QVariantMap{
                {QStringLiteral("nome"), QString::fromStdString(gruppo.nome)},
                {QStringLiteral("colore"), QString::fromStdString(gruppo.colore)},
                {QStringLiteral("frazione"), frazione(gruppo.totale, sommaPositivi)},
                {QStringLiteral("importo"), formato::importo(gruppo.totale)},
                {QStringLiteral("percentuale"), percentuale(gruppo.totale, sommaPositivi)},
                {QStringLiteral("gruppo"), static_cast<int>(i)},
            });
        }
    } catch (const std::exception &errore) {
        m_controlloOk = false;
        m_controllo = tr("Impossibile calcolare il riepilogo: %1").arg(QString::fromUtf8(errore.what()));
        m_righe.imposta({});
        m_fette.clear();
    }
    emit datiCambiati();
}

} // namespace bilancio
