#pragma once

#include <compare>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace bilancio {

// Data di calendario locale, senza fuso, rappresentata come testo ISO «AAAA-MM-GG».
class Data
{
public:
    // 1970-01-01: serve solo come valore iniziale dei record non ancora compilati.
    constexpr Data() = default;

    static std::optional<Data> crea(int anno, int mese, int giorno);
    // Accetta solo il formato esatto «AAAA-MM-GG».
    static std::optional<Data> daIso(std::string_view testo);

    static bool bisestile(int anno);
    static int giorniNelMese(int anno, int mese);

    constexpr int anno() const { return m_anno; }
    constexpr int mese() const { return m_mese; }
    constexpr int giorno() const { return m_giorno; }

    std::string iso() const;

    Data inizioMese() const;
    Data fineMese() const;

    // Numero progressivo del giorno (0 = 1970-01-01), per l'aritmetica sulle date.
    std::int64_t numeroGiorno() const;
    static Data daNumeroGiorno(std::int64_t numero);
    Data piuGiorni(std::int64_t giorni) const { return daNumeroGiorno(numeroGiorno() + giorni); }
    // 1 = lunedì … 7 = domenica.
    int giornoSettimana() const;

    constexpr auto operator<=>(const Data &) const = default;

private:
    constexpr Data(int anno, int mese, int giorno) : m_anno(anno), m_mese(mese), m_giorno(giorno) {}

    // L'ordine dei membri conta: il confronto predefinito li usa in quest'ordine.
    int m_anno = 1970;
    int m_mese = 1;
    int m_giorno = 1;
};

// Mese di calendario (anno e mese), per riepiloghi e navigazione.
struct Mese
{
    int anno = 1970;
    int mese = 1;

    static Mese di(const Data &data) { return Mese{data.anno(), data.mese()}; }

    Data primoGiorno() const;
    Data ultimoGiorno() const;
    Mese precedente() const;
    Mese successivo() const;
    // «gennaio 2026»
    std::string nome() const;

    constexpr auto operator<=>(const Mese &) const = default;
};

} // namespace bilancio
