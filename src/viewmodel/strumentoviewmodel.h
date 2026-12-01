#pragma once

#include "dominio/entita.h"

#include <QObject>
#include <QString>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

namespace bilancio {

class ServizioInvestimenti;

// Pagina di uno strumento: dati anagrafici, situazione, aggiornamento del
// valore con valutazione datata e storico delle valutazioni.
class StrumentoViewModel : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Creato dal C++")

    Q_PROPERTY(bool modifica READ modifica NOTIFY moduloCambiato)
    Q_PROPERTY(QString nome READ nome WRITE setNome NOTIFY moduloCambiato)
    Q_PROPERTY(QString tipo READ tipo WRITE setTipo NOTIFY moduloCambiato)
    Q_PROPERTY(bool esterno READ esterno WRITE setEsterno NOTIFY moduloCambiato)
    Q_PROPERTY(QString identificativo READ identificativo WRITE setIdentificativo NOTIFY moduloCambiato)
    Q_PROPERTY(QString versatoInizialeTesto READ versatoInizialeTesto WRITE setVersatoInizialeTesto NOTIFY moduloCambiato)
    Q_PROPERTY(QString dataAperturaIso READ dataAperturaIso WRITE setDataAperturaIso NOTIFY moduloCambiato)
    Q_PROPERTY(QString dataAperturaTesto READ dataAperturaTesto NOTIFY moduloCambiato)
    Q_PROPERTY(QString valoreInizialeTesto READ valoreInizialeTesto WRITE setValoreInizialeTesto NOTIFY moduloCambiato)
    Q_PROPERTY(bool archiviato READ archiviato WRITE setArchiviato NOTIFY moduloCambiato)
    Q_PROPERTY(bool esclusoDalPatrimonio READ esclusoDalPatrimonio WRITE setEsclusoDalPatrimonio NOTIFY moduloCambiato)
    // Situazione dello strumento salvato.
    Q_PROPERTY(QString valore READ valore NOTIFY moduloCambiato)
    Q_PROPERTY(QString versato READ versato NOTIFY moduloCambiato)
    Q_PROPERTY(QString rendimento READ rendimento NOTIFY moduloCambiato)
    Q_PROPERTY(int segnoRendimento READ segnoRendimento NOTIFY moduloCambiato)
    // Storico: idValutazione, data, valore.
    Q_PROPERTY(QVariantList valutazioni READ valutazioni NOTIFY moduloCambiato)
    // Nuova valutazione.
    Q_PROPERTY(QString dataValoreIso READ dataValoreIso WRITE setDataValoreIso NOTIFY moduloCambiato)
    Q_PROPERTY(QString dataValoreTesto READ dataValoreTesto NOTIFY moduloCambiato)
    Q_PROPERTY(QString nuovoValoreTesto READ nuovoValoreTesto WRITE setNuovoValoreTesto NOTIFY moduloCambiato)
    Q_PROPERTY(QString errori READ errori NOTIFY moduloCambiato)

public:
    explicit StrumentoViewModel(ServizioInvestimenti &servizio, QObject *parent = nullptr);

    bool modifica() const { return m_strumento.id != 0; }
    QString nome() const { return m_nome; }
    void setNome(const QString &valore);
    QString tipo() const;
    void setTipo(const QString &valore);
    bool esterno() const { return m_esterno; }
    void setEsterno(bool valore);
    QString identificativo() const { return m_identificativo; }
    void setIdentificativo(const QString &valore);
    QString versatoInizialeTesto() const { return m_versatoInizialeTesto; }
    void setVersatoInizialeTesto(const QString &valore);
    QString dataAperturaIso() const { return QString::fromStdString(m_dataApertura.iso()); }
    void setDataAperturaIso(const QString &valore);
    QString dataAperturaTesto() const;
    QString valoreInizialeTesto() const { return m_valoreInizialeTesto; }
    void setValoreInizialeTesto(const QString &valore);
    bool archiviato() const { return m_archiviato; }
    void setArchiviato(bool valore);
    bool esclusoDalPatrimonio() const { return m_esclusoDalPatrimonio; }
    void setEsclusoDalPatrimonio(bool valore);
    QString valore() const { return m_valore; }
    QString versato() const { return m_versato; }
    QString rendimento() const { return m_rendimento; }
    int segnoRendimento() const { return m_segnoRendimento; }
    QVariantList valutazioni() const { return m_valutazioni; }
    QString dataValoreIso() const { return QString::fromStdString(m_dataValore.iso()); }
    void setDataValoreIso(const QString &valore);
    QString dataValoreTesto() const;
    QString nuovoValoreTesto() const { return m_nuovoValoreTesto; }
    void setNuovoValoreTesto(const QString &valore);
    QString errori() const { return m_errori; }

    Q_INVOKABLE void nuovo();
    Q_INVOKABLE bool carica(qint64 id);
    Q_INVOKABLE bool salva();
    Q_INVOKABLE bool registraValore();
    Q_INVOKABLE void eliminaValutazione(qint64 id);

signals:
    void moduloCambiato();
    void strumentiCambiati();

private:
    void aggiornaSituazione();
    void impostaErrori(const std::vector<std::string> &errori);

    ServizioInvestimenti &m_servizio;
    Strumento m_strumento;
    QString m_nome;
    TipoStrumento m_tipo = TipoStrumento::Fondo;
    bool m_esterno = false;
    QString m_identificativo;
    QString m_versatoInizialeTesto;
    Data m_dataApertura;
    QString m_valoreInizialeTesto;
    bool m_archiviato = false;
    bool m_esclusoDalPatrimonio = false;
    QString m_valore;
    QString m_versato;
    QString m_rendimento;
    int m_segnoRendimento = 0;
    QVariantList m_valutazioni;
    Data m_dataValore;
    QString m_nuovoValoreTesto;
    QString m_errori;
};

} // namespace bilancio
