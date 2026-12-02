#include "viewmodel/novitaviewmodel.h"

#include "viewmodel/preferenze.h"

#include <QCoreApplication>
#include <QDate>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QtDebug>

namespace bilancio {

namespace {

const QString chiaveUltimaVista = QStringLiteral("novita/ultimaVersioneVista");
const QString fileNovita = QStringLiteral(":/qt/qml/Bilancio/qml/novita.json");

} // namespace

int NovitaViewModel::confronta(const QString &a, const QString &b)
{
    const QStringList parteA = a.split(QLatin1Char('.'));
    const QStringList parteB = b.split(QLatin1Char('.'));
    for (qsizetype i = 0; i < std::max(parteA.size(), parteB.size()); ++i) {
        const int numeroA = i < parteA.size() ? parteA[i].toInt() : 0;
        const int numeroB = i < parteB.size() ? parteB[i].toInt() : 0;
        if (numeroA != numeroB)
            return numeroA < numeroB ? -1 : 1;
    }
    return 0;
}

NovitaViewModel::NovitaViewModel(QObject *parent)
    : QObject(parent)
    , m_versione(QCoreApplication::applicationVersion())
{
    QFile file(fileNovita);
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning().noquote() << "Novità non disponibili:" << file.errorString();
        return;
    }
    const QJsonArray versioni = QJsonDocument::fromJson(file.readAll()).object().value(QStringLiteral("versioni")).toArray();
    const QLocale italiano(QLocale::Italian, QLocale::Italy);
    for (const QJsonValue &valore : versioni) {
        const QJsonObject voce = valore.toObject();
        const QString versione = voce.value(QStringLiteral("versione")).toString();
        const QDate data = QDate::fromString(voce.value(QStringLiteral("data")).toString(), Qt::ISODate);
        m_versioni.append(QVariantMap{
            {QStringLiteral("versione"), versione},
            {QStringLiteral("data"), data.isValid() ? italiano.toString(data, QStringLiteral("d MMMM yyyy")) : QString()},
            {QStringLiteral("titolo"), voce.value(QStringLiteral("titolo")).toString()},
            {QStringLiteral("attuale"), versione == m_versione},
            {QStringLiteral("novita"), voce.value(QStringLiteral("novita")).toArray().toVariantList()},
        });
    }

    // Si mostra se la versione installata è più nuova dell'ultima vista (o se
    // non se n'è mai vista una) e il file ne descrive le novità.
    const QString ultimaVista = preferenze::apri().value(chiaveUltimaVista).toString();
    const bool descritta = !m_versioni.isEmpty() && m_versioni.front().toMap().value(QStringLiteral("attuale")).toBool();
    m_daMostrare = descritta && (ultimaVista.isEmpty() || confronta(ultimaVista, m_versione) < 0);
}

void NovitaViewModel::segnaVista()
{
    preferenze::apri().setValue(chiaveUltimaVista, m_versione);
    if (m_daMostrare) {
        m_daMostrare = false;
        emit daMostrareCambiato();
    }
}

} // namespace bilancio
