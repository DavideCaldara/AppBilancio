#pragma once

#include "dominio/data.h"
#include "servizi/serviziosaldi.h"

#include <QAbstractListModel>
#include <QObject>
#include <QString>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

#include <vector>

namespace bilancio {

class ServizioMovimenti;

// Righe del riepilogo mensile: intestazioni di sezione, gruppi e categorie.
class ModelloRiepilogo : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Creato dal C++")

public:
    enum Ruolo {
        RuoloLivello = Qt::UserRole + 1, // 0 sezione, 1 gruppo, 2 categoria
        RuoloNome,
        RuoloColore,
        RuoloImporto,
        RuoloPercentuale,  // del totale della sezione, «34 %»
        RuoloFrazione,     // 0..1, per la barra
        RuoloDettaglio,    // «3 movimenti · rimborsati 30,00 €»
        RuoloUscita,       // la riga appartiene alle uscite
        RuoloGruppo,       // indice del gruppo nella sezione (anche per le sue categorie), -1 per le sezioni
    };

    struct Riga
    {
        int livello = 0;
        QString nome;
        QString colore;
        QString importo;
        QString percentuale;
        double frazione = 0.0;
        QString dettaglio;
        bool uscita = true;
        int gruppo = -1;
    };

    explicit ModelloRiepilogo(QObject *parent = nullptr);

    void imposta(std::vector<Riga> righe);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

private:
    std::vector<Riga> m_righe;
};

// Pagina «Riepilogo del mese»: totali per gruppo e categoria.
class RiepilogoViewModel : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Creato dal C++")

    Q_PROPERTY(QString titoloMese READ titoloMese NOTIFY datiCambiati)
    // Primo giorno del mese mostrato, «AAAA-MM-GG» (per il dialogo di scelta del mese).
    Q_PROPERTY(QString meseIso READ meseIso NOTIFY datiCambiati)
    Q_PROPERTY(QString entrate READ entrate NOTIFY datiCambiati)
    Q_PROPERTY(QString usciteEffettive READ usciteEffettive NOTIFY datiCambiati)
    Q_PROPERTY(QString variazione READ variazione NOTIFY datiCambiati)
    Q_PROPERTY(int segnoVariazione READ segnoVariazione NOTIFY datiCambiati)
    Q_PROPERTY(QString controllo READ controllo NOTIFY datiCambiati)
    Q_PROPERTY(bool controlloOk READ controlloOk NOTIFY datiCambiati)
    Q_PROPERTY(bilancio::ModelloRiepilogo *righe READ righe CONSTANT)
    // Fette della torta: gruppi di uscite con totale positivo, nell'ordine delle righe.
    // Ogni voce: nome, colore, frazione (0..1), importo, percentuale, gruppo (indice).
    Q_PROPERTY(QVariantList fette READ fette NOTIFY datiCambiati)

public:
    RiepilogoViewModel(ServizioSaldi &saldi, ServizioMovimenti &movimenti, QObject *parent = nullptr);

    QString titoloMese() const { return m_titoloMese; }
    QString meseIso() const { return QString::fromStdString(m_mese.primoGiorno().iso()); }
    QString entrate() const { return m_entrate; }
    QString usciteEffettive() const { return m_usciteEffettive; }
    QString variazione() const { return m_variazione; }
    int segnoVariazione() const { return m_segnoVariazione; }
    QString controllo() const { return m_controllo; }
    bool controlloOk() const { return m_controlloOk; }
    ModelloRiepilogo *righe() { return &m_righe; }
    QVariantList fette() const { return m_fette; }

    // Mostra il mese della data ISO indicata (di solito quello della home).
    Q_INVOKABLE void mostraMese(const QString &dataIso);
    Q_INVOKABLE void mesePrecedente();
    Q_INVOKABLE void meseSuccessivo();

signals:
    void datiCambiati();

private:
    void aggiorna();

    ServizioSaldi &m_servizioSaldi;
    ServizioMovimenti &m_servizioMovimenti;
    Mese m_mese;

    QString m_titoloMese;
    QString m_entrate;
    QString m_usciteEffettive;
    QString m_variazione;
    int m_segnoVariazione = 0;
    QString m_controllo;
    bool m_controlloOk = true;
    ModelloRiepilogo m_righe;
    QVariantList m_fette;
};

} // namespace bilancio
