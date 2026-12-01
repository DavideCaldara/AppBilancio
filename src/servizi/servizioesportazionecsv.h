#pragma once

#include "dominio/repository.h"

#include <string>

namespace bilancio {

// Esporta i movimenti attivi in un CSV leggibile dai fogli di calcolo italiani.
class ServizioEsportazioneCsv
{
public:
    explicit ServizioEsportazioneCsv(Archivio &archivio) : m_archivio(archivio) {}

    std::string genera() const;

private:
    Archivio &m_archivio;
};

} // namespace bilancio
