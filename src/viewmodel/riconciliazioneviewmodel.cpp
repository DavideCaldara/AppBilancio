#include "viewmodel/riconciliazioneviewmodel.h"

#include "viewmodel/formato.h"
#include "viewmodel/tastierinoimporto.h"

#include <QDate>
#include <QLocale>

namespace bilancio {

namespace {

int segno(Denaro valore)
{
    return valore.positivo() ? 1 : (valore.negativo() ? -1 : 0);
}

} // namespace

// --- ModelloRiconciliazioni ---------------------------------------------------------

ModelloRiconciliazioni::ModelloRiconciliazioni(QObject *parent)
    : QAbstractListModel(parent)
{
}

void ModelloRiconciliazioni::imposta(std::vector<VoceRiconciliazione> voci)
{
    beginResetModel();
    m_voci = std::move(voci);
    endResetModel();
}

int ModelloRiconciliazioni::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_voci.size());
}

QVariant ModelloRiconciliazioni::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= rowCount())
        return {};
    const VoceRiconciliazione &voce = m_voci[static_cast<std::size_t>(index.row())];
    const Riconciliazione &r = voce.riconciliazione;
    switch (role) {
    case RuoloId: return QVariant::fromValue<qint64>(r.id);
    case Qt::DisplayRole:
    case RuoloData: return QLocale().toString(formato::data(r.data), QStringLiteral("d MMMM yyyy"));
    case RuoloSaldoReale: return formato::importo(r.saldoReale);
    case RuoloSaldoCalcolato: return formato::importo(voce.saldoCalcolato);
    case RuoloDiscrepanza: return voce.discrepanza.zero() ? tr("allineato") : formato::importoConSegno(voce.discrepanza);
    case RuoloSegno: return segno(voce.discrepanza);
    case RuoloNota: return r.nota ? QString::fromStdString(*r.nota) : QString();
    default: return {};
    }
}

QHash<int, QByteArray> ModelloRiconciliazioni::roleNames() const
{
    return {
        {RuoloId, "idRiconciliazione"},
        {RuoloData, "dataTesto"},
        {RuoloSaldoReale, "saldoReale"},
        {RuoloSaldoCalcolato, "saldoCalcolato"},
        {RuoloDiscrepanza, "discrepanza"},
        {RuoloSegno, "segno"},
        {RuoloNota, "nota"},
    };
}

// --- RiconciliazioneViewModel ---------------------------------------------------------

RiconciliazioneViewModel::RiconciliazioneViewModel(ServizioRiconciliazione &servizio, QObject *parent)
    : QObject(parent)
    , m_servizio(servizio)
    , m_data(servizio.oggi())
    , m_storico(this)
{
    nuova();
}

QString RiconciliazioneViewModel::spiegazioneDiscrepanza(Denaro discrepanza)
{
    const QString importo = formato::importo(discrepanza.negativo() ? -discrepanza : discrepanza);
    if (discrepanza.zero())
        return tr("Il saldo dell'app coincide con quello della banca.");
    if (discrepanza.positivo())
        return tr("L'app conta %1 in più della banca: probabilmente manca un'uscita o c'è un'entrata di troppo.").arg(importo);
    return tr("L'app conta %1 in meno della banca: probabilmente manca un'entrata o c'è un'uscita di troppo.").arg(importo);
}

void RiconciliazioneViewModel::setDataIso(const QString &dataIso)
{
    const std::optional<Data> data = Data::daIso(dataIso.toStdString());
    if (!data || *data == m_data)
        return;
    m_data = *data;
    aggiornaAnteprima();
}

QString RiconciliazioneViewModel::dataTesto() const
{
    const QDate data = formato::data(m_data);
    if (data == formato::data(m_servizio.oggi()))
        return tr("Oggi");
    return formato::maiuscolaIniziale(QLocale().toString(data, QStringLiteral("dddd d MMMM yyyy")));
}

