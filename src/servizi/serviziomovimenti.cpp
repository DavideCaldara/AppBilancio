#include "servizi/serviziomovimenti.h"

#include "dominio/regolemovimento.h"

namespace bilancio {

std::vector<std::string> ServizioMovimenti::registra(Movimento &movimento)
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

    if (errori.empty())
        m_archivio.movimenti().inserisci(movimento);
    return errori;
}

void ServizioMovimenti::elimina(Id id)
{
    m_archivio.movimenti().elimina(id);
}

} // namespace bilancio
