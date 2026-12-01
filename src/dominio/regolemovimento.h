#pragma once

#include "dominio/entita.h"

#include <string>
#include <vector>

namespace bilancio {

// Vincoli del dominio su un movimento (sezione 5), non tutti esprimibili in SQL.
// categoria: la categoria indicata da movimento.categoriaId, se esiste.
// spesaRimborsata: il movimento indicato da movimento.rimborsaMovimentoId, se esiste.
// Restituisce l'elenco degli errori, vuoto se il movimento è valido.
std::vector<std::string> verificaMovimento(const Movimento &movimento,
                                           const Categoria *categoria,
                                           const Movimento *spesaRimborsata);

} // namespace bilancio
