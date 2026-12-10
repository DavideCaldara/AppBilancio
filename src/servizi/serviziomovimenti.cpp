#include "servizi/serviziomovimenti.h"

#include "dominio/regolemovimento.h"

#include <algorithm>
#include <cctype>
#include <map>

namespace bilancio {

namespace {

// Chiave di ricerca: minuscole e lettere accentate latine ridotte alla lettera
// base, così «È», «é» ed «e» si trovano a vicenda. Il testo è UTF-8: si
// riconoscono le lettere del blocco Latin-1 (byte iniziale 0xC3); il resto
// passa invariato.
std::string minuscolo(std::string_view testo)
{
    // Lettere base per i caratteri da U+00C0 a U+00FF (0 = lasciare com'è).
    static constexpr char basi[] = "aaaaaaaceeeeiiii" "dnooooo\0ouuuuy\0s" "aaaaaaaceeeeiiii" "dnooooo\0ouuuuy\0y";
    std::string risultato;
    risultato.reserve(testo.size());
    for (std::size_t i = 0; i < testo.size(); ++i) {
        const auto c = static_cast<unsigned char>(testo[i]);
        if (c == 0xC3 && i + 1 < testo.size()) {
            const auto secondo = static_cast<unsigned char>(testo[i + 1]);
            if (secondo >= 0x80 && secondo <= 0xBF) {
                const char base = basi[secondo - 0x80];
                if (base != 0) {
                    risultato += base;
                    ++i;
                    continue;
                }
            }
        }
        risultato += static_cast<char>(std::tolower(c));
    }
    return risultato;
}

Data mesiFa(Data oggi, int mesi)
{
    Mese mese = Mese::di(oggi);
    for (int i = 0; i < mesi; ++i)
        mese = mese.precedente();
    return mese.primoGiorno();
}

} // namespace

std::vector<Conto> ServizioMovimenti::conti()
{
    return m_archivio.conti().tutti();
}

std::vector<Strumento> ServizioMovimenti::strumenti(bool includiArchiviati)
{
    return m_archivio.strumenti().tutti(includiArchiviati);
}

std::optional<Movimento> ServizioMovimenti::perId(Id id)
{
    return m_archivio.movimenti().perId(id);
}

std::vector<VoceMovimento> ServizioMovimenti::delMese(Mese mese, const FiltroMovimenti &filtro)
{
    return nelPeriodo(mese.primoGiorno(), mese.ultimoGiorno(), filtro);
}

std::vector<VoceMovimento> ServizioMovimenti::nelPeriodo(Data da, Data a, const FiltroMovimenti &filtro)
{
    std::map<Id, Categoria> categorie;
    for (Categoria &categoria : m_archivio.categorie().tutte(true))
        categorie.emplace(categoria.id, std::move(categoria));
    std::map<Id, std::string> nomiConti;
    for (const Conto &conto : m_archivio.conti().tutti())
        nomiConti.emplace(conto.id, conto.nome);

    std::vector<Movimento> movimenti = m_archivio.movimenti().nelPeriodo(da, a);
    const std::string cercato = minuscolo(filtro.testo);

    // Rimborsi delle uscite del mese, di qualunque data.
    std::vector<Id> idUscite;
    for (const Movimento &m : movimenti)
        if (m.tipo == TipoMovimento::Uscita)
            idUscite.push_back(m.id);
    std::map<Id, Denaro> rimborsatoPerSpesa;
    for (const Movimento &rimborso : m_archivio.movimenti().rimborsiDi(idUscite))
        rimborsatoPerSpesa[*rimborso.rimborsaMovimentoId] += rimborso.importo;

    // Descrizioni delle spese rimborsate, lette tutte insieme.
    std::vector<Id> idSpese;
    for (const Movimento &m : movimenti)
        if (m.rimborsaMovimentoId)
            idSpese.push_back(*m.rimborsaMovimentoId);
    std::ranges::sort(idSpese);
    idSpese.erase(std::unique(idSpese.begin(), idSpese.end()), idSpese.end());
    std::map<Id, std::string> descrizioniSpese;
    for (Movimento &spesa : m_archivio.movimenti().perIds(idSpese))
        descrizioniSpese.emplace(spesa.id, std::move(spesa.descrizione));

    std::vector<VoceMovimento> voci;
    for (Movimento &movimento : movimenti) {
        VoceMovimento voce;
        if (movimento.categoriaId) {
            const auto categoria = categorie.find(*movimento.categoriaId);
            if (categoria != categorie.end()) {
                voce.nomeCategoria = categoria->second.nome;
                voce.colore = categoria->second.colore.value_or(std::string());
                voce.icona = categoria->second.icona.value_or(std::string());
                if (categoria->second.padreId) {
                    const auto gruppo = categorie.find(*categoria->second.padreId);
                    if (gruppo != categorie.end()) {
                        voce.nomeGruppo = gruppo->second.nome;
                        if (voce.colore.empty())
                            voce.colore = gruppo->second.colore.value_or(std::string());
                    }
                }
            }
        }
        if (movimento.contoId && nomiConti.contains(*movimento.contoId))
            voce.nomeContoOrigine = nomiConti[*movimento.contoId];
        if (movimento.contoDestinazioneId && nomiConti.contains(*movimento.contoDestinazioneId))
            voce.nomeContoDestinazione = nomiConti[*movimento.contoDestinazioneId];
        if (const auto rimborsato = rimborsatoPerSpesa.find(movimento.id); rimborsato != rimborsatoPerSpesa.end())
            voce.rimborsato = rimborsato->second;
        if (movimento.rimborsaMovimentoId) {
            if (const auto spesa = descrizioniSpese.find(*movimento.rimborsaMovimentoId); spesa != descrizioniSpese.end())
                voce.descrizioneSpesaRimborsata = spesa->second;
        }

        // Filtri
        if (filtro.soloTrasferimenti && movimento.tipo != TipoMovimento::Trasferimento)
            continue;
        if (filtro.categoria) {
            bool corrisponde = movimento.categoriaId == filtro.categoria;
            if (!corrisponde && movimento.categoriaId) {
                const auto categoria = categorie.find(*movimento.categoriaId);
                corrisponde = categoria != categorie.end() && categoria->second.padreId == filtro.categoria;
            }
            if (!corrisponde)
                continue;
        }
        if (!cercato.empty()) {
            const bool trovato = minuscolo(movimento.descrizione).find(cercato) != std::string::npos
                || (movimento.nota && minuscolo(*movimento.nota).find(cercato) != std::string::npos)
                || minuscolo(voce.nomeCategoria).find(cercato) != std::string::npos
                || minuscolo(voce.nomeGruppo).find(cercato) != std::string::npos;
            if (!trovato)
                continue;
        }

        voce.movimento = std::move(movimento);
        voci.push_back(std::move(voce));
    }
    return voci;
}

std::vector<std::string> ServizioMovimenti::verifica(const Movimento &movimento)
{
    std::optional<Categoria> categoria;
    if (movimento.categoriaId)
        categoria = m_archivio.categorie().perId(*movimento.categoriaId);

    std::optional<Movimento> spesaRimborsata;
    if (movimento.rimborsaMovimentoId)
        spesaRimborsata = m_archivio.movimenti().perId(*movimento.rimborsaMovimentoId);

    std::vector<std::string> errori = verificaMovimento(movimento,
                                                        categoria ? &*categoria : nullptr,
                                                        spesaRimborsata ? &*spesaRimborsata : nullptr);
    if (movimento.contoId && !m_archivio.conti().perId(*movimento.contoId))
        errori.emplace_back("Il conto indicato non esiste.");
    if (movimento.contoDestinazioneId && !m_archivio.conti().perId(*movimento.contoDestinazioneId))
        errori.emplace_back("Il conto di destinazione non esiste.");

    // Una spesa con rimborsi collegati deve restare un'uscita.
    if (movimento.id != 0 && movimento.tipo != TipoMovimento::Uscita) {
        const std::optional<Movimento> salvato = m_archivio.movimenti().perId(movimento.id);
        if (salvato && salvato->tipo == TipoMovimento::Uscita) {
            const Id id = movimento.id;
            if (!m_archivio.movimenti().rimborsiDi(std::span<const Id>(&id, 1)).empty())
                errori.emplace_back("Questa spesa ha dei rimborsi collegati: deve restare un'uscita.");
        }
    }
    return errori;
}

std::vector<std::string> ServizioMovimenti::registra(Movimento &movimento)
{
    std::vector<std::string> errori = verifica(movimento);
    if (errori.empty())
        m_archivio.movimenti().inserisci(movimento);
    return errori;
}

std::vector<std::string> ServizioMovimenti::aggiorna(Movimento &movimento)
{
    if (movimento.id == 0)
        return {"Il movimento da modificare non è stato salvato."};
    std::vector<std::string> errori = verifica(movimento);
    if (errori.empty())
        m_archivio.movimenti().aggiorna(movimento);
    return errori;
}

std::vector<std::string> ServizioMovimenti::avvisi(const Movimento &movimento)
{
    std::vector<std::string> avvisi;
    if (movimento.tipo == TipoMovimento::Entrata && movimento.rimborsaMovimentoId) {
        const std::optional<Movimento> spesa = m_archivio.movimenti().perId(*movimento.rimborsaMovimentoId);
        if (spesa) {
            const Denaro totale = rimborsatoDi(spesa->id, movimento.id) + movimento.importo;
            if (totale > spesa->importo)
                avvisi.push_back("I rimborsi collegati (" + totale.formatta() + ") superano la spesa ("
                                 + spesa->importo.formatta() + ").");
        }
    }
    return avvisi;
}

EliminazioneMovimento ServizioMovimenti::elimina(Id id)
{
    EliminazioneMovimento eliminazione;
    eliminazione.movimento = id;
    m_archivio.inTransazione([&] {
        for (Movimento &rimborso : m_archivio.movimenti().rimborsiDi(std::span<const Id>(&id, 1))) {
            rimborso.rimborsaMovimentoId.reset();
            m_archivio.movimenti().aggiorna(rimborso);
            eliminazione.rimborsiScollegati.push_back(rimborso.id);
        }
        // Senza il movimento il rifornimento resterebbe nel registro e, se il
        // movimento viene inserito di nuovo, sarebbe contato due volte.
        for (const Rifornimento &rifornimento : m_archivio.rifornimenti().tutti())
            if (rifornimento.movimentoId == id) {
                m_archivio.rifornimenti().elimina(rifornimento.id);
                eliminazione.rifornimentiEliminati.push_back(rifornimento.id);
            }
        m_archivio.movimenti().elimina(id);
    });
    return eliminazione;
}

void ServizioMovimenti::ripristina(const EliminazioneMovimento &eliminazione)
{
    const Id id = eliminazione.movimento;
    m_archivio.inTransazione([&] {
        m_archivio.movimenti().ripristina(id);
        for (Id idRimborso : eliminazione.rimborsiScollegati) {
            std::optional<Movimento> rimborso = m_archivio.movimenti().perId(idRimborso);
            if (rimborso && !rimborso->rimborsaMovimentoId) {
                rimborso->rimborsaMovimentoId = id;
                m_archivio.movimenti().aggiorna(*rimborso);
            }
        }
        for (Id idRifornimento : eliminazione.rifornimentiEliminati)
            m_archivio.rifornimenti().ripristina(idRifornimento);
    });
}

std::vector<SpesaRimborsabile> ServizioMovimenti::spesePerRimborso(std::string_view testo, int mesi)
{
    const std::string cercato = minuscolo(testo);
    std::vector<SpesaRimborsabile> spese;
    std::vector<Id> idSpese;
    for (Movimento &m : m_archivio.movimenti().nelPeriodo(mesiFa(oggi(), mesi), oggi())) {
        if (m.tipo != TipoMovimento::Uscita)
            continue;
        if (!cercato.empty() && minuscolo(m.descrizione).find(cercato) == std::string::npos)
            continue;
        idSpese.push_back(m.id);
        spese.push_back({std::move(m), Denaro{}});
    }
    std::map<Id, Denaro> rimborsato;
    for (const Movimento &rimborso : m_archivio.movimenti().rimborsiDi(idSpese))
        rimborsato[*rimborso.rimborsaMovimentoId] += rimborso.importo;
    for (SpesaRimborsabile &spesa : spese)
        spesa.rimborsato = rimborsato[spesa.spesa.id];
    return spese;
}

Denaro ServizioMovimenti::rimborsatoDi(Id spesa, Id escluso)
{
    Denaro totale;
    for (const Movimento &rimborso : m_archivio.movimenti().rimborsiDi(std::span<const Id>(&spesa, 1)))
        if (rimborso.id != escluso)
            totale += rimborso.importo;
    return totale;
}

std::vector<DescrizioneUsata> ServizioMovimenti::suggerimenti(std::string_view testo, int limite)
{
    return m_archivio.movimenti().descrizioniUsate(testo, limite);
}

} // namespace bilancio
