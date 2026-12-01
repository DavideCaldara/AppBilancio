#pragma once

#include <QObject>
#include <QString>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

namespace bilancio {

class ServizioRicorrenze;

// Sezione «Ricorrenti»: elenco delle regole, prossime scadenze, occorrenze da
// confermare. Si occupa anche della generazione all'avvio e al ritorno in primo
// piano, e dell'avviso in home quando sono stati registrati movimenti.
class RicorrentiViewModel : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Creato dal C++")

    // Regole: idRegola, nome, importo, tipo, frequenza, categoria, colore,
    // prossima, conferma (bool), attiva (bool), terminata (bool).
    Q_PROPERTY(QVariantList regole READ regole NOTIFY datiCambiati)
    // Da confermare: idOccorrenza, nome, data, importo, tipo.
    Q_PROPERTY(QVariantList daConfermare READ daConfermare NOTIFY datiCambiati)
    // Messaggio dopo una generazione («Registrati 3 movimenti ricorrenti»), vuoto se nulla.
    Q_PROPERTY(QString avviso READ avviso NOTIFY avvisoCambiato)
    Q_PROPERTY(QString errori READ errori NOTIFY datiCambiati)

public:
    explicit RicorrentiViewModel(ServizioRicorrenze &servizio, QObject *parent = nullptr);

    QVariantList regole() const { return m_regole; }
    QVariantList daConfermare() const { return m_daConfermare; }
    QString avviso() const { return m_avviso; }
    QString errori() const { return m_errori; }

    // Genera le occorrenze scadute; emette movimentiCambiati se ha registrato movimenti.
    Q_INVOKABLE void genera();
    Q_INVOKABLE void aggiorna();
    Q_INVOKABLE void conferma(qint64 idOccorrenza);
    Q_INVOKABLE void salta(qint64 idOccorrenza);
    Q_INVOKABLE void chiudiAvviso();

signals:
    void datiCambiati();
    void avvisoCambiato();
    void movimentiCambiati();

private:
    ServizioRicorrenze &m_servizio;
    QVariantList m_regole;
    QVariantList m_daConfermare;
    QString m_avviso;
    QString m_errori;
};

} // namespace bilancio
