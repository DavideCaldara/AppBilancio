#pragma once

#include <QDate>
#include <QObject>
#include <QString>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

namespace bilancio {

class Orologio;
class ServizioBackup;

// Backup automatico (sezione 12): all'apertura dell'app, ogni sette giorni, una
// copia del database nella cartella del telefono scelta dall'utente. Solo Android.
class BackupAutomaticoViewModel : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Creato dal C++")

    Q_PROPERTY(bool disponibile READ disponibile CONSTANT)
    Q_PROPERTY(bool attivo READ attivo NOTIFY cambiato)
    Q_PROPERTY(QString nomeCartella READ nomeCartella NOTIFY cambiato)
    Q_PROPERTY(QString ultimaCopia READ ultimaCopia NOTIFY cambiato)
    // Vuoto se l'ultimo tentativo è riuscito.
    Q_PROPERTY(QString errore READ errore NOTIFY cambiato)

public:
    BackupAutomaticoViewModel(ServizioBackup &servizio, const Orologio &orologio, QObject *parent = nullptr);

    // Giorni tra una copia e l'altra, e copie conservate.
    static constexpr int giorniTraLeCopie = 7;
    static constexpr int copieConservate = 5;

    bool disponibile() const;
    bool attivo() const { return !m_cartella.isEmpty(); }
    QString nomeCartella() const { return m_nomeCartella; }
    QString ultimaCopia() const;
    QString errore() const { return m_errore; }

    // Attiva il backup nella cartella e fa subito una copia.
    Q_INVOKABLE void scegliCartella(const QUrl &cartella);
    // Le copie già fatte restano nella cartella.
    Q_INVOKABLE void disattiva();
    Q_INVOKABLE void copiaOra();
    // Fa una copia se è il momento: all'avvio e al ritorno in primo piano.
    void controlla();

signals:
    void cambiato();

private:
    QDate dataOggi() const;

    ServizioBackup &m_servizio;
    const Orologio &m_orologio;
    QString m_cartella; // indirizzo della cartella; vuoto = non attivo
    QString m_nomeCartella;
    QDate m_ultima;
    QString m_errore;
};

} // namespace bilancio
