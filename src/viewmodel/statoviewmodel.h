#pragma once

#include "viewmodel/modellocategorie.h"

#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

namespace bilancio {

class ServizioCategorie;
class ServizioProvaCalcoli;
class ServizioStato;

// Viewmodel della finestra di verifica di M1: stato del database, categorie
// iniziali e prova dei calcoli su dati inventati.
class StatoViewModel : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Creato dal C++")

    Q_PROPERTY(QString erroreAvvio READ erroreAvvio NOTIFY statoCambiato)
    Q_PROPERTY(QString percorsoDatabase READ percorsoDatabase NOTIFY statoCambiato)
    Q_PROPERTY(int versioneSchema READ versioneSchema NOTIFY statoCambiato)
    Q_PROPERTY(QString idDispositivo READ idDispositivo NOTIFY statoCambiato)
    Q_PROPERTY(QString conti READ conti NOTIFY statoCambiato)
    Q_PROPERTY(QString riepilogoCategorie READ riepilogoCategorie NOTIFY statoCambiato)
    Q_PROPERTY(ModelloCategorie *categorie READ categorie CONSTANT)
    Q_PROPERTY(QString resocontoProva READ resocontoProva NOTIFY resocontoProvaCambiato)

public:
    // I servizi possono mancare se il database non si è aperto: in quel caso
    // la finestra mostra erroreAvvio.
    StatoViewModel(ServizioStato *stato, ServizioCategorie *categorie, ServizioProvaCalcoli *prova,
                   QString erroreAvvio, QObject *parent = nullptr);

    QString erroreAvvio() const { return m_erroreAvvio; }
    QString percorsoDatabase() const { return m_percorsoDatabase; }
    int versioneSchema() const { return m_versioneSchema; }
    QString idDispositivo() const { return m_idDispositivo; }
    QString conti() const { return m_conti; }
    QString riepilogoCategorie() const { return m_riepilogoCategorie; }
    ModelloCategorie *categorie() { return &m_modelloCategorie; }
    QString resocontoProva() const { return m_resocontoProva; }

    Q_INVOKABLE void aggiorna();
    Q_INVOKABLE void eseguiProvaCalcoli();

signals:
    void statoCambiato();
    void resocontoProvaCambiato();

private:
    ServizioStato *m_servizioStato;
    ServizioCategorie *m_servizioCategorie;
    ServizioProvaCalcoli *m_servizioProva;

    QString m_erroreAvvio;
    QString m_percorsoDatabase;
    int m_versioneSchema = 0;
    QString m_idDispositivo;
    QString m_conti;
    QString m_riepilogoCategorie;
    ModelloCategorie m_modelloCategorie;
    QString m_resocontoProva;
};

} // namespace bilancio
