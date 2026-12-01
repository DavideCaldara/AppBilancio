#include "dati/utilsql.h"

#include "dominio/repository.h"

#include <QSqlError>
#include <QUuid>

namespace bilancio::sql {

namespace {

[[noreturn]] void solleva(const QString &contesto, const QSqlError &errore)
{
    throw ErroreDati((contesto + QStringLiteral(": ") + errore.text()).toStdString());
}

} // namespace

QSqlQuery prepara(const QSqlDatabase &db, const QString &testo)
{
    QSqlQuery query(db);
    if (!query.prepare(testo))
        solleva(QStringLiteral("Preparazione della query non riuscita (%1)").arg(testo.left(80)), query.lastError());
    return query;
}

void esegui(QSqlQuery &query)
{
    if (!query.exec())
        solleva(QStringLiteral("Esecuzione della query non riuscita (%1)").arg(query.lastQuery().left(80)), query.lastError());
}

void eseguiDiretto(const QSqlDatabase &db, const QString &testo)
{
    QSqlQuery query(db);
    if (!query.exec(testo))
        solleva(QStringLiteral("Esecuzione non riuscita (%1)").arg(testo.left(80)), query.lastError());
}

QString testo(const std::string &valore)
{
    return QString::fromStdString(valore);
}

QString testo(std::string_view valore)
{
    return QString::fromUtf8(valore.data(), static_cast<qsizetype>(valore.size()));
}

std::string stringa(const QVariant &valore)
{
    return valore.toString().toStdString();
}

QVariant valore(const std::optional<Id> &id)
{
    return id ? QVariant(static_cast<qint64>(*id)) : QVariant();
}

QVariant valore(const std::optional<std::string> &testoOpzionale)
{
    return testoOpzionale ? QVariant(testo(*testoOpzionale)) : QVariant();
}

QVariant valore(const std::optional<Data> &dataOpzionale)
{
    return dataOpzionale ? QVariant(testo(dataOpzionale->iso())) : QVariant();
}

std::optional<Id> idOpzionale(const QVariant &valore)
{
    if (valore.isNull())
        return std::nullopt;
    return static_cast<Id>(valore.toLongLong());
}

std::optional<std::string> testoOpzionale(const QVariant &valore)
{
    if (valore.isNull())
        return std::nullopt;
    return valore.toString().toStdString();
}

std::optional<Data> dataOpzionale(const QVariant &valore)
{
    if (valore.isNull())
        return std::nullopt;
    return data(valore);
}

Data data(const QVariant &valore)
{
    const std::string testoData = valore.toString().toStdString();
    const std::optional<Data> risultato = Data::daIso(testoData);
    if (!risultato)
        throw ErroreDati("Data non valida nel database: «" + testoData + "»");
    return *risultato;
}

QString nuovoUuid()
{
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
}

Tracciamento nuovaTraccia(const Orologio &orologio)
{
    Tracciamento traccia;
    traccia.uuid = nuovoUuid().toStdString();
    traccia.creatoIl = orologio.istanteUtc();
    traccia.aggiornatoIl = traccia.creatoIl;
    return traccia;
}

Tracciamento leggiTraccia(const QSqlQuery &query, int colonnaUuid)
{
    // Convenzione dei repository: uuid, creato_il, aggiornato_il, eliminato_il consecutivi.
    Tracciamento traccia;
    traccia.uuid = stringa(query.value(colonnaUuid));
    traccia.creatoIl = stringa(query.value(colonnaUuid + 1));
    traccia.aggiornatoIl = stringa(query.value(colonnaUuid + 2));
    traccia.eliminatoIl = testoOpzionale(query.value(colonnaUuid + 3));
    return traccia;
}

} // namespace bilancio::sql
