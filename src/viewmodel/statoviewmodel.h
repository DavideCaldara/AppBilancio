#pragma once

#include <QDate>
#include <QObject>
#include <QString>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

namespace bilancio {

class Orologio;
class ServizioDatiEsempio;
class ServizioProvaCalcoli;
class ServizioBackup;
class ServizioEsportazioneCsv;
class ServizioStato;

// Viewmodel della sezione «Informazioni e sviluppo» delle impostazioni:
// stato del database, dati di esempio e prova dei calcoli.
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
    Q_PROPERTY(bool datiEsempioDisponibili READ datiEsempioDisponibili NOTIFY statoCambiato)
    Q_PROPERTY(QString esitoDatiEsempio READ esitoDatiEsempio NOTIFY statoCambiato)
    Q_PROPERTY(QString esitoBackup READ esitoBackup NOTIFY statoCambiato)
    Q_PROPERTY(QString esitoRipristino READ esitoRipristino NOTIFY statoCambiato)
    Q_PROPERTY(bool ripristinoPronto READ ripristinoPronto NOTIFY statoCambiato)
    Q_PROPERTY(QString esitoEsportazioneCsv READ esitoEsportazioneCsv NOTIFY statoCambiato)
    Q_PROPERTY(QString esitoAzzeramento READ esitoAzzeramento NOTIFY statoCambiato)
    Q_PROPERTY(QString resocontoProva READ resocontoProva NOTIFY resocontoProvaCambiato)
    // Promemoria di backup: avviso in home se l'ultimo backup è troppo vecchio.
    Q_PROPERTY(bool promemoriaBackup READ promemoriaBackup NOTIFY backupCambiato)
    Q_PROPERTY(QString testoPromemoriaBackup READ testoPromemoriaBackup NOTIFY backupCambiato)
    Q_PROPERTY(QString ultimoBackup READ ultimoBackup NOTIFY backupCambiato)

public:
    // I servizi dell'archivio possono mancare se il database non si è aperto:
    // in quel caso la finestra mostra erroreAvvio.
    StatoViewModel(ServizioStato *stato, ServizioDatiEsempio *datiEsempio, ServizioProvaCalcoli *prova,
                   ServizioBackup *backup,
                   ServizioEsportazioneCsv *esportazioneCsv, const Orologio &orologio,
                   QString erroreAvvio, QObject *parent = nullptr);

    QString erroreAvvio() const { return m_erroreAvvio; }
    QString percorsoDatabase() const { return m_percorsoDatabase; }
    int versioneSchema() const { return m_versioneSchema; }
    QString idDispositivo() const { return m_idDispositivo; }
    QString conti() const { return m_conti; }
    QString riepilogoCategorie() const { return m_riepilogoCategorie; }
    bool datiEsempioDisponibili() const { return m_datiEsempioDisponibili; }
    QString esitoDatiEsempio() const { return m_esitoDatiEsempio; }
    QString esitoBackup() const { return m_esitoBackup; }
    QString esitoRipristino() const { return m_esitoRipristino; }
    bool ripristinoPronto() const { return m_ripristinoPronto; }
    QString esitoEsportazioneCsv() const { return m_esitoEsportazioneCsv; }
    QString esitoAzzeramento() const { return m_esitoAzzeramento; }
    QString resocontoProva() const { return m_resocontoProva; }
    bool promemoriaBackup() const { return m_promemoriaBackup; }
    QString testoPromemoriaBackup() const { return m_testoPromemoriaBackup; }
    QString ultimoBackup() const { return m_ultimoBackup; }

    // Giorni dall'ultimo backup oltre i quali compare il promemoria, e giorni
    // di pausa quando lo si chiude.
    static constexpr int giorniPromemoriaBackup = 30;
    static constexpr int giorniRinvioBackup = 7;

    Q_INVOKABLE void aggiorna();
    Q_INVOKABLE void generaDatiEsempio();
    Q_INVOKABLE void eseguiProvaCalcoli();
    Q_INVOKABLE void creaBackup(const QUrl &urlDestinazione);
    Q_INVOKABLE void ripristinaBackup(const QUrl &urlBackup);
    Q_INVOKABLE void esportaCsv(const QUrl &urlDestinazione);
    Q_INVOKABLE void condividiBackup();
    Q_INVOKABLE void condividiCsv();
    // Prepara l'azzeramento di dati e preferenze, applicato alla riapertura.
    // Vero se è pronto (l'app va chiusa); altrimenti l'errore è in esitoAzzeramento.
    Q_INVOKABLE bool azzeraTutto();
    // Nasconde il promemoria per qualche giorno.
    Q_INVOKABLE void rimandaPromemoriaBackup();

signals:
    void statoCambiato();
    void resocontoProvaCambiato();
    // I movimenti del database sono cambiati: le altre schermate vanno riaggiornate.
    void movimentiCambiati();
    void backupCambiato();

private:
    QDate dataOggi() const;
    // Annota nelle preferenze la data di un backup riuscito.
    void registraBackup();
    void aggiornaPromemoriaBackup();

    ServizioStato *m_servizioStato;
    ServizioDatiEsempio *m_servizioDatiEsempio;
    ServizioProvaCalcoli *m_servizioProva;
    ServizioBackup *m_servizioBackup;
    ServizioEsportazioneCsv *m_servizioEsportazioneCsv;
    const Orologio &m_orologio;

    QString m_erroreAvvio;
    QString m_percorsoDatabase;
    int m_versioneSchema = 0;
    QString m_idDispositivo;
    QString m_conti;
    QString m_riepilogoCategorie;
    bool m_datiEsempioDisponibili = false;
    QString m_esitoDatiEsempio;
    QString m_esitoBackup;
    QString m_esitoRipristino;
    bool m_ripristinoPronto = false;
    QString m_esitoEsportazioneCsv;
    QString m_esitoAzzeramento;
    QString m_resocontoProva;
    bool m_promemoriaBackup = false;
    QString m_testoPromemoriaBackup;
    QString m_ultimoBackup;
};

} // namespace bilancio
