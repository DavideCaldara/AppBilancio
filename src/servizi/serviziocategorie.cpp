#include "servizi/serviziocategorie.h"

#include <map>

namespace bilancio {

std::vector<VoceCategoria> ServizioCategorie::elenco(bool includiArchiviate)
{
    const std::vector<Categoria> tutte = m_archivio.categorie().tutte(includiArchiviate);

    std::map<Id, const Categoria *> gruppi;
    for (const Categoria &categoria : tutte)
        if (categoria.gruppo())
            gruppi.emplace(categoria.id, &categoria);

    std::vector<VoceCategoria> voci;
    for (const Categoria &categoria : tutte) {
        if (categoria.gruppo())
            continue;
        const auto gruppo = gruppi.find(*categoria.padreId);
        if (gruppo == gruppi.end())
            continue; // gruppo archiviato ed escluso dall'elenco
        VoceCategoria voce;
        voce.categoria = categoria;
        voce.nomeGruppo = gruppo->second->nome;
        voce.colore = categoria.colore.value_or(gruppo->second->colore.value_or(std::string()));
        voce.gruppoArchiviato = gruppo->second->archiviata;
        voci.push_back(std::move(voce));
    }
    return voci;
}

} // namespace bilancio
