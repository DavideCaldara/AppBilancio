#pragma once

#include "dominio/repository.h"

#include <string>
#include <vector>

namespace bilancio {

// Una categoria con le informazioni del suo gruppo, pronta da mostrare.
struct VoceCategoria
{
    Categoria categoria;
    std::string nomeGruppo;
    std::string colore;      // della categoria se impostato, altrimenti del gruppo
    bool gruppoArchiviato = false;
};

class ServizioCategorie
{
public:
    explicit ServizioCategorie(Archivio &archivio) : m_archivio(archivio) {}

    // Le categorie (non i gruppi), nell'ordine dei gruppi.
    std::vector<VoceCategoria> elenco(bool includiArchiviate);

private:
    Archivio &m_archivio;
};

} // namespace bilancio
