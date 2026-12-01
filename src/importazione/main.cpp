#include "lettorexlsx.h"

#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QTextStream>

#include <algorithm>
#include <array>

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

QString riassunto(const CartellaXlsx &workbook)
{
    static constexpr std::array<QStringView, 12> mesi{{
        u"Gennaio", u"Febbraio", u"Marzo", u"Aprile", u"Maggio", u"Giugno",
        u"Luglio", u"Agosto", u"Settembre", u"Ottobre", u"Novembre", u"Dicembre"
    }};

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

        const bool mensile = std::any_of(mesi.cbegin(), mesi.cend(), [&](QStringView mese) {
            return foglio.nome.compare(mese, Qt::CaseInsensitive) == 0;
        });
        const int rigaIntestazione = mensile ? 3 : 1;
        const RigaXlsx *intestazione = nullptr;
        for (const RigaXlsx &riga : foglio.righe) {
            if (riga.numero == rigaIntestazione) {
                intestazione = &riga;
                break;
            }
        }
        const bool intestazioneData = intestazione
            && intestazione->cella(1).testo.compare(QStringLiteral("Data"), Qt::CaseInsensitive) == 0;

        out << foglio.nome << ": " << righeNonVuote << " righe non vuote, "
            << ultimaColonna << " colonne usate, " << righeConData << " celle data in colonna A";
        if (mensile)
            out << ", intestazione riga 3 " << (intestazioneData ? "riconosciuta" : "NON riconosciuta");
        out << '\n';
    }
    return risultato;
}

} // namespace

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("bilancio_importatore"));
    QCoreApplication::setApplicationVersion(QStringLiteral("0.1.0"));

    QCommandLineParser parser;
    parser.setApplicationDescription(
        QStringLiteral("Legge in sola lettura il workbook di origine e ne riepiloga la struttura."));
    parser.addHelpOption();
    parser.addVersionOption();
    const QCommandLineOption analizzaOption(
        QStringList{QStringLiteral("a"), QStringLiteral("analizza")},
        QStringLiteral("Analizza la struttura del workbook senza modificarlo."),
        QStringLiteral("file.xlsx"));
    parser.addOption(analizzaOption);
    parser.process(app);

    const QString percorso = parser.value(analizzaOption);
    if (percorso.isEmpty()) {
        QTextStream(stderr) << parser.helpText();
        return 2;
    }

    try {
        const CartellaXlsx workbook = LettoreXlsx{}.leggi(percorso);
        QTextStream(stdout) << riassunto(workbook);
        return 0;
    } catch (const std::exception &errore) {
        QTextStream(stderr) << "Analisi non riuscita: " << errore.what() << '\n';
        return 1;
    }
}
