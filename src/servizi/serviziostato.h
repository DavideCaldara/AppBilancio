#pragma once

#include "dominio/repository.h"

#include <vector>

namespace bilancio {

struct StatoArchivio
{
    InformazioniArchivio informazioni;
    std::vector<Conto> conti;
    int gruppi = 0;
    int categorie = 0;
    int gruppiArchiviati = 0;
    int categorieArchiviate = 0;
};

// Informazioni generali sul database, per la finestra di verifica.
class ServizioStato
{
public:
    explicit ServizioStato(Archivio &archivio) : m_archivio(archivio) {}

    StatoArchivio stato();

private:
    Archivio &m_archivio;
};

} // namespace bilancio
