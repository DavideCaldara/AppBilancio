#include "viewmodel/strumentoviewmodel.h"

#include "dominio/investimenti.h"
#include "servizi/serviziinvestimenti.h"
#include "viewmodel/formato.h"

#include <QLocale>
#include <QStringList>

namespace bilancio {

namespace {

QString testoData(Data data)
{
    return formato::maiuscolaIniziale(QLocale().toString(formato::data(data), QStringLiteral("dddd d MMMM yyyy")));
}

} // namespace

StrumentoViewModel::StrumentoViewModel(ServizioInvestimenti &servizio, QObject *parent)
    : QObject(parent)
    , m_servizio(servizio)
    , m_dataApertura(servizio.oggi())
    , m_dataValore(servizio.oggi())
{
    nuovo();
}

#define BILANCIO_IMPOSTA(membro, valore)  \
    if ((valore) == (membro))             \
        return;                           \
    membro = (valore);                    \
    emit moduloCambiato();

void StrumentoViewModel::setNome(const QString &valore) { BILANCIO_IMPOSTA(m_nome, valore) }
void StrumentoViewModel::setEsterno(bool valore) { BILANCIO_IMPOSTA(m_esterno, valore) }
void StrumentoViewModel::setIdentificativo(const QString &valore) { BILANCIO_IMPOSTA(m_identificativo, valore) }
void StrumentoViewModel::setVersatoInizialeTesto(const QString &valore) { BILANCIO_IMPOSTA(m_versatoInizialeTesto, valore) }
void StrumentoViewModel::setValoreInizialeTesto(const QString &valore) { BILANCIO_IMPOSTA(m_valoreInizialeTesto, valore) }
void StrumentoViewModel::setArchiviato(bool valore) { BILANCIO_IMPOSTA(m_archiviato, valore) }
void StrumentoViewModel::setEsclusoDalPatrimonio(bool valore) { BILANCIO_IMPOSTA(m_esclusoDalPatrimonio, valore) }
void StrumentoViewModel::setNuovoValoreTesto(const QString &valore) { BILANCIO_IMPOSTA(m_nuovoValoreTesto, valore) }

#undef BILANCIO_IMPOSTA

QString StrumentoViewModel::tipo() const
{
    const std::string_view t = testo(m_tipo);
    return QString::fromUtf8(t.data(), static_cast<qsizetype>(t.size()));
}

void StrumentoViewModel::setTipo(const QString &valore)
{
    const std::optional<TipoStrumento> tipo = tipoStrumentoDaTesto(valore.toStdString());
    if (!tipo || *tipo == m_tipo)
        return;
    m_tipo = *tipo;
    // Le polizze di norma non stanno nel conto investimenti.
    if (!modifica() && m_tipo == TipoStrumento::Polizza)
        m_esterno = true;
    emit moduloCambiato();
}

void StrumentoViewModel::setDataAperturaIso(const QString &valore)
{
    if (const std::optional<Data> data = Data::daIso(valore.toStdString()); data && *data != m_dataApertura) {
        m_dataApertura = *data;
        emit moduloCambiato();
    }
}

QString StrumentoViewModel::dataAperturaTesto() const
{
    return testoData(m_dataApertura);
}

void StrumentoViewModel::setDataValoreIso(const QString &valore)
{
    if (const std::optional<Data> data = Data::daIso(valore.toStdString()); data && *data != m_dataValore) {
        m_dataValore = *data;
        emit moduloCambiato();
    }
}

QString StrumentoViewModel::dataValoreTesto() const
{
    return m_dataValore == m_servizio.oggi() ? tr("Oggi") : testoData(m_dataValore);
}

void StrumentoViewModel::impostaErrori(const std::vector<std::string> &errori)
{
    QStringList testi;
    for (const std::string &errore : errori)
        testi << QString::fromStdString(errore);
    m_errori = testi.join(u'\n');
}

void StrumentoViewModel::nuovo()
{
    m_strumento = Strumento{};
    m_nome.clear();
    m_tipo = TipoStrumento::Fondo;
    m_esterno = false;
    m_identificativo.clear();
    m_versatoInizialeTesto.clear();
    m_dataApertura = m_servizio.oggi();
    m_valoreInizialeTesto.clear();
    m_archiviato = false;
    m_esclusoDalPatrimonio = false;
    m_valore.clear();
    m_versato.clear();
    m_rendimento.clear();
    m_segnoRendimento = 0;
    m_valutazioni.clear();
    m_dataValore = m_servizio.oggi();
    m_nuovoValoreTesto.clear();
    m_errori.clear();
    emit moduloCambiato();
}

bool StrumentoViewModel::carica(qint64 id)
{
    std::optional<Strumento> strumento;
    QString erroreCaricamento;
    try {
        strumento = m_servizio.perId(id);
    } catch (const std::exception &errore) {
        erroreCaricamento = QString::fromUtf8(errore.what());
    }
    nuovo(); // azzera anche gli errori: quello del caricamento va dopo
    if (!strumento) {
        m_errori = erroreCaricamento.isEmpty() ? tr("Strumento non trovato.") : erroreCaricamento;
        emit moduloCambiato();
        return false;
    }
    m_strumento = *strumento;
    m_nome = QString::fromStdString(strumento->nome);
    m_tipo = strumento->tipo;
    m_esterno = strumento->custodia == Custodia::Esterno;
    m_identificativo = QString::fromStdString(strumento->identificativo.value_or(std::string()));
    m_versatoInizialeTesto = QString::fromStdString(strumento->versatoIniziale.formattaSenzaSimbolo());
    m_dataApertura = strumento->dataApertura.value_or(m_servizio.oggi());
    m_archiviato = strumento->archiviato;
    m_esclusoDalPatrimonio = strumento->esclusoDalPatrimonio;
    aggiornaSituazione();
    emit moduloCambiato();
    return true;
}

void StrumentoViewModel::aggiornaSituazione()
{
    m_valutazioni.clear();
    if (!modifica())
        return;
    try {
        if (const std::optional<SituazioneStrumento> situazione = m_servizio.situazioneDi(m_strumento.id)) {
            const SituazioneStrumento &st = *situazione;
            m_valore = st.ultima ? formato::importo(st.valore) : tr("Da valutare");
            m_versato = formato::importo(st.versato);
            m_rendimento = st.ultima
                ? formato::importoConSegno(st.rendimento)
                    + (st.rendimentoCentesimiDiPunto ? QStringLiteral(" (%1)").arg(formato::percentualeDaCentesimi(*st.rendimentoCentesimiDiPunto)) : QString())
                : tr("Non disponibile");
            m_segnoRendimento = st.rendimento.positivo() ? 1 : (st.rendimento.negativo() ? -1 : 0);
        }
        for (const Valutazione &v : m_servizio.valutazioni(m_strumento.id))
            m_valutazioni.append(QVariantMap{
                {QStringLiteral("idValutazione"), QVariant::fromValue<qint64>(v.id)},
                {QStringLiteral("data"), QLocale().toString(formato::data(v.data), QStringLiteral("d MMMM yyyy"))},
                {QStringLiteral("valore"), formato::importo(v.valore)},
            });
    } catch (const std::exception &errore) {
        m_errori = QString::fromUtf8(errore.what());
    }
}

bool StrumentoViewModel::salva()
{
    Strumento s = m_strumento;
    s.nome = m_nome.trimmed().toStdString();
    s.tipo = m_tipo;
    s.custodia = m_esterno ? Custodia::Esterno : Custodia::ContoInvestimenti;
    const QString identificativo = m_identificativo.trimmed();
    s.identificativo = identificativo.isEmpty() ? std::nullopt : std::optional<std::string>(identificativo.toStdString());
    s.dataApertura = m_dataApertura;
    s.archiviato = m_archiviato;
    s.esclusoDalPatrimonio = m_esclusoDalPatrimonio;

    std::vector<std::string> errori;
    const QString versatoTesto = m_versatoInizialeTesto.trimmed();
    const std::optional<Denaro> versato = versatoTesto.isEmpty() ? std::optional<Denaro>(Denaro{})
                                                                 : Denaro::analizza(versatoTesto.toStdString());
    if (!versato)
        errori.emplace_back(tr("Il versato iniziale non è un importo valido.").toStdString());
    else
        s.versatoIniziale = *versato;

    std::optional<Denaro> valoreIniziale;
    if (!modifica()) {
        const QString valoreTesto = m_valoreInizialeTesto.trimmed();
        if (valoreTesto.isEmpty())
            valoreIniziale = s.versatoIniziale; // senza indicazioni, vale quanto versato
        else if (!(valoreIniziale = Denaro::analizza(valoreTesto.toStdString())))
            errori.emplace_back(tr("Il valore attuale non è un importo valido.").toStdString());
    }

    if (errori.empty()) {
        try {
            errori = m_servizio.salva(s, valoreIniziale);
        } catch (const std::exception &errore) {
            errori.emplace_back(errore.what());
        }
    }
    if (!errori.empty()) {
        impostaErrori(errori);
        emit moduloCambiato();
        return false;
    }
    m_strumento = s;
    m_errori.clear();
    aggiornaSituazione();
    emit moduloCambiato();
    emit strumentiCambiati();
    return true;
}

bool StrumentoViewModel::registraValore()
{
    const std::optional<Denaro> valore = Denaro::analizza(m_nuovoValoreTesto.toStdString());
    std::vector<std::string> errori;
    if (!valore)
        errori.emplace_back(tr("Scrivi il valore attuale dello strumento.").toStdString());
    else {
        try {
            errori = m_servizio.aggiornaValore(m_strumento.id, m_dataValore, *valore);
        } catch (const std::exception &errore) {
            errori.emplace_back(errore.what());
        }
    }
    if (!errori.empty()) {
        impostaErrori(errori);
        emit moduloCambiato();
        return false;
    }
    m_nuovoValoreTesto.clear();
    m_dataValore = m_servizio.oggi();
    m_errori.clear();
    aggiornaSituazione();
    emit moduloCambiato();
    emit strumentiCambiati();
    return true;
}

void StrumentoViewModel::eliminaValutazione(qint64 id)
{
    try {
        m_servizio.eliminaValutazione(id);
    } catch (const std::exception &errore) {
        m_errori = QString::fromUtf8(errore.what());
    }
    aggiornaSituazione();
    emit moduloCambiato();
    emit strumentiCambiati();
}

} // namespace bilancio
