#pragma once

#include "dominio/investimenti.h"
#include "dominio/orologio.h"
#include "dominio/repository.h"

#include <optional>
#include <string>
#include <vector>

namespace bilancio {

struct SituazioneInvestimenti
{
    std::vector<SituazioneStrumento> strumenti;   // attivi, poi archiviati
    Patrimonio patrimonio;
    // Trasferimenti tra conto corrente e conto investimenti senza strumento:
    // non entrano nel versato di nessuno strumento.
    int trasferimentiSenzaStrumento = 0;
    Denaro importoSenzaStrumento;                 // versamenti − prelievi
};

// Investimenti (sezione 6 e 8): strumenti, valutazioni, versato, rendimento, patrimonio.
class ServizioInvestimenti
{
public:
    ServizioInvestimenti(Archivio &archivio, const Orologio &orologio)
        : m_archivio(archivio), m_orologio(orologio) {}

    Data oggi() const { return m_orologio.oggi(); }

    // Situazione a oggi; la liquidità è il saldo del conto corrente a oggi.
    SituazioneInvestimenti situazione(bool includiEsterni);

    // Situazione a oggi di un solo strumento; vuota se non esiste.
    std::optional<SituazioneStrumento> situazioneDi(Id strumentoId);

    std::vector<Strumento> strumenti(bool includiArchiviati);
    std::optional<Strumento> perId(Id id);
    std::vector<Valutazione> valutazioni(Id strumentoId);

    // Salva uno strumento. Per uno nuovo, valoreIniziale (se c'è) diventa la
    // prima valutazione alla data di apertura, o a oggi.
    std::vector<std::string> salva(Strumento &strumento, std::optional<Denaro> valoreIniziale);
    // Valore di mercato a una data (non futura); sostituisce quello della stessa data.
    std::vector<std::string> aggiornaValore(Id strumentoId, Data data, Denaro valore);
    void eliminaValutazione(Id idValutazione);

private:
    Id contoInvestimenti();

    Archivio &m_archivio;
    const Orologio &m_orologio;
};

} // namespace bilancio
