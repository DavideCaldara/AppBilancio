#include "viewmodel/statoviewmodel.h"

#include "servizi/serviziocategorie.h"
#include "servizi/servizioprovacalcoli.h"
#include "servizi/serviziostato.h"

#include <QStringList>

namespace bilancio {

StatoViewModel::StatoViewModel(ServizioStato *stato, ServizioCategorie *categorie, ServizioProvaCalcoli *prova,
                               QString erroreAvvio, QObject *parent)
    : QObject(parent)
    , m_servizioStato(stato)
    , m_servizioCategorie(categorie)
    , m_servizioProva(prova)
    , m_erroreAvvio(std::move(erroreAvvio))
    , m_modelloCategorie(this)
{
    aggiorna();
}

void StatoViewModel::aggiorna()
{
    if (!m_servizioStato || !m_servizioCategorie)
        return;

    try {
        const StatoArchivio stato = m_servizioStato->stato();
        m_percorsoDatabase = QString::fromStdString(stato.informazioni.percorso);
        m_versioneSchema = stato.informazioni.versioneSchema;
        m_idDispositivo = QString::fromStdString(stato.informazioni.idDispositivo);

        QStringList conti;
        for (const Conto &conto : stato.conti) {
            QString descrizione = QString::fromStdString(conto.nome);
            if (conto.principale)
                descrizione += tr(" (principale)");
            conti << descrizione;
        }
        m_conti = conti.join(QStringLiteral(", "));
        m_riepilogoCategorie = tr("%1 gruppi e %2 categorie, di cui archiviati %3 gruppi e %4 categorie")
                                   .arg(stato.gruppi).arg(stato.categorie)
                                   .arg(stato.gruppiArchiviati).arg(stato.categorieArchiviate);

        m_modelloCategorie.imposta(m_servizioCategorie->elenco(true));
    } catch (const std::exception &errore) {
        m_erroreAvvio = tr("Errore nella lettura del database: %1").arg(QString::fromUtf8(errore.what()));
    }
    emit statoCambiato();
}

void StatoViewModel::eseguiProvaCalcoli()
{
    if (!m_servizioProva)
        return;
    m_resocontoProva = QString::fromStdString(m_servizioProva->esegui());
    emit resocontoProvaCambiato();
}

} // namespace bilancio
