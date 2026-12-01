#pragma once

#include "dominio/orologio.h"
#include "dominio/repository.h"

#include <string>

namespace bilancio {

// Riempie un database senza movimenti con sei mesi di movimenti INVENTATI
// (fino a oggi), per provare l'interfaccia prima dell'import del foglio (M2).
// I dati sono sempre gli stessi a parità di data odierna.
class ServizioDatiEsempio
{
public:
    ServizioDatiEsempio(Archivio &archivio, const Orologio &orologio)
        : m_archivio(archivio), m_orologio(orologio) {}

    // Vero se il database non ha movimenti e quindi si possono generare.
    bool disponibile();

    struct Esito
    {
        int movimenti = 0;
        std::string errore; // vuoto se tutto è andato bene
    };

    // Genera i movimenti in un'unica transazione. Non fa nulla se il
    // database contiene già movimenti.
    Esito genera();

private:
    Archivio &m_archivio;
    const Orologio &m_orologio;
};

} // namespace bilancio
