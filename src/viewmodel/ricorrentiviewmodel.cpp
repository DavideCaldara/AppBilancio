#include "viewmodel/ricorrentiviewmodel.h"

#include "servizi/servizioricorrenze.h"
#include "viewmodel/formato.h"

#include <QLocale>
#include <QStringList>

namespace bilancio {

namespace {

QString dataLeggibile(Data data)
{
    return QLocale().toString(formato::data(data), QStringLiteral("d MMMM yyyy"));
}

QString importoConTipo(Denaro importo, TipoMovimento tipo)
{
    if (tipo == TipoMovimento::Entrata)
        return formato::importoConSegno(importo);
    if (tipo == TipoMovimento::Uscita)
        return formato::importo(-importo);
    return formato::importo(importo);
}

QString testoTipo(TipoMovimento tipo)
{
    const std::string_view t = testo(tipo);
    return QString::fromUtf8(t.data(), static_cast<qsizetype>(t.size()));
}

} // namespace

RicorrentiViewModel::RicorrentiViewModel(ServizioRicorrenze &servizio, QObject *parent)
    : QObject(parent)
    , m_servizio(servizio)
{
}

void RicorrentiViewModel::genera()
{
    EsitoGenerazione esito;
    try {
        esito = m_servizio.genera();
    } catch (const std::exception &errore) {
        esito.errori.emplace_back(errore.what());
    }

    QStringList parti;
    if (esito.registrati == 1)
        parti << tr("Registrato 1 movimento ricorrente");
    else if (esito.registrati > 1)
        parti << tr("Registrati %1 movimenti ricorrenti").arg(esito.registrati);
    if (esito.daConfermare == 1)
        parti << tr("1 nuova scadenza da confermare");
    else if (esito.daConfermare > 1)
        parti << tr("%1 nuove scadenze da confermare").arg(esito.daConfermare);
    if (!esito.errori.empty())
        parti << tr("Alcune regole non sono state applicate: %1").arg(QString::fromStdString(esito.errori.front()));
    if (!parti.isEmpty()) {
        m_avviso = parti.join(QStringLiteral(" · "));
        emit avvisoCambiato();
    }

    aggiorna();
    if (esito.registrati > 0)
        emit movimentiCambiati();
}

void RicorrentiViewModel::aggiorna()
{
    m_regole.clear();
    m_daConfermare.clear();
    try {
        for (const VoceRegola &voce : m_servizio.regole()) {
            const RegolaRicorrente &r = voce.regola;
            m_regole.append(QVariantMap{
                {QStringLiteral("idRegola"), QVariant::fromValue<qint64>(r.id)},
                {QStringLiteral("nome"), QString::fromStdString(r.nome)},
                {QStringLiteral("importo"), importoConTipo(r.importo, r.tipo)},
                {QStringLiteral("tipo"), testoTipo(r.tipo)},
                {QStringLiteral("frequenza"), QString::fromStdString(voce.frequenza)},
                {QStringLiteral("categoria"), QString::fromStdString(voce.nomeCategoria)},
                {QStringLiteral("colore"), QString::fromStdString(voce.colore)},
                {QStringLiteral("icona"), QString::fromStdString(voce.icona)},
                {QStringLiteral("prossima"), voce.prossima ? dataLeggibile(*voce.prossima) : QString()},
                {QStringLiteral("conferma"), r.modalita == ModalitaRicorrenza::Conferma},
                {QStringLiteral("attiva"), r.attiva},
                {QStringLiteral("terminata"), !voce.prossima.has_value()},
            });
        }
        for (const VoceOccorrenza &voce : m_servizio.daConfermare()) {
            m_daConfermare.append(QVariantMap{
                {QStringLiteral("idOccorrenza"), QVariant::fromValue<qint64>(voce.occorrenza.id)},
                {QStringLiteral("nome"), QString::fromStdString(voce.regola.nome)},
                {QStringLiteral("data"), dataLeggibile(voce.occorrenza.scadenza)},
                {QStringLiteral("importo"), importoConTipo(voce.regola.importo, voce.regola.tipo)},
                {QStringLiteral("tipo"), testoTipo(voce.regola.tipo)},
            });
        }
        m_errori.clear();
    } catch (const std::exception &errore) {
        m_errori = tr("Impossibile leggere le ricorrenze: %1").arg(QString::fromUtf8(errore.what()));
    }
    emit datiCambiati();
}

void RicorrentiViewModel::conferma(qint64 idOccorrenza)
{
    std::vector<std::string> errori;
    try {
        errori = m_servizio.conferma(idOccorrenza);
    } catch (const std::exception &errore) {
        errori.emplace_back(errore.what());
    }
    aggiorna();
    if (errori.empty()) {
        emit movimentiCambiati();
    } else {
        m_errori = QString::fromStdString(errori.front());
        emit datiCambiati();
    }
}

void RicorrentiViewModel::salta(qint64 idOccorrenza)
{
    QString erroreSalto;
    try {
        m_servizio.salta(idOccorrenza);
    } catch (const std::exception &errore) {
        erroreSalto = tr("Impossibile saltare la scadenza: %1").arg(QString::fromUtf8(errore.what()));
    }
    aggiorna(); // azzera gli errori: quello del salto va dopo
    if (!erroreSalto.isEmpty()) {
        m_errori = erroreSalto;
        emit datiCambiati();
    }
}

void RicorrentiViewModel::chiudiAvviso()
{
    m_avviso.clear();
    emit avvisoCambiato();
}

} // namespace bilancio
