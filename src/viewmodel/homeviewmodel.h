#pragma once

#include "dominio/data.h"
#include "dominio/entita.h"
#include "viewmodel/modellomovimenti.h"

#include <QObject>
#include <QString>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

#include <vector>

namespace bilancio {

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
    Q_PROPERTY(bool meseDiOggi READ meseDiOggi NOTIFY datiCambiati)
    Q_PROPERTY(QString liquidita READ liquidita NOTIFY datiCambiati)
    Q_PROPERTY(bool liquiditaNegativa READ liquiditaNegativa NOTIFY datiCambiati)
    Q_PROPERTY(QString variazione READ variazione NOTIFY datiCambiati)
    Q_PROPERTY(int segnoVariazione READ segnoVariazione NOTIFY datiCambiati)
    Q_PROPERTY(QString entrate READ entrate NOTIFY datiCambiati)
    Q_PROPERTY(QString usciteEffettive READ usciteEffettive NOTIFY datiCambiati)
    Q_PROPERTY(QString versato READ versato NOTIFY datiCambiati)
    Q_PROPERTY(int numeroMovimenti READ numeroMovimenti NOTIFY datiCambiati)
    Q_PROPERTY(ModelloMovimenti *movimenti READ movimenti CONSTANT)
    Q_PROPERTY(QString errore READ errore NOTIFY datiCambiati)
    Q_PROPERTY(bool annullabile READ annullabile NOTIFY annullabileCambiato)
    Q_PROPERTY(QString messaggioEliminazione READ messaggioEliminazione NOTIFY annullabileCambiato)

public:
    HomeViewModel(ServizioMovimenti &movimenti, ServizioSaldi &saldi, QObject *parent = nullptr);

    QString titoloMese() const { return m_titoloMese; }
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

private:
    // Rilegge dati e riepilogo senza azzerare l'eventuale errore.
    void ricarica();
    void impostaAnnullabile(Id id);

    ServizioMovimenti &m_servizioMovimenti;
    ServizioSaldi &m_servizioSaldi;
    Mese m_mese;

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

    Id m_ultimoEliminato = 0;
    std::vector<Id> m_rimborsiScollegati; // da ricollegare se si annulla
    QString m_messaggioEliminazione;
    QTimer m_scadenzaAnnulla;
};

} // namespace bilancio
