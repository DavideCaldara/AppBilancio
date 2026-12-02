#pragma once

#include <QObject>
#include <QString>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

namespace bilancio {

class ServizioBenzina;

// Registro benzina (pagina aperta dalle Statistiche): riepilogo, spesa per
// mese e rifornimenti, da aggiungere, correggere o eliminare.
class BenzinaViewModel : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Creato dal C++")

    Q_PROPERTY(int rifornimenti READ rifornimenti NOTIFY datiCambiati)
    Q_PROPERTY(QString kmPercorsi READ kmPercorsi NOTIFY datiCambiati)
    Q_PROPERTY(QString spesa READ spesa NOTIFY datiCambiati)
    Q_PROPERTY(QString costoMedio READ costoMedio NOTIFY datiCambiati)
    Q_PROPERTY(QString kmMedi READ kmMedi NOTIFY datiCambiati)
    Q_PROPERTY(QString ultimo READ ultimo NOTIFY datiCambiati)
    // Dal più recente: { id, data, dataIso, km, kmTesto, kmParziali, importo,
    // importoTesto, costo100, litriTesto, nota, collegato }.
    Q_PROPERTY(QVariantList righe READ righe NOTIFY datiCambiati)
    // Ultimi 12 mesi: { etichetta, importo, altezza (0..1), meseCorrente }.
    Q_PROPERTY(QVariantList mesi READ mesi NOTIFY datiCambiati)
    Q_PROPERTY(QString oggiIso READ oggiIso NOTIFY datiCambiati)
    Q_PROPERTY(QString esito READ esito NOTIFY esitoCambiato)

public:
    explicit BenzinaViewModel(ServizioBenzina &servizio, QObject *parent = nullptr);

    int rifornimenti() const { return m_rifornimenti; }
    QString kmPercorsi() const { return m_kmPercorsi; }
    QString spesa() const { return m_spesa; }
    QString costoMedio() const { return m_costoMedio; }
    QString kmMedi() const { return m_kmMedi; }
    QString ultimo() const { return m_ultimo; }
    QVariantList righe() const { return m_righe; }
    QVariantList mesi() const { return m_mesi; }
    QString oggiIso() const { return m_oggiIso; }
    QString esito() const { return m_esito; }

    Q_INVOKABLE void aggiorna();
    // id 0 = nuovo rifornimento (non collegato a un movimento).
    Q_INVOKABLE bool salva(qint64 id, const QString &dataIso, const QString &kmTesto, const QString &importoTesto,
                           const QString &litriTesto, const QString &nota);
    Q_INVOKABLE bool elimina(qint64 id);
    Q_INVOKABLE void azzeraEsito();

    // Testo dei km per la lettura: «58.691 km».
    static QString km(qint64 valore);

signals:
    void datiCambiati();
    void esitoCambiato();

private:
    ServizioBenzina &m_servizio;
    int m_rifornimenti = 0;
    QString m_kmPercorsi;
    QString m_spesa;
    QString m_costoMedio;
    QString m_kmMedi;
    QString m_ultimo;
    QVariantList m_righe;
    QVariantList m_mesi;
    QString m_oggiIso;
    QString m_esito;
};

} // namespace bilancio
