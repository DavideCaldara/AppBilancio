#pragma once

#include "dominio/entita.h"

#include <QHash>
#include <QString>
#include <QStringList>
#include <QVector>

#include <optional>

namespace bilancio::importazione {

// Regole di import modificabili dall'utente (sezione 9 della specifica): stanno
// in due file CSV locali, fuori dal controllo di versione perché contengono
// nomi e parole prese dal foglio reale. Formato comune: separatore «;», righe
// vuote e righe che iniziano con «#» ignorate, prima riga utile = intestazione.

// --- mappatura-categorie.csv ------------------------------------------------
//
//   categoria_foglio;tipo;parole_chiave;destinazione;opzioni
//
// - categoria_foglio: categoria scritta nel foglio, oppure «*» per qualsiasi.
// - tipo: «entrata», «uscita» oppure «*».
// - parole_chiave: elenco separato da virgole; la regola vale se la descrizione
//   ne contiene almeno una (senza distinguere maiuscole e minuscole). Vuoto =
//   qualsiasi descrizione; «(vuota)» = solo righe senza descrizione.
// - destinazione: «Gruppo/Categoria» dell'app, oppure «strumento» per un
//   versamento verso uno strumento (attribuito con mappatura-strumenti.csv).
// - opzioni: elenco separato da virgole: «segnala» mette la riga nella coda di
//   revisione del report, «escludi» la esclude dalle statistiche.
//
// Vale la prima regola che corrisponde, nell'ordine del file.

struct RegolaCategoria
{
    QString categoriaFoglio;            // vuoto = qualsiasi
    std::optional<TipoMovimento> tipo;  // vuoto = qualsiasi
    QStringList paroleChiave;           // in minuscolo
    bool soloDescrizioneVuota = false;
    bool versoStrumento = false;
    QString gruppo;
    QString categoria;
    bool segnala = false;
    bool escludi = false;
    int rigaFile = 0;
};

// --- mappatura-strumenti.csv ------------------------------------------------
//
//   nome;tipo;custodia;patrimonio;riga_foglio;descrizioni;ricorrenza
//
// - nome: nome dello strumento nell'app.
// - tipo: fondo, certificato, polizza, previdenza, altro.
// - custodia: conto_investimenti oppure esterno.
// - patrimonio: «si» o «no» (no = escluso da ogni totale patrimoniale).
// - riga_foglio: riga del foglio Investimenti con versato e valore attuali;
//   vuoto se lo strumento non è nel foglio (niente valutazione).
// - descrizioni: descrizioni dei versamenti attribuiti allo strumento,
//   separate da «|», confrontate per intero senza maiuscole né spazi doppi.
//   Una descrizione elencata in più strumenti indica righe dello stesso piano
//   scritte in modo diverso: nel mese si sommano e si dividono in parti uguali.
// - ricorrenza: «importo@giorno» (es. «150@15») per il versamento mensile
//   automatico che parte dopo la data della situazione; vuoto = nessuna.

struct DefinizioneStrumento
{
    QString nome;
    TipoStrumento tipo = TipoStrumento::Fondo;
    Custodia custodia = Custodia::ContoInvestimenti;
    bool esclusoDalPatrimonio = false;
    std::optional<int> rigaFoglio;
    QStringList descrizioni;            // normalizzate
    std::optional<Denaro> importoRicorrente;
    int giornoRicorrenza = 0;
    int rigaFile = 0;
};

struct Mappatura
{
    QVector<RegolaCategoria> categorie;
    QVector<DefinizioneStrumento> strumenti;

    // Prima regola che corrisponde, o nullptr.
    const RegolaCategoria *regolaPer(const QString &categoriaFoglio, TipoMovimento tipo,
                                     const QString &descrizione) const;
    // Indici degli strumenti che elencano la descrizione (vuoto = nessuno).
    QVector<int> strumentiPer(const QString &descrizione) const;
};

// Minuscolo, senza spazi iniziali e finali né spazi ripetuti.
QString normalizza(const QString &testo);

// Legge i due file; solleva std::runtime_error con file e riga dell'errore.
Mappatura leggiMappatura(const QString &fileCategorie, const QString &fileStrumenti);

} // namespace bilancio::importazione
