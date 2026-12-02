#pragma once

#include "dominio/entita.h"
#include "viewmodel/modellocategorie.h"

#include <QObject>
#include <QString>
#include <QVariantList>

#include <vector>
#include <QtQml/qqmlregistration.h>

namespace bilancio {

class ServizioCategorie;
class ServizioMovimenti;
class ServizioRicorrenze;

// Modulo per creare o modificare una regola ricorrente, con anteprima delle
// prossime scadenze e degli arretrati che verranno creati.
class RegolaViewModel : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Creato dal C++")

    Q_PROPERTY(bool modifica READ modifica NOTIFY moduloCambiato)
    Q_PROPERTY(QString nome READ nome WRITE setNome NOTIFY moduloCambiato)
    Q_PROPERTY(QString tipo READ tipo WRITE setTipo NOTIFY moduloCambiato)
    Q_PROPERTY(QString importoTesto READ importoTesto WRITE setImportoTesto NOTIFY moduloCambiato)
    Q_PROPERTY(qint64 categoriaId READ categoriaId WRITE setCategoriaId NOTIFY moduloCambiato)
    Q_PROPERTY(bilancio::ModelloCategorie *categorie READ categorie CONSTANT)
    Q_PROPERTY(bool versoInvestimenti READ versoInvestimenti WRITE setVersoInvestimenti NOTIFY moduloCambiato)
    // Strumenti tra cui scegliere: idStrumento, nome, esterno. Lo 0 è «nessuno strumento».
    Q_PROPERTY(QVariantList strumenti READ strumenti NOTIFY moduloCambiato)
    Q_PROPERTY(qint64 strumentoId READ strumentoId WRITE setStrumentoId NOTIFY moduloCambiato)
    Q_PROPERTY(QString frequenza READ frequenza WRITE setFrequenza NOTIFY moduloCambiato)
    Q_PROPERTY(int intervallo READ intervallo WRITE setIntervallo NOTIFY moduloCambiato)
    // 0 = il giorno della data di inizio.
    Q_PROPERTY(int giornoDelMese READ giornoDelMese WRITE setGiornoDelMese NOTIFY moduloCambiato)
    Q_PROPERTY(QString dataInizioIso READ dataInizioIso WRITE setDataInizioIso NOTIFY moduloCambiato)
    Q_PROPERTY(QString dataInizioTesto READ dataInizioTesto NOTIFY moduloCambiato)
    Q_PROPERTY(bool conFine READ conFine WRITE setConFine NOTIFY moduloCambiato)
    Q_PROPERTY(QString dataFineIso READ dataFineIso WRITE setDataFineIso NOTIFY moduloCambiato)
    Q_PROPERTY(QString dataFineTesto READ dataFineTesto NOTIFY moduloCambiato)
    Q_PROPERTY(bool chiediConferma READ chiediConferma WRITE setChiediConferma NOTIFY moduloCambiato)
    Q_PROPERTY(bool attiva READ attiva WRITE setAttiva NOTIFY moduloCambiato)
    Q_PROPERTY(QString anteprima READ anteprima NOTIFY moduloCambiato)
    Q_PROPERTY(QString errori READ errori NOTIFY moduloCambiato)

public:
    RegolaViewModel(ServizioRicorrenze &ricorrenze, ServizioCategorie &categorie, ServizioMovimenti &movimenti,
                    QObject *parent = nullptr);

    bool modifica() const { return m_regola.id != 0; }
    QString nome() const { return m_nome; }
    void setNome(const QString &nome);
    QString tipo() const;
    void setTipo(const QString &tipo);
    QString importoTesto() const { return m_importoTesto; }
    void setImportoTesto(const QString &testo);
    qint64 categoriaId() const { return m_categoriaId; }
    void setCategoriaId(qint64 id);
    ModelloCategorie *categorie() { return &m_categorie; }
    bool versoInvestimenti() const { return m_versoInvestimenti; }
    QVariantList strumenti() const { return m_strumenti; }
    qint64 strumentoId() const { return m_strumentoId; }
    void setStrumentoId(qint64 id);
    void setVersoInvestimenti(bool verso);
    QString frequenza() const;
    void setFrequenza(const QString &frequenza);
    int intervallo() const { return m_intervallo; }
    void setIntervallo(int intervallo);
    int giornoDelMese() const { return m_giornoDelMese; }
    void setGiornoDelMese(int giorno);
    QString dataInizioIso() const { return QString::fromStdString(m_dataInizio.iso()); }
    void setDataInizioIso(const QString &iso);
    QString dataInizioTesto() const;
    bool conFine() const { return m_conFine; }
    void setConFine(bool conFine);
    QString dataFineIso() const { return QString::fromStdString(m_dataFine.iso()); }
    void setDataFineIso(const QString &iso);
    QString dataFineTesto() const;
    bool chiediConferma() const { return m_chiediConferma; }
    void setChiediConferma(bool conferma);
    bool attiva() const { return m_attiva; }
    void setAttiva(bool attiva);
    QString anteprima() const { return m_anteprima; }
    QString errori() const { return m_errori; }

    Q_INVOKABLE void nuova();
    Q_INVOKABLE bool carica(qint64 id);
    // Prepara una regola mensile a partire da un movimento esistente.
    Q_INVOKABLE bool nuovaDaMovimento(qint64 idMovimento);
    Q_INVOKABLE void aggiungiCarattere(const QString &carattere);
    Q_INVOKABLE void cancellaCarattere();
    Q_INVOKABLE bool salva();
    Q_INVOKABLE bool elimina();

signals:
    void moduloCambiato();
    // Regole cambiate (e forse movimenti generati): le altre schermate vanno aggiornate.
    void regoleCambiate();

private:
    RegolaRicorrente regolaDalModulo() const;
    void caricaConti();
    void caricaCategorie();
    void aggiornaAnteprima();
    void cambiato();

    ServizioRicorrenze &m_ricorrenze;
    ServizioCategorie &m_servizioCategorie;
    ServizioMovimenti &m_movimenti;

    RegolaRicorrente m_regola; // quella caricata (id e campi non gestiti)
    QString m_nome;
    TipoMovimento m_tipo = TipoMovimento::Uscita;
    QString m_importoTesto;
    qint64 m_categoriaId = 0;
    bool m_versoInvestimenti = true;
    Frequenza m_frequenza = Frequenza::Mensile;
    int m_intervallo = 1;
    int m_giornoDelMese = 0;
    Data m_dataInizio;
    bool m_conFine = false;
    Data m_dataFine;
    bool m_chiediConferma = false;
    bool m_attiva = true;
    QString m_anteprima;
    QString m_errori;

    Id m_contoCorrente = 0;
    Id m_contoInvestimenti = 0;
    QVariantList m_strumenti;
    std::vector<Strumento> m_elencoStrumenti;
    qint64 m_strumentoId = 0;
    ModelloCategorie m_categorie;
};

} // namespace bilancio
