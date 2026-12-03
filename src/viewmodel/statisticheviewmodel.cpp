#include "viewmodel/statisticheviewmodel.h"

#include "servizi/serviziomovimenti.h"
#include "viewmodel/formato.h"

#include <QColor>
#include <QLocale>

#include <algorithm>

namespace bilancio {

namespace {

QString percentuale(Denaro parte, Denaro totale)
{
    if (!totale.positivo())
        return QString();
    const std::int64_t p = (parte.centesimi() * 100 + totale.centesimi() / 2) / totale.centesimi();
    return QStringLiteral("%1 %").arg(p);
}

// Rapporti solo per disegnare (lunghezze e angoli): gli importi restano interi.
double rapporto(Denaro parte, Denaro totale)
{
    if (!totale.positivo() || !parte.positivo())
        return 0.0;
    return std::min(1.0, static_cast<double>(parte.centesimi()) / static_cast<double>(totale.centesimi()));
}

// Sfumature del colore del gruppo per distinguere le sue categorie nella torta.
QString sfumatura(const QString &colore, int indice, int totale)
{
    QColor base(colore.isEmpty() ? QStringLiteral("#94a3b8") : colore);
    if (totale <= 1)
        return base.name();
    // Dalla tonalità più scura alla più chiara, attorno al colore del gruppo.
    const int fattore = 70 + (indice * 90) / (totale - 1); // 70..160
    return (fattore >= 100 ? base.lighter(fattore) : base.darker(200 - fattore)).name();
}

QVariantMap voce(const QString &nome, const QString &colore, Denaro valore, Denaro totale, Denaro massimo, int gruppo)
{
    return QVariantMap{
        {QStringLiteral("nome"), nome},
        {QStringLiteral("colore"), colore},
        {QStringLiteral("frazione"), rapporto(valore, totale)},
        {QStringLiteral("lunghezza"), rapporto(valore, massimo)},
        {QStringLiteral("importo"), formato::importo(valore)},
        {QStringLiteral("percentuale"), percentuale(valore, totale)},
        {QStringLiteral("gruppo"), gruppo},
    };
}

} // namespace

StatisticheViewModel::StatisticheViewModel(ServizioSaldi &saldi, ServizioMovimenti &movimenti, QObject *parent)
    : QObject(parent)
    , m_servizioSaldi(saldi)
    , m_servizioMovimenti(movimenti)
    , m_mese(Mese::di(movimenti.oggi()))
{
    aggiorna();
}

bool StatisticheViewModel::meseDiOggi() const
{
    return m_mese == Mese::di(m_servizioMovimenti.oggi());
}

void StatisticheViewModel::mesePrecedente()
{
    m_mese = m_mese.precedente();
    m_indiceGruppo = -1;
    aggiorna();
}

void StatisticheViewModel::meseSuccessivo()
{
    m_mese = m_mese.successivo();
    m_indiceGruppo = -1;
    aggiorna();
}

void StatisticheViewModel::tornaAOggi()
{
    m_mese = Mese::di(m_servizioMovimenti.oggi());
    m_indiceGruppo = -1;
    aggiorna();
}

void StatisticheViewModel::mostraMese(const QString &dataIso)
{
    if (const std::optional<Data> data = Data::daIso(dataIso.toStdString())) {
        m_mese = Mese::di(*data);
        m_indiceGruppo = -1;
    }
    aggiorna();
}

void StatisticheViewModel::scendiNelGruppo(int indice)
{
    if (!m_riepilogo || indice < 0 || indice >= static_cast<int>(m_riepilogo->uscite.size()))
        return;
    m_indiceGruppo = indice;
    m_nomeGruppo = m_riepilogo->uscite[static_cast<std::size_t>(indice)].nome;
    costruisciVoci();
    emit datiCambiati();
}

void StatisticheViewModel::tornaAiGruppi()
{
    m_indiceGruppo = -1;
    costruisciVoci();
    emit datiCambiati();
}

void StatisticheViewModel::aggiorna()
{
    m_titoloMese = formato::titoloMese(m_mese);
    m_riepilogo.reset();
    m_andamento.clear();
    try {
        Id principale = 0;
        for (const Conto &conto : m_servizioMovimenti.conti())
            if (conto.principale)
                principale = conto.id;

        m_riepilogo = m_servizioSaldi.riepilogoCategorie(principale, m_mese);
        m_usciteEffettive = formato::importo(m_riepilogo->totali.usciteEffettive);
        m_entrate = formato::importo(m_riepilogo->totali.entrate);

        // Ultimi 6 mesi fino a quello mostrato; le barre sono in scala sul valore più alto.
        const std::vector<RiepilogoMese> mesi = m_servizioSaldi.andamento(principale, m_mese, mesiAndamento);
        Denaro massimo;
        for (const RiepilogoMese &r : mesi)
            massimo = std::max({massimo, r.totali.entrate, r.totali.usciteEffettive});
        for (const RiepilogoMese &r : mesi) {
            const QString etichetta = QLocale().standaloneMonthName(r.mese.mese, QLocale::ShortFormat);
            m_andamento.append(QVariantMap{
                {QStringLiteral("etichetta"), formato::maiuscolaIniziale(etichetta)},
                {QStringLiteral("anno"), r.mese.anno},
                {QStringLiteral("entrate"), formato::importo(r.totali.entrate)},
                {QStringLiteral("uscite"), formato::importo(r.totali.usciteEffettive)},
                {QStringLiteral("altezzaEntrate"), rapporto(r.totali.entrate, massimo)},
                {QStringLiteral("altezzaUscite"), rapporto(r.totali.usciteEffettive, massimo)},
                {QStringLiteral("meseIso"), QString::fromStdString(r.mese.primoGiorno().iso())},
                {QStringLiteral("selezionato"), r.mese == m_mese},
            });
        }

        // Criterio della tappa M6: i totali coincidono con il riepilogo mensile.
        const RiepilogoMese &ultimo = mesi.back();
        m_controlloOk = m_riepilogo->totaleUscite == ultimo.totali.usciteEffettive
                        && m_riepilogo->totaleEntrate == ultimo.totali.entrate;
        m_controllo = m_controlloOk
            ? tr("I totali per gruppo coincidono con il riepilogo del mese.")
            : tr("Attenzione: i totali per gruppo non coincidono con il riepilogo del mese.");
    } catch (const std::exception &errore) {
        m_controlloOk = false;
        m_controllo = tr("Impossibile calcolare le statistiche: %1").arg(QString::fromUtf8(errore.what()));
    }
    // L'ordine dei gruppi segue i totali e può cambiare: il gruppo aperto si
    // ritrova per nome, e se non c'è più si torna ai gruppi.
    if (m_indiceGruppo >= 0) {
        m_indiceGruppo = -1;
        if (m_riepilogo)
            for (std::size_t i = 0; i < m_riepilogo->uscite.size(); ++i)
                if (m_riepilogo->uscite[i].nome == m_nomeGruppo)
                    m_indiceGruppo = static_cast<int>(i);
    }
    costruisciVoci();
    emit datiCambiati();
}

void StatisticheViewModel::costruisciVoci()
{
    m_voci.clear();
    m_gruppoAperto.clear();
    m_totaleVista.clear();
    if (!m_riepilogo)
        return;

    if (m_indiceGruppo < 0) {
        // Tutti i gruppi di uscite con totale positivo.
        Denaro totale;
        Denaro massimo;
        for (const GruppoRiepilogo &gruppo : m_riepilogo->uscite) {
            if (gruppo.totale.positivo()) {
                totale += gruppo.totale;
                massimo = std::max(massimo, gruppo.totale);
            }
        }
        for (std::size_t i = 0; i < m_riepilogo->uscite.size(); ++i) {
            const GruppoRiepilogo &gruppo = m_riepilogo->uscite[i];
            if (gruppo.totale.positivo())
                m_voci.append(voce(QString::fromStdString(gruppo.nome), QString::fromStdString(gruppo.colore),
                                   gruppo.totale, totale, massimo, static_cast<int>(i)));
        }
        m_totaleVista = formato::importo(m_riepilogo->totali.usciteEffettive);
        return;
    }

    // Categorie del gruppo aperto, con sfumature del suo colore.
    const GruppoRiepilogo &gruppo = m_riepilogo->uscite[static_cast<std::size_t>(m_indiceGruppo)];
    m_gruppoAperto = QString::fromStdString(gruppo.nome);
    m_totaleVista = formato::importo(gruppo.totale);
    Denaro totale;
    Denaro massimo;
    int positive = 0;
    for (const VoceRiepilogoCategoria &categoria : gruppo.categorie) {
        if (categoria.netto.positivo()) {
            totale += categoria.netto;
            massimo = std::max(massimo, categoria.netto);
            ++positive;
        }
    }
    int indice = 0;
    for (const VoceRiepilogoCategoria &categoria : gruppo.categorie) {
        if (!categoria.netto.positivo())
            continue;
        m_voci.append(voce(QString::fromStdString(categoria.nome),
                           sfumatura(QString::fromStdString(gruppo.colore), indice, positive),
                           categoria.netto, totale, massimo, indice));
        ++indice;
    }
}

} // namespace bilancio
