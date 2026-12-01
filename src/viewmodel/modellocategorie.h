#pragma once

#include "servizi/serviziocategorie.h"

#include <QAbstractListModel>
#include <QtQml/qqmlregistration.h>

#include <vector>

namespace bilancio {

// Elenco delle categorie per QML, nell'ordine dei gruppi.
class ModelloCategorie : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Creato dal C++")

public:
    enum Ruolo {
        RuoloNome = Qt::UserRole + 1,
        RuoloGruppo,
        RuoloColore,
        RuoloNatura,
        RuoloArchiviata,
        RuoloPrimaDelGruppo,
    };

    explicit ModelloCategorie(QObject *parent = nullptr);

    void imposta(std::vector<VoceCategoria> voci);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

private:
    std::vector<VoceCategoria> m_voci;
};

} // namespace bilancio
