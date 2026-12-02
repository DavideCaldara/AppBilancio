#pragma once

#include "dominio/salvadanai.h"

#include <QObject>
#include <QString>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

namespace bilancio {

class ServizioSalvadanai;

// Testi comuni ai viewmodel dei salvadanai.
namespace testiSalvadanaio {
// «luglio 2027»
QString meseObiettivo(Data data);
// Riga sotto il nome: «Mancano 70,00 € · entro luglio 2027», «Obiettivo raggiunto»…
QString dettaglio(const SituazioneSalvadanaio &situazione);
// Voce per QML: idSalvadanaio, nome, icona, colore, accantonato, obiettivo,
// frazione (0–1, -1 senza obiettivo), dettaglio, concluso.
QVariantMap voce(const SituazioneSalvadanaio &situazione);
} // namespace testiSalvadanaio

// Riquadro «Salvadanai» nella sezione Investimenti: salvadanai aperti, conclusi
// e somma accantonata.
class SalvadanaiViewModel : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Creato dal C++")

    Q_PROPERTY(QVariantList aperti READ aperti NOTIFY datiCambiati)
    Q_PROPERTY(QVariantList conclusi READ conclusi NOTIFY datiCambiati)
    Q_PROPERTY(QString accantonato READ accantonato NOTIFY datiCambiati)
    Q_PROPERTY(bool mostraConclusi READ mostraConclusi WRITE setMostraConclusi NOTIFY datiCambiati)
    Q_PROPERTY(QString errori READ errori NOTIFY datiCambiati)

public:
    explicit SalvadanaiViewModel(ServizioSalvadanai &servizio, QObject *parent = nullptr);

    QVariantList aperti() const { return m_aperti; }
    QVariantList conclusi() const { return m_conclusi; }
    QString accantonato() const { return m_accantonato; }
    bool mostraConclusi() const { return m_mostraConclusi; }
    void setMostraConclusi(bool mostra);
    QString errori() const { return m_errori; }

    Q_INVOKABLE void aggiorna();

signals:
    void datiCambiati();

private:
    ServizioSalvadanai &m_servizio;
    QVariantList m_aperti;
    QVariantList m_conclusi;
    QString m_accantonato;
    bool m_mostraConclusi = false;
    QString m_errori;
};

} // namespace bilancio
