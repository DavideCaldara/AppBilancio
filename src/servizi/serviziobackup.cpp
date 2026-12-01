#include "servizi/serviziobackup.h"

namespace bilancio {

void ServizioBackup::creaBackup(const std::string &percorsoDestinazione)
{
    m_archivio.creaSnapshot(percorsoDestinazione);
}

} // namespace bilancio
