#pragma once

#include "dominio/data.h"
#include "dominio/entita.h"

#include <functional>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace bilancio {

// Interfacce dei repository: il dominio e i servizi conoscono solo queste,
// l'implementazione SQLite sta in src/dati.
//
// Regole comuni:
// - inserisci() assegna id, uuid, creatoIl e aggiornatoIl al record passato;
// - aggiorna() rinnova aggiornatoIl;
// - le letture escludono i record eliminati logicamente;
// - un errore del database solleva ErroreDati.

class ErroreDati : public std::runtime_error
{
public:
    using std::runtime_error::runtime_error;
};

class RepositorioConti
{
public:
    virtual ~RepositorioConti() = default;

    virtual std::vector<Conto> tutti() = 0;
    virtual std::optional<Conto> perId(Id id) = 0;
    virtual std::optional<Conto> principale() = 0;
    virtual void inserisci(Conto &conto) = 0;
    virtual void aggiorna(Conto &conto) = 0;
};

// Categorie con un ruolo nell'app, ricordate in meta_app: restano riconosciute
// anche se vengono rinominate.
enum class CategoriaSpeciale { Rimborsi, Carburante };

class RepositorioCategorie
{
public:
    virtual ~RepositorioCategorie() = default;

    // Gruppi e categorie, ordinati per gruppo e poi per ordine.
    virtual std::vector<Categoria> tutte(bool includiArchiviate) = 0;
    virtual std::optional<Categoria> perId(Id id) = 0;
    virtual void inserisci(Categoria &categoria) = 0;
    virtual void aggiorna(Categoria &categoria) = 0;
    // Cancellazione logica.
    virtual void elimina(Id id) = 0;
    // Vero se la categoria è usata da un movimento (anche eliminato, che si può
    // ripristinare) o da una regola ricorrente non eliminata.
    virtual bool inUso(Id id) = 0;
    // Categoria con il ruolo indicato; nessuna se non è registrata o è stata eliminata.
    virtual std::optional<Id> speciale(CategoriaSpeciale ruolo) = 0;
};

// Descrizione già usata nei movimenti, per l'autocompletamento.
struct DescrizioneUsata
{
    std::string descrizione;           // come scritta nell'ultimo movimento
    TipoMovimento tipo = TipoMovimento::Uscita;
    std::optional<Id> categoriaId;     // dell'ultimo movimento con questa descrizione
    Denaro ultimoImporto;              // importo abituale: quello dell'ultimo movimento
    int utilizzi = 0;
};

struct UtilizzoCategoria
{
    Id categoriaId = 0;
    int utilizzi = 0;
};

class RepositorioMovimenti
{
public:
    virtual ~RepositorioMovimenti() = default;

    virtual int conteggio() = 0;
    virtual std::optional<Movimento> perId(Id id) = 0;
    // Come perId() per più movimenti, con una sola lettura; quelli che non esistono mancano.
    virtual std::vector<Movimento> perIds(std::span<const Id> ids) = 0;
    // Movimenti con data compresa tra da e a (inclusi), ordinati per data
    // decrescente e poi per id decrescente (sezione 6).
    virtual std::vector<Movimento> nelPeriodo(Data da, Data a) = 0;
    // Movimenti con data fino ad a compresa, nello stesso ordine.
    virtual std::vector<Movimento> finoA(Data a) = 0;
    // I soli trasferimenti con data fino ad a compresa, nello stesso ordine.
    virtual std::vector<Movimento> trasferimentiFinoA(Data a) = 0;
    // Somma degli effetti sul conto dei movimenti con data fino ad a compresa:
    // come effettoSulConto(), ma calcolata dal database. Con il saldo di
    // apertura dà il saldo del conto.
    virtual Denaro effettoFinoA(Id contoId, Data a) = 0;
    // Entrate che rimborsano uno dei movimenti indicati, di qualunque data.
    virtual std::vector<Movimento> rimborsiDi(std::span<const Id> idSpese) = 0;
    virtual void inserisci(Movimento &movimento) = 0;
    virtual void aggiorna(Movimento &movimento) = 0;
    // Cancellazione logica: valorizza eliminatoIl.
    virtual void elimina(Id id) = 0;
    // Annulla una cancellazione logica.
    virtual void ripristina(Id id) = 0;

    // Descrizioni che contengono testo (senza distinzione tra maiuscole e
    // minuscole), prima quelle che iniziano con testo, poi le più usate.
    virtual std::vector<DescrizioneUsata> descrizioniUsate(std::string_view testo, int limite) = 0;
    // Quante volte è stata usata ogni categoria dai movimenti con data >= da.
    virtual std::vector<UtilizzoCategoria> utilizzoCategorie(Data da) = 0;
};

class RepositorioRiconciliazioni
{
public:
    virtual ~RepositorioRiconciliazioni() = default;

    // Riconciliazioni del conto, dalla più recente (data e id decrescenti).
    virtual std::vector<Riconciliazione> delConto(Id contoId) = 0;
    virtual void inserisci(Riconciliazione &riconciliazione) = 0;
    // Cancellazione logica.
    virtual void elimina(Id id) = 0;
};

class RepositorioRegole
{
public:
    virtual ~RepositorioRegole() = default;

    // Regole non eliminate, in ordine di prossima scadenza.
    virtual std::vector<RegolaRicorrente> tutte() = 0;
    virtual std::optional<RegolaRicorrente> perId(Id id) = 0;
    virtual void inserisci(RegolaRicorrente &regola) = 0;
    virtual void aggiorna(RegolaRicorrente &regola) = 0;
    // Cancellazione logica.
    virtual void elimina(Id id) = 0;
};

