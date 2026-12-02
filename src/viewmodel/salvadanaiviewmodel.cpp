#include "viewmodel/salvadanaiviewmodel.h"

#include "servizi/serviziosalvadanai.h"
#include "viewmodel/formato.h"

#include <QCoreApplication>
#include <QLocale>

namespace bilancio {

namespace testiSalvadanaio {

namespace {

QString tr(const char *testo)
{
    return QCoreApplication::translate("SalvadanaiViewModel", testo);
}

} // namespace

QString meseObiettivo(Data data)
{
    return QLocale().toString(formato::data(data), QStringLiteral("MMMM yyyy"));
}

QString dettaglio(const SituazioneSalvadanaio &situazione)
{
    const Salvadanaio &s = situazione.salvadanaio;
    if (s.concluso())
        return tr("Concluso il %1").arg(QLocale().toString(formato::data(*s.conclusoIl), QStringLiteral("d MMMM yyyy")));
    if (situazione.mancante) {
        if (!situazione.mancante->positivo())
            return tr("Obiettivo raggiunto");
        QString testo = tr("Mancano %1").arg(formato::importo(*situazione.mancante));
        if (s.dataObiettivo)
            testo += tr(" · entro %1").arg(meseObiettivo(*s.dataObiettivo));
        return testo;
    }
    if (situazione.quote == 0)
        return tr("Nessuna quota");
    return situazione.quote == 1 ? tr("1 quota") : tr("%1 quote").arg(situazione.quote);
}

QVariantMap voce(const SituazioneSalvadanaio &situazione)
{
    const Salvadanaio &s = situazione.salvadanaio;
    return QVariantMap{
        {QStringLiteral("idSalvadanaio"), QVariant::fromValue<qint64>(s.id)},
        {QStringLiteral("nome"), QString::fromStdString(s.nome)},
        {QStringLiteral("icona"), QString::fromStdString(s.icona.value_or(std::string()))},
        {QStringLiteral("colore"), QString::fromStdString(s.colore.value_or(std::string()))},
        {QStringLiteral("accantonato"), formato::importo(situazione.accantonato)},
        {QStringLiteral("obiettivo"), s.obiettivo ? formato::importo(*s.obiettivo) : QString()},
        {QStringLiteral("frazione"), situazione.permille ? *situazione.permille / 1000.0 : -1.0},
        {QStringLiteral("dettaglio"), dettaglio(situazione)},
        {QStringLiteral("concluso"), s.concluso()},
    };
}

} // namespace testiSalvadanaio

SalvadanaiViewModel::SalvadanaiViewModel(ServizioSalvadanai &servizio, QObject *parent)
    : QObject(parent)
    , m_servizio(servizio)
{
    aggiorna();
}

void SalvadanaiViewModel::setMostraConclusi(bool mostra)
{
    if (mostra == m_mostraConclusi)
        return;
    m_mostraConclusi = mostra;
    emit datiCambiati();
}

void SalvadanaiViewModel::aggiorna()
{
    m_aperti.clear();
    m_conclusi.clear();
    m_errori.clear();
    try {
        const ElencoSalvadanai elenco = m_servizio.elenco();
        for (const SituazioneSalvadanaio &s : elenco.aperti)
            m_aperti.append(testiSalvadanaio::voce(s));
        for (const SituazioneSalvadanaio &s : elenco.conclusi)
            m_conclusi.append(testiSalvadanaio::voce(s));
        m_accantonato = formato::importo(elenco.accantonato);
    } catch (const std::exception &errore) {
        m_errori = tr("Impossibile leggere i salvadanai: %1").arg(QString::fromUtf8(errore.what()));
    }
    emit datiCambiati();
}

} // namespace bilancio
