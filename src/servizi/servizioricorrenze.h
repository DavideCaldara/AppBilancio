#pragma once

#include "dominio/orologio.h"
#include "dominio/repository.h"

#include <string>
#include <vector>

namespace bilancio {

// Esito di una generazione delle occorrenze (all'avvio o al ritorno in primo piano).
struct EsitoGenerazione
{
    int registrati = 0;    // movimenti creati dalle regole automatiche
    int daConfermare = 0;  // nuove occorrenze in attesa
    std::vector<std::string> errori;
};

// Una regola pronta da mostrare.
struct VoceRegola
{
    RegolaRicorrente regola;
    std::string frequenza;          // «ogni mese il giorno 31…»
    std::string nomeCategoria;      // o la direzione del trasferimento
    std::string colore;
    std::string icona;              // della categoria; vuota = iniziale del nome
    std::optional<Data> prossima;   // vuota se la regola è terminata
};

// Un'occorrenza da confermare con la sua regola.
struct VoceOccorrenza
{
    OccorrenzaRicorrente occorrenza;
    RegolaRicorrente regola;
};

struct AnteprimaRegola
{
    std::vector<Data> prossime;  // prossime scadenze future (al massimo 3)
    int arretrati = 0;           // scadenze già passate che verranno create subito
    std::string frequenza;
};

// Spese ricorrenti (sezione 10).
class ServizioRicorrenze
{
public:
    ServizioRicorrenze(Archivio &archivio, const Orologio &orologio)
        : m_archivio(archivio), m_orologio(orologio) {}

    Data oggi() const { return m_orologio.oggi(); }

    // Genera tutte le occorrenze con scadenza fino a oggi, recuperando gli
    // arretrati. Idempotente: un'occorrenza già esistente (regola + scadenza)
    // non viene mai ricreata, anche se la regola non era stata aggiornata.
    EsitoGenerazione genera();

    std::vector<VoceRegola> regole();
    std::optional<RegolaRicorrente> perId(Id id);
    std::vector<VoceOccorrenza> daConfermare();

    // Cosa succederà salvando la regola: prossime scadenze e arretrati.
    AnteprimaRegola anteprima(const RegolaRicorrente &regola);

    // Salva una regola nuova o modificata e calcola la prossima scadenza.
    // Una regola nuova parte dalla data di inizio (gli arretrati si generano
    // subito); una modificata vale dalle scadenze future.
    std::vector<std::string> salva(RegolaRicorrente &regola);
    // Cancellazione logica; le sue occorrenze in attesa vengono saltate.
    void elimina(Id id);

    // Registra il movimento di un'occorrenza in attesa.
    std::vector<std::string> conferma(Id idOccorrenza);
    void salta(Id idOccorrenza);

private:
    Archivio &m_archivio;
    const Orologio &m_orologio;
};

} // namespace bilancio