class RepositorioOccorrenze
{
public:
    virtual ~RepositorioOccorrenze() = default;

    // Vero se esiste già un'occorrenza per la regola e la scadenza, in
    // qualunque stato: è la garanzia di idempotenza della generazione.
    virtual bool esiste(Id regolaId, Data scadenza) = 0;
    virtual std::optional<OccorrenzaRicorrente> perId(Id id) = 0;
    // Occorrenze in attesa di conferma, dalla scadenza più vecchia.
    virtual std::vector<OccorrenzaRicorrente> inAttesa() = 0;
    virtual void inserisci(OccorrenzaRicorrente &occorrenza) = 0;
    virtual void aggiornaStato(Id id, StatoOccorrenza stato, std::optional<Id> movimentoId) = 0;
};

class RepositorioStrumenti
{
public:
    virtual ~RepositorioStrumenti() = default;

    // Strumenti non eliminati, in ordine di nome; gli archiviati solo se richiesti.
    virtual std::vector<Strumento> tutti(bool includiArchiviati) = 0;
    virtual std::optional<Strumento> perId(Id id) = 0;
    virtual void inserisci(Strumento &strumento) = 0;
    virtual void aggiorna(Strumento &strumento) = 0;
};

class RepositorioValutazioni
{
public:
    virtual ~RepositorioValutazioni() = default;

    // Tutte le valutazioni non eliminate.
    virtual std::vector<Valutazione> tutte() = 0;
    // Valutazioni di uno strumento, dalla più recente.
    virtual std::vector<Valutazione> delloStrumento(Id strumentoId) = 0;
    // Inserisce, o aggiorna se esiste già una valutazione dello strumento in
    // quella data (vincolo UNIQUE(strumento_id, data)).
    virtual void salva(Valutazione &valutazione) = 0;
    // Cancellazione logica.
    virtual void elimina(Id id) = 0;
};

class RepositorioRifornimenti
{
public:
    virtual ~RepositorioRifornimenti() = default;

    // Rifornimenti non eliminati, dal più vecchio (data e id crescenti).
    virtual std::vector<Rifornimento> tutti() = 0;
    virtual void inserisci(Rifornimento &rifornimento) = 0;
    virtual void aggiorna(Rifornimento &rifornimento) = 0;
    // Cancellazione logica e suo annullamento.
    virtual void elimina(Id id) = 0;
    virtual void ripristina(Id id) = 0;

    // Letture del contachilometri non eliminate, dalla più vecchia (data e id crescenti).
    virtual std::vector<LetturaKm> letture() = 0;
    virtual void inserisciLettura(LetturaKm &lettura) = 0;
    virtual void aggiornaLettura(LetturaKm &lettura) = 0;
};

class RepositorioSalvadanai
{
public:
    virtual ~RepositorioSalvadanai() = default;

    // Salvadanai non eliminati, in ordine di nome.
    virtual std::vector<Salvadanaio> tutti() = 0;
    virtual std::optional<Salvadanaio> perId(Id id) = 0;
    virtual void inserisci(Salvadanaio &salvadanaio) = 0;
    virtual void aggiorna(Salvadanaio &salvadanaio) = 0;
    // Cancellazione logica del salvadanaio e delle sue quote.
    virtual void elimina(Id id) = 0;

    // Quote non eliminate di tutti i salvadanai, dalla più recente (data e id decrescenti).
    virtual std::vector<QuotaSalvadanaio> quote() = 0;
    virtual void inserisciQuota(QuotaSalvadanaio &quota) = 0;
    virtual void aggiornaQuota(QuotaSalvadanaio &quota) = 0;
    // Cancellazione logica.
    virtual void eliminaQuota(Id id) = 0;
};

struct InformazioniArchivio
{
    std::string percorso;
    int versioneSchema = 0;
    std::string idDispositivo;
};

// Accesso unitario ai dati: repository e transazioni.
class Archivio
{
public:
    virtual ~Archivio() = default;

    virtual RepositorioConti &conti() = 0;
    virtual RepositorioCategorie &categorie() = 0;
    virtual RepositorioMovimenti &movimenti() = 0;
    virtual RepositorioRiconciliazioni &riconciliazioni() = 0;
    virtual RepositorioRegole &regole() = 0;
    virtual RepositorioOccorrenze &occorrenze() = 0;
    virtual RepositorioStrumenti &strumenti() = 0;
    virtual RepositorioValutazioni &valutazioni() = 0;
    virtual RepositorioRifornimenti &rifornimenti() = 0;
    virtual RepositorioSalvadanai &salvadanai() = 0;

    virtual InformazioniArchivio informazioni() = 0;

    // Crea una copia coerente del database nel percorso indicato.
    virtual void creaSnapshot(const std::string &percorsoDestinazione) = 0;

    // Verifica un backup e lo prepara per il ripristino al successivo avvio.
    virtual void preparaRipristino(const std::string &percorsoBackup) = 0;

    // Prepara l'azzeramento completo: al successivo avvio il database viene
    // cancellato e ricreato vuoto, come in una nuova installazione.
    virtual void preparaAzzeramento() = 0;

    // Esegue operazione in una transazione: commit se termina, rollback se solleva.
    virtual void inTransazione(const std::function<void()> &operazione) = 0;
};

} // namespace bilancio
