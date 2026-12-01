#include "viewmodel/modellocategorie.h"

namespace bilancio {

ModelloCategorie::ModelloCategorie(QObject *parent)
    : QAbstractListModel(parent)
{
}

void ModelloCategorie::imposta(std::vector<VoceCategoria> voci)
{
    beginResetModel();
    m_voci = std::move(voci);
    endResetModel();
}

int ModelloCategorie::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_voci.size());
}

QVariant ModelloCategorie::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= rowCount())
        return {};
    const VoceCategoria &voce = m_voci[static_cast<std::size_t>(index.row())];

    switch (role) {
    case RuoloId:
        return QVariant::fromValue<qint64>(voce.categoria.id);
    case Qt::DisplayRole:
    case RuoloNome:
        return QString::fromStdString(voce.categoria.nome);
    case RuoloGruppo:
        return QString::fromStdString(voce.nomeGruppo);
    case RuoloColore:
        return QString::fromStdString(voce.colore);
    case RuoloUtilizzi:
        return voce.utilizzi;
    case RuoloInEvidenza:
        // L'elenco è già ordinato per uso: sono in evidenza le prime usate almeno una volta.
        return voce.utilizzi > 0 && index.row() < inEvidenzaMassime;
    default:
        return {};
    }
}

QHash<int, QByteArray> ModelloCategorie::roleNames() const
{
    return {
        {RuoloId, "idCategoria"},
        {RuoloNome, "nome"},
        {RuoloGruppo, "gruppo"},
        {RuoloColore, "colore"},
        {RuoloUtilizzi, "utilizzi"},
        {RuoloInEvidenza, "inEvidenza"},
    };
}

} // namespace bilancio
