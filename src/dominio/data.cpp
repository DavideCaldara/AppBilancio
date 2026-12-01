#include "dominio/data.h"

#include <array>

namespace bilancio {

namespace {

bool cifra(char c) { return c >= '0' && c <= '9'; }

int numero(std::string_view testo)
{
    int valore = 0;
    for (char c : testo)
        valore = valore * 10 + (c - '0');
    return valore;
}

void aggiungiCifre(std::string &destinazione, int valore, int cifre)
{
    std::string testo = std::to_string(valore);
    while (static_cast<int>(testo.size()) < cifre)
        testo.insert(testo.begin(), '0');
    destinazione += testo;
}

} // namespace

bool Data::bisestile(int anno)
{
    return (anno % 4 == 0 && anno % 100 != 0) || anno % 400 == 0;
}

int Data::giorniNelMese(int anno, int mese)
{
    static constexpr std::array<int, 12> giorni{31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (mese < 1 || mese > 12)
        return 0;
    if (mese == 2 && bisestile(anno))
        return 29;
    return giorni[static_cast<std::size_t>(mese - 1)];
}

std::optional<Data> Data::crea(int anno, int mese, int giorno)
{
    if (anno < 1 || anno > 9999 || mese < 1 || mese > 12)
        return std::nullopt;
    if (giorno < 1 || giorno > giorniNelMese(anno, mese))
        return std::nullopt;
    return Data(anno, mese, giorno);
}

std::optional<Data> Data::daIso(std::string_view testo)
{
    if (testo.size() != 10 || testo[4] != '-' || testo[7] != '-')
        return std::nullopt;
    for (std::size_t i : {0u, 1u, 2u, 3u, 5u, 6u, 8u, 9u})
        if (!cifra(testo[i]))
            return std::nullopt;
    return crea(numero(testo.substr(0, 4)), numero(testo.substr(5, 2)), numero(testo.substr(8, 2)));
}

std::string Data::iso() const
{
    std::string risultato;
    risultato.reserve(10);
    aggiungiCifre(risultato, m_anno, 4);
    risultato += '-';
    aggiungiCifre(risultato, m_mese, 2);
    risultato += '-';
    aggiungiCifre(risultato, m_giorno, 2);
    return risultato;
}

Data Data::inizioMese() const
{
    return Data(m_anno, m_mese, 1);
}

Data Data::fineMese() const
{
    return Data(m_anno, m_mese, giorniNelMese(m_anno, m_mese));
}

Data Mese::primoGiorno() const
{
    return *Data::crea(anno, mese, 1);
}

Data Mese::ultimoGiorno() const
{
    return *Data::crea(anno, mese, Data::giorniNelMese(anno, mese));
}

Mese Mese::precedente() const
{
    return mese == 1 ? Mese{anno - 1, 12} : Mese{anno, mese - 1};
}

Mese Mese::successivo() const
{
    return mese == 12 ? Mese{anno + 1, 1} : Mese{anno, mese + 1};
}

std::string Mese::nome() const
{
    static constexpr std::array<std::string_view, 12> nomi{
        "gennaio", "febbraio", "marzo", "aprile", "maggio", "giugno",
        "luglio", "agosto", "settembre", "ottobre", "novembre", "dicembre"};
    std::string risultato(nomi[static_cast<std::size_t>(mese - 1)]);
    risultato += ' ';
    risultato += std::to_string(anno);
    return risultato;
}

} // namespace bilancio
