#include "servizi/serviziocategorie.h"

#include <algorithm>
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

std::vector<VoceCategoria> ServizioCategorie::perUso(Natura natura, Data da)
{
    std::map<Id, int> utilizzi;
    for (const UtilizzoCategoria &utilizzo : m_archivio.movimenti().utilizzoCategorie(da))
        utilizzi[utilizzo.categoriaId] = utilizzo.utilizzi;

    std::vector<VoceCategoria> voci;
    for (VoceCategoria &voce : elenco(false)) {
        if (voce.categoria.natura != natura)
            continue;
        const auto trovato = utilizzi.find(voce.categoria.id);
        voce.utilizzi = trovato != utilizzi.end() ? trovato->second : 0;
        voci.push_back(std::move(voce));
    }
    std::stable_sort(voci.begin(), voci.end(), [](const VoceCategoria &a, const VoceCategoria &b) {
        return a.utilizzi > b.utilizzi;
    });
    return voci;
}

} // namespace bilancio
