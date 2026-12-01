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
    const auto riga = static_cast<std::size_t>(index.row());
    const VoceCategoria &voce = m_voci[riga];

    switch (role) {
    case Qt::DisplayRole:
    case RuoloNome:
        return QString::fromStdString(voce.categoria.nome);
    case RuoloGruppo:
        return QString::fromStdString(voce.nomeGruppo);
    case RuoloColore:
        return QString::fromStdString(voce.colore);
    case RuoloNatura:
        return voce.categoria.natura == Natura::Entrata ? QStringLiteral("entrata") : QStringLiteral("uscita");
    case RuoloArchiviata:
        return voce.categoria.archiviata || voce.gruppoArchiviato;
    case RuoloPrimaDelGruppo:
        return riga == 0 || m_voci[riga - 1].categoria.padreId != voce.categoria.padreId;
    default:
        return {};
    }
}

QHash<int, QByteArray> ModelloCategorie::roleNames() const
{
    return {
        {RuoloNome, "nome"},
        {RuoloGruppo, "gruppo"},
        {RuoloColore, "colore"},
        {RuoloNatura, "natura"},
        {RuoloArchiviata, "archiviata"},
        {RuoloPrimaDelGruppo, "primaDelGruppo"},
    };
}

} // namespace bilancio
