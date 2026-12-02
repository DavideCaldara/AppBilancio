#include "viewmodel/modellocategorie.h"

#include <algorithm>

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

    const auto voceMappa = [](const VoceCategoria &voce) {
        return QVariantMap{
            {QStringLiteral("idCategoria"), QVariant::fromValue<qint64>(voce.categoria.id)},
            {QStringLiteral("nome"), QString::fromStdString(voce.categoria.nome)},
            {QStringLiteral("gruppo"), QString::fromStdString(voce.nomeGruppo)},
            {QStringLiteral("colore"), QString::fromStdString(voce.colore)},
            {QStringLiteral("icona"), QString::fromStdString(voce.categoria.icona.value_or(std::string()))},
        };
    };

    // L'elenco arriva ordinato per uso: le prime usate almeno una volta.
    m_piuUsate.clear();
    for (const VoceCategoria &voce : m_voci) {
        if (voce.utilizzi <= 0 || m_piuUsate.size() >= inEvidenzaMassime)
            break;
        m_piuUsate.append(voceMappa(voce));
    }

    // Raggruppate nell'ordine di gruppi e categorie delle impostazioni.
    std::vector<const VoceCategoria *> ordinate;
    for (const VoceCategoria &voce : m_voci)
        ordinate.push_back(&voce);
    std::stable_sort(ordinate.begin(), ordinate.end(), [](const VoceCategoria *a, const VoceCategoria *b) {
        if (a->ordineGruppo != b->ordineGruppo)
            return a->ordineGruppo < b->ordineGruppo;
        if (*a->categoria.padreId != *b->categoria.padreId)
            return *a->categoria.padreId < *b->categoria.padreId;
        if (a->categoria.ordine != b->categoria.ordine)
            return a->categoria.ordine < b->categoria.ordine;
        return a->categoria.id < b->categoria.id;
    });
    m_gruppi.clear();
    Id gruppoCorrente = -1;
    QVariantMap gruppo;
    QVariantList categorie;
    const auto chiudiGruppo = [&] {
        if (gruppoCorrente < 0)
            return;
        gruppo.insert(QStringLiteral("categorie"), categorie);
        m_gruppi.append(gruppo);
    };
    for (const VoceCategoria *voce : ordinate) {
        if (*voce->categoria.padreId != gruppoCorrente) {
            chiudiGruppo();
            gruppoCorrente = *voce->categoria.padreId;
            categorie.clear();
            gruppo = QVariantMap{
                {QStringLiteral("idGruppo"), QVariant::fromValue<qint64>(gruppoCorrente)},
                {QStringLiteral("nome"), QString::fromStdString(voce->nomeGruppo)},
                {QStringLiteral("colore"), QString::fromStdString(voce->colore)},
            };
        }
        categorie.append(voceMappa(*voce));
    }
    chiudiGruppo();
    emit elenchiCambiati();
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
