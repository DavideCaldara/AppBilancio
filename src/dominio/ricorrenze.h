#pragma once

#include "dominio/entita.h"

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace bilancio {

// Regole delle spese ricorrenti (sezione 10).
//
// Le scadenze si calcolano sempre a partire dalla data di inizio e non dalla
// scadenza precedente: la k-esima scadenza di una regola mensile del 31 è il 31
// del mese, o l'ultimo giorno se il mese è più corto (31 gen, 28 feb, 31 mar…).
// Il giorno di riferimento è giornoDelMese se impostato, altrimenti il giorno
// della data di inizio; per le settimanali conta il giorno della settimana della
// data di inizio.

std::string_view testo(Frequenza valore);
std::string_view testo(ModalitaRicorrenza valore);
std::string_view testo(StatoOccorrenza valore);
std::optional<Frequenza> frequenzaDaTesto(std::string_view testo);
std::optional<ModalitaRicorrenza> modalitaDaTesto(std::string_view testo);
std::optional<StatoOccorrenza> statoOccorrenzaDaTesto(std::string_view testo);

// Scadenza teorica numero k (k >= 0); può precedere la data di inizio solo per
// le mensili e annuali con giornoDelMese minore del giorno di inizio.
// Vuota se esce dal calendario gestito.
std::optional<Data> scadenzaNumero(const RegolaRicorrente &regola, std::int64_t k);

// Prima scadenza valida (>= data di inizio, <= data di fine) che cade il giorno
// da o dopo. Vuota se la regola è finita.
std::optional<Data> primaScadenzaDa(const RegolaRicorrente &regola, Data da);

// Scadenze valide comprese tra da e a (inclusi), in ordine.
std::vector<Data> scadenzeTra(const RegolaRicorrente &regola, Data da, Data a, std::size_t massimo = 1000);

// Il movimento che la regola genera a una scadenza.
Movimento movimentoDaRegola(const RegolaRicorrente &regola, Data scadenza);

// Controlli sui campi della regola (quelli sul movimento si fanno con verificaMovimento).
std::vector<std::string> verificaRegola(const RegolaRicorrente &regola);

// «ogni mese il giorno 31», «ogni 2 settimane (lunedì)», «ogni anno il 15 marzo»…
std::string descrizioneFrequenza(const RegolaRicorrente &regola);

} // namespace bilancio
