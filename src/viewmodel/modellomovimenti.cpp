#include "viewmodel/modellomovimenti.h"

#include "dominio/calcolosaldi.h"
#include "viewmodel/formato.h"

namespace bilancio {

ModelloMovimenti::ModelloMovimenti(QObject *parent)
    : QAbstractListModel(parent)
{
}

namespace {

Denaro importoFirmato(const Movimento &m, Id contoPrincipale)
{
    // Per entrate e uscite il segno dipende dal tipo; per i trasferimenti
    // dalla direzione rispetto al conto principale.
    if (m.tipo == TipoMovimento::Trasferimento) {
        const Denaro effetto = effettoSulConto(m, contoPrincipale);
        return effetto.zero() ? m.importo : effetto;
    }
    return m.tipo == TipoMovimento::Entrata ? m.importo : -m.importo;
}

} // namespace

void ModelloMovimenti::imposta(std::vector<VoceMovimento> voci, Id contoPrincipale, bool mostraAnno)
{
    beginResetModel();
    m_voci = std::move(voci);
    m_contoPrincipale = contoPrincipale;
    m_mostraAnno = mostraAnno;
    endResetModel();
}

Denaro ModelloMovimenti::totale() const
{
    Denaro somma;
    for (const VoceMovimento &voce : m_voci)
        somma += importoFirmato(voce.movimento, m_contoPrincipale);
    return somma;
}

int ModelloMovimenti::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_voci.size());
}

QVariant ModelloMovimenti::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= rowCount())
        return {};
    const VoceMovimento &voce = m_voci[static_cast<std::size_t>(index.row())];
    const Movimento &m = voce.movimento;

    const auto firmato = [&]() { return importoFirmato(m, m_contoPrincipale); };

    switch (role) {
    case RuoloId:
        return QVariant::fromValue<qint64>(m.id);
    case RuoloGiorno:
        return QString::fromStdString(m.data.iso());
    case RuoloTitoloGiorno:
        return m_mostraAnno
            ? formato::maiuscolaIniziale(QLocale().toString(formato::data(m.data), QStringLiteral("dddd d MMMM yyyy")))
            : formato::titoloGiorno(m.data);
    case Qt::DisplayRole:
    case RuoloDescrizione:
        if (!m.descrizione.empty())
            return QString::fromStdString(m.descrizione);
        return m.tipo == TipoMovimento::Trasferimento ? tr("Trasferimento") : QString::fromStdString(voce.nomeCategoria);
    case RuoloCategoria:
        if (m.tipo == TipoMovimento::Trasferimento) {
            const QString origine = voce.nomeContoOrigine.empty() ? tr("Esterno") : QString::fromStdString(voce.nomeContoOrigine);
            const QString destinazione = voce.nomeContoDestinazione.empty() ? tr("Esterno") : QString::fromStdString(voce.nomeContoDestinazione);
            return origine + QStringLiteral(" → ") + destinazione;
        }
        return QString::fromStdString(voce.nomeCategoria);
    case RuoloGruppo:
        return QString::fromStdString(voce.nomeGruppo);
    case RuoloIcona:
        return QString::fromStdString(voce.icona);
    case RuoloColore:
        return QString::fromStdString(voce.colore);
    case RuoloTipo:
        return QString::fromUtf8(testo(m.tipo).data(), static_cast<qsizetype>(testo(m.tipo).size()));
    case RuoloImporto:
        return formato::importoConSegno(firmato());
    case RuoloSegno: {
        const Denaro valore = firmato();
        return valore.positivo() ? 1 : (valore.negativo() ? -1 : 0);
    }
    case RuoloEsclusa:
        return m.esclusaDalleStatistiche;
    case RuoloRimborso:
        return m.rimborsaMovimentoId.has_value();
    case RuoloInfoRimborso:
        if (m.tipo == TipoMovimento::Uscita && !voce.rimborsato.zero())
            return tr("rimborsata %1 · netto %2").arg(formato::importo(voce.rimborsato), formato::importo(m.importo - voce.rimborsato));
        if (m.rimborsaMovimentoId)
            return voce.descrizioneSpesaRimborsata.empty()
                ? tr("rimborso")
                : tr("rimborso di: %1").arg(QString::fromStdString(voce.descrizioneSpesaRimborsata));
        return QString();
    case RuoloNota:
        return m.nota ? QString::fromStdString(*m.nota) : QString();
    default:
        return {};
    }
}

QHash<int, QByteArray> ModelloMovimenti::roleNames() const
{
    return {
        {RuoloId, "idMovimento"},
        {RuoloGiorno, "giorno"},
        {RuoloTitoloGiorno, "titoloGiorno"},
        {RuoloDescrizione, "descrizione"},
        {RuoloCategoria, "categoria"},
        {RuoloGruppo, "gruppo"},
        {RuoloColore, "colore"},
        {RuoloIcona, "icona"},
        {RuoloTipo, "tipo"},
        {RuoloImporto, "importo"},
        {RuoloSegno, "segno"},
        {RuoloEsclusa, "esclusa"},
        {RuoloRimborso, "rimborso"},
        {RuoloInfoRimborso, "infoRimborso"},
        {RuoloNota, "nota"},
    };
}

} // namespace bilancio
