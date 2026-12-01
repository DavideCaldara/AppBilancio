#include "viewmodel/investimentiviewmodel.h"

#include "servizi/serviziinvestimenti.h"
#include "viewmodel/formato.h"

#include <QDir>
#include <QLocale>
#include <QSettings>
#include <QStandardPaths>

namespace bilancio {

namespace {

const QString chiaveIncludiEsterni = QStringLiteral("investimenti/includiEsterni");

// Preferenze dell'interfaccia in un file accanto al database (cartella privata dell'app).
QSettings preferenze()
{
    const QString cartella = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    return QSettings(QDir(cartella).filePath(QStringLiteral("impostazioni.ini")), QSettings::IniFormat);
}

} // namespace

InvestimentiViewModel::InvestimentiViewModel(ServizioInvestimenti &servizio, QObject *parent)
    : QObject(parent)
    , m_servizio(servizio)
{
    // Preferenza dell'interruttore, ricordata tra un avvio e l'altro.
    m_includiEsterni = preferenze().value(chiaveIncludiEsterni, false).toBool();
    aggiorna();
}

void InvestimentiViewModel::setIncludiEsterni(bool includi)
{
    if (includi == m_includiEsterni)
        return;
    m_includiEsterni = includi;
    preferenze().setValue(chiaveIncludiEsterni, includi);
    aggiorna();
}

void InvestimentiViewModel::aggiorna()
{
    m_strumenti.clear();
    try {
        const SituazioneInvestimenti s = m_servizio.situazione(m_includiEsterni);
        m_patrimonio = formato::importo(s.patrimonio.totale);
        m_liquidita = formato::importo(s.patrimonio.liquidita);
        m_contoInvestimenti = formato::importo(s.patrimonio.contoInvestimenti);
        m_esterni = formato::importo(s.patrimonio.esterni);

        for (const SituazioneStrumento &st : s.strumenti) {
            const int segno = st.rendimento.positivo() ? 1 : (st.rendimento.negativo() ? -1 : 0);
            m_strumenti.append(QVariantMap{
                {QStringLiteral("idStrumento"), QVariant::fromValue<qint64>(st.strumento.id)},
                {QStringLiteral("nome"), QString::fromStdString(st.strumento.nome)},
                {QStringLiteral("tipo"), QString::fromStdString(nomeTipoStrumento(st.strumento.tipo))},
                {QStringLiteral("esterno"), st.strumento.custodia == Custodia::Esterno},
                {QStringLiteral("archiviato"), st.strumento.archiviato},
                {QStringLiteral("esclusoDalPatrimonio"), st.strumento.esclusoDalPatrimonio},
                {QStringLiteral("valore"), st.ultima ? formato::importo(st.valore) : tr("Da valutare")},
                {QStringLiteral("versato"), formato::importo(st.versato)},
                {QStringLiteral("rendimento"), st.ultima ? formato::importoConSegno(st.rendimento) : tr("Non disponibile")},
                {QStringLiteral("percentuale"), st.rendimentoCentesimiDiPunto
                                                    ? formato::percentualeDaCentesimi(*st.rendimentoCentesimiDiPunto)
                                                    : QString()},
                {QStringLiteral("segno"), segno},
                {QStringLiteral("ultimaValutazione"), st.ultima
                                                          ? QLocale().toString(formato::data(st.ultima->data), QStringLiteral("d MMM yyyy"))
                                                          : QString()},
            });
        }

        if (s.trasferimentiSenzaStrumento == 0)
            m_notaSenzaStrumento.clear();
        else
            m_notaSenzaStrumento = tr("%1 trasferimenti verso il conto investimenti non sono attribuiti a uno strumento "
                                      "(%2 netti): non entrano nel versato. Aprili e scegli lo strumento.")
                                       .arg(s.trasferimentiSenzaStrumento)
                                       .arg(formato::importo(s.importoSenzaStrumento));
        m_errori.clear();
    } catch (const std::exception &errore) {
        m_errori = tr("Impossibile calcolare gli investimenti: %1").arg(QString::fromUtf8(errore.what()));
    }
    emit datiCambiati();
}

} // namespace bilancio
