#pragma once

#include "dominio/repository.h"

#include <string>

namespace bilancio {

// Operazioni di backup esposte alla UI senza dipendenza dal motore SQLite.
class ServizioBackup
{
public:
    explicit ServizioBackup(Archivio &archivio) : m_archivio(archivio) {}

    void creaBackup(const std::string &percorsoDestinazione);
    void ripristinaBackup(const std::string &percorsoBackup);
    // Azzeramento completo, applicato al successivo avvio dell'app.
    void preparaAzzeramento();

private:
    Archivio &m_archivio;
};

} // namespace bilancio
