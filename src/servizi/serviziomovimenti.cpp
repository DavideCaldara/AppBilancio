#include "servizi/serviziomovimenti.h"

#include "dominio/regolemovimento.h"

#include <map>

namespace bilancio {

std::vector<Conto> ServizioMovimenti::conti()
{
    return m_archivio.conti().tutti();
}

std::optional<Movimento> ServizioMovimenti::perId(Id id)
{
    return m_archivio.movimenti().perId(id);
}

std::vector<VoceMovimento> ServizioMovimenti::delMese(Mese mese)
{
    std::map<Id, Categoria> categorie;
    for (Categoria &categoria : m_archivio.categorie().tutte(true))
        categorie.emplace(categoria.id, std::move(categoria));
    std::map<Id, std::string> nomiConti;
    for (const Conto &conto : m_archivio.conti().tutti())
        nomiConti.emplace(conto.id, conto.nome);

    std::vector<VoceMovimento> voci;
    for (Movimento &movimento : m_archivio.movimenti().nelPeriodo(mese.primoGiorno(), mese.ultimoGiorno())) {
        VoceMovimento voce;
        if (movimento.categoriaId) {
            const auto categoria = categorie.find(*movimento.categoriaId);
            if (categoria != categorie.end()) {
                voce.nomeCategoria = categoria->second.nome;
                voce.colore = categoria->second.colore.value_or(std::string());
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

void ServizioMovimenti::elimina(Id id)
{
    m_archivio.movimenti().elimina(id);
}

void ServizioMovimenti::ripristina(Id id)
{
    m_archivio.movimenti().ripristina(id);
}

std::vector<DescrizioneUsata> ServizioMovimenti::suggerimenti(std::string_view testo, int limite)
{
    return m_archivio.movimenti().descrizioniUsate(testo, limite);
}

} // namespace bilancio
