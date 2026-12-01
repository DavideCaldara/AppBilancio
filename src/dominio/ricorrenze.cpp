#include "dominio/ricorrenze.h"

#include <algorithm>
#include <array>

namespace bilancio {

namespace {

constexpr std::array<std::string_view, 7> nomiGiorni{
    "lunedì", "martedì", "mercoledì", "giovedì", "venerdì", "sabato", "domenica"};
constexpr std::array<std::string_view, 12> nomiMesi{
    "gennaio", "febbraio", "marzo", "aprile", "maggio", "giugno",
    "luglio", "agosto", "settembre", "ottobre", "novembre", "dicembre"};

int giornoRiferimento(const RegolaRicorrente &regola)
{
    return regola.giornoDelMese.value_or(regola.dataInizio.giorno());
}

std::optional<Data> dataConGiornoAdattato(std::int64_t anno, std::int64_t mese, int giorno)
{
    if (anno < 1 || anno > 9999)
        return std::nullopt;
    const int a = static_cast<int>(anno);
    const int m = static_cast<int>(mese);
    return Data::crea(a, m, std::min(giorno, Data::giorniNelMese(a, m)));
}

// Primo k da cui conviene cercare la scadenza che cade il giorno da o dopo.
std::int64_t stimaK(const RegolaRicorrente &regola, Data da)
{
    const std::int64_t intervallo = std::max(1, regola.intervallo);
    switch (regola.frequenza) {
    case Frequenza::Giornaliera:
    case Frequenza::Settimanale: {
        const std::int64_t passo = intervallo * (regola.frequenza == Frequenza::Settimanale ? 7 : 1);
        const std::int64_t giorni = da.numeroGiorno() - regola.dataInizio.numeroGiorno();
        return giorni <= 0 ? 0 : giorni / passo;
    }
    case Frequenza::Mensile: {
        const std::int64_t mesi = (std::int64_t(da.anno()) * 12 + da.mese()) - (std::int64_t(regola.dataInizio.anno()) * 12 + regola.dataInizio.mese());
        return mesi <= 0 ? 0 : std::max<std::int64_t>(0, mesi / intervallo - 1);
    }
    case Frequenza::Annuale: {
        const std::int64_t anni = da.anno() - regola.dataInizio.anno();
        return anni <= 0 ? 0 : std::max<std::int64_t>(0, anni / intervallo - 1);
    }
    }
    return 0;
}

} // namespace

std::string_view testo(Frequenza valore)
{
    switch (valore) {
    case Frequenza::Giornaliera: return "giornaliera";
    case Frequenza::Settimanale: return "settimanale";
    case Frequenza::Mensile: return "mensile";
    case Frequenza::Annuale: return "annuale";
    }
    return {};
}

std::string_view testo(ModalitaRicorrenza valore)
{
    return valore == ModalitaRicorrenza::Conferma ? "conferma" : "automatica";
}

std::string_view testo(StatoOccorrenza valore)
{
    switch (valore) {
    case StatoOccorrenza::InAttesa: return "in_attesa";
    case StatoOccorrenza::Registrata: return "registrata";
    case StatoOccorrenza::Saltata: return "saltata";
    }
    return {};
}

std::optional<Frequenza> frequenzaDaTesto(std::string_view valore)
{
    if (valore == "giornaliera") return Frequenza::Giornaliera;
    if (valore == "settimanale") return Frequenza::Settimanale;
    if (valore == "mensile") return Frequenza::Mensile;
    if (valore == "annuale") return Frequenza::Annuale;
    return std::nullopt;
}

std::optional<ModalitaRicorrenza> modalitaDaTesto(std::string_view valore)
{
    if (valore == "automatica") return ModalitaRicorrenza::Automatica;
    if (valore == "conferma") return ModalitaRicorrenza::Conferma;
    return std::nullopt;
}

std::optional<StatoOccorrenza> statoOccorrenzaDaTesto(std::string_view valore)
{
    if (valore == "in_attesa") return StatoOccorrenza::InAttesa;
    if (valore == "registrata") return StatoOccorrenza::Registrata;
    if (valore == "saltata") return StatoOccorrenza::Saltata;
    return std::nullopt;
}

std::optional<Data> scadenzaNumero(const RegolaRicorrente &regola, std::int64_t k)
{
    const std::int64_t intervallo = std::max(1, regola.intervallo);
    const Data &inizio = regola.dataInizio;
    switch (regola.frequenza) {
    case Frequenza::Giornaliera:
        return inizio.piuGiorni(k * intervallo);
    case Frequenza::Settimanale:
        return inizio.piuGiorni(k * intervallo * 7);
    case Frequenza::Mensile: {
        const std::int64_t indiceMese = (inizio.mese() - 1) + k * intervallo;
        return dataConGiornoAdattato(inizio.anno() + indiceMese / 12, indiceMese % 12 + 1, giornoRiferimento(regola));
    }
    case Frequenza::Annuale:
        return dataConGiornoAdattato(inizio.anno() + k * intervallo, inizio.mese(), giornoRiferimento(regola));
    }
    return std::nullopt;
}

std::optional<Data> primaScadenzaDa(const RegolaRicorrente &regola, Data da)
{
    const Data soglia = std::max(da, regola.dataInizio);
    for (std::int64_t k = stimaK(regola, soglia);; ++k) {
        const std::optional<Data> scadenza = scadenzaNumero(regola, k);
        if (!scadenza)
            return std::nullopt;
        if (regola.dataFine && *scadenza > *regola.dataFine)
            return std::nullopt;
        if (*scadenza >= soglia)
            return scadenza;
    }
}

std::vector<Data> scadenzeTra(const RegolaRicorrente &regola, Data da, Data a, std::size_t massimo)
{
    std::vector<Data> scadenze;
    std::optional<Data> prossima = primaScadenzaDa(regola, da);
    while (prossima && *prossima <= a && scadenze.size() < massimo) {
        scadenze.push_back(*prossima);
        prossima = primaScadenzaDa(regola, prossima->piuGiorni(1));
    }
    return scadenze;
}

Movimento movimentoDaRegola(const RegolaRicorrente &regola, Data scadenza)
{
    Movimento m;
    m.data = scadenza;
    m.importo = regola.importo;
    m.tipo = regola.tipo;
    m.contoId = regola.contoId;
    m.contoDestinazioneId = regola.contoDestinazioneId;
    m.categoriaId = regola.categoriaId;
    m.strumentoId = regola.strumentoId;
    m.descrizione = regola.descrizione.empty() ? regola.nome : regola.descrizione;
    m.regolaRicorrenteId = regola.id;
    return m;
}

std::vector<std::string> verificaRegola(const RegolaRicorrente &regola)
{
    std::vector<std::string> errori;
    if (regola.nome.empty())
        errori.emplace_back("Dai un nome alla regola.");
    if (!regola.importo.positivo())
        errori.emplace_back("L'importo deve essere maggiore di zero.");
    if (regola.intervallo < 1 || regola.intervallo > 366)
        errori.emplace_back("L'intervallo deve essere tra 1 e 366.");
    if (regola.giornoDelMese && (*regola.giornoDelMese < 1 || *regola.giornoDelMese > 31))
        errori.emplace_back("Il giorno del mese deve essere tra 1 e 31.");
    if (regola.dataFine && *regola.dataFine < regola.dataInizio)
        errori.emplace_back("La data di fine non può precedere quella di inizio.");
    return errori;
}

std::string descrizioneFrequenza(const RegolaRicorrente &regola)
{
    const int n = std::max(1, regola.intervallo);
    const std::string ogni = n == 1 ? "ogni " : "ogni " + std::to_string(n) + " ";
    switch (regola.frequenza) {
    case Frequenza::Giornaliera:
        return n == 1 ? "ogni giorno" : ogni + "giorni";
    case Frequenza::Settimanale: {
        const std::string giorno(nomiGiorni[static_cast<std::size_t>(regola.dataInizio.giornoSettimana() - 1)]);
        return (n == 1 ? "ogni settimana" : ogni + "settimane") + " di " + giorno;
    }
    case Frequenza::Mensile: {
        const int giorno = giornoRiferimento(regola);
        const std::string quando = giorno >= 29
            ? "il giorno " + std::to_string(giorno) + " (o l'ultimo del mese)"
            : "il giorno " + std::to_string(giorno);
        return (n == 1 ? "ogni mese " : ogni + "mesi ") + quando;
    }
    case Frequenza::Annuale: {
        const std::string mese(nomiMesi[static_cast<std::size_t>(regola.dataInizio.mese() - 1)]);
        return (n == 1 ? "ogni anno" : ogni + "anni") + " il " + std::to_string(giornoRiferimento(regola)) + " " + mese;
    }
    }
    return {};
}

} // namespace bilancio
