#pragma once

#include "dominio/orologio.h"
#include "dominio/repository.h"
#include "dominio/salvadanai.h"

#include <optional>
#include <string>
#include <vector>

namespace bilancio {

struct ElencoSalvadanai
{
    std::vector<SituazioneSalvadanaio> aperti;    // in ordine di nome
    std::vector<SituazioneSalvadanaio> conclusi;  // dal più recente
    Denaro accantonato;                           // nei salvadanai aperti
};

// Salvadanai (sezione 8): soldi del conto messi da parte per uno scopo, con
// le loro quote. Non toccano movimenti, saldi o statistiche.
class ServizioSalvadanai
{
public:
    ServizioSalvadanai(Archivio &archivio, const Orologio &orologio)
        : m_archivio(archivio), m_orologio(orologio) {}

    Data oggi() const { return m_orologio.oggi(); }

    ElencoSalvadanai elenco();
    std::optional<SituazioneSalvadanaio> situazione(Id id);
    // Quote del salvadanaio, dalla più recente.
    std::vector<QuotaSalvadanaio> quote(Id salvadanaioId);
    // Valori già usati per «chi l'ha messa», dal più frequente.
    std::vector<std::string> nomiUsati();
    // L'acquisto collegato, se esiste ancora.
    std::optional<Movimento> movimento(Id id);

    std::vector<std::string> salva(Salvadanaio &salvadanaio);
    void elimina(Id id);
    std::vector<std::string> salvaQuota(QuotaSalvadanaio &quota);
    void eliminaQuota(Id id);
    // Conclude il salvadanaio a oggi, collegando eventualmente l'uscita dell'acquisto.
    std::vector<std::string> concludi(Id id, std::optional<Id> movimentoId);
    void riapri(Id id);

private:
    Archivio &m_archivio;
    const Orologio &m_orologio;
};

} // namespace bilancio
