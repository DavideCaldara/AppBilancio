#pragma once

#include "dominio/data.h"
#include "servizi/serviziriconciliazione.h"

#include <QAbstractListModel>
#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

#include <vector>

namespace bilancio {

// Riconciliazioni registrate, dalla più recente.
class ModelloRiconciliazioni : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Creato dal C++")

public:
    enum Ruolo {
        RuoloId = Qt::UserRole + 1,
        RuoloData,
        RuoloSaldoReale,
        RuoloSaldoCalcolato,
        RuoloDiscrepanza,
        RuoloSegno,        // -1, 0, +1
        RuoloNota,
    };

    explicit ModelloRiconciliazioni(QObject *parent = nullptr);

    void imposta(std::vector<VoceRiconciliazione> voci);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

private:
    std::vector<VoceRiconciliazione> m_voci;
};

// Pagina «Riconciliazione»: saldo reale della banca a una data, confronto
// immediato con il saldo calcolato e storico delle riconciliazioni.
class RiconciliazioneViewModel : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Creato dal C++")

    Q_PROPERTY(QString dataIso READ dataIso WRITE setDataIso NOTIFY moduloCambiato)
    Q_PROPERTY(QString dataTesto READ dataTesto NOTIFY moduloCambiato)
    Q_PROPERTY(QString saldoRealeTesto READ saldoRealeTesto WRITE setSaldoRealeTesto NOTIFY moduloCambiato)
    Q_PROPERTY(QString nota READ nota WRITE setNota NOTIFY moduloCambiato)
    Q_PROPERTY(bool anteprimaValida READ anteprimaValida NOTIFY moduloCambiato)
    Q_PROPERTY(QString saldoCalcolato READ saldoCalcolato NOTIFY moduloCambiato)
    Q_PROPERTY(QString discrepanza READ discrepanza NOTIFY moduloCambiato)
    Q_PROPERTY(int segnoDiscrepanza READ segnoDiscrepanza NOTIFY moduloCambiato)
    Q_PROPERTY(QString spiegazione READ spiegazione NOTIFY moduloCambiato)
    Q_PROPERTY(QString errori READ errori NOTIFY moduloCambiato)
    Q_PROPERTY(bilancio::ModelloRiconciliazioni *storico READ storico CONSTANT)

public:
    explicit RiconciliazioneViewModel(ServizioRiconciliazione &servizio, QObject *parent = nullptr);

    QString dataIso() const { return QString::fromStdString(m_data.iso()); }
    void setDataIso(const QString &dataIso);
    QString dataTesto() const;
    QString saldoRealeTesto() const { return m_saldoRealeTesto; }
    void setSaldoRealeTesto(const QString &testo);
    QString nota() const { return m_nota; }
    void setNota(const QString &nota);
    bool anteprimaValida() const { return m_anteprimaValida; }
    QString saldoCalcolato() const { return m_saldoCalcolato; }
    QString discrepanza() const { return m_discrepanza; }
    int segnoDiscrepanza() const { return m_segnoDiscrepanza; }
    QString spiegazione() const { return m_spiegazione; }
    QString errori() const { return m_errori; }
    ModelloRiconciliazioni *storico() { return &m_storico; }

    // Riparte da oggi con il modulo vuoto e rilegge lo storico.
    Q_INVOKABLE void nuova();
    Q_INVOKABLE void aggiungiCarattere(const QString &carattere);
    Q_INVOKABLE void cambiaSegno();
    Q_INVOKABLE void cancellaCarattere();
    Q_INVOKABLE void spostaData(int giorni);
    Q_INVOKABLE bool salva();
    Q_INVOKABLE void elimina(qint64 id);

    // Testo che spiega una discrepanza, usato anche per le righe dello storico.
    static QString spiegazioneDiscrepanza(Denaro discrepanza);

signals:
    void moduloCambiato();

private:
    void aggiornaAnteprima();
    void aggiornaStorico();

    ServizioRiconciliazione &m_servizio;
    Data m_data;
    QString m_saldoRealeTesto;
    QString m_nota;
    bool m_anteprimaValida = false;
    QString m_saldoCalcolato;
    QString m_discrepanza;
    int m_segnoDiscrepanza = 0;
    QString m_spiegazione;
    QString m_errori;
    ModelloRiconciliazioni m_storico;
};

} // namespace bilancio
