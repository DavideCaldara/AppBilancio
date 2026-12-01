#include "dati/archiviosqlite.h"
#include "dati/orologiosistema.h"
#include "servizi/serviziocategorie.h"
#include "servizi/serviziodatiesempio.h"
#include "servizi/servizioprovacalcoli.h"
#include "servizi/serviziostato.h"
#include "viewmodel/statoviewmodel.h"

#include <QCoreApplication>
#include <QDir>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QStandardPaths>
#include <QtDebug>

#include <cstdio>
#include <memory>
#include <optional>
#include <string>

using namespace bilancio;

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("Bilancio"));
    QGuiApplication::setApplicationVersion(QStringLiteral("0.1.0"));
    // Material su tutte le piattaforme: segue il tema chiaro/scuro del sistema.
    QQuickStyle::setStyle(QStringLiteral("Material"));

    // Composizione: orologio, archivio, servizi, viewmodel. L'ordine delle
    // dichiarazioni garantisce che il motore QML sia distrutto per primo.
    const OrologioDiSistema orologio;

    // Cartella privata dell'app (su Android non è accessibile alle altre app).
    const QString cartellaDati = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(cartellaDati);
    const QString percorsoDatabase = QDir(cartellaDati).filePath(QStringLiteral("bilancio.db"));

    std::unique_ptr<ArchivioSqlite> archivio;
    QString erroreAvvio;
    try {
        archivio = ArchivioSqlite::apri(percorsoDatabase, orologio);
    } catch (const std::exception &errore) {
        erroreAvvio = QCoreApplication::translate("main", "Impossibile aprire il database: %1")
                          .arg(QString::fromUtf8(errore.what()));
        qCritical().noquote() << erroreAvvio;
    }

    std::optional<ServizioStato> servizioStato;
    std::optional<ServizioCategorie> servizioCategorie;
    if (archivio) {
        servizioStato.emplace(*archivio);
        servizioCategorie.emplace(*archivio);
    }
    ServizioProvaCalcoli servizioProva([](const Orologio &orologioProva) -> std::unique_ptr<Archivio> {
        return ArchivioSqlite::apri(ArchivioSqlite::inMemoria, orologioProva);
    });

    // «bilancio --dati-esempio»: riempie il database dell'app (se vuoto) con
    // movimenti inventati ed esce (per lo sviluppo).
    if (QCoreApplication::arguments().contains(QStringLiteral("--dati-esempio"))) {
        if (!archivio) {
            std::fputs("Database non disponibile.\n", stderr);
            return 1;
        }
        ServizioDatiEsempio datiEsempio(*archivio, orologio);
        const ServizioDatiEsempio::Esito esito = datiEsempio.genera();
        const std::string messaggio = esito.errore.empty()
            ? "Creati " + std::to_string(esito.movimenti) + " movimenti di esempio in " + percorsoDatabase.toStdString() + "\n"
            : esito.errore + "\n";
        std::fwrite(messaggio.data(), 1, messaggio.size(), esito.errore.empty() ? stdout : stderr);
        return esito.errore.empty() ? 0 : 1;
    }

    // «bilancio --prova-calcoli»: stampa il resoconto della prova ed esce (per lo sviluppo).
    if (QCoreApplication::arguments().contains(QStringLiteral("--prova-calcoli"))) {
        const std::string resoconto = servizioProva.esegui();
        std::fwrite(resoconto.data(), 1, resoconto.size(), stdout);
        std::fflush(stdout);
        return 0;
    }

    StatoViewModel stato(servizioStato ? &*servizioStato : nullptr,
                         servizioCategorie ? &*servizioCategorie : nullptr,
                         &servizioProva, erroreAvvio);

    QQmlApplicationEngine motore;
    QObject::connect(
        &motore, &QQmlApplicationEngine::objectCreationFailed,
        &app, []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);
    motore.setInitialProperties({{QStringLiteral("stato"), QVariant::fromValue(&stato)}});
    motore.loadFromModule("Bilancio", "Main");

    return QGuiApplication::exec();
}
