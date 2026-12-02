#include "servizi/serviziobackup.h"

namespace bilancio {

void ServizioBackup::creaBackup(const std::string &percorsoDestinazione)
{
    m_archivio.creaSnapshot(percorsoDestinazione);
}

void ServizioBackup::ripristinaBackup(const std::string &percorsoBackup)
{
    m_archivio.preparaRipristino(percorsoBackup);
}

void ServizioBackup::preparaAzzeramento()
{
    m_archivio.preparaAzzeramento();
}

} // namespace bilancio
