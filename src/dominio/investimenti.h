#pragma once

#include "dominio/entita.h"

#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace bilancio {

// Regole degli investimenti (sezione 6).
//
// Uno strumento «sta» nel conto investimenti (custodia conto_investimenti) oppure
// fuori da ogni conto (custodia esterno, per esempio una polizza). Un
// trasferimento con quello strumento è un versamento se arriva dove sta lo
// strumento, un prelievo se parte da lì: per uno strumento esterno il «dove» è
// il conto vuoto (conto di destinazione o di origine NULL).

std::string_view testo(TipoStrumento valore);
std::string_view testo(Custodia valore);
std::optional<TipoStrumento> tipoStrumentoDaTesto(std::string_view testo);
std::optional<Custodia> custodiaDaTesto(std::string_view testo);
// «Fondo», «Polizza»…
std::string nomeTipoStrumento(TipoStrumento valore);

enum class Direzione { Nessuna, VersoLoStrumento, DalloStrumento };

// Conti di un trasferimento tra conto corrente e uno strumento (o il conto
// investimenti se non c'è strumento): versamento = dal conto corrente verso lo
// strumento, prelievo = il contrario. Per uno strumento esterno il lato dello
// strumento è vuoto.
struct ContiTrasferimento
{
    std::optional<Id> origine;
    std::optional<Id> destinazione;
};

ContiTrasferimento contiTrasferimento(bool versamento, Id contoCorrente, Id contoInvestimenti,
                                      std::optional<Custodia> custodiaStrumento);

Direzione direzioneRispetto(const Movimento &movimento, const Strumento &strumento, Id contoInvestimenti);

// Versato = versato iniziale + trasferimenti verso lo strumento − trasferimenti dallo strumento.
Denaro versatoStrumento(const Strumento &strumento, std::span<const Movimento> movimenti, Id contoInvestimenti);

// Ultima valutazione dello strumento con data fino a finoA compresa.
std::optional<Valutazione> ultimaValutazione(std::span<const Valutazione> valutazioni, Id strumentoId, Data finoA);

struct SituazioneStrumento
{
    Strumento strumento;
    Denaro versato;
    std::optional<Valutazione> ultima;  // vuota se lo strumento non ha valutazioni
    Denaro valore;                      // ultimo valore di mercato (0 senza valutazioni)
    Denaro rendimento;                  // valore − versato
    // Rendimento % in centesimi di punto (1234 = 12,34 %), vuoto se il versato non è positivo.
    std::optional<std::int64_t> rendimentoCentesimiDiPunto;
};

SituazioneStrumento situazioneStrumento(const Strumento &strumento, std::span<const Movimento> movimenti,
                                        std::span<const Valutazione> valutazioni, Id contoInvestimenti, Data finoA);

// Rendimento % = rendimento / versato, in centesimi di punto arrotondati.
std::optional<std::int64_t> rendimentoPercentuale(Denaro rendimento, Denaro versato);

struct Patrimonio
{
    Denaro liquidita;          // saldo del conto corrente principale
    Denaro contoInvestimenti;  // somma degli ultimi valori degli strumenti nel conto investimenti
    Denaro esterni;            // somma degli ultimi valori degli strumenti esterni
    bool includeEsterni = false;
    Denaro totale;             // liquidità + conto investimenti (+ esterni se inclusi)
};

// Gli strumenti archiviati (chiusi) non entrano nel patrimonio.
Patrimonio calcolaPatrimonio(Denaro liquidita, std::span<const SituazioneStrumento> strumenti, bool includiEsterni);

} // namespace bilancio