void RiconciliazioneViewModel::setSaldoRealeTesto(const QString &testo)
{
    if (testo == m_saldoRealeTesto)
        return;
    m_saldoRealeTesto = testo;
    aggiornaAnteprima();
}

void RiconciliazioneViewModel::setNota(const QString &nota)
{
    if (nota == m_nota)
        return;
    m_nota = nota;
    emit moduloCambiato();
}

void RiconciliazioneViewModel::nuova()
{
    m_data = m_servizio.oggi();
    m_saldoRealeTesto.clear();
    m_nota.clear();
    m_errori.clear();
    aggiornaStorico();
    aggiornaAnteprima();
}

void RiconciliazioneViewModel::aggiungiCarattere(const QString &carattere)
{
    setSaldoRealeTesto(tastierino::aggiungi(m_saldoRealeTesto, carattere));
}

void RiconciliazioneViewModel::cambiaSegno()
{
    setSaldoRealeTesto(tastierino::cambiaSegno(m_saldoRealeTesto));
}

void RiconciliazioneViewModel::cancellaCarattere()
{
    setSaldoRealeTesto(tastierino::cancella(m_saldoRealeTesto));
}

void RiconciliazioneViewModel::spostaData(int giorni)
{
    setDataIso(formato::data(m_data).addDays(giorni).toString(Qt::ISODate));
}

void RiconciliazioneViewModel::aggiornaAnteprima()
{
    const std::optional<Denaro> reale = Denaro::analizza(m_saldoRealeTesto.toStdString());
    m_errori.clear(); // l'errore di un salvataggio precedente non vale più
    m_anteprimaValida = false;
    m_saldoCalcolato.clear();
    m_discrepanza.clear();
    m_spiegazione.clear();
    m_segnoDiscrepanza = 0;
    try {
        // Il saldo calcolato si mostra subito, la discrepanza quando c'è il saldo reale.
        const VoceRiconciliazione voce = m_servizio.anteprima(m_data, reale.value_or(Denaro{}));
        m_saldoCalcolato = formato::importo(voce.saldoCalcolato);
        if (reale) {
            m_anteprimaValida = true;
            m_discrepanza = voce.discrepanza.zero() ? tr("nessuna") : formato::importoConSegno(voce.discrepanza);
            m_segnoDiscrepanza = segno(voce.discrepanza);
            m_spiegazione = spiegazioneDiscrepanza(voce.discrepanza);
        }
    } catch (const std::exception &errore) {
        m_errori = QString::fromUtf8(errore.what());
    }
    emit moduloCambiato();
}

void RiconciliazioneViewModel::aggiornaStorico()
{
    try {
        m_storico.imposta(m_servizio.storico());
    } catch (const std::exception &errore) {
        m_errori = QString::fromUtf8(errore.what());
        m_storico.imposta({});
    }
}

bool RiconciliazioneViewModel::salva()
{
    const std::optional<Denaro> reale = Denaro::analizza(m_saldoRealeTesto.toStdString());
    if (!reale) {
        m_errori = tr("Inserisci il saldo che vedi nell'app della banca.");
        emit moduloCambiato();
        return false;
    }
    std::vector<std::string> errori;
    try {
        errori = m_servizio.registra(m_data, *reale, m_nota.trimmed().toStdString());
    } catch (const std::exception &errore) {
        errori.emplace_back(errore.what());
    }
    if (!errori.empty()) {
        m_errori = QString::fromStdString(errori.front());
        emit moduloCambiato();
        return false;
    }
    nuova();
    return true;
}

void RiconciliazioneViewModel::elimina(qint64 id)
{
    m_errori.clear();
    try {
        m_servizio.elimina(id);
    } catch (const std::exception &errore) {
        m_errori = QString::fromUtf8(errore.what());
    }
    aggiornaStorico();
    emit moduloCambiato();
}

} // namespace bilancio
