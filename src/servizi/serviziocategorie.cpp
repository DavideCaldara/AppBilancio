#include "servizi/serviziocategorie.h"

#include <algorithm>
#include <map>

namespace bilancio {

std::vector<VoceCategoria> ServizioCategorie::elenco(bool includiArchiviate)
{
    const std::vector<Categoria> tutte = m_archivio.categorie().tutte(includiArchiviate);

    std::map<Id, const Categoria *> gruppi;
    for (const Categoria &categoria : tutte)
        if (categoria.gruppo())
            gruppi.emplace(categoria.id, &categoria);

    std::vector<VoceCategoria> voci;
    for (const Categoria &categoria : tutte) {
        if (categoria.gruppo())
            continue;
        const auto gruppo = gruppi.find(*categoria.padreId);
        if (gruppo == gruppi.end())
            continue; // gruppo archiviato ed escluso dall'elenco
        VoceCategoria voce;
        voce.categoria = categoria;
        voce.nomeGruppo = gruppo->second->nome;
        voce.colore = categoria.colore.value_or(gruppo->second->colore.value_or(std::string()));
        voce.gruppoArchiviato = gruppo->second->archiviata;
        voce.ordineGruppo = gruppo->second->ordine;
        voci.push_back(std::move(voce));
    }
    return voci;
}

std::vector<VoceCategoria> ServizioCategorie::perUso(Natura natura, Data da)
{
    std::map<Id, int> utilizzi;
    for (const UtilizzoCategoria &utilizzo : m_archivio.movimenti().utilizzoCategorie(da))
        utilizzi[utilizzo.categoriaId] = utilizzo.utilizzi;

    std::vector<VoceCategoria> voci;
    for (VoceCategoria &voce : elenco(false)) {
        if (voce.categoria.natura != natura)
            continue;
        const auto trovato = utilizzi.find(voce.categoria.id);
        voce.utilizzi = trovato != utilizzi.end() ? trovato->second : 0;
        voci.push_back(std::move(voce));
    }
    std::stable_sort(voci.begin(), voci.end(), [](const VoceCategoria &a, const VoceCategoria &b) {
        return a.utilizzi > b.utilizzi;
    });
    return voci;
}

std::optional<Id> ServizioCategorie::categoriaRimborsi()
{
    if (const std::optional<Id> id = m_archivio.categorie().speciale(CategoriaSpeciale::Rimborsi))
        return id;
    // Non registrata: si riconosce dal nome iniziale.
    for (const Categoria &categoria : m_archivio.categorie().tutte(false))
        if (!categoria.gruppo() && categoria.natura == Natura::Entrata && categoria.nome == "Rimborsi")
            return categoria.id;
    return std::nullopt;
}

// ============================================================================
// Gestione
// ============================================================================

namespace {

constexpr std::size_t lunghezzaMassimaNome = 40;

std::string senzaSpaziAiBordi(const std::string &testo)
{
    const auto inizio = testo.find_first_not_of(" \t\r\n");
    if (inizio == std::string::npos)
        return {};
    const auto fine = testo.find_last_not_of(" \t\r\n");
    return testo.substr(inizio, fine - inizio + 1);
}

// Minuscole per il confronto dei nomi (lettere ASCII; le accentate restano come sono).
std::string minuscolo(std::string testo)
{
    for (char &c : testo)
        if (c >= 'A' && c <= 'Z')
            c = static_cast<char>(c - 'A' + 'a');
    return testo;
}

// Lunghezza in caratteri di un testo UTF-8.
std::size_t caratteri(const std::string &testo)
{
    std::size_t n = 0;
    for (const unsigned char c : testo)
        if ((c & 0xC0) != 0x80)
            ++n;
    return n;
}

bool coloreValido(const std::string &colore)
{
    if (colore.size() != 7 || colore[0] != '#')
        return false;
    return std::all_of(colore.begin() + 1, colore.end(), [](char c) {
        return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
    });
}

bool primaNellOrdine(const Categoria &a, const Categoria &b)
{
    return a.ordine != b.ordine ? a.ordine < b.ordine : a.id < b.id;
}

} // namespace

const std::vector<std::string> &ServizioCategorie::coloriProposti()
{
    // I colori dei gruppi iniziali (sezione 7) e qualche alternativa.
    static const std::vector<std::string> colori = {
        "#dc2626", "#ea580c", "#f59e0b", "#ca8a04", "#84cc16", "#16a34a", "#0d9488", "#0891b2",
        "#38bdf8", "#2563eb", "#7c3aed", "#9333ea", "#db2777", "#92400e", "#475569", "#d6d3d1",
    };
    return colori;
}

const std::vector<std::string> &ServizioCategorie::iconeDisponibili()
{
    // Raggruppate per tema, nell'ordine in cui si propongono.
    static const std::vector<std::string> icone = {
        "carrello", "posate", "pizza", "caffe",
        "auto", "carburante", "parcheggio", "strada", "bus", "treno", "aereo", "valigia",
        "casa", "fulmine", "wifi", "divano", "lampadina",
        "telefono", "musica", "film", "gioco", "biglietto", "albero", "sport", "libro",
        "regalo", "persone", "cuore", "zampa",
        "maglietta", "pacco", "salute", "pillola", "cura",
        "banca", "percentuale", "documento", "scudo",
        "stipendio", "rimborso", "investimenti", "etichetta", "monete", "salvadanaio", "ricorrenti",
        "domanda", "puntini",
    };
    return icone;
}

namespace {

bool iconaValida(const std::string &icona)
{
    const std::vector<std::string> &icone = ServizioCategorie::iconeDisponibili();
    return icona.empty() || std::find(icone.begin(), icone.end(), icona) != icone.end();
}

} // namespace

std::vector<GruppoGestito> ServizioCategorie::gestione(Natura natura)
{
    const std::vector<Categoria> tutte = m_archivio.categorie().tutte(true);
    std::vector<GruppoGestito> gruppi;
    for (const Categoria &voce : tutte)
        if (voce.gruppo() && voce.natura == natura)
            gruppi.push_back({voce, {}, false});
    std::stable_sort(gruppi.begin(), gruppi.end(), [](const GruppoGestito &a, const GruppoGestito &b) {
        return primaNellOrdine(a.gruppo, b.gruppo);
    });
    for (GruppoGestito &gruppo : gruppi) {
        for (const Categoria &voce : tutte) {
            if (voce.gruppo() || *voce.padreId != gruppo.gruppo.id)
                continue;
            const bool usata = m_archivio.categorie().inUso(voce.id);
            gruppo.categorie.push_back({voce, usata});
            gruppo.inUso = gruppo.inUso || usata;
        }
        std::stable_sort(gruppo.categorie.begin(), gruppo.categorie.end(),
                         [](const CategoriaGestita &a, const CategoriaGestita &b) {
                             return primaNellOrdine(a.categoria, b.categoria);
                         });
    }
    return gruppi;
}

std::vector<Categoria> ServizioCategorie::fratelli(const Categoria &voce)
{
    std::vector<Categoria> risultato;
    for (const Categoria &altra : m_archivio.categorie().tutte(true)) {
        if (voce.gruppo() ? (altra.gruppo() && altra.natura == voce.natura)
                          : (!altra.gruppo() && *altra.padreId == *voce.padreId))
            risultato.push_back(altra);
    }
    std::stable_sort(risultato.begin(), risultato.end(), primaNellOrdine);
    return risultato;
}

std::vector<std::string> ServizioCategorie::verificaNome(const std::string &nome, std::optional<Id> padreId,
                                                         Natura natura, Id escluso)
{
    if (nome.empty())
        return {"Scrivi un nome."};
    if (caratteri(nome) > lunghezzaMassimaNome)
        return {"Il nome è troppo lungo (al massimo " + std::to_string(lunghezzaMassimaNome) + " caratteri)."};
    const std::string cercato = minuscolo(nome);
    for (const Categoria &altra : m_archivio.categorie().tutte(true)) {
        if (altra.id == escluso || altra.padreId != padreId)
            continue;
        if (!padreId && altra.natura != natura)
            continue;
        if (minuscolo(altra.nome) == cercato)
            return {padreId ? "In questo gruppo c'è già una categoria con questo nome."
                            : "C'è già un gruppo con questo nome."};
    }
    return {};
}

std::vector<std::string> ServizioCategorie::aggiungiGruppo(const std::string &nome, Natura natura,
                                                           const std::string &colore)
{
    Categoria gruppo;
    gruppo.nome = senzaSpaziAiBordi(nome);
    gruppo.natura = natura;
    std::vector<std::string> errori = verificaNome(gruppo.nome, std::nullopt, natura, 0);
    if (!coloreValido(colore))
        errori.emplace_back("Scegli un colore.");
    if (!errori.empty())
        return errori;
    gruppo.colore = colore;
    int ultimo = 0;
    for (const Categoria &voce : m_archivio.categorie().tutte(true))
        if (voce.gruppo())
            ultimo = std::max(ultimo, voce.ordine);
    gruppo.ordine = ultimo + 1;
    m_archivio.categorie().inserisci(gruppo);
    return {};
}

std::vector<std::string> ServizioCategorie::aggiungiCategoria(Id gruppoId, const std::string &nome,
                                                              const std::string &icona)
{
    if (!iconaValida(icona))
        return {"Icona non valida."};
    const std::optional<Categoria> gruppo = m_archivio.categorie().perId(gruppoId);
    if (!gruppo || !gruppo->gruppo())
        return {"Il gruppo non esiste."};
    Categoria categoria;
    categoria.padreId = gruppoId;
    categoria.nome = senzaSpaziAiBordi(nome);
    categoria.natura = gruppo->natura;
    std::vector<std::string> errori = verificaNome(categoria.nome, gruppoId, gruppo->natura, 0);
    if (!errori.empty())
        return errori;
    if (!icona.empty())
        categoria.icona = icona;
    const std::vector<Categoria> altre = fratelli(categoria);
    categoria.ordine = altre.empty() ? 1 : altre.back().ordine + 1;
    m_archivio.categorie().inserisci(categoria);
    return {};
}

std::vector<std::string> ServizioCategorie::rinomina(Id id, const std::string &nome)
{
    std::optional<Categoria> voce = m_archivio.categorie().perId(id);
    if (!voce)
        return {"La categoria non esiste."};
    const std::string pulito = senzaSpaziAiBordi(nome);
    std::vector<std::string> errori = verificaNome(pulito, voce->padreId, voce->natura, id);
    if (!errori.empty())
        return errori;
    voce->nome = pulito;
    m_archivio.categorie().aggiorna(*voce);
    return {};
}

std::vector<std::string> ServizioCategorie::impostaColore(Id gruppoId, const std::string &colore)
{
    std::optional<Categoria> gruppo = m_archivio.categorie().perId(gruppoId);
    if (!gruppo || !gruppo->gruppo())
        return {"Il gruppo non esiste."};
    if (!coloreValido(colore))
        return {"Colore non valido."};
    gruppo->colore = colore;
    m_archivio.categorie().aggiorna(*gruppo);
    return {};
}

std::vector<std::string> ServizioCategorie::impostaIcona(Id categoriaId, const std::string &icona)
{
    std::optional<Categoria> categoria = m_archivio.categorie().perId(categoriaId);
    if (!categoria || categoria->gruppo())
        return {"La categoria non esiste."};
    if (!iconaValida(icona))
        return {"Icona non valida."};
    categoria->icona = icona.empty() ? std::nullopt : std::optional<std::string>(icona);
    m_archivio.categorie().aggiorna(*categoria);
    return {};
}

std::vector<std::string> ServizioCategorie::sposta(Id id, int verso)
{
    const std::optional<Categoria> voce = m_archivio.categorie().perId(id);
    if (!voce)
        return {"La categoria non esiste."};
    std::vector<Categoria> elenco = fratelli(*voce);
    const auto posizione = std::find_if(elenco.begin(), elenco.end(), [&](const Categoria &c) { return c.id == id; });
    if (posizione == elenco.end())
        return {"La categoria non esiste."};
    const auto indice = static_cast<std::size_t>(posizione - elenco.begin());
    if ((verso < 0 && indice == 0) || (verso > 0 && indice + 1 >= elenco.size()))
        return {}; // già in cima o in fondo
    const std::size_t destinazione = verso < 0 ? indice - 1 : indice + 1;

    // Gli ordini attuali del livello, crescenti e senza doppioni, si riassegnano
    // nel nuovo ordine: per i gruppi resta la numerazione condivisa tra le nature.
    std::vector<int> ordini;
    for (const Categoria &c : elenco)
        ordini.push_back(c.ordine);
    for (std::size_t i = 1; i < ordini.size(); ++i)
        if (ordini[i] <= ordini[i - 1])
            ordini[i] = ordini[i - 1] + 1;
    std::swap(elenco[indice], elenco[destinazione]);
    m_archivio.inTransazione([&] {
        for (std::size_t i = 0; i < elenco.size(); ++i) {
            if (elenco[i].ordine == ordini[i])
                continue;
            elenco[i].ordine = ordini[i];
            m_archivio.categorie().aggiorna(elenco[i]);
        }
    });
    return {};
}

std::vector<std::string> ServizioCategorie::archivia(Id id, bool archiviata)
{
    std::optional<Categoria> voce = m_archivio.categorie().perId(id);
    if (!voce)
        return {"La categoria non esiste."};
    voce->archiviata = archiviata;
    m_archivio.categorie().aggiorna(*voce);
    return {};
}

std::vector<std::string> ServizioCategorie::elimina(Id id)
{
    const std::optional<Categoria> voce = m_archivio.categorie().perId(id);
    if (!voce)
        return {"La categoria non esiste."};

    if (!voce->gruppo()) {
        if (m_archivio.categorie().inUso(id))
            return {"«" + voce->nome + "» è usata da movimenti o regole: archiviala invece di eliminarla."};
        m_archivio.categorie().elimina(id);
        return {};
    }

    std::vector<Id> figlie;
    for (const Categoria &altra : m_archivio.categorie().tutte(true)) {
        if (altra.gruppo() || *altra.padreId != id)
            continue;
        if (m_archivio.categorie().inUso(altra.id))
            return {"Il gruppo «" + voce->nome + "» ha categorie usate da movimenti o regole: archivialo invece di eliminarlo."};
        figlie.push_back(altra.id);
    }
    m_archivio.inTransazione([&] {
        for (const Id figlia : figlie)
            m_archivio.categorie().elimina(figlia);
        m_archivio.categorie().elimina(id);
    });
    return {};
}

} // namespace bilancio
