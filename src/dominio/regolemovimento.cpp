#include "dominio/regolemovimento.h"

namespace bilancio {

std::vector<std::string> verificaMovimento(const Movimento &movimento,
                                           const Categoria *categoria,
                                           const Movimento *spesaRimborsata)
{
    std::vector<std::string> errori;

    if (!movimento.importo.positivo())
        errori.emplace_back("L'importo deve essere maggiore di zero.");

    if (movimento.tipo == TipoMovimento::Trasferimento) {
        if (movimento.categoriaId)
            errori.emplace_back("Un trasferimento non ha categoria.");
        if (!movimento.contoId && !movimento.contoDestinazioneId)
            errori.emplace_back("Un trasferimento richiede almeno un conto, di origine o di destinazione.");
        if (movimento.contoId && movimento.contoDestinazioneId && *movimento.contoId == *movimento.contoDestinazioneId)
            errori.emplace_back("Conto di origine e di destinazione devono essere diversi.");
        if ((!movimento.contoId || !movimento.contoDestinazioneId) && !movimento.strumentoId)
            errori.emplace_back("Un trasferimento da o verso l'esterno richiede uno strumento.");
        if (movimento.rimborsaMovimentoId)
            errori.emplace_back("Solo un'entrata può rimborsare una spesa.");
        return errori;
    }

    // Entrata o uscita
    if (!movimento.contoId)
        errori.emplace_back("Manca il conto.");
    if (movimento.contoDestinazioneId)
        errori.emplace_back("Solo un trasferimento ha un conto di destinazione.");
    if (movimento.strumentoId)
        errori.emplace_back("Solo un trasferimento è attribuito a uno strumento.");

    if (!movimento.categoriaId) {
        errori.emplace_back("Manca la categoria.");
    } else if (categoria) {
        const Natura attesa = movimento.tipo == TipoMovimento::Entrata ? Natura::Entrata : Natura::Uscita;
        if (categoria->gruppo())
            errori.emplace_back("Va scelta una categoria, non un gruppo.");
        if (categoria->natura != attesa)
            errori.emplace_back(movimento.tipo == TipoMovimento::Entrata
                                    ? "La categoria scelta non è di entrata."
                                    : "La categoria scelta non è di uscita.");
    } else {
        errori.emplace_back("La categoria indicata non esiste.");
    }

    if (movimento.rimborsaMovimentoId) {
        if (movimento.tipo != TipoMovimento::Entrata)
            errori.emplace_back("Solo un'entrata può rimborsare una spesa.");
        else if (!spesaRimborsata)
            errori.emplace_back("La spesa rimborsata non esiste.");
        else if (spesaRimborsata->tipo != TipoMovimento::Uscita)
            errori.emplace_back("Il movimento rimborsato deve essere un'uscita.");
        else if (movimento.id != 0 && spesaRimborsata->id == movimento.id)
            errori.emplace_back("Un movimento non può rimborsare sé stesso.");
    }

    return errori;
}

} // namespace bilancio
