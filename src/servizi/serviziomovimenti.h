#pragma once

#include "dominio/orologio.h"
#include "dominio/repository.h"

#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace bilancio {

// Un movimento con le informazioni necessarie per mostrarlo.
struct VoceMovimento
{
    Movimento movimento;
    std::string nomeCategoria;   // vuoto per i trasferimenti
    std::string nomeGruppo;
    std::string colore;          // della categoria o del gruppo
    std::string icona;           // della categoria; vuota = iniziale del nome
    std::string nomeContoOrigine;
    std::string nomeContoDestinazione;
    Denaro rimborsato;                       // per un'uscita: somma dei rimborsi collegati
    std::string descrizioneSpesaRimborsata;  // per un rimborso: la spesa collegata
};

// Filtri della lista dei movimenti (sezione 8: ricerca e filtro per categoria).
struct FiltroMovimenti
{
    std::string testo;                 // cercato in descrizione, nota e categoria
    std::optional<Id> categoria;       // una categoria o un gruppo (con tutte le sue categorie)
    bool soloTrasferimenti = false;

    bool attivo() const { return !testo.empty() || categoria || soloTrasferimenti; }
};

// Un'uscita che si può collegare a un rimborso, con quanto è già stato rimborsato.
// Ciò che l'eliminazione di un movimento ha cambiato, per poterla annullare.
struct EliminazioneMovimento
{
    Id movimento = 0;
    std::vector<Id> rimborsiScollegati;    // tornati entrate normali
    std::vector<Id> rifornimentiEliminati; // del registro benzina, collegati al movimento
};

struct SpesaRimborsabile
{
    Movimento spesa;
    Denaro rimborsato;
};

// Casi d'uso sui movimenti: elenco del mese, registrazione, modifica,
// eliminazione logica (con annullamento), rimborsi e suggerimenti.
class ServizioMovimenti
{
public:
    ServizioMovimenti(Archivio &archivio, const Orologio &orologio)
        : m_archivio(archivio), m_orologio(orologio) {}

    Data oggi() const { return m_orologio.oggi(); }

    std::vector<Conto> conti();
    // Strumenti di investimento (gli archiviati solo se richiesti).
    std::vector<Strumento> strumenti(bool includiArchiviati);
    std::optional<Movimento> perId(Id id);

    // Movimenti del mese nell'ordine della sezione 6 (data e id decrescenti).
    std::vector<VoceMovimento> delMese(Mese mese, const FiltroMovimenti &filtro = {});
    // Come delMese() ma su un intervallo qualsiasi (per la ricerca in tutti i mesi).
    std::vector<VoceMovimento> nelPeriodo(Data da, Data a, const FiltroMovimenti &filtro = {});

    // Verifica i vincoli del dominio e, se il movimento è valido, lo salva
    // assegnandogli id e tracciamento. Restituisce gli errori (vuoto = salvato).
    std::vector<std::string> registra(Movimento &movimento);
    // Come registra(), per un movimento già salvato.
    std::vector<std::string> aggiorna(Movimento &movimento);
    // Segnalazioni che non impediscono il salvataggio (per esempio rimborsi
    // che superano la spesa).
    std::vector<std::string> avvisi(const Movimento &movimento);

    // Cancellazione logica. I rimborsi collegati alla spesa eliminata vengono
    // scollegati (tornano entrate normali) e il rifornimento collegato viene
    // eliminato: il risultato va passato a ripristina() per annullare tutto.
    EliminazioneMovimento elimina(Id id);
    void ripristina(const EliminazioneMovimento &eliminazione);

    // Uscite degli ultimi mesi che contengono testo, per collegarvi un rimborso.
    std::vector<SpesaRimborsabile> spesePerRimborso(std::string_view testo, int mesi = 6);
    // Somma dei rimborsi collegati alla spesa, escluso eventualmente un movimento.
    Denaro rimborsatoDi(Id spesa, Id escluso = 0);

    // Descrizioni già usate che contengono testo, per l'autocompletamento.
    std::vector<DescrizioneUsata> suggerimenti(std::string_view testo, int limite = 6);

    // Vincoli del dominio e coerenza con conti e categorie, senza salvare.
    std::vector<std::string> verifica(const Movimento &movimento);

private:

    Archivio &m_archivio;
    const Orologio &m_orologio;
};

} // namespace bilancio
