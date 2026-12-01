#pragma once

#include <compare>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace bilancio {

// Importo in euro espresso in centesimi interi. Mai double o float.
// Può essere negativo (per esempio un saldo); il segno di un movimento
// deriva invece dal suo tipo, e il suo importo è sempre positivo.
class Denaro
{
public:
    constexpr Denaro() = default;

    static constexpr Denaro daCentesimi(std::int64_t centesimi) { return Denaro(centesimi); }

    // Interpreta un importo scritto a mano o letto dal foglio:
    // «12,50», «12.50», «1.234,56 €», «1,234.56», «-3», «1.234» (= 1234).
    // Regole: con entrambi i separatori, l'ultimo è quello decimale; con un solo
    // separatore seguito da 1 o 2 cifre è decimale, seguito da 3 cifre è delle
    // migliaia. Spazi e simbolo € sono ignorati. Più di 2 decimali: non valido.
    static std::optional<Denaro> analizza(std::string_view testo);

    constexpr std::int64_t centesimi() const { return m_centesimi; }
    constexpr bool zero() const { return m_centesimi == 0; }
    constexpr bool positivo() const { return m_centesimi > 0; }
    constexpr bool negativo() const { return m_centesimi < 0; }

    // Formato it_IT: «1.234,56 €», con spazio non separabile prima del simbolo.
    std::string formatta() const;
    // Come formatta() ma senza simbolo: «1.234,56».
    std::string formattaSenzaSimbolo() const;

    constexpr Denaro operator-() const { return Denaro(-m_centesimi); }
    constexpr Denaro operator+(Denaro altro) const { return Denaro(m_centesimi + altro.m_centesimi); }
    constexpr Denaro operator-(Denaro altro) const { return Denaro(m_centesimi - altro.m_centesimi); }
    constexpr Denaro &operator+=(Denaro altro) { m_centesimi += altro.m_centesimi; return *this; }
    constexpr Denaro &operator-=(Denaro altro) { m_centesimi -= altro.m_centesimi; return *this; }

    constexpr auto operator<=>(const Denaro &) const = default;

private:
    constexpr explicit Denaro(std::int64_t centesimi) : m_centesimi(centesimi) {}

    std::int64_t m_centesimi = 0;
};

} // namespace bilancio
