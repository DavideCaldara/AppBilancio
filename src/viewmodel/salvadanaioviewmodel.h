#pragma once

#include "dominio/entita.h"
#include "viewmodel/modellospese.h"

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

namespace bilancio {

class ServizioMovimenti;
class ServizioSalvadanai;

// Pagina di un salvadanaio: dati (nome, obiettivo, data, icona, colore),
// avanzamento, quote, conclusione con l'acquisto collegato.
class SalvadanaioViewModel : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Creato dal C++")

    Q_PROPERTY(bool modifica READ modifica NOTIFY moduloCambiato)
    Q_PROPERTY(QString nome READ nome WRITE setNome NOTIFY moduloCambiato)
    Q_PROPERTY(QString obiettivoTesto READ obiettivoTesto WRITE setObiettivoTesto NOTIFY moduloCambiato)
    // Data obiettivo: un mese, salvato come suo ultimo giorno; vuota = nessuna data.
    Q_PROPERTY(bool conData READ conData NOTIFY moduloCambiato)
    Q_PROPERTY(QString meseObiettivoIso READ meseObiettivoIso NOTIFY moduloCambiato)
    Q_PROPERTY(QString meseObiettivoTesto READ meseObiettivoTesto NOTIFY moduloCambiato)
    Q_PROPERTY(QString icona READ icona WRITE setIcona NOTIFY moduloCambiato)
    Q_PROPERTY(QString colore READ colore WRITE setColore NOTIFY moduloCambiato)
    Q_PROPERTY(QStringList coloriProposti READ coloriProposti CONSTANT)
    Q_PROPERTY(QStringList iconeDisponibili READ iconeDisponibili CONSTANT)
    // Situazione del salvadanaio salvato.
    Q_PROPERTY(bool concluso READ concluso NOTIFY moduloCambiato)
    Q_PROPERTY(QString conclusione READ conclusione NOTIFY moduloCambiato)
    Q_PROPERTY(QString accantonato READ accantonato NOTIFY moduloCambiato)
    Q_PROPERTY(QString obiettivo READ obiettivo NOTIFY moduloCambiato)
    Q_PROPERTY(qreal frazione READ frazione NOTIFY moduloCambiato)
    Q_PROPERTY(QString dettaglio READ dettaglio NOTIFY moduloCambiato)
    Q_PROPERTY(QString suggerimento READ suggerimento NOTIFY moduloCambiato)
    // Quote: idQuota, data, importo, chi, nota.
    Q_PROPERTY(QVariantList quote READ quote NOTIFY moduloCambiato)
    Q_PROPERTY(QString errori READ errori NOTIFY moduloCambiato)
    // Modulo della quota (nuova o in modifica).
    Q_PROPERTY(bool quotaInModifica READ quotaInModifica NOTIFY quotaCambiata)
    Q_PROPERTY(QString quotaImportoTesto READ quotaImportoTesto WRITE setQuotaImportoTesto NOTIFY quotaCambiata)
    Q_PROPERTY(QString quotaDataIso READ quotaDataIso WRITE setQuotaDataIso NOTIFY quotaCambiata)
    Q_PROPERTY(QString quotaDataTesto READ quotaDataTesto NOTIFY quotaCambiata)
    Q_PROPERTY(QString quotaChi READ quotaChi WRITE setQuotaChi NOTIFY quotaCambiata)
    Q_PROPERTY(QString quotaNota READ quotaNota WRITE setQuotaNota NOTIFY quotaCambiata)
    Q_PROPERTY(QStringList nomiUsati READ nomiUsati NOTIFY quotaCambiata)
    Q_PROPERTY(QString erroriQuota READ erroriQuota NOTIFY quotaCambiata)
    // Uscite tra cui scegliere l'acquisto (stessa interfaccia del rimborso).
    Q_PROPERTY(bilancio::ModelloSpese *spese READ spese CONSTANT)

public:
    SalvadanaioViewModel(ServizioSalvadanai &servizio, ServizioMovimenti &movimenti, QObject *parent = nullptr);

