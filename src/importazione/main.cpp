#include "importatore.h"
#include "lettorexlsx.h"

#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QTextStream>

#include <algorithm>
#include <array>

using namespace bilancio;
using namespace bilancio::importazione;

namespace {

bool cellaPresente(const CellaXlsx &cella)
{
    return cella.tipo != TipoCellaXlsx::Vuota;
}

int colonneUsate(const RigaXlsx &riga)
{
    int ultima = 0;
    for (auto it = riga.celle.cbegin(); it != riga.celle.cend(); ++it) {
        if (cellaPresente(it.value()))
            ultima = std::max(ultima, it.key());
    }
    return ultima;
}

// Struttura del workbook senza valori: fogli, righe e colonne usate.
QString riassunto(const CartellaXlsx &workbook)
{
    QString risultato;
    QTextStream out(&risultato);
    out << "Fogli rilevati: " << workbook.fogli.size() << '\n';
    for (const FoglioXlsx &foglio : workbook.fogli) {
        int righeNonVuote = 0;
        int righeConData = 0;
        int ultimaColonna = 0;
        for (const RigaXlsx &riga : foglio.righe) {
            const int ultima = colonneUsate(riga);
            if (ultima == 0)
                continue;
            ++righeNonVuote;
            ultimaColonna = std::max(ultimaColonna, ultima);
            if (riga.cella(1).tipo == TipoCellaXlsx::Data)
                ++righeConData;
        }
        out << foglio.nome << ": " << righeNonVuote << " righe non vuote, "
            << ultimaColonna << " colonne usate, " << righeConData << " celle data in colonna A\n";
    }
    return risultato;
}

} // namespace

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("bilancio_importatore"));
    QCoreApplication::setApplicationVersion(QStringLiteral("0.2.0"));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral(
        "Importa il foglio del bilancio in un database nuovo dell'app (sezione 9 della specifica).\n"
        "Le regole di mappatura stanno, di default, nella cartella del foglio."));
    parser.addHelpOption();
    parser.addVersionOption();
    const QCommandLineOption analizza(QStringList{QStringLiteral("a"), QStringLiteral("analizza")},
        QStringLiteral("Mostra solo la struttura del workbook, senza importare."));
    const QCommandLineOption categorie(QStringLiteral("categorie"),
        QStringLiteral("Regole delle categorie (default: mappatura-categorie.csv accanto al foglio)."), QStringLiteral("file.csv"));
    const QCommandLineOption strumenti(QStringLiteral("strumenti"),
        QStringLiteral("Strumenti e versamenti (default: mappatura-strumenti.csv accanto al foglio)."), QStringLiteral("file.csv"));
    const QCommandLineOption database(QStringList{QStringLiteral("d"), QStringLiteral("database")},
        QStringLiteral("Database da creare; non deve esistere (default: bilancio-importato.db accanto al foglio)."), QStringLiteral("file.db"));
    const QCommandLineOption report(QStringList{QStringLiteral("r"), QStringLiteral("report")},
        QStringLiteral("Report Markdown (default: report-importazione.md accanto al foglio)."), QStringLiteral("file.md"));
    const QCommandLineOption situazione(QStringLiteral("data-situazione"),
        QStringLiteral("Data AAAA-MM-GG del foglio Investimenti e da cui partono le ricorrenze (default: fine dell'ultimo mese)."),
        QStringLiteral("data"));
    parser.addOptions({analizza, categorie, strumenti, database, report, situazione});
    parser.addPositionalArgument(QStringLiteral("foglio"), QStringLiteral("Workbook XLSX del bilancio."));
    parser.process(app);

    QTextStream err(stderr);
    if (parser.positionalArguments().size() != 1) {
        err << parser.helpText();
        return 2;
    }
    const QString foglio = parser.positionalArguments().front();
    const QDir cartella = QFileInfo(foglio).absoluteDir();
    const auto valore = [&](const QCommandLineOption &opzione, const QString &predefinito) {
        return parser.isSet(opzione) ? parser.value(opzione) : cartella.filePath(predefinito);
    };

    try {
        if (parser.isSet(analizza)) {
            QTextStream(stdout) << riassunto(LettoreXlsx{}.leggi(foglio));
            return 0;
        }

        OpzioniImportazione opzioni;
        opzioni.fileFoglio = foglio;
        opzioni.fileCategorie = valore(categorie, QStringLiteral("mappatura-categorie.csv"));
        opzioni.fileStrumenti = valore(strumenti, QStringLiteral("mappatura-strumenti.csv"));
        opzioni.fileDatabase = valore(database, QStringLiteral("bilancio-importato.db"));
        opzioni.fileReport = valore(report, QStringLiteral("report-importazione.md"));
        if (parser.isSet(situazione)) {
            opzioni.dataSituazione = Data::daIso(parser.value(situazione).toStdString());
            if (!opzioni.dataSituazione) {
                err << "Data della situazione non valida: serve AAAA-MM-GG\n";
                return 2;
            }
        }

        const EsitoImportazione esito = importa(opzioni);
        QTextStream out(stdout);
        out << "Database creato: " << QDir::toNativeSeparators(opzioni.fileDatabase) << '\n'
            << "Report: " << QDir::toNativeSeparators(opzioni.fileReport) << '\n'
            << esito.movimenti << " movimenti importati, " << esito.daRivedere << " da rivedere, "
            << esito.anomalie << " anomalie\n"
            << (esito.saldiCoincidono ? "Verifica dei saldi: tutti i saldi coincidono.\n"
                                      : "Verifica dei saldi: CI SONO SCOSTAMENTI, vedi il report.\n");
        return esito.saldiCoincidono ? 0 : 3;
    } catch (const std::exception &errore) {
        err << "Importazione non riuscita: " << QString::fromUtf8(errore.what()) << '\n';
        return 1;
    }
}
