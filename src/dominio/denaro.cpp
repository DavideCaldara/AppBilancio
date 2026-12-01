#include "dominio/denaro.h"


namespace bilancio {

namespace {

constexpr std::string_view spazioNonSeparabile = "\xC2\xA0";        // U+00A0
constexpr std::string_view spazioStrettoNonSeparabile = "\xE2\x80\xAF"; // U+202F
constexpr std::string_view simboloEuro = "\xE2\x82\xAC";             // €
constexpr int cifreInteriMassime = 15;

bool cifra(char c) { return c >= '0' && c <= '9'; }

// Toglie spazi (anche non separabili) e simbolo dell'euro, ovunque si trovino.
std::string ripulisci(std::string_view testo)
{
    std::string risultato;
    risultato.reserve(testo.size());
    std::size_t i = 0;
    while (i < testo.size()) {
        const std::string_view resto = testo.substr(i);
        if (resto.starts_with(spazioNonSeparabile)) { i += spazioNonSeparabile.size(); continue; }
        if (resto.starts_with(spazioStrettoNonSeparabile)) { i += spazioStrettoNonSeparabile.size(); continue; }
        if (resto.starts_with(simboloEuro)) { i += simboloEuro.size(); continue; }
        const char c = testo[i];
        if (c != ' ' && c != '\t' && c != '\r' && c != '\n')
            risultato.push_back(c);
        ++i;
    }
    return risultato;
}

// Verifica i gruppi delle migliaia: il primo da 1 a 3 cifre, i successivi da 3.
bool gruppiMigliaiaValidi(std::string_view parteIntera, char separatore)
{
    std::size_t inizio = 0;
    bool primo = true;
    while (true) {
        const std::size_t fine = parteIntera.find(separatore, inizio);
        const std::string_view gruppo = parteIntera.substr(inizio, fine == std::string_view::npos ? std::string_view::npos : fine - inizio);
        if (gruppo.empty())
            return false;
        if (primo ? gruppo.size() > 3 : gruppo.size() != 3)
            return false;
        primo = false;
        if (fine == std::string_view::npos)
            return true;
        inizio = fine + 1;
    }
}

std::string raggruppaMigliaia(std::int64_t valore)
{
    std::string cifre = std::to_string(valore);
    std::string risultato;
    const std::size_t n = cifre.size();
    for (std::size_t i = 0; i < n; ++i) {
        if (i > 0 && (n - i) % 3 == 0)
            risultato.push_back('.');
        risultato.push_back(cifre[i]);
    }
    return risultato;
}

} // namespace

std::optional<Denaro> Denaro::analizza(std::string_view testo)
{
    std::string pulito = ripulisci(testo);
    if (pulito.empty())
        return std::nullopt;

    bool negativo = false;
    if (pulito.front() == '-' || pulito.front() == '+') {
        negativo = pulito.front() == '-';
        pulito.erase(0, 1);
    }
    if (pulito.empty() || !cifra(pulito.front()) || !cifra(pulito.back()))
        return std::nullopt;

    int punti = 0;
    int virgole = 0;
    for (char c : pulito) {
        if (c == '.') ++punti;
        else if (c == ',') ++virgole;
        else if (!cifra(c)) return std::nullopt;
    }

    char separatoreDecimale = 0;
    char separatoreMigliaia = 0;
    if (punti > 0 && virgole > 0) {
        separatoreDecimale = pulito[pulito.find_last_of(".,")];
        separatoreMigliaia = separatoreDecimale == ',' ? '.' : ',';
        if ((separatoreDecimale == ',' ? virgole : punti) != 1)
            return std::nullopt;
    } else if (punti + virgole == 1) {
        const char separatore = punti == 1 ? '.' : ',';
        const std::size_t cifreDopo = pulito.size() - pulito.find(separatore) - 1;
        if (cifreDopo == 1 || cifreDopo == 2)
            separatoreDecimale = separatore;
        else if (cifreDopo == 3)
            separatoreMigliaia = separatore;
        else
            return std::nullopt;
    } else if (punti + virgole > 1) {
        separatoreMigliaia = punti > 0 ? '.' : ',';
    }

    std::string_view parteIntera = pulito;
    std::string_view parteDecimale;
    if (separatoreDecimale != 0) {
        const std::size_t posizione = pulito.rfind(separatoreDecimale);
        parteIntera = std::string_view(pulito).substr(0, posizione);
        parteDecimale = std::string_view(pulito).substr(posizione + 1);
        if (parteDecimale.empty() || parteDecimale.size() > 2)
            return std::nullopt;
    }
    if (parteIntera.empty())
        return std::nullopt;
    if (separatoreMigliaia != 0 && !gruppiMigliaiaValidi(parteIntera, separatoreMigliaia))
        return std::nullopt;

    std::int64_t interi = 0;
    int cifreLette = 0;
    for (char c : parteIntera) {
        if (c == separatoreMigliaia)
            continue;
        if (++cifreLette > cifreInteriMassime)
            return std::nullopt;
        interi = interi * 10 + (c - '0');
    }
    std::int64_t centesimi = 0;
    if (!parteDecimale.empty()) {
        centesimi = (parteDecimale[0] - '0') * 10;
        if (parteDecimale.size() == 2)
            centesimi += parteDecimale[1] - '0';
    }

    const std::int64_t totale = interi * 100 + centesimi;
    return Denaro(negativo ? -totale : totale);
}

std::string Denaro::formattaSenzaSimbolo() const
{
    const std::int64_t assoluto = m_centesimi < 0 ? -m_centesimi : m_centesimi;
    const std::int64_t centesimi = assoluto % 100;
    std::string risultato = m_centesimi < 0 ? "-" : "";
    risultato += raggruppaMigliaia(assoluto / 100);
    risultato += ',';
    risultato += static_cast<char>('0' + centesimi / 10);
    risultato += static_cast<char>('0' + centesimi % 10);
    return risultato;
}

std::string Denaro::formatta() const
{
    std::string risultato = formattaSenzaSimbolo();
    risultato += spazioNonSeparabile;
    risultato += simboloEuro;
    return risultato;
}

} // namespace bilancio