    bool modifica() const { return m_salvadanaio.id != 0; }
    QString nome() const { return m_nome; }
    void setNome(const QString &valore);
    QString obiettivoTesto() const { return m_obiettivoTesto; }
    void setObiettivoTesto(const QString &valore);
    bool conData() const { return m_dataObiettivo.has_value(); }
    QString meseObiettivoIso() const;
    QString meseObiettivoTesto() const;
    QString icona() const { return m_icona; }
    void setIcona(const QString &valore);
    QString colore() const { return m_colore; }
    void setColore(const QString &valore);
    QStringList coloriProposti() const;
    QStringList iconeDisponibili() const;
    bool concluso() const { return m_salvadanaio.concluso(); }
    QString conclusione() const { return m_conclusione; }
    QString accantonato() const { return m_accantonato; }
    QString obiettivo() const { return m_obiettivo; }
    qreal frazione() const { return m_frazione; }
    QString dettaglio() const { return m_dettaglio; }
    QString suggerimento() const { return m_suggerimento; }
    QVariantList quote() const { return m_quote; }
    QString errori() const { return m_errori; }
    bool quotaInModifica() const { return m_quota.id != 0; }
    QString quotaImportoTesto() const { return m_quotaImportoTesto; }
    void setQuotaImportoTesto(const QString &valore);
    QString quotaDataIso() const { return QString::fromStdString(m_quota.data.iso()); }
    void setQuotaDataIso(const QString &valore);
    QString quotaDataTesto() const;
    QString quotaChi() const { return m_quotaChi; }
    void setQuotaChi(const QString &valore);
    QString quotaNota() const { return m_quotaNota; }
    void setQuotaNota(const QString &valore);
    QStringList nomiUsati() const { return m_nomiUsati; }
    QString erroriQuota() const { return m_erroriQuota; }
    ModelloSpese *spese() { return &m_spese; }

    Q_INVOKABLE void nuovo();
    Q_INVOKABLE bool carica(qint64 id);
    Q_INVOKABLE bool salva();
    Q_INVOKABLE void elimina();
    // Mese obiettivo da una data ISO qualsiasi del mese; vuoto toglie la data.
    Q_INVOKABLE void impostaMeseObiettivo(const QString &dataIso);

    Q_INVOKABLE void nuovaQuota();
    Q_INVOKABLE void caricaQuota(qint64 id);
    Q_INVOKABLE bool salvaQuota();
    Q_INVOKABLE void eliminaQuota();
    // Toglie un nome dai suggerimenti di «chi l'ha messa» (le quote restano com'erano);
    // torna se lo si riscrive in una quota. «Io» resta sempre.
    Q_INVOKABLE void nascondiNome(const QString &nome);
    // Tastierino del telefono per l'importo della quota.
    Q_INVOKABLE void aggiungiCarattere(const QString &carattere);
    Q_INVOKABLE void cancellaCarattere();

    Q_INVOKABLE void cercaSpese(const QString &testo);
    // Conclude collegando l'uscita scelta (stesso nome usato da DialogoSpese).
    Q_INVOKABLE void collegaSpesa(qint64 idSpesa);
    Q_INVOKABLE void concludiSenzaAcquisto();
    Q_INVOKABLE void riapri();

signals:
    void moduloCambiato();
    void quotaCambiata();
    // Elenco o somme dei salvadanai cambiati: il riquadro va riaggiornato.
    void salvadanaiCambiati();

private:
    void aggiornaSituazione();
    void caricaNomiUsati();
    void concludi(std::optional<Id> movimentoId);

    ServizioSalvadanai &m_servizio;
    ServizioMovimenti &m_movimenti;
    Salvadanaio m_salvadanaio;
    QString m_nome;
    QString m_obiettivoTesto;
    std::optional<Data> m_dataObiettivo;
    QString m_icona;
    QString m_colore;
    QString m_conclusione;
    QString m_accantonato;
    QString m_obiettivo;
    qreal m_frazione = -1;
    QString m_dettaglio;
    QString m_suggerimento;
    QVariantList m_quote;
    QString m_errori;

    QuotaSalvadanaio m_quota;
    QString m_quotaImportoTesto;
    QString m_quotaChi;
    QString m_quotaNota;
    QStringList m_nomiUsati;
    QString m_erroriQuota;
    ModelloSpese m_spese;
};

} // namespace bilancio
