#pragma once

#include "dominio/repository.h"

#include <optional>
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
    int ordineGruppo = 0;
    int utilizzi = 0;        // solo per perUso()
};

// Gestione delle categorie (sezione 7): un gruppo con le sue categorie,
// archiviate comprese, e se ciascuna è in uso (allora si archivia, non si elimina).
struct CategoriaGestita
{
    Categoria categoria;
    bool inUso = false;
};

struct GruppoGestito
{
    Categoria gruppo;
    std::vector<CategoriaGestita> categorie;
    bool inUso = false;  // almeno una delle sue categorie è in uso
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

    // La categoria dei rimborsi, anche se rinominata; nessuna se non c'è più.
    std::optional<Id> categoriaRimborsi();

    // --- Gestione (le funzioni restituiscono gli errori; vuoto = fatto) ------

    // Gruppi della natura indicata, nell'ordine, con le categorie.
    std::vector<GruppoGestito> gestione(Natura natura);

    std::vector<std::string> aggiungiGruppo(const std::string &nome, Natura natura, const std::string &colore);
    // icona vuota = nessuna (si vede l'iniziale del nome).
    std::vector<std::string> aggiungiCategoria(Id gruppoId, const std::string &nome, const std::string &icona = {});
    std::vector<std::string> rinomina(Id id, const std::string &nome);
    // Solo per i gruppi: le categorie usano il colore del gruppo.
    std::vector<std::string> impostaColore(Id gruppoId, const std::string &colore);
    // Solo per le categorie; icona vuota la toglie.
    std::vector<std::string> impostaIcona(Id categoriaId, const std::string &icona);
    // Sposta di un posto (verso < 0 su, > 0 giù) tra le voci dello stesso livello.
    std::vector<std::string> sposta(Id id, int verso);
    std::vector<std::string> archivia(Id id, bool archiviata);
    // Elimina (logicamente) una categoria non in uso, o un gruppo con tutte le
    // sue categorie se nessuna è in uso.
    std::vector<std::string> elimina(Id id);

    // Colori proposti per i gruppi, «#rrggbb».
    static const std::vector<std::string> &coloriProposti();
    // Icone che si possono dare a una categoria (i nomi delle icone dell'interfaccia).
    static const std::vector<std::string> &iconeDisponibili();

private:
    // Voci dello stesso livello (gruppi della stessa natura, o categorie dello
    // stesso gruppo), non eliminate, nell'ordine.
    std::vector<Categoria> fratelli(const Categoria &voce);
    std::vector<std::string> verificaNome(const std::string &nome, std::optional<Id> padreId, Natura natura,
                                          Id escluso);

    Archivio &m_archivio;
};

} // namespace bilancio
