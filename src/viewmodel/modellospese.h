#pragma once

#include "servizi/serviziomovimenti.h"

#include <QAbstractListModel>
#include <QtQml/qqmlregistration.h>

#include <vector>

namespace bilancio {

// Uscite tra cui scegliere quella rimborsata da un'entrata.
class ModelloSpese : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Creato dal C++")

public:
    enum Ruolo {
        RuoloId = Qt::UserRole + 1,
        RuoloDescrizione,
        RuoloData,        // «12 ottobre 2026»
        RuoloImporto,
        RuoloRimborsato,  // «già rimborsati 30,00 €», vuoto se nulla
    };

    explicit ModelloSpese(QObject *parent = nullptr);

    void imposta(std::vector<SpesaRimborsabile> spese);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

private:
    std::vector<SpesaRimborsabile> m_spese;
};

} // namespace bilancio
