#include "viewmodel/modellospese.h"

#include "viewmodel/formato.h"

namespace bilancio {

ModelloSpese::ModelloSpese(QObject *parent)
    : QAbstractListModel(parent)
{
}

void ModelloSpese::imposta(std::vector<SpesaRimborsabile> spese)
{
    beginResetModel();
    m_spese = std::move(spese);
    endResetModel();
}

int ModelloSpese::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_spese.size());
}

QVariant ModelloSpese::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= rowCount())
        return {};
    const SpesaRimborsabile &voce = m_spese[static_cast<std::size_t>(index.row())];

    switch (role) {
    case RuoloId:
        return QVariant::fromValue<qint64>(voce.spesa.id);
    case Qt::DisplayRole:
    case RuoloDescrizione:
        return QString::fromStdString(voce.spesa.descrizione);
    case RuoloData:
        return QLocale().toString(formato::data(voce.spesa.data), QStringLiteral("d MMMM yyyy"));
    case RuoloImporto:
        return formato::importo(voce.spesa.importo);
    case RuoloRimborsato:
        return voce.rimborsato.zero() ? QString() : tr("già rimborsati %1").arg(formato::importo(voce.rimborsato));
    default:
        return {};
    }
}

QHash<int, QByteArray> ModelloSpese::roleNames() const
{
    return {
        {RuoloId, "idSpesa"},
        {RuoloDescrizione, "descrizione"},
        {RuoloData, "dataSpesa"},
        {RuoloImporto, "importo"},
        {RuoloRimborsato, "rimborsato"},
    };
}

} // namespace bilancio
