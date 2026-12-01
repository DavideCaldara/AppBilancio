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
    int utilizzi = 0;        // solo per perUso()
};

class ServizioCategorie
{
public:
    explicit ServizioCategorie(Archivio &archivio) : m_archivio(archivio) {}

    // Le categorie (non i gruppi), nell'ordine dei gruppi.
    std::vector<VoceCategoria> elenco(bool includiArchiviate);

    // Categorie attive della natura indicata, dalle più usate dai movimenti con
    // data >= da; a parità di utilizzi nell'ordine dei gruppi.
    std::vector<VoceCategoria> perUso(Natura natura, Data da);

private:
    Archivio &m_archivio;
};

} // namespace bilancio
