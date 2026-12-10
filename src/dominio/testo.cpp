#include "dominio/testo.h"

#include <cstddef>

namespace bilancio {

std::string chiaveConfronto(std::string_view testo)
{
    // Il testo è UTF-8: si riconoscono le lettere del blocco Latin-1 (byte
    // iniziale 0xC3); il resto passa invariato.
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
        risultato += (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : testo[i];
    }
    return risultato;
}

} // namespace bilancio
