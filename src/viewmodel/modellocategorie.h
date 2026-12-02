#pragma once

#include "servizi/serviziocategorie.h"

#include <QAbstractListModel>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

#include <vector>

namespace bilancio {

// Categorie da scegliere nel modulo del movimento e della regola: elenco
// dalle più usate, e le stesse categorie raggruppate per gruppo.
class ModelloCategorie : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Creato dal C++")

    // Le più usate (al massimo inEvidenzaMassime): { idCategoria, nome, gruppo, colore, icona }.
    Q_PROPERTY(QVariantList piuUsate READ piuUsate NOTIFY elenchiCambiati)
    // Gruppi nell'ordine delle impostazioni: { idGruppo, nome, colore,
    // categorie: [{ idCategoria, nome, gruppo, colore, icona }] }.
    Q_PROPERTY(QVariantList gruppi READ gruppi NOTIFY elenchiCambiati)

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
    QVariantList piuUsate() const { return m_piuUsate; }
    QVariantList gruppi() const { return m_gruppi; }

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

signals:
    void elenchiCambiati();

private:
    std::vector<VoceCategoria> m_voci;
    QVariantList m_piuUsate;
    QVariantList m_gruppi;
};

} // namespace bilancio
