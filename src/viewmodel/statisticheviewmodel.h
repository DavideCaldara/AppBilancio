#pragma once

#include "dominio/data.h"
#include "servizi/serviziosaldi.h"

#include <QObject>
#include <QString>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

#include <optional>
#include <string>

namespace bilancio {

class ServizioMovimenti;

// Sezione «Statistiche» (sezione 8): torta delle uscite effettive per gruppo,
// barre per gruppo con importo e percentuale, discesa nelle categorie di un
// gruppo e confronto tra entrate e uscite effettive degli ultimi 6 mesi.
class StatisticheViewModel : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Creato dal C++")

    Q_PROPERTY(QString titoloMese READ titoloMese NOTIFY datiCambiati)
    // Primo giorno del mese mostrato, «AAAA-MM-GG» (per il dialogo di scelta del mese).
    Q_PROPERTY(QString meseIso READ meseIso NOTIFY datiCambiati)
    Q_PROPERTY(bool meseDiOggi READ meseDiOggi NOTIFY datiCambiati)
    Q_PROPERTY(QString usciteEffettive READ usciteEffettive NOTIFY datiCambiati)
    Q_PROPERTY(QString entrate READ entrate NOTIFY datiCambiati)
    // Nome del gruppo in cui si è scesi, vuoto se si vedono tutti i gruppi.
    Q_PROPERTY(QString gruppoAperto READ gruppoAperto NOTIFY datiCambiati)
    Q_PROPERTY(QString totaleVista READ totaleVista NOTIFY datiCambiati)
    // Voci della vista (gruppi o categorie): nome, colore, frazione (0..1 del
    // totale), lunghezza (0..1 rispetto alla voce più alta), importo,
    // percentuale, gruppo (indice per la torta).
    Q_PROPERTY(QVariantList voci READ voci NOTIFY datiCambiati)
    // Ultimi 6 mesi: etichetta, entrate, uscite (testi), altezzaEntrate,
    // altezzaUscite (0..1), meseIso, selezionato.
    Q_PROPERTY(QVariantList andamento READ andamento NOTIFY datiCambiati)
    Q_PROPERTY(QString controllo READ controllo NOTIFY datiCambiati)
    Q_PROPERTY(bool controlloOk READ controlloOk NOTIFY datiCambiati)

public:
    static constexpr int mesiAndamento = 6;

    StatisticheViewModel(ServizioSaldi &saldi, ServizioMovimenti &movimenti, QObject *parent = nullptr);

    QString titoloMese() const { return m_titoloMese; }
    QString meseIso() const { return QString::fromStdString(m_mese.primoGiorno().iso()); }
    bool meseDiOggi() const;
    QString usciteEffettive() const { return m_usciteEffettive; }
    QString entrate() const { return m_entrate; }
    QString gruppoAperto() const { return m_gruppoAperto; }
    QString totaleVista() const { return m_totaleVista; }
    QVariantList voci() const { return m_voci; }
    QVariantList andamento() const { return m_andamento; }
    QString controllo() const { return m_controllo; }
    bool controlloOk() const { return m_controlloOk; }

    Q_INVOKABLE void aggiorna();
    Q_INVOKABLE void mesePrecedente();
    Q_INVOKABLE void meseSuccessivo();
    Q_INVOKABLE void tornaAOggi();
    Q_INVOKABLE void mostraMese(const QString &dataIso);
    // Scende nelle categorie del gruppo indicato (campo «gruppo» delle voci).
    Q_INVOKABLE void scendiNelGruppo(int indice);
    Q_INVOKABLE void tornaAiGruppi();

signals:
    void datiCambiati();

private:
    void costruisciVoci();

    ServizioSaldi &m_servizioSaldi;
    ServizioMovimenti &m_servizioMovimenti;
    Mese m_mese;
    std::optional<RiepilogoCategorie> m_riepilogo;
    int m_indiceGruppo = -1;
    std::string m_nomeGruppo; // del gruppo aperto, per ritrovarlo dopo un aggiornamento

    QString m_titoloMese;
    QString m_usciteEffettive;
    QString m_entrate;
    QString m_gruppoAperto;
    QString m_totaleVista;
    QVariantList m_voci;
    QVariantList m_andamento;
    QString m_controllo;
    bool m_controlloOk = true;
};

} // namespace bilancio
