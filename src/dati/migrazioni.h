#pragma once

#include "dominio/orologio.h"

#include <QSqlDatabase>

namespace bilancio {

// Versione dello schema raggiunta dall'ultima migrazione conosciuta.
int versioneSchemaAttesa();

// Legge PRAGMA user_version.
int versioneSchema(const QSqlDatabase &db);

// Applica in ordine le migrazioni mancanti, ciascuna nella propria transazione
// insieme all'aggiornamento di PRAGMA user_version. Restituisce la versione finale.
// Solleva ErroreDati se una migrazione fallisce (quella migrazione viene annullata)
// o se il database è di una versione più recente dell'app.
int applicaMigrazioni(const QSqlDatabase &db, const Orologio &orologio);

} // namespace bilancio
