#pragma once

#include "dominio/entita.h"
#include "dominio/orologio.h"

#include <QSqlDatabase>
#include <QSqlQuery>
#include <QString>
#include <QVariant>

#include <optional>
#include <string>

// Funzioni di supporto per i repository SQLite: preparazione ed esecuzione
// delle query con errori trasformati in ErroreDati, conversioni tra tipi del
// dominio e valori SQL.
namespace bilancio::sql {

QSqlQuery prepara(const QSqlDatabase &db, const QString &testo);
void esegui(QSqlQuery &query);
void eseguiDiretto(const QSqlDatabase &db, const QString &testo);

QString testo(const std::string &valore);
QString testo(std::string_view valore);
std::string stringa(const QVariant &valore);

QVariant valore(const std::optional<Id> &id);
QVariant valore(const std::optional<std::string> &testo);
QVariant valore(const std::optional<Data> &data);

std::optional<Id> idOpzionale(const QVariant &valore);
std::optional<std::string> testoOpzionale(const QVariant &valore);
std::optional<Data> dataOpzionale(const QVariant &valore);
Data data(const QVariant &valore);

QString nuovoUuid();
// Tracciamento di un record nuovo: uuid e istanti di creazione e aggiornamento.
Tracciamento nuovaTraccia(const Orologio &orologio);
Tracciamento leggiTraccia(const QSqlQuery &query, int colonnaUuid);

} // namespace bilancio::sql
