#include "viewmodel/salvadanaioviewmodel.h"

#include "servizi/serviziocategorie.h"
#include "servizi/serviziomovimenti.h"
#include "servizi/serviziosalvadanai.h"
#include "viewmodel/formato.h"
#include "viewmodel/preferenze.h"
#include "viewmodel/salvadanaiviewmodel.h"
#include "viewmodel/tastierinoimporto.h"

#include <QLocale>

namespace bilancio {

namespace {

// Nomi tolti dai suggerimenti, nelle preferenze dell'app.
const QString chiaveNomiNascosti = QStringLiteral("salvadanai/nomiNascosti");

QStringList nomiNascosti()
{
    return preferenze::apri().value(chiaveNomiNascosti).toStringList();
}

void salvaNomiNascosti(const QStringList &nomi)
{
    QSettings impostazioni = preferenze::apri();
    if (nomi.isEmpty())
        impostazioni.remove(chiaveNomiNascosti);
    else
        impostazioni.setValue(chiaveNomiNascosti, nomi);
    impostazioni.sync();
}

QString unisci(const std::vector<std::string> &errori)
{
    QStringList testi;
    for (const std::string &errore : errori)
        testi << QString::fromStdString(errore);
    return testi.join(u'\n');
}

std::optional<std::string> testoFacoltativo(const QString &testo)
{
    const QString pulito = testo.trimmed();
    return pulito.isEmpty() ? std::nullopt : std::optional<std::string>(pulito.toStdString());
}

} // namespace

SalvadanaioViewModel::SalvadanaioViewModel(ServizioSalvadanai &servizio, ServizioMovimenti &movimenti, QObject *parent)
    : QObject(parent)
    , m_servizio(servizio)
    , m_movimenti(movimenti)
    , m_spese(this)
{
    nuovo();
}

#define BILANCIO_IMPOSTA(membro, valore, segnale) \
    if ((valore) == (membro))                     \
        return;                                   \
    membro = (valore);                            \
    emit segnale();

void SalvadanaioViewModel::setNome(const QString &valore) { BILANCIO_IMPOSTA(m_nome, valore, moduloCambiato) }
void SalvadanaioViewModel::setObiettivoTesto(const QString &valore) { BILANCIO_IMPOSTA(m_obiettivoTesto, valore, moduloCambiato) }
void SalvadanaioViewModel::setIcona(const QString &valore) { BILANCIO_IMPOSTA(m_icona, valore, moduloCambiato) }
void SalvadanaioViewModel::setColore(const QString &valore) { BILANCIO_IMPOSTA(m_colore, valore, moduloCambiato) }
void SalvadanaioViewModel::setQuotaImportoTesto(const QString &valore) { BILANCIO_IMPOSTA(m_quotaImportoTesto, valore, quotaCambiata) }
void SalvadanaioViewModel::setQuotaChi(const QString &valore) { BILANCIO_IMPOSTA(m_quotaChi, valore, quotaCambiata) }
void SalvadanaioViewModel::setQuotaNota(const QString &valore) { BILANCIO_IMPOSTA(m_quotaNota, valore, quotaCambiata) }

#undef BILANCIO_IMPOSTA

QString SalvadanaioViewModel::meseObiettivoIso() const
{
    return QString::fromStdString((m_dataObiettivo ? *m_dataObiettivo : m_servizio.oggi()).iso());
}

QString SalvadanaioViewModel::meseObiettivoTesto() const
{
    return m_dataObiettivo ? testiSalvadanaio::meseObiettivo(*m_dataObiettivo) : tr("Nessuna data");
}

void SalvadanaioViewModel::impostaMeseObiettivo(const QString &dataIso)
{
    std::optional<Data> data;
    if (!dataIso.isEmpty()) {
        data = Data::daIso(dataIso.toStdString());
        if (!data)
            return;
        data = data->fineMese();
    }
    if (data == m_dataObiettivo)
        return;
    m_dataObiettivo = data;
    emit moduloCambiato();
}

QStringList SalvadanaioViewModel::coloriProposti() const
{
    QStringList colori;
    for (const std::string &colore : ServizioCategorie::coloriProposti())
        colori << QString::fromStdString(colore);
    return colori;
}

QStringList SalvadanaioViewModel::iconeDisponibili() const
{
    QStringList icone;
    for (const std::string &icona : ServizioCategorie::iconeDisponibili())
        icone << QString::fromStdString(icona);
    return icone;
}

void SalvadanaioViewModel::nuovo()
{
    m_salvadanaio = Salvadanaio{};
    m_nome.clear();
    m_obiettivoTesto.clear();
    m_dataObiettivo.reset();
    m_icona = QStringLiteral("salvadanaio");
    m_colore = QStringLiteral("#db2777"); // rosa, come il classico porcellino
    m_errori.clear();
    aggiornaSituazione();
    emit moduloCambiato();
}

bool SalvadanaioViewModel::carica(qint64 id)
{
    std::optional<SituazioneSalvadanaio> situazione;
    try {
        situazione = m_servizio.situazione(id);
    } catch (const std::exception &errore) {
        m_errori = QString::fromUtf8(errore.what());
    }
    if (!situazione)
        return false;
    const Salvadanaio &s = situazione->salvadanaio;
    m_salvadanaio = s;
    m_nome = QString::fromStdString(s.nome);
    m_obiettivoTesto = s.obiettivo ? QString::fromStdString(s.obiettivo->formattaSenzaSimbolo()) : QString();
    m_dataObiettivo = s.dataObiettivo;
    m_icona = QString::fromStdString(s.icona.value_or(std::string()));
    m_colore = QString::fromStdString(s.colore.value_or(std::string()));
    m_errori.clear();
    aggiornaSituazione();
    emit moduloCambiato();
    return true;
}

void SalvadanaioViewModel::aggiornaSituazione()
{
    m_conclusione.clear();
    m_accantonato.clear();
    m_obiettivo.clear();
    m_frazione = -1;
    m_dettaglio.clear();
    m_suggerimento.clear();
    m_quote.clear();
    if (!modifica())
        return;
    try {
        const std::optional<SituazioneSalvadanaio> situazione = m_servizio.situazione(m_salvadanaio.id);
        if (!situazione)
            return;
        m_salvadanaio = situazione->salvadanaio;
        m_accantonato = formato::importo(situazione->accantonato);
        if (m_salvadanaio.obiettivo)
            m_obiettivo = formato::importo(*m_salvadanaio.obiettivo);
        if (situazione->permille)
            m_frazione = *situazione->permille / 1000.0;
        m_dettaglio = testiSalvadanaio::dettaglio(*situazione);

        if (situazione->mesiRimanenti) {
            const int mesi = *situazione->mesiRimanenti;
            if (mesi == 0)
                m_suggerimento = tr("La data è passata: puoi spostarla più avanti o concludere il salvadanaio.");
            else if (mesi == 1)
                m_suggerimento = tr("Per arrivarci entro %1 servono %2 questo mese.")
                                     .arg(testiSalvadanaio::meseObiettivo(*m_salvadanaio.dataObiettivo),
                                          formato::importo(*situazione->quotaSuggerita));
            else
                m_suggerimento = tr("Per arrivarci entro %1: %2 al mese per %3 mesi.")
                                     .arg(testiSalvadanaio::meseObiettivo(*m_salvadanaio.dataObiettivo),
                                          formato::importo(*situazione->quotaSuggerita))
                                     .arg(mesi);
        }

        if (m_salvadanaio.concluso()) {
            m_conclusione = tr("Concluso il %1.")
                                .arg(QLocale().toString(formato::data(*m_salvadanaio.conclusoIl), QStringLiteral("d MMMM yyyy")));
            if (m_salvadanaio.movimentoId) {
                if (const std::optional<Movimento> acquisto = m_servizio.movimento(*m_salvadanaio.movimentoId))
                    m_conclusione += tr(" Acquisto: %1, %2 il %3.")
                                         .arg(QString::fromStdString(acquisto->descrizione),
                                              formato::importo(acquisto->importo),
                                              QLocale().toString(formato::data(acquisto->data), QStringLiteral("d MMMM yyyy")));
            }
        }

        for (const QuotaSalvadanaio &q : m_servizio.quote(m_salvadanaio.id))
            m_quote.append(QVariantMap{
                {QStringLiteral("idQuota"), QVariant::fromValue<qint64>(q.id)},
                {QStringLiteral("data"), QLocale().toString(formato::data(q.data), QStringLiteral("d MMMM yyyy"))},
                {QStringLiteral("importo"), formato::importo(q.importo)},
                {QStringLiteral("chi"), QString::fromStdString(q.chi.value_or(std::string()))},
                {QStringLiteral("nota"), QString::fromStdString(q.nota.value_or(std::string()))},
            });
    } catch (const std::exception &errore) {
        m_errori = QString::fromUtf8(errore.what());
    }
}

bool SalvadanaioViewModel::salva()
{
    Salvadanaio s = m_salvadanaio;
    s.nome = m_nome.trimmed().toStdString();
    s.dataObiettivo = m_dataObiettivo;
    s.icona = testoFacoltativo(m_icona);
    s.colore = testoFacoltativo(m_colore);

    std::vector<std::string> errori;
    const QString obiettivoTesto = m_obiettivoTesto.trimmed();
    if (obiettivoTesto.isEmpty()) {
        s.obiettivo.reset();
    } else if (const std::optional<Denaro> obiettivo = Denaro::analizza(obiettivoTesto.toStdString())) {
        s.obiettivo = *obiettivo;
    } else {
        errori.emplace_back(tr("L'obiettivo non è un importo valido.").toStdString());
    }
    if (errori.empty()) {
        try {
            errori = m_servizio.salva(s);
        } catch (const std::exception &errore) {
            errori.emplace_back(errore.what());
        }
    }
    if (!errori.empty()) {
        m_errori = unisci(errori);
        emit moduloCambiato();
        return false;
    }
    m_salvadanaio = s;
    m_errori.clear();
    aggiornaSituazione();
    emit moduloCambiato();
    emit salvadanaiCambiati();
    return true;
}

void SalvadanaioViewModel::elimina()
{
    if (!modifica())
        return;
    try {
        m_servizio.elimina(m_salvadanaio.id);
    } catch (const std::exception &errore) {
        m_errori = QString::fromUtf8(errore.what());
        emit moduloCambiato();
        return;
    }
    nuovo();
    emit salvadanaiCambiati();
}

// --- Quote ------------------------------------------------------------------------

QString SalvadanaioViewModel::quotaDataTesto() const
{
    const QDate data = formato::data(m_quota.data);
    if (m_quota.data == m_servizio.oggi())
        return tr("Oggi");
    return formato::maiuscolaIniziale(QLocale().toString(data, QStringLiteral("dddd d MMMM yyyy")));
}

void SalvadanaioViewModel::setQuotaDataIso(const QString &valore)
{
    if (const std::optional<Data> data = Data::daIso(valore.toStdString()); data && *data != m_quota.data) {
        m_quota.data = *data;
        emit quotaCambiata();
    }
}

void SalvadanaioViewModel::nuovaQuota()
{
    m_quota = QuotaSalvadanaio{};
    m_quota.salvadanaioId = m_salvadanaio.id;
    m_quota.data = m_servizio.oggi();
    m_quotaImportoTesto.clear();
    m_quotaNota.clear();
    m_erroriQuota.clear();
    caricaNomiUsati();
    m_quotaChi.clear(); // vuoto = «Io» al salvataggio
    emit quotaCambiata();
}

void SalvadanaioViewModel::caricaNomiUsati()
{
    m_nomiUsati.clear();
    const QStringList nascosti = nomiNascosti();
    try {
        for (const std::string &nome : m_servizio.nomiUsati()) {
            const QString testo = QString::fromStdString(nome);
            if (!nascosti.contains(testo, Qt::CaseInsensitive))
                m_nomiUsati << testo;
        }
    } catch (const std::exception &) {
        // i suggerimenti sono un di più
    }
    const QString io = tr("Io");
    m_nomiUsati.removeAll(io);
    m_nomiUsati.prepend(io);
}

void SalvadanaioViewModel::nascondiNome(const QString &nome)
{
    if (nome.isEmpty() || nome == tr("Io"))
        return;
    QStringList nascosti = nomiNascosti();
    if (!nascosti.contains(nome, Qt::CaseInsensitive))
        nascosti << nome;
    salvaNomiNascosti(nascosti);
    caricaNomiUsati();
    emit quotaCambiata();
}

void SalvadanaioViewModel::caricaQuota(qint64 id)
{
    nuovaQuota();
    for (const QuotaSalvadanaio &q : m_servizio.quote(m_salvadanaio.id)) {
        if (q.id != id)
            continue;
        m_quota = q;
        m_quotaImportoTesto = QString::fromStdString(q.importo.formattaSenzaSimbolo());
        m_quotaChi = QString::fromStdString(q.chi.value_or(std::string()));
        m_quotaNota = QString::fromStdString(q.nota.value_or(std::string()));
    }
    emit quotaCambiata();
}

bool SalvadanaioViewModel::salvaQuota()
{
    QuotaSalvadanaio quota = m_quota;
    quota.salvadanaioId = m_salvadanaio.id;
    quota.chi = testoFacoltativo(m_quotaChi).value_or(tr("Io").toStdString());
    quota.nota = testoFacoltativo(m_quotaNota);
    std::vector<std::string> errori;
    if (const std::optional<Denaro> importo = Denaro::analizza(m_quotaImportoTesto.trimmed().toStdString()))
        quota.importo = *importo;
    else
        errori.emplace_back(tr("Scrivi l'importo della quota.").toStdString());
    if (errori.empty()) {
        try {
            errori = m_servizio.salvaQuota(quota);
        } catch (const std::exception &errore) {
            errori.emplace_back(errore.what());
        }
    }
    if (!errori.empty()) {
        m_erroriQuota = unisci(errori);
        emit quotaCambiata();
        return false;
    }
    m_erroriQuota.clear();
    // Un nome riscritto torna tra i suggerimenti.
    if (quota.chi) {
        QStringList nascosti = nomiNascosti();
        if (nascosti.removeIf([&](const QString &n) {
                return n.compare(QString::fromStdString(*quota.chi), Qt::CaseInsensitive) == 0;
            }) > 0)
            salvaNomiNascosti(nascosti);
    }
    aggiornaSituazione();
    emit moduloCambiato();
    emit quotaCambiata();
    emit salvadanaiCambiati();
    return true;
}

void SalvadanaioViewModel::eliminaQuota()
{
    if (m_quota.id == 0)
        return;
    try {
        m_servizio.eliminaQuota(m_quota.id);
    } catch (const std::exception &errore) {
        m_errori = QString::fromUtf8(errore.what());
    }
    nuovaQuota();
    aggiornaSituazione();
    emit moduloCambiato();
    emit salvadanaiCambiati();
}

void SalvadanaioViewModel::aggiungiCarattere(const QString &carattere)
{
    setQuotaImportoTesto(tastierino::aggiungi(m_quotaImportoTesto, carattere));
}

void SalvadanaioViewModel::cancellaCarattere()
{
    setQuotaImportoTesto(tastierino::cancella(m_quotaImportoTesto));
}

// --- Conclusione -------------------------------------------------------------------

void SalvadanaioViewModel::cercaSpese(const QString &testo)
{
    try {
        m_spese.imposta(m_movimenti.spesePerRimborso(testo.trimmed().toStdString()));
    } catch (const std::exception &) {
        m_spese.imposta({});
    }
}

void SalvadanaioViewModel::collegaSpesa(qint64 idSpesa)
{
    concludi(idSpesa);
}

void SalvadanaioViewModel::concludiSenzaAcquisto()
{
    concludi(std::nullopt);
}

void SalvadanaioViewModel::concludi(std::optional<Id> movimentoId)
{
    std::vector<std::string> errori;
    try {
        errori = m_servizio.concludi(m_salvadanaio.id, movimentoId);
    } catch (const std::exception &errore) {
        errori.emplace_back(errore.what());
    }
    m_errori = unisci(errori);
    aggiornaSituazione();
    emit moduloCambiato();
    emit salvadanaiCambiati();
}

void SalvadanaioViewModel::riapri()
{
    try {
        m_servizio.riapri(m_salvadanaio.id);
        m_errori.clear();
    } catch (const std::exception &errore) {
        m_errori = QString::fromUtf8(errore.what());
    }
    aggiornaSituazione();
    emit moduloCambiato();
    emit salvadanaiCambiati();
}

} // namespace bilancio
