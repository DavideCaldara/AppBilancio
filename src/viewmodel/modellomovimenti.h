#pragma once

#include "servizi/serviziomovimenti.h"

#include <QAbstractListModel>
#include <QtQml/qqmlregistration.h>

#include <vector>

namespace bilancio {

// Movimenti di un mese per la lista della home, raggruppabili per giorno.
class ModelloMovimenti : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Creato dal C++")

public:
    enum Ruolo {
        RuoloId = Qt::UserRole + 1,
        RuoloGiorno,          // ISO, per le sezioni della lista
        RuoloTitoloGiorno,    // «Lunedì 5 gennaio»
        RuoloDescrizione,
        RuoloCategoria,       // «Spesa» oppure «Conto corrente → Conto investimenti»
        RuoloGruppo,
        RuoloColore,
        RuoloIcona,
        RuoloTipo,            // entrata, uscita, trasferimento
        RuoloImporto,         // con segno rispetto al conto principale
        RuoloSegno,           // -1, 0, +1 rispetto al conto principale
        RuoloEsclusa,
        RuoloRimborso,        // è un rimborso collegato a una spesa
        RuoloInfoRimborso,    // «rimborsata 90,00 € · netto 30,00 €» o «rimborso di: Cena»
        RuoloNota,
    };

    explicit ModelloMovimenti(QObject *parent = nullptr);

    // mostraAnno: i titoli dei giorni includono l'anno (ricerca in tutti i mesi).
    void imposta(std::vector<VoceMovimento> voci, Id contoPrincipale, bool mostraAnno = false);
    // Somma degli importi con segno rispetto al conto principale.
    Denaro totale() const;

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

private:
    std::vector<VoceMovimento> m_voci;
    Id m_contoPrincipale = 0;
    bool m_mostraAnno = false;
};

} // namespace bilancio
