#include "viewmodel/regolaviewmodel.h"

#include "dominio/investimenti.h"
#include "dominio/ricorrenze.h"
#include "servizi/serviziocategorie.h"
#include "servizi/serviziomovimenti.h"
#include "servizi/servizioricorrenze.h"
#include "viewmodel/formato.h"
#include "viewmodel/tastierinoimporto.h"

#include <QLocale>
#include <QStringList>

#include <algorithm>

namespace bilancio {

namespace {

QString testoData(Data data)
{
    return formato::maiuscolaIniziale(QLocale().toString(formato::data(data), QStringLiteral("dddd d MMMM yyyy")));
}

} // namespace

RegolaViewModel::RegolaViewModel(ServizioRicorrenze &ricorrenze, ServizioCategorie &categorie,
                                 ServizioMovimenti &movimenti, QObject *parent)
    : QObject(parent)
    , m_ricorrenze(ricorrenze)
    , m_servizioCategorie(categorie)
    , m_movimenti(movimenti)
    , m_dataInizio(movimenti.oggi())
    , m_dataFine(movimenti.oggi())
    , m_categorie(this)
{
    nuova();
}

// --- Proprietà ----------------------------------------------------------------------

void RegolaViewModel::cambiato()
{
    aggiornaAnteprima();
    emit moduloCambiato();
}

void RegolaViewModel::setNome(const QString &nome)
{
    if (nome == m_nome)
        return;
    m_nome = nome;
    emit moduloCambiato();
}

QString RegolaViewModel::tipo() const
{
    const std::string_view t = testo(m_tipo);
    return QString::fromUtf8(t.data(), static_cast<qsizetype>(t.size()));
}

void RegolaViewModel::setTipo(const QString &tipo)
{
    const std::optional<TipoMovimento> nuovo = tipoMovimentoDaTesto(tipo.toStdString());
    if (!nuovo || *nuovo == m_tipo)
        return;
    m_tipo = *nuovo;
    caricaCategorie();
    cambiato();
}

void RegolaViewModel::setImportoTesto(const QString &testo)
{
    if (testo == m_importoTesto)
        return;
    m_importoTesto = testo;
    emit moduloCambiato();
}

void RegolaViewModel::setCategoriaId(qint64 id)
{
    if (id == m_categoriaId)
        return;
    m_categoriaId = id;
    emit moduloCambiato();
}

void RegolaViewModel::setStrumentoId(qint64 id)
{
    if (id == m_strumentoId)
        return;
    m_strumentoId = id;
    emit moduloCambiato();
}

void RegolaViewModel::setVersoInvestimenti(bool verso)
{
    if (verso == m_versoInvestimenti)
        return;
    m_versoInvestimenti = verso;
    emit moduloCambiato();
}

QString RegolaViewModel::frequenza() const
{
    const std::string_view t = testo(m_frequenza);
    return QString::fromUtf8(t.data(), static_cast<qsizetype>(t.size()));
}

void RegolaViewModel::setFrequenza(const QString &frequenza)
{
    const std::optional<Frequenza> nuova = frequenzaDaTesto(frequenza.toStdString());
    if (!nuova || *nuova == m_frequenza)
        return;
    m_frequenza = *nuova;
    cambiato();
}

void RegolaViewModel::setIntervallo(int intervallo)
{
    intervallo = std::clamp(intervallo, 1, 366);
    if (intervallo == m_intervallo)
        return;
    m_intervallo = intervallo;
    cambiato();
}

void RegolaViewModel::setGiornoDelMese(int giorno)
{
    giorno = std::clamp(giorno, 0, 31);
    if (giorno == m_giornoDelMese)
        return;
    m_giornoDelMese = giorno;
    cambiato();
}

void RegolaViewModel::setDataInizioIso(const QString &iso)
{
    const std::optional<Data> data = Data::daIso(iso.toStdString());
    if (!data || *data == m_dataInizio)
        return;
    m_dataInizio = *data;
    cambiato();
}

QString RegolaViewModel::dataInizioTesto() const
{
    return testoData(m_dataInizio);
}

void RegolaViewModel::setConFine(bool conFine)
{
    if (conFine == m_conFine)
        return;
    m_conFine = conFine;
    cambiato();
}

void RegolaViewModel::setDataFineIso(const QString &iso)
{
    const std::optional<Data> data = Data::daIso(iso.toStdString());
    if (!data || *data == m_dataFine)
        return;
    m_dataFine = *data;
    cambiato();
}

QString RegolaViewModel::dataFineTesto() const
{
    return testoData(m_dataFine);
}

void RegolaViewModel::setChiediConferma(bool conferma)
{
    if (conferma == m_chiediConferma)
        return;
    m_chiediConferma = conferma;
    emit moduloCambiato();
}

void RegolaViewModel::setAttiva(bool attiva)
{
    if (attiva == m_attiva)
        return;
    m_attiva = attiva;
    emit moduloCambiato();
}

void RegolaViewModel::aggiungiCarattere(const QString &carattere)
{
    setImportoTesto(tastierino::aggiungi(m_importoTesto, carattere));
}

void RegolaViewModel::cancellaCarattere()
{
    setImportoTesto(tastierino::cancella(m_importoTesto));
}

// --- Caricamento ------------------------------------------------------------------------

void RegolaViewModel::caricaConti()
{
    try {
        for (const Conto &conto : m_movimenti.conti()) {
            if (conto.principale)
                m_contoCorrente = conto.id;
            else if (conto.tipo == TipoConto::Investimenti && m_contoInvestimenti == 0)
                m_contoInvestimenti = conto.id;
        }
        m_elencoStrumenti.clear();
        m_strumenti.clear();
        for (Strumento &s : m_movimenti.strumenti(true)) {
            if (s.archiviato && s.id != m_regola.strumentoId)
                continue;
            m_strumenti.append(QVariantMap{
                {QStringLiteral("idStrumento"), QVariant::fromValue<qint64>(s.id)},
                {QStringLiteral("nome"), QString::fromStdString(s.nome)},
                {QStringLiteral("esterno"), s.custodia == Custodia::Esterno},
            });
            m_elencoStrumenti.push_back(std::move(s));
        }
    } catch (const std::exception &errore) {
        m_errori = QString::fromUtf8(errore.what());
    }
}

void RegolaViewModel::caricaCategorie()
{
    if (m_tipo == TipoMovimento::Trasferimento) {
        m_categorie.imposta({});
        m_categoriaId = 0;
        return;
    }
    try {
        const Natura natura = m_tipo == TipoMovimento::Entrata ? Natura::Entrata : Natura::Uscita;
        m_categorie.imposta(m_servizioCategorie.perUso(natura, m_movimenti.oggi().piuGiorni(-365)));
    } catch (const std::exception &errore) {
        m_errori = QString::fromUtf8(errore.what());
        m_categorie.imposta({});
    }
}

void RegolaViewModel::nuova()
{
    m_regola = RegolaRicorrente{};
    m_nome.clear();
    m_tipo = TipoMovimento::Uscita;
    m_importoTesto.clear();
    m_categoriaId = 0;
    m_versoInvestimenti = true;
    m_strumentoId = 0;
    m_frequenza = Frequenza::Mensile;
    m_intervallo = 1;
    m_giornoDelMese = 0;
    m_dataInizio = m_movimenti.oggi();
    m_conFine = false;
    m_dataFine = m_movimenti.oggi();
    m_chiediConferma = false;
    m_attiva = true;
    m_errori.clear();
    caricaConti();
    caricaCategorie();
    cambiato();
}

bool RegolaViewModel::carica(qint64 id)
{
    std::optional<RegolaRicorrente> regola;
    QString erroreCaricamento;
    try {
        regola = m_ricorrenze.perId(id);
    } catch (const std::exception &errore) {
        erroreCaricamento = QString::fromUtf8(errore.what());
    }
    if (!regola) {
        nuova(); // azzera anche gli errori: quello del caricamento va dopo
        m_errori = erroreCaricamento.isEmpty() ? tr("Regola non trovata.") : erroreCaricamento;
        emit moduloCambiato();
        return false;
    }
    nuova();
    m_regola = *regola;
    m_nome = QString::fromStdString(regola->nome);
    m_tipo = regola->tipo;
    m_importoTesto = QString::fromStdString(regola->importo.formattaSenzaSimbolo());
    m_versoInvestimenti = regola->tipo != TipoMovimento::Trasferimento || regola->contoId == m_contoCorrente;
    caricaConti();
    m_strumentoId = regola->strumentoId.value_or(0);
    m_frequenza = regola->frequenza;
    m_intervallo = regola->intervallo;
    m_giornoDelMese = regola->giornoDelMese.value_or(0);
    m_dataInizio = regola->dataInizio;
    m_conFine = regola->dataFine.has_value();
    m_dataFine = regola->dataFine.value_or(m_movimenti.oggi());
    m_chiediConferma = regola->modalita == ModalitaRicorrenza::Conferma;
    m_attiva = regola->attiva;
    caricaCategorie();
    m_categoriaId = regola->categoriaId.value_or(0);
    cambiato();
    return true;
}

bool RegolaViewModel::nuovaDaMovimento(qint64 idMovimento)
{
    std::optional<Movimento> movimento;
    QString erroreCaricamento;
    try {
        movimento = m_movimenti.perId(idMovimento);
    } catch (const std::exception &errore) {
        erroreCaricamento = QString::fromUtf8(errore.what());
    }
    nuova(); // azzera anche gli errori: quello del caricamento va dopo
    if (!movimento) {
        m_errori = erroreCaricamento.isEmpty() ? tr("Movimento non trovato.") : erroreCaricamento;
        emit moduloCambiato();
        return false;
    }
    m_nome = QString::fromStdString(movimento->descrizione);
    m_tipo = movimento->tipo;
    m_importoTesto = QString::fromStdString(movimento->importo.formattaSenzaSimbolo());
    m_versoInvestimenti = movimento->tipo != TipoMovimento::Trasferimento || movimento->contoId == m_contoCorrente;
    m_strumentoId = movimento->strumentoId.value_or(0);
    // Parte dal mese successivo, lo stesso giorno: il movimento di questo mese c'è già.
    Mese prossimo = Mese::di(movimento->data).successivo();
    m_dataInizio = *Data::crea(prossimo.anno, prossimo.mese,
                               std::min(movimento->data.giorno(), Data::giorniNelMese(prossimo.anno, prossimo.mese)));
    m_giornoDelMese = movimento->data.giorno();
    caricaCategorie();
    m_categoriaId = movimento->categoriaId.value_or(0);
    cambiato();
    return true;
}

// --- Anteprima e salvataggio --------------------------------------------------------------

RegolaRicorrente RegolaViewModel::regolaDalModulo() const
{
    RegolaRicorrente r = m_regola;
    r.nome = m_nome.trimmed().toStdString();
    r.descrizione = r.nome;
    r.tipo = m_tipo;
    r.importo = Denaro::analizza(m_importoTesto.toStdString()).value_or(Denaro{});
    r.frequenza = m_frequenza;
    r.intervallo = m_intervallo;
    r.giornoDelMese = (m_frequenza == Frequenza::Mensile && m_giornoDelMese > 0) ? std::optional<int>(m_giornoDelMese) : std::nullopt;
    r.dataInizio = m_dataInizio;
    r.dataFine = m_conFine ? std::optional<Data>(m_dataFine) : std::nullopt;
    r.modalita = m_chiediConferma ? ModalitaRicorrenza::Conferma : ModalitaRicorrenza::Automatica;
    r.attiva = m_attiva;
    r.strumentoId.reset();
    if (m_tipo == TipoMovimento::Trasferimento) {
        r.categoriaId.reset();
        std::optional<Custodia> custodia;
        for (const Strumento &s : m_elencoStrumenti)
            if (s.id == m_strumentoId) {
                custodia = s.custodia;
                r.strumentoId = s.id;
            }
        const ContiTrasferimento conti = contiTrasferimento(m_versoInvestimenti, m_contoCorrente, m_contoInvestimenti, custodia);
        r.contoId = conti.origine;
        r.contoDestinazioneId = conti.destinazione;
    } else {
        r.categoriaId = m_categoriaId != 0 ? std::optional<Id>(m_categoriaId) : std::nullopt;
        r.contoId = m_contoCorrente;
        r.contoDestinazioneId.reset();
    }
    return r;
}

void RegolaViewModel::aggiornaAnteprima()
{
    try {
        const AnteprimaRegola anteprima = m_ricorrenze.anteprima(regolaDalModulo());
        QStringList date;
        for (const Data &data : anteprima.prossime)
            date << QLocale().toString(formato::data(data), QStringLiteral("d MMM yyyy"));
        QString testo = formato::maiuscolaIniziale(QString::fromStdString(anteprima.frequenza)) + QStringLiteral(".");
        testo += date.isEmpty() ? tr(" Nessuna scadenza futura.") : tr(" Prossime scadenze: %1.").arg(date.join(QStringLiteral(", ")));
        if (anteprima.arretrati == 1)
            testo += tr(" Salvando verrà registrata subito 1 scadenza già passata.");
        else if (anteprima.arretrati > 1)
            testo += tr(" Salvando verranno registrate subito %1 scadenze già passate.").arg(anteprima.arretrati);
        m_anteprima = testo;
    } catch (const std::exception &errore) {
        m_anteprima = QString::fromUtf8(errore.what());
    }
}

bool RegolaViewModel::salva()
{
    RegolaRicorrente regola = regolaDalModulo();
    std::vector<std::string> errori;
    try {
        errori = m_ricorrenze.salva(regola);
    } catch (const std::exception &errore) {
        errori.emplace_back(errore.what());
    }
    if (!errori.empty()) {
        QStringList testi;
        for (const std::string &errore : errori)
            testi << QString::fromStdString(errore);
        m_errori = testi.join(u'\n');
        emit moduloCambiato();
        return false;
    }
    m_regola = regola;
    m_errori.clear();
    emit regoleCambiate();
    return true;
}

bool RegolaViewModel::elimina()
{
    if (m_regola.id == 0)
        return false;
    try {
        m_ricorrenze.elimina(m_regola.id);
    } catch (const std::exception &errore) {
        m_errori = QString::fromUtf8(errore.what());
        emit moduloCambiato();
        return false;
    }
    emit regoleCambiate();
    return true;
}

} // namespace bilancio
