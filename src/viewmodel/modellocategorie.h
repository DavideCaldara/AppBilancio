#pragma once

#include "servizi/serviziocategorie.h"

#include <QAbstractListModel>
#include <QtQml/qqmlregistration.h>

#include <vector>

namespace bilancio {

// Categorie da scegliere come chip nel modulo del movimento, dalle più usate.
class ModelloCategorie : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Creato dal C++")

public:
    enum Ruolo {
        RuoloId = Qt::UserRole + 1,
        RuoloNome,
        RuoloGruppo,
        RuoloColore,
        RuoloUtilizzi,
        RuoloInEvidenza, // tra le più usate
    };

    // Quante categorie al massimo stanno «in evidenza».
    static constexpr int inEvidenzaMassime = 8;

    explicit ModelloCategorie(QObject *parent = nullptr);

    void imposta(std::vector<VoceCategoria> voci);
    const std::vector<VoceCategoria> &voci() const { return m_voci; }

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

private:
    std::vector<VoceCategoria> m_voci;
};

} // namespace bilancio
