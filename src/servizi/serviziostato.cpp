#include "servizi/serviziostato.h"

namespace bilancio {

StatoArchivio ServizioStato::stato()
{
    StatoArchivio stato;
    stato.informazioni = m_archivio.informazioni();
    stato.conti = m_archivio.conti().tutti();
    for (const Categoria &categoria : m_archivio.categorie().tutte(true)) {
        int &totale = categoria.gruppo() ? stato.gruppi : stato.categorie;
        int &archiviati = categoria.gruppo() ? stato.gruppiArchiviati : stato.categorieArchiviate;
        ++totale;
        if (categoria.archiviata)
            ++archiviati;
    }
    return stato;
}

} // namespace bilancio
