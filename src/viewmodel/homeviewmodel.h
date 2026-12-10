#pragma once

#include "dominio/data.h"
#include "dominio/entita.h"
#include "servizi/serviziomovimenti.h"
#include "viewmodel/modellomovimenti.h"

#include <QObject>
#include <QString>
#include <QTimer>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

#include <vector>

namespace bilancio {

class ServizioCategorie;
class ServizioMovimenti;
class ServizioSaldi;

// Home «Movimenti»: mese selezionato, liquidità a fine mese, riepilogo e
// lista dei movimenti; eliminazione logica con possibilità di annullare.
class HomeViewModel : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Creato dal C++")

    Q_PROPERTY(QString titoloMese READ titoloMese NOTIFY datiCambiati)
    Q_PROPERTY(QString meseIso READ meseIso NOTIFY datiCambiati)
    Q_PROPERTY(bool meseDiOggi READ meseDiOggi NOTIFY datiCambiati)
    Q_PROPERTY(QString liquidita READ liquidita NOTIFY datiCambiati)
    Q_PROPERTY(bool liquiditaNegativa READ liquiditaNegativa NOTIFY datiCambiati)
    Q_PROPERTY(QString variazione READ variazione NOTIFY datiCambiati)
    Q_PROPERTY(int segnoVariazione READ segnoVariazione NOTIFY datiCambiati)
    Q_PROPERTY(QString entrate READ entrate NOTIFY datiCambiati)
    Q_PROPERTY(QString usciteEffettive READ usciteEffettive NOTIFY datiCambiati)
    Q_PROPERTY(QString versato READ versato NOTIFY datiCambiati)
    Q_PROPERTY(int numeroMovimenti READ numeroMovimenti NOTIFY datiCambiati)
    Q_PROPERTY(bilancio::ModelloMovimenti *movimenti READ movimenti CONSTANT)
    Q_PROPERTY(QString errore READ errore NOTIFY datiCambiati)
    Q_PROPERTY(bool annullabile READ annullabile NOTIFY annullabileCambiato)
    Q_PROPERTY(QString testoRicerca READ testoRicerca WRITE setTestoRicerca NOTIFY filtriCambiati)
    Q_PROPERTY(qint64 filtroCategoria READ filtroCategoria WRITE setFiltroCategoria NOTIFY filtriCambiati)
    Q_PROPERTY(bool cercaInTuttiIMesi READ cercaInTuttiIMesi WRITE setCercaInTuttiIMesi NOTIFY filtriCambiati)
    Q_PROPERTY(bool filtroAttivo READ filtroAttivo NOTIFY filtriCambiati)
    Q_PROPERTY(QString riepilogoFiltro READ riepilogoFiltro NOTIFY datiCambiati)
    Q_PROPERTY(QVariantList opzioniFiltro READ opzioniFiltro NOTIFY opzioniFiltroCambiate)
    Q_PROPERTY(QString messaggioEliminazione READ messaggioEliminazione NOTIFY annullabileCambiato)

public:
    // Valori speciali di filtroCategoria.
    static constexpr qint64 tutteLeCategorie = 0;
    static constexpr qint64 soloTrasferimenti = -1;

    HomeViewModel(ServizioMovimenti &movimenti, ServizioSaldi &saldi, ServizioCategorie &categorie,
                  QObject *parent = nullptr);

    QString titoloMese() const { return m_titoloMese; }
    // Primo giorno del mese mostrato, ISO.
    QString meseIso() const { return QString::fromStdString(m_mese.primoGiorno().iso()); }
    bool meseDiOggi() const;
    QString liquidita() const { return m_liquidita; }
    bool liquiditaNegativa() const { return m_liquiditaNegativa; }
    QString variazione() const { return m_variazione; }
    int segnoVariazione() const { return m_segnoVariazione; }
    QString entrate() const { return m_entrate; }
    QString usciteEffettive() const { return m_usciteEffettive; }
    QString versato() const { return m_versato; }
    int numeroMovimenti() const { return m_modello.rowCount(); }
    ModelloMovimenti *movimenti() { return &m_modello; }
    QString errore() const { return m_errore; }
    bool annullabile() const { return m_ultimoEliminato != 0; }
    QString messaggioEliminazione() const { return m_messaggioEliminazione; }
    QString testoRicerca() const { return m_testoRicerca; }
    void setTestoRicerca(const QString &testo);
    qint64 filtroCategoria() const { return m_filtroCategoria; }
    void setFiltroCategoria(qint64 id);
    bool cercaInTuttiIMesi() const { return m_cercaInTuttiIMesi; }
    void setCercaInTuttiIMesi(bool ovunque);
    bool filtroAttivo() const;
    QString riepilogoFiltro() const { return m_riepilogoFiltro; }
    QVariantList opzioniFiltro() const { return m_opzioniFiltro; }

    Q_INVOKABLE void azzeraFiltri();
    // Rilegge l'elenco delle categorie per il filtro.
    Q_INVOKABLE void aggiornaOpzioniFiltro();

    Q_INVOKABLE void aggiorna();
    Q_INVOKABLE void mesePrecedente();
    Q_INVOKABLE void meseSuccessivo();
    Q_INVOKABLE void tornaAOggi();
    // Elimina (logicamente) il movimento; si può annullare finché non scade il tempo.
    Q_INVOKABLE void elimina(qint64 id);
    Q_INVOKABLE void annullaEliminazione();
    // Porta la home sul mese di una data ISO (per esempio dopo un salvataggio).
    Q_INVOKABLE void mostraMeseDi(const QString &dataIso);

signals:
    void datiCambiati();
    void annullabileCambiato();
    void filtriCambiati();
    void opzioniFiltroCambiate();

private:
    // Rilegge riepilogo del mese e lista senza azzerare l'eventuale errore.
    void ricarica();
    // Riapplica i filtri alla sola lista: il riepilogo del mese non ne dipende.
    void aggiornaLista();
    void leggiRiepilogo();
    void leggiLista();
    // Esegue una lettura e ne segnala l'esito, mostrando l'eventuale errore.
    template <typename Lettura>
    void leggi(Lettura lettura);
    void impostaAnnullabile(Id id);

    ServizioMovimenti &m_servizioMovimenti;
    ServizioSaldi &m_servizioSaldi;
    ServizioCategorie &m_servizioCategorie;
    Mese m_mese;
    Id m_contoPrincipale = 0; // 0 finché il riepilogo non è stato letto

    QString m_titoloMese;
    QString m_liquidita;
    bool m_liquiditaNegativa = false;
    QString m_variazione;
    int m_segnoVariazione = 0;
    QString m_entrate;
    QString m_usciteEffettive;
    QString m_versato;
    QString m_errore;
    ModelloMovimenti m_modello;

    QString m_testoRicerca;
    qint64 m_filtroCategoria = tutteLeCategorie;
    bool m_cercaInTuttiIMesi = false;
    QString m_riepilogoFiltro;
    QVariantList m_opzioniFiltro;

    Id m_ultimoEliminato = 0;
    EliminazioneMovimento m_eliminazione; // da annullare con annullaEliminazione()
    QString m_messaggioEliminazione;
    QTimer m_scadenzaAnnulla;
};

} // namespace bilancio
