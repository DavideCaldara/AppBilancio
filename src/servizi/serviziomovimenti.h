#pragma once

#include "dominio/orologio.h"
#include "dominio/repository.h"

#include <string>
#include <string_view>
#include <vector>

namespace bilancio {

// Un movimento con le informazioni necessarie per mostrarlo.
struct VoceMovimento
{
    Movimento movimento;
    std::string nomeCategoria;   // vuoto per i trasferimenti
    std::string nomeGruppo;
    std::string colore;          // della categoria o del gruppo
    std::string nomeContoOrigine;
    std::string nomeContoDestinazione;
};

// Casi d'uso sui movimenti: elenco del mese, registrazione, modifica,
// eliminazione logica (con annullamento) e suggerimenti per l'inserimento.
class ServizioMovimenti
{
public:
    ServizioMovimenti(Archivio &archivio, const Orologio &orologio)
        : m_archivio(archivio), m_orologio(orologio) {}

    Data oggi() const { return m_orologio.oggi(); }

    std::vector<Conto> conti();
    std::optional<Movimento> perId(Id id);

    // Movimenti del mese nell'ordine della sezione 6 (data e id decrescenti).
    std::vector<VoceMovimento> delMese(Mese mese);

    // Verifica i vincoli del dominio e, se il movimento è valido, lo salva
    // assegnandogli id e tracciamento. Restituisce gli errori (vuoto = salvato).
    std::vector<std::string> registra(Movimento &movimento);
    // Come registra(), per un movimento già salvato.
    std::vector<std::string> aggiorna(Movimento &movimento);

    // Cancellazione logica e suo annullamento.
    void elimina(Id id);
    void ripristina(Id id);

    // Descrizioni già usate che contengono testo, per l'autocompletamento.
    std::vector<DescrizioneUsata> suggerimenti(std::string_view testo, int limite = 6);

private:
    std::vector<std::string> verifica(const Movimento &movimento);

    Archivio &m_archivio;
    const Orologio &m_orologio;
};

} // namespace bilancio
