#pragma once

#include "dominio/entita.h"

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace bilancio {

// Registro benzina (sezione 8): calcoli «da pieno a pieno». Il carburante
// comprato a un rifornimento ha coperto i km percorsi dal rifornimento
// precedente: per ogni riga i km parziali e il costo per 100 km usano il
// suo importo e la distanza dal rifornimento prima.

struct RigaRegistro
{
    Rifornimento rifornimento;
    std::optional<std::int64_t> kmParziali;   // vuoto per il primo
    std::optional<Denaro> costoPer100Km;      // vuoto per il primo o con 0 km
};

struct RiepilogoBenzina
{
    int rifornimenti = 0;
    std::int64_t kmPercorsi = 0;              // dal primo all'ultimo
    Denaro spesa;                             // tutti i rifornimenti
    std::optional<Denaro> costoMedioPer100Km; // spesa dal secondo in poi / km percorsi
    std::optional<std::int64_t> kmMediTraPieni;
};

// Rifornimenti nell'ordine del contachilometri (data, poi km, poi id).
std::vector<Rifornimento> ordinaRifornimenti(std::span<const Rifornimento> rifornimenti);

// Righe del registro nello stesso ordine.
std::vector<RigaRegistro> calcolaRegistro(std::span<const Rifornimento> rifornimenti);

RiepilogoBenzina riepilogaRegistro(std::span<const RigaRegistro> righe);

// Controlli su un rifornimento rispetto agli altri: km e importo positivi, e
// km coerenti con le date (non meno di un rifornimento precedente, non più
// di uno successivo). altri può contenere il rifornimento stesso (stesso id).
std::vector<std::string> verificaRifornimento(const Rifornimento &rifornimento,
                                              std::span<const Rifornimento> altri);

// Valore attuale del contachilometri: la lettura o il rifornimento con la data
// più recente (a parità di data, i km più alti). Non entra nei calcoli
// «da pieno a pieno».
struct Contachilometri
{
    std::int64_t km = 0;
    Data data;
    bool daRifornimento = false;
};

std::optional<Contachilometri> contachilometri(std::span<const Rifornimento> rifornimenti,
                                               std::span<const LetturaKm> letture);

// Controlli su una lettura: km positivi, data non futura, km non meno del
// rifornimento o della lettura precedenti né più di un rifornimento successivo.
// letture può contenere la lettura stessa (stesso id).
std::vector<std::string> verificaLettura(const LetturaKm &lettura, std::span<const Rifornimento> rifornimenti,
                                         std::span<const LetturaKm> letture, Data oggi);

} // namespace bilancio
