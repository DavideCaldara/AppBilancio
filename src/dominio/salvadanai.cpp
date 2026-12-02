#include "dominio/salvadanai.h"

#include <algorithm>

namespace bilancio {

namespace {

int indiceMese(const Data &data)
{
    return data.anno() * 12 + data.mese() - 1;
}

} // namespace

SituazioneSalvadanaio situazioneSalvadanaio(const Salvadanaio &salvadanaio,
                                            std::span<const QuotaSalvadanaio> quote, Data oggi)
{
    SituazioneSalvadanaio s;
    s.salvadanaio = salvadanaio;
    bool quotaNelMese = false;
    for (const QuotaSalvadanaio &quota : quote) {
        if (quota.salvadanaioId != salvadanaio.id)
            continue;
        s.accantonato += quota.importo;
        ++s.quote;
        if (indiceMese(quota.data) == indiceMese(oggi))
            quotaNelMese = true;
    }

    if (!salvadanaio.obiettivo || !salvadanaio.obiettivo->positivo())
        return s;
    const Denaro obiettivo = *salvadanaio.obiettivo;
    const Denaro mancante = obiettivo - s.accantonato;
    s.mancante = mancante.positivo() ? mancante : Denaro{};
    const std::int64_t permille = s.accantonato.centesimi() * 1000 / obiettivo.centesimi();
    s.permille = static_cast<int>(std::clamp<std::int64_t>(permille, 0, 1000));

    if (!salvadanaio.dataObiettivo || !s.mancante->positivo() || salvadanaio.concluso())
        return s;
    const int distanza = indiceMese(*salvadanaio.dataObiettivo) - indiceMese(oggi);
    // Il mese in corso conta finché non ha la sua quota; nel mese della
    // scadenza resta comunque un mese per completare.
    s.mesiRimanenti = distanza < 0 ? 0 : std::max(distanza + (quotaNelMese ? 0 : 1), 1);
    if (*s.mesiRimanenti > 0) {
        const std::int64_t centesimi = s.mancante->centesimi();
        s.quotaSuggerita = Denaro::daCentesimi((centesimi + *s.mesiRimanenti - 1) / *s.mesiRimanenti);
    }
    return s;
}

Denaro totaleAccantonato(std::span<const SituazioneSalvadanaio> situazioni)
{
    Denaro totale;
    for (const SituazioneSalvadanaio &s : situazioni)
        if (!s.salvadanaio.concluso())
            totale += s.accantonato;
    return totale;
}

std::vector<std::string> verificaSalvadanaio(const Salvadanaio &salvadanaio)
{
    std::vector<std::string> errori;
    if (salvadanaio.nome.empty())
        errori.emplace_back("Dai un nome al salvadanaio.");
    if (salvadanaio.obiettivo && !salvadanaio.obiettivo->positivo())
        errori.emplace_back("L'obiettivo deve essere maggiore di zero, oppure lascialo vuoto.");
    return errori;
}

std::vector<std::string> verificaQuota(const QuotaSalvadanaio &quota, Data oggi)
{
    std::vector<std::string> errori;
    if (!quota.importo.positivo())
        errori.emplace_back("L'importo della quota deve essere maggiore di zero.");
    if (quota.data > oggi)
        errori.emplace_back("La data della quota non può essere nel futuro.");
    return errori;
}

} // namespace bilancio
