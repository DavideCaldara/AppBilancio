#include "viewmodel/modulomovimentoviewmodel.h"

#include "dominio/investimenti.h"
#include "servizi/serviziobenzina.h"
#include "servizi/serviziocategorie.h"
#include "servizi/serviziomovimenti.h"
#include "viewmodel/formato.h"
#include "viewmodel/tastierinoimporto.h"

#include <QDate>

namespace bilancio {

namespace {


constexpr int suggerimentiMassimi = 6;

Data daQDate(const QDate &data)
{
    return Data::crea(data.year(), data.month(), data.day()).value_or(Data());
}

QString testoTipo(TipoMovimento tipo)
{
    const std::string_view t = testo(tipo);
    return QString::fromUtf8(t.data(), static_cast<qsizetype>(t.size()));
}

} // namespace

ModuloMovimentoViewModel::ModuloMovimentoViewModel(ServizioMovimenti &movimenti, ServizioCategorie &categorie,
                                                   ServizioBenzina &benzina, QObject *parent)
    : QObject(parent)
    , m_servizioMovimenti(movimenti)
    , m_servizioCategorie(categorie)
    , m_servizioBenzina(benzina)
    , m_data(movimenti.oggi())
    , m_categorie(this)
    , m_spese(this)
{
    nuovo();
}

// --- Proprietà ----------------------------------------------------------------

QString ModuloMovimentoViewModel::tipo() const
{
    return testoTipo(m_tipo);
}

void ModuloMovimentoViewModel::setTipo(const QString &tipo)
{
    const std::optional<TipoMovimento> nuovo = tipoMovimentoDaTesto(tipo.toStdString());
    if (!nuovo || *nuovo == m_tipo)
        return;
    m_tipo = *nuovo;
    caricaCategorie();
    aggiornaAvvisi();
    emit moduloCambiato();
}

void ModuloMovimentoViewModel::setImportoTesto(const QString &testo)
{
    if (testo == m_importoTesto)
        return;
    m_importoTesto = testo;
    aggiornaAvvisi();
    emit moduloCambiato();
}

bool ModuloMovimentoViewModel::importoValido() const
{
    const std::optional<Denaro> importo = Denaro::analizza(m_importoTesto.toStdString());
    return importo && importo->positivo();
}

void ModuloMovimentoViewModel::setDescrizione(const QString &descrizione)
{
    if (descrizione == m_descrizione)
        return;
    m_descrizione = descrizione;
    aggiornaSuggerimenti();
    emit moduloCambiato();
}

void ModuloMovimentoViewModel::setDataIso(const QString &dataIso)
{
    const std::optional<Data> data = Data::daIso(dataIso.toStdString());
    if (!data || *data == m_data)
        return;
    m_data = *data;
    emit moduloCambiato();
}

QString ModuloMovimentoViewModel::dataTesto() const
{
    const QDate data = formato::data(m_data);
    const QDate oggi = formato::data(m_servizioMovimenti.oggi());
    if (data == oggi)
        return tr("Oggi");
    if (data == oggi.addDays(-1))
        return tr("Ieri");
    return formato::maiuscolaIniziale(QLocale().toString(data, QStringLiteral("dddd d MMMM yyyy")));
}

void ModuloMovimentoViewModel::setCategoriaId(qint64 id)
{
    if (id == m_categoriaId)
        return;
    m_categoriaId = id;
    emit moduloCambiato();
}

void ModuloMovimentoViewModel::setVersoInvestimenti(bool verso)
{
    if (verso == m_versoInvestimenti)
        return;
    m_versoInvestimenti = verso;
    emit moduloCambiato();
}

const Strumento *ModuloMovimentoViewModel::strumentoScelto() const
{
    for (const Strumento &s : m_elencoStrumenti)
        if (s.id == m_strumentoId)
            return &s;
    return nullptr;
}

void ModuloMovimentoViewModel::setStrumentoId(qint64 id)
{
    if (id == m_strumentoId)
        return;
    m_strumentoId = id;
    emit moduloCambiato();
}

QString ModuloMovimentoViewModel::descrizioneVersamento() const
{
    const Strumento *s = strumentoScelto();
    return tr("Versamento: %1 → %2").arg(m_nomeContoCorrente, s ? QString::fromStdString(s->nome) : m_nomeContoInvestimenti);
}

QString ModuloMovimentoViewModel::descrizionePrelievo() const
{
    const Strumento *s = strumentoScelto();
    return tr("Prelievo: %1 → %2").arg(s ? QString::fromStdString(s->nome) : m_nomeContoInvestimenti, m_nomeContoCorrente);
}

void ModuloMovimentoViewModel::setNota(const QString &nota)
{
    if (nota == m_nota)
        return;
    m_nota = nota;
    emit moduloCambiato();
}

void ModuloMovimentoViewModel::setEsclusa(bool esclusa)
{
    if (esclusa == m_esclusa)
        return;
    m_esclusa = esclusa;
    emit moduloCambiato();
}

// --- Caricamento --------------------------------------------------------------

void ModuloMovimentoViewModel::caricaConti()
{
    try {
        for (const Conto &conto : m_servizioMovimenti.conti()) {
            if (conto.principale) {
                m_contoCorrente = conto.id;
                m_nomeContoCorrente = QString::fromStdString(conto.nome);
            } else if (conto.tipo == TipoConto::Investimenti && m_contoInvestimenti == 0) {
                m_contoInvestimenti = conto.id;
                m_nomeContoInvestimenti = QString::fromStdString(conto.nome);
            }
        }
        // Strumenti attivi, più quello del movimento caricato anche se chiuso.
        m_elencoStrumenti.clear();
        m_strumenti.clear();
        for (Strumento &s : m_servizioMovimenti.strumenti(true)) {
            if (s.archiviato && s.id != m_movimento.strumentoId)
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

void ModuloMovimentoViewModel::caricaCategorie()
{
    if (m_tipo == TipoMovimento::Trasferimento) {
        m_categorie.imposta({});
        m_categoriaId = 0;
        return;
    }
    try {
        // Le più usate nell'ultimo anno.
        const Data unAnnoFa = daQDate(formato::data(m_servizioMovimenti.oggi()).addYears(-1));
        const Natura natura = m_tipo == TipoMovimento::Entrata ? Natura::Entrata : Natura::Uscita;
        m_categorie.imposta(m_servizioCategorie.perUso(natura, unAnnoFa));
    } catch (const std::exception &errore) {
        m_errori = QString::fromUtf8(errore.what());
        m_categorie.imposta({});
    }
    bool presente = false;
    for (const VoceCategoria &voce : m_categorie.voci())
        presente = presente || voce.categoria.id == m_categoriaId;
    if (!presente)
        m_categoriaId = 0;
}

void ModuloMovimentoViewModel::aggiornaSuggerimenti()
{
    m_suggerimenti.clear();
    m_testiSuggerimenti.clear();
    const QString cercato = m_descrizione.trimmed();
    if (!cercato.isEmpty()) {
        try {
            m_suggerimenti = m_servizioMovimenti.suggerimenti(cercato.toStdString(), suggerimentiMassimi);
        } catch (const std::exception &) {
            m_suggerimenti.clear(); // l'autocompletamento è un aiuto: se fallisce si tace
        }
        // Inutile suggerire esattamente ciò che è già scritto.
        if (m_suggerimenti.size() == 1
            && QString::fromStdString(m_suggerimenti.front().descrizione).compare(cercato, Qt::CaseInsensitive) == 0)
            m_suggerimenti.clear();
        for (const DescrizioneUsata &voce : m_suggerimenti)
            m_testiSuggerimenti << QString::fromStdString(voce.descrizione);
    }
    emit suggerimentiCambiati();
}

void ModuloMovimentoViewModel::azzera(bool conservaTipoEData)
{
    if (!conservaTipoEData) {
        m_tipo = TipoMovimento::Uscita;
        m_data = m_servizioMovimenti.oggi();
        m_versoInvestimenti = true;
        m_strumentoId = 0;
    }
    m_importoTesto.clear();
    m_descrizione.clear();
    m_categoriaId = 0;
    m_nota.clear();
    m_esclusa = false;
    m_errori.clear();
    m_avvisi.clear();
    m_rimborsaId = 0;
    m_rimborsaTesto.clear();
    m_kmTesto.clear();
    m_litriTesto.clear();
    m_rifornimento.reset();
    caricaConti();
    caricaCategorie();
    m_suggerimenti.clear();
    m_testiSuggerimenti.clear();
    emit suggerimentiCambiati();
    emit moduloCambiato();
}

void ModuloMovimentoViewModel::nuovo()
{
    m_movimento = Movimento{};
    azzera(false);
}

bool ModuloMovimentoViewModel::carica(qint64 id)
{
    std::optional<Movimento> movimento;
    QString erroreCaricamento;
    try {
        movimento = m_servizioMovimenti.perId(id);
    } catch (const std::exception &errore) {
        erroreCaricamento = QString::fromUtf8(errore.what());
    }
    if (!movimento) {
        nuovo(); // azzera anche gli errori: quello del caricamento va dopo
        m_errori = erroreCaricamento.isEmpty() ? tr("Movimento non trovato.") : erroreCaricamento;
        emit moduloCambiato();
        return false;
    }

    m_movimento = *movimento;
    azzera(false);
    m_tipo = movimento->tipo;
    m_data = movimento->data;
    m_importoTesto = QString::fromStdString(movimento->importo.formattaSenzaSimbolo());
    m_descrizione = QString::fromStdString(movimento->descrizione);
    m_nota = movimento->nota ? QString::fromStdString(*movimento->nota) : QString();
    m_esclusa = movimento->esclusaDalleStatistiche;
    m_categoriaId = movimento->categoriaId.value_or(0);
    m_versoInvestimenti = movimento->tipo != TipoMovimento::Trasferimento || movimento->contoId == m_contoCorrente;
    caricaConti(); // ora che m_movimento è impostato, include il suo strumento anche se chiuso
    m_strumentoId = movimento->strumentoId.value_or(0);
    if (movimento->rimborsaMovimentoId)
        collegaSpesa(*movimento->rimborsaMovimentoId);
    caricaCategorie();
    m_categoriaId = movimento->categoriaId.value_or(0); // anche se archiviata, resta quella del movimento
    try {
        m_rifornimento = m_servizioBenzina.perMovimento(movimento->id);
    } catch (const std::exception &) {
        m_rifornimento.reset(); // il registro è un di più: il movimento si modifica lo stesso
    }
    if (m_rifornimento) {
        m_kmTesto = QString::number(m_rifornimento->kmTotali);
        m_litriTesto = m_rifornimento->litri ? QLocale().toString(*m_rifornimento->litri, 'f', 2) : QString();
    }
    emit moduloCambiato();
    return true;
}

// --- Tastierino e scorciatoie -------------------------------------------------

void ModuloMovimentoViewModel::aggiungiCarattere(const QString &carattere)
{
    setImportoTesto(tastierino::aggiungi(m_importoTesto, carattere));
}

void ModuloMovimentoViewModel::cancellaCarattere()
{
    setImportoTesto(tastierino::cancella(m_importoTesto));
}

void ModuloMovimentoViewModel::scegliSuggerimento(int indice)
{
    if (indice < 0 || indice >= static_cast<int>(m_suggerimenti.size()))
        return;
    const DescrizioneUsata scelto = m_suggerimenti[static_cast<std::size_t>(indice)];

    m_descrizione = QString::fromStdString(scelto.descrizione);
    if (scelto.tipo != m_tipo) {
        m_tipo = scelto.tipo;
        caricaCategorie();
    }
    if (scelto.categoriaId)
        m_categoriaId = *scelto.categoriaId;
    // L'importo abituale si propone solo se non è già stato scritto.
    if (!importoValido())
        m_importoTesto = QString::fromStdString(scelto.ultimoImporto.formattaSenzaSimbolo());

    m_suggerimenti.clear();
    m_testiSuggerimenti.clear();
    aggiornaAvvisi(); // l'importo proposto può superare la spesa rimborsata
    emit suggerimentiCambiati();
    emit moduloCambiato();
}

void ModuloMovimentoViewModel::spostaData(int giorni)
{
    setDataIso(formato::data(m_data).addDays(giorni).toString(Qt::ISODate));
}

// --- Salvataggio ---------------------------------------------------------------

Movimento ModuloMovimentoViewModel::movimentoDalModulo() const
{
    Movimento m = m_movimento; // conserva id e campi non gestiti dal modulo
    const bool eraTrasferimento = m.id != 0 && m.tipo == TipoMovimento::Trasferimento;

    m.tipo = m_tipo;
    m.data = m_data;
    m.descrizione = m_descrizione.trimmed().toStdString();
    const QString nota = m_nota.trimmed();
    m.nota = nota.isEmpty() ? std::nullopt : std::optional<std::string>(nota.toStdString());
    m.esclusaDalleStatistiche = m_esclusa;
    m.importo = Denaro::analizza(m_importoTesto.toStdString()).value_or(Denaro{});

    if (m_tipo == TipoMovimento::Trasferimento) {
        m.categoriaId.reset();
        m.rimborsaMovimentoId.reset();
        const Strumento *strumento = strumentoScelto();
        const ContiTrasferimento conti = contiTrasferimento(
            m_versoInvestimenti, m_contoCorrente, m_contoInvestimenti,
            strumento ? std::optional<Custodia>(strumento->custodia) : std::nullopt);
        m.contoId = conti.origine;
        m.contoDestinazioneId = conti.destinazione;
        m.strumentoId = strumento ? std::optional<Id>(strumento->id) : std::nullopt;
    } else {
        m.categoriaId = m_categoriaId != 0 ? std::optional<Id>(m_categoriaId) : std::nullopt;
        if (!m.contoId || eraTrasferimento)
            m.contoId = m_contoCorrente;
        m.contoDestinazioneId.reset();
        m.strumentoId.reset();
        m.rimborsaMovimentoId = (m_tipo == TipoMovimento::Entrata && m_rimborsaId != 0)
            ? std::optional<Id>(m_rimborsaId) : std::nullopt;
    }
    return m;
}

bool ModuloMovimentoViewModel::salvaInterno()
{
    if (!importoValido()) {
        m_errori = tr("Inserisci un importo maggiore di zero.");
        emit moduloCambiato();
        return false;
    }
    Movimento m = movimentoDalModulo();

    // Km e litri si controllano prima: un errore lì non deve lasciare il
    // movimento salvato senza il suo rifornimento.
    QStringList erroriRifornimento;
    std::optional<Rifornimento> rifornimento = rifornimentoDalModulo(m, erroriRifornimento);
    if (!erroriRifornimento.isEmpty()) {
        m_errori = erroriRifornimento.join(u'\n');
        emit moduloCambiato();
        return false;
    }

    std::vector<std::string> errori;
    try {
        errori = m.id == 0 ? m_servizioMovimenti.registra(m) : m_servizioMovimenti.aggiorna(m);
        if (errori.empty()) {
            // Il movimento è salvato: se il rifornimento non riesce, un nuovo
            // tentativo deve aggiornarlo, non inserirne un altro.
            m_movimento = m;
            if (rifornimento) {
                rifornimento->movimentoId = m.id;
                errori = m_servizioBenzina.salva(*rifornimento);
                if (errori.empty())
                    m_rifornimento = rifornimento;
            } else if (m_rifornimento) {
                // Non più carburante, o km tolti: il rifornimento collegato
                // non deve restare nel registro con data e importo vecchi.
                m_servizioBenzina.elimina(m_rifornimento->id);
                m_rifornimento.reset();
            }
        }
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

    m_movimento = m;
    m_errori.clear();
    emit salvato(QString::fromStdString(m.data.iso()));
    return true;
}

bool ModuloMovimentoViewModel::carburante() const
{
    if (m_tipo != TipoMovimento::Uscita || m_categoriaId == 0)
        return false;
    try {
        return m_servizioBenzina.categoriaCarburante(m_categoriaId);
    } catch (const std::exception &) {
        return false;
    }
}

void ModuloMovimentoViewModel::setKmTesto(const QString &testo)
{
    if (testo == m_kmTesto)
        return;
    m_kmTesto = testo;
    emit moduloCambiato();
}

void ModuloMovimentoViewModel::setLitriTesto(const QString &testo)
{
    if (testo == m_litriTesto)
        return;
    m_litriTesto = testo;
    emit moduloCambiato();
}

std::optional<Rifornimento> ModuloMovimentoViewModel::rifornimentoDalModulo(const Movimento &movimento,
                                                                            QStringList &errori) const
{
    // Senza km (o non più carburante) non c'è rifornimento: se ce n'era uno
    // collegato, salvaInterno() lo elimina.
    if (!carburante() || m_kmTesto.trimmed().isEmpty())
        return std::nullopt;

    Rifornimento rifornimento = m_rifornimento.value_or(Rifornimento{});
    const std::optional<qint64> chilometri = formato::km(m_kmTesto);
    if (!chilometri) {
        errori << tr("I km del contachilometri vanno scritti solo con le cifre.");
        return std::nullopt;
    }
    rifornimento.kmTotali = *chilometri;
    bool ok = false;
    QString litri = m_litriTesto.trimmed().replace(QLatin1Char(','), QLatin1Char('.'));
    if (litri.isEmpty()) {
        rifornimento.litri.reset();
    } else {
        const double valore = litri.toDouble(&ok);
        if (!ok) {
            errori << tr("I litri non sono un numero valido.");
            return std::nullopt;
        }
        rifornimento.litri = valore;
    }
    rifornimento.data = movimento.data;
    rifornimento.importo = movimento.importo;
    try {
        for (const std::string &errore : m_servizioBenzina.verifica(rifornimento))
            errori << QString::fromStdString(errore);
    } catch (const std::exception &errore) {
        errori << QString::fromUtf8(errore.what());
    }
    return rifornimento;
}

bool ModuloMovimentoViewModel::salva()
{
    return salvaInterno();
}

bool ModuloMovimentoViewModel::salvaEAggiungiAltro()
{
    if (!salvaInterno())
        return false;
    m_movimento = Movimento{};
    azzera(true);
    return true;
}

// --- Rimborsi -------------------------------------------------------------------

namespace {

QString testoSpesa(const Movimento &spesa)
{
    return QStringLiteral("%1 · %2 · %3").arg(
        QString::fromStdString(spesa.descrizione),
        QLocale().toString(formato::data(spesa.data), QStringLiteral("d MMMM yyyy")),
        formato::importo(spesa.importo));
}

} // namespace

void ModuloMovimentoViewModel::nuovoRimborsoDi(qint64 idSpesa)
{
    nuovo();
    m_tipo = TipoMovimento::Entrata;
    caricaCategorie();
    for (const VoceCategoria &voce : m_categorie.voci())
        if (voce.categoria.nome == "Rimborsi")
            m_categoriaId = voce.categoria.id;
    collegaSpesa(idSpesa);
    try {
        if (const std::optional<Movimento> spesa = m_servizioMovimenti.perId(idSpesa))
            m_descrizione = tr("Rimborso %1").arg(QString::fromStdString(spesa->descrizione));
    } catch (const std::exception &) {
        // la descrizione è solo un aiuto
    }
    emit moduloCambiato();
}

void ModuloMovimentoViewModel::cercaSpese(const QString &testo)
{
    try {
        m_spese.imposta(m_servizioMovimenti.spesePerRimborso(testo.trimmed().toStdString()));
    } catch (const std::exception &errore) {
        m_spese.imposta({});
        m_errori = QString::fromUtf8(errore.what());
        emit moduloCambiato();
    }
}

void ModuloMovimentoViewModel::collegaSpesa(qint64 idSpesa)
{
    std::optional<Movimento> spesa;
    try {
        spesa = m_servizioMovimenti.perId(idSpesa);
    } catch (const std::exception &errore) {
        m_errori = QString::fromUtf8(errore.what());
    }
    if (!spesa || spesa->tipo != TipoMovimento::Uscita) {
        scollegaSpesa();
        return;
    }
    m_rimborsaId = spesa->id;
    m_rimborsaTesto = testoSpesa(*spesa);
    aggiornaAvvisi();
    emit moduloCambiato();
}

void ModuloMovimentoViewModel::scollegaSpesa()
{
    m_rimborsaId = 0;
    m_rimborsaTesto.clear();
    aggiornaAvvisi();
    emit moduloCambiato();
}

void ModuloMovimentoViewModel::aggiornaAvvisi()
{
    m_avvisi.clear();
    if (m_tipo != TipoMovimento::Entrata || m_rimborsaId == 0 || !importoValido())
        return;
    try {
        QStringList testi;
        for (const std::string &avviso : m_servizioMovimenti.avvisi(movimentoDalModulo()))
            testi << QString::fromStdString(avviso);
        m_avvisi = testi.join(u'\n');
    } catch (const std::exception &) {
        // gli avvisi sono facoltativi
    }
}

} // namespace bilancio
