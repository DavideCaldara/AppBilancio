#pragma once

#include "dominio/data.h"

#include <QString>

#include <optional>

namespace bilancio::importazione {

struct OpzioniImportazione
{
    QString fileFoglio;      // workbook XLSX, letto in sola lettura
    QString fileCategorie;   // mappatura-categorie.csv
    QString fileStrumenti;   // mappatura-strumenti.csv
    QString fileDatabase;    // database da creare (non deve esistere)
    QString fileReport;      // report Markdown
    // Data della situazione del foglio Investimenti (valutazioni) e da cui
    // partono le ricorrenze; vuota = ultimo giorno dell'ultimo mese con movimenti.
    std::optional<Data> dataSituazione;
};

struct EsitoImportazione
{
    bool database = false;   // il database è stato creato
    bool saldiCoincidono = false;
    int movimenti = 0;
    int daRivedere = 0;
    int anomalie = 0;
};

// Import una tantum del foglio (sezione 9): crea un database nuovo con conti,
// movimenti, strumenti, valutazioni, ricorrenze e rifornimenti, ricalcola i
// saldi con le regole dell'app e scrive un report con anomalie, righe da
// rivedere e confronto dei saldi. Solleva std::runtime_error per errori che
// impediscono l'import (file mancanti, regole non valide…).
EsitoImportazione importa(const OpzioniImportazione &opzioni);

} // namespace bilancio::importazione
