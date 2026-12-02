#pragma once

#include <QObject>
#include <QString>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

namespace bilancio {

// Novità delle versioni («What's new»): l'elenco viene da qml/novita.json
// nelle risorse dell'app; l'ultima versione di cui l'utente ha visto le novità
// si ricorda nelle preferenze. All'avvio la pagina si apre se la versione
// installata è più nuova.
class NovitaViewModel : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Creato dal C++")

    Q_PROPERTY(QString versione READ versione CONSTANT)
    // Versioni dalla più recente: { versione, data, titolo, attuale,
    // novita: [{ icona, titolo, testo }] }.
    Q_PROPERTY(QVariantList versioni READ versioni CONSTANT)
    Q_PROPERTY(bool daMostrare READ daMostrare NOTIFY daMostrareCambiato)

public:
    explicit NovitaViewModel(QObject *parent = nullptr);

    QString versione() const { return m_versione; }
    QVariantList versioni() const { return m_versioni; }
    bool daMostrare() const { return m_daMostrare; }

    // L'utente ha visto le novità della versione installata.
    Q_INVOKABLE void segnaVista();

    // Confronto numerico tra versioni «a.b.c»: negativo, zero o positivo.
    static int confronta(const QString &a, const QString &b);

signals:
    void daMostrareCambiato();

private:
    QString m_versione;
    QVariantList m_versioni;
    bool m_daMostrare = false;
};

} // namespace bilancio
