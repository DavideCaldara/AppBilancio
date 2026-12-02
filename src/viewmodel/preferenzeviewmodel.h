#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

namespace bilancio {

// Preferenze dell'interfaccia scelte nelle impostazioni, ricordate tra un
// avvio e l'altro. Per ora il tema: 0 = come il dispositivo, 1 = chiaro, 2 = scuro.
class PreferenzeViewModel : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Creato dal C++")

    Q_PROPERTY(int tema READ tema WRITE setTema NOTIFY temaCambiato)

public:
    enum Tema { ComeIlDispositivo = 0, Chiaro = 1, Scuro = 2 };
    Q_ENUM(Tema)

    // Legge la preferenza salvata e la applica subito.
    explicit PreferenzeViewModel(QObject *parent = nullptr);

    int tema() const { return m_tema; }
    void setTema(int tema);

    // Applica un tema senza salvarlo (opzione di sviluppo --tema).
    void applicaTemporaneamente(int tema);

signals:
    void temaCambiato();

private:
    static void applica(int tema);

    int m_tema = ComeIlDispositivo;
};

} // namespace bilancio
