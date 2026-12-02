#pragma once

#include "dominio/entita.h"

#include <optional>
#include <span>
#include <string>
#include <vector>

namespace bilancio {

// Salvadanai (sezione 8): soldi del conto corrente messi da parte per uno
// scopo. Sono un'annotazione: la liquidità resta quella del conto.

struct SituazioneSalvadanaio
{
    Salvadanaio salvadanaio;
    Denaro accantonato;                    // somma delle quote
    int quote = 0;
    std::optional<Denaro> mancante;        // solo con obiettivo; zero se raggiunto
    std::optional<int> permille;           // avanzamento verso l'obiettivo, 0–1000
    // Solo con obiettivo, data e qualcosa che manca: mesi per arrivarci, contando
    // quello in corso se nel mese non c'è ancora una quota; almeno 1 fino al
    // mese della data, 0 quando la data è superata.
    std::optional<int> mesiRimanenti;
    std::optional<Denaro> quotaSuggerita;  // mancante / mesi, arrotondata per eccesso al centesimo
};

// Situazione di un salvadanaio; quote può contenere anche quelle di altri
// salvadanai, che vengono ignorate.
SituazioneSalvadanaio situazioneSalvadanaio(const Salvadanaio &salvadanaio,
                                            std::span<const QuotaSalvadanaio> quote, Data oggi);

// Somma accantonata nei salvadanai non conclusi.
Denaro totaleAccantonato(std::span<const SituazioneSalvadanaio> situazioni);

// Problemi da correggere prima di salvare; vuoto se va bene.
std::vector<std::string> verificaSalvadanaio(const Salvadanaio &salvadanaio);
std::vector<std::string> verificaQuota(const QuotaSalvadanaio &quota, Data oggi);

} // namespace bilancio
