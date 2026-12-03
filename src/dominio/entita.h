#pragma once

#include "dominio/data.h"
#include "dominio/denaro.h"

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace bilancio {

// Identificativo di riga nel database; 0 = record non ancora salvato.
using Id = std::int64_t;

// Campi comuni a ogni record, per la sincronizzazione futura (sezione 13).
// Gli istanti sono ISO 8601 in UTC; eliminatoIl valorizzato = cancellazione logica.
struct Tracciamento
{
    std::string uuid;
    std::string creatoIl;
    std::string aggiornatoIl;
    std::optional<std::string> eliminatoIl;

    bool eliminato() const { return eliminatoIl.has_value(); }
};

// --- Enumerazioni, con il testo usato nel database -------------------------

enum class TipoConto { Corrente, Investimenti };
enum class Natura { Uscita, Entrata };
enum class TipoMovimento { Entrata, Uscita, Trasferimento };
enum class TipoStrumento { Fondo, Certificato, Polizza, Previdenza, Altro };
enum class Custodia { ContoInvestimenti, Esterno };
enum class Frequenza { Giornaliera, Settimanale, Mensile, Annuale };
enum class ModalitaRicorrenza { Automatica, Conferma };
enum class StatoOccorrenza { InAttesa, Registrata, Saltata };

std::string_view testo(TipoConto valore);
std::string_view testo(Natura valore);
std::string_view testo(TipoMovimento valore);

std::optional<TipoConto> tipoContoDaTesto(std::string_view testo);
std::optional<Natura> naturaDaTesto(std::string_view testo);
std::optional<TipoMovimento> tipoMovimentoDaTesto(std::string_view testo);

// --- Entità ------------------------------------------------------------------

struct Conto
{
    Id id = 0;
    Tracciamento traccia;
    std::string nome;
    TipoConto tipo = TipoConto::Corrente;
    std::string valuta = "EUR";
    Denaro saldoApertura;
    std::optional<Data> dataApertura;
    bool principale = false;
    bool archiviato = false;
};

// Due livelli: un gruppo ha padreId vuoto, una categoria ha il gruppo come padre.
struct Categoria
{
    Id id = 0;
    Tracciamento traccia;
    std::optional<Id> padreId;
    std::string nome;
    std::optional<std::string> colore; // «#rrggbb»; per le categorie vale quello del gruppo se vuoto
    std::optional<std::string> icona;  // nome di un'icona (solo categorie); vuota = iniziale del nome
    Natura natura = Natura::Uscita;
    int ordine = 0;
    bool archiviata = false;

    bool gruppo() const { return !padreId.has_value(); }
};

struct Movimento
{
    Id id = 0;
    Tracciamento traccia;
    Data data;
    Denaro importo;                         // sempre positivo
    TipoMovimento tipo = TipoMovimento::Uscita;
    std::optional<Id> contoId;              // conto di origine
    std::optional<Id> contoDestinazioneId;  // solo trasferimenti
    std::optional<Id> categoriaId;          // obbligatoria per entrata e uscita
    std::optional<Id> strumentoId;          // strumento coinvolto in un trasferimento
    std::string descrizione;
    std::optional<std::string> nota;
    std::optional<Id> rimborsaMovimentoId;  // entrata che rimborsa una spesa
    bool esclusaDalleStatistiche = false;
    std::optional<Id> regolaRicorrenteId;
};

struct Strumento
{
    Id id = 0;
    Tracciamento traccia;
    std::string nome;
    TipoStrumento tipo = TipoStrumento::Fondo;
    Custodia custodia = Custodia::ContoInvestimenti;
    std::optional<std::string> identificativo;
    Denaro versatoIniziale;
    std::optional<Data> dataApertura;
    bool archiviato = false;
    bool esclusoDalPatrimonio = false;
};

struct Valutazione
{
    Id id = 0;
    Tracciamento traccia;
    Id strumentoId = 0;
    Data data;
    Denaro valore;
};

struct RegolaRicorrente
{
    Id id = 0;
    Tracciamento traccia;
    std::string nome;
    TipoMovimento tipo = TipoMovimento::Uscita;
    Denaro importo;
    std::optional<Id> contoId;
    std::optional<Id> contoDestinazioneId;
    std::optional<Id> categoriaId;
    std::optional<Id> strumentoId;
    std::string descrizione;
    Frequenza frequenza = Frequenza::Mensile;
    int intervallo = 1;
    std::optional<int> giornoDelMese;
    std::optional<int> giornoSettimana;
    Data dataInizio;
    std::optional<Data> dataFine;
    Data prossimaScadenza;
    ModalitaRicorrenza modalita = ModalitaRicorrenza::Automatica;
    bool attiva = true;
};

struct OccorrenzaRicorrente
{
    Id id = 0;
    Tracciamento traccia;
    Id regolaId = 0;
    Data scadenza;
    StatoOccorrenza stato = StatoOccorrenza::InAttesa;
    std::optional<Id> movimentoId;
};

struct Riconciliazione
{
    Id id = 0;
    Tracciamento traccia;
    Id contoId = 0;
    Data data;
    Denaro saldoReale;
    std::optional<std::string> nota;
};

// Salvadanaio (sezione 8): soldi del conto messi da parte per uno scopo. Le
// quote non sono movimenti: non cambiano saldi né statistiche.
struct Salvadanaio
{
    Id id = 0;
    Tracciamento traccia;
    std::string nome;
    std::optional<Denaro> obiettivo;           // somma da raggiungere, facoltativa
    std::optional<Data> dataObiettivo;         // entro quando, facoltativa
    std::optional<std::string> icona;          // come le categorie
    std::optional<std::string> colore;         // «#rrggbb»
    std::optional<Data> conclusoIl;            // valorizzata quando lo scopo è raggiunto
    std::optional<Id> movimentoId;             // l'acquisto collegato alla conclusione

    bool concluso() const { return conclusoIl.has_value(); }
};

struct QuotaSalvadanaio
{
    Id id = 0;
    Tracciamento traccia;
    Id salvadanaioId = 0;
    Data data;
    Denaro importo;                            // sempre positivo
    std::optional<std::string> chi;            // chi l'ha messa (testo libero)
    std::optional<std::string> nota;
};

struct Rifornimento
{
    Id id = 0;
    Tracciamento traccia;
    Data data;
    std::int64_t kmTotali = 0;
    Denaro importo;
    std::optional<double> litri; // quantità fisica, non un importo
    std::optional<Id> movimentoId;
    std::optional<std::string> nota;
};

// Km letti sul contachilometri senza un rifornimento (registro benzina).
struct LetturaKm
{
    Id id = 0;
    Tracciamento traccia;
    Data data;
    std::int64_t km = 0;
};

} // namespace bilancio
