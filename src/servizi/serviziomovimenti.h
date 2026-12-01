#pragma once

#include "dominio/repository.h"

#include <string>
#include <vector>

namespace bilancio {

// Casi d'uso sui movimenti. In M1 solo registrazione ed eliminazione,
// usate dalla prova dei calcoli; il resto arriva con M4.
class ServizioMovimenti
{
public:
    explicit ServizioMovimenti(Archivio &archivio) : m_archivio(archivio) {}

    // Verifica i vincoli del dominio e, se il movimento è valido, lo salva
    // assegnandogli id e tracciamento. Restituisce gli errori (vuoto = salvato).
    std::vector<std::string> registra(Movimento &movimento);

    // Cancellazione logica.
    void elimina(Id id);

private:
    Archivio &m_archivio;
};

} // namespace bilancio
