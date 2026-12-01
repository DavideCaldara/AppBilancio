#include "lettorexlsx.h"

#include <QDir>
#include <QXmlStreamReader>
#include <QtCore/private/qzipreader_p.h>

#include <stdexcept>
#include <utility>

namespace bilancio::importazione {

namespace {

const CellaXlsx cellaVuota;

QString testoElemento(QXmlStreamReader &xml)
{
    QString risultato;
    while (!xml.atEnd()) {
        xml.readNext();
        if (xml.isStartElement() && xml.name() == QStringLiteral("t"))
            risultato += xml.readElementText(QXmlStreamReader::IncludeChildElements);
        else if (xml.isEndElement() && xml.name() == QStringLiteral("si"))
            break;
    }
    return risultato;
}

QHash<QString, QString> leggiRelazioni(const QByteArray &contenuto)
{
    QHash<QString, QString> risultato;
    QXmlStreamReader xml(contenuto);
    while (!xml.atEnd()) {
        xml.readNext();
        if (!xml.isStartElement() || xml.name() != QStringLiteral("Relationship"))
            continue;
        const auto attributi = xml.attributes();
        risultato.insert(attributi.value(QStringLiteral("Id")).toString(),
                         attributi.value(QStringLiteral("Target")).toString());
    }
    if (xml.hasError())
        throw std::runtime_error("File XLSX non valido: relazioni del workbook illeggibili.");
    return risultato;
}

QVector<QString> leggiStringheCondivise(const QByteArray &contenuto)
{
    QVector<QString> risultato;
    QXmlStreamReader xml(contenuto);
    while (!xml.atEnd()) {
        xml.readNext();
        if (xml.isStartElement() && xml.name() == QStringLiteral("si"))
            risultato.push_back(testoElemento(xml));
    }
    if (xml.hasError())
        throw std::runtime_error("File XLSX non valido: stringhe condivise illeggibili.");
    return risultato;
}

QHash<int, bool> leggiStiliData(const QByteArray &contenuto)
{
    QHash<int, QString> formati;
    QVector<int> stili;
    QXmlStreamReader xml(contenuto);
    while (!xml.atEnd()) {
        xml.readNext();
        if (!xml.isStartElement())
            continue;
        if (xml.name() == QStringLiteral("numFmt")) {
            bool okId = false;
            const int id = xml.attributes().value(QStringLiteral("numFmtId")).toInt(&okId);
            if (okId)
                formati.insert(id, xml.attributes().value(QStringLiteral("formatCode")).toString());
        } else if (xml.name() == QStringLiteral("cellXfs")) {
            while (xml.readNextStartElement()) {
                if (xml.name() == QStringLiteral("xf")) {
                    bool okId = false;
                    const int id = xml.attributes().value(QStringLiteral("numFmtId")).toInt(&okId);
                    stili.push_back(okId ? id : 0);
                    xml.skipCurrentElement();
                } else {
                    xml.skipCurrentElement();
                }
            }
        }
    }
    if (xml.hasError())
        throw std::runtime_error("File XLSX non valido: formati delle celle illeggibili.");

    QHash<int, bool> risultato;
    for (qsizetype i = 0; i < stili.size(); ++i) {
        const int id = stili.at(i);
        const QString codice = formati.value(id);
        const bool formatoData = (id >= 14 && id <= 22) || (id >= 45 && id <= 47)
                                 || (codice.contains(QLatin1Char('y'), Qt::CaseInsensitive)
                                     && codice.contains(QLatin1Char('d'), Qt::CaseInsensitive));
        risultato.insert(static_cast<int>(i), formatoData);
    }
    return risultato;
}

int colonnaDaRiferimento(QStringView riferimento)
{
    int colonna = 0;
    for (const QChar carattere : riferimento) {
        if (!carattere.isLetter())
            break;
        const ushort codice = carattere.toUpper().unicode();
        if (codice < 'A' || codice > 'Z')
            return 0;
        colonna = colonna * 26 + static_cast<int>(codice - 'A' + 1);
    }
    return colonna;
}

QDate dataExcel(const QString &numero)
{
    bool ok = false;
    const double seriale = numero.toDouble(&ok);
    if (!ok || seriale < 1.0 || seriale > 2958465.0)
        return {};
    // Excel conserva l'origine storica 1900, incluso il giorno bisestile fittizio.
    return QDate(1899, 12, 30).addDays(static_cast<qint64>(seriale));
}

QVector<RigaXlsx> leggiRigheFoglio(const QByteArray &contenuto,
                                   const QVector<QString> &stringhe,
                                   const QHash<int, bool> &stiliData)
{
    QVector<RigaXlsx> risultato;
    QXmlStreamReader xml(contenuto);
    while (!xml.atEnd()) {
        xml.readNext();
        if (!xml.isStartElement() || xml.name() != QStringLiteral("row"))
            continue;
        bool okNumero = false;
        const int numeroRiga = xml.attributes().value(QStringLiteral("r")).toInt(&okNumero);
        if (!okNumero || numeroRiga <= 0)
            continue;
        RigaXlsx riga;
        riga.numero = numeroRiga;
        while (xml.readNextStartElement()) {
            if (xml.name() != QStringLiteral("c")) {
                xml.skipCurrentElement();
                continue;
            }
            const auto attributi = xml.attributes();
            const int colonna = colonnaDaRiferimento(attributi.value(QStringLiteral("r")));
            const QString tipo = attributi.value(QStringLiteral("t")).toString();
            bool formula = false;
            QString valore;
            while (xml.readNextStartElement()) {
                if (xml.name() == QStringLiteral("f")) {
                    formula = true;
                    xml.skipCurrentElement();
                } else if (xml.name() == QStringLiteral("v")) {
                    valore = xml.readElementText();
                } else if (xml.name() == QStringLiteral("is")) {
                    valore = testoElemento(xml);
                } else {
                    xml.skipCurrentElement();
                }
            }
            if (colonna <= 0)
                continue;

            CellaXlsx cella;
            cella.formula = formula;
            cella.testo = valore;
            if (valore.isEmpty() && !formula) {
                cella.tipo = TipoCellaXlsx::Vuota;
            } else if (tipo == QStringLiteral("s")) {
                bool okIndice = false;
                const int indice = valore.toInt(&okIndice);
                if (okIndice && indice >= 0 && indice < stringhe.size()) {
                    cella.tipo = TipoCellaXlsx::Testo;
                    cella.testo = stringhe.at(indice);
                } else {
                    cella.tipo = TipoCellaXlsx::Errore;
                }
            } else if (tipo == QStringLiteral("inlineStr") || tipo == QStringLiteral("str")) {
                cella.tipo = TipoCellaXlsx::Testo;
            } else if (tipo == QStringLiteral("b")) {
                cella.tipo = TipoCellaXlsx::Booleano;
            } else if (tipo == QStringLiteral("e")) {
                cella.tipo = TipoCellaXlsx::Errore;
            } else if (tipo == QStringLiteral("d")) {
                cella.data = QDate::fromString(valore, Qt::ISODate);
                cella.tipo = cella.data.isValid() ? TipoCellaXlsx::Data : TipoCellaXlsx::Errore;
            } else {
                bool okStile = false;
                const int indiceStile = attributi.value(QStringLiteral("s")).toInt(&okStile);
                if (okStile && stiliData.value(indiceStile)) {
                    cella.data = dataExcel(valore);
                    cella.tipo = cella.data.isValid() ? TipoCellaXlsx::Data : TipoCellaXlsx::Errore;
                    if (cella.data.isValid())
                        cella.testo = cella.data.toString(Qt::ISODate);
                } else {
                    cella.tipo = TipoCellaXlsx::Numero;
                    cella.numero = valore;
                }
            }
            riga.celle.insert(colonna, std::move(cella));
        }
        risultato.push_back(std::move(riga));
    }
    if (xml.hasError())
        throw std::runtime_error("File XLSX non valido: un foglio di lavoro è illeggibile.");
    return risultato;
}

QByteArray leggiParte(const QZipReader &zip, const QString &percorso)
{
    const QByteArray contenuto = zip.fileData(percorso);
    if (contenuto.isNull())
        throw std::runtime_error("File XLSX incompleto: manca una parte del workbook.");
    return contenuto;
}

} // namespace

const CellaXlsx &RigaXlsx::cella(int colonna) const
{
    const auto it = celle.constFind(colonna);
    return it == celle.cend() ? cellaVuota : it.value();
}

const FoglioXlsx *CartellaXlsx::foglio(const QString &nome) const
{
    for (const FoglioXlsx &elemento : fogli) {
        if (elemento.nome.compare(nome, Qt::CaseInsensitive) == 0)
            return &elemento;
    }
    return nullptr;
}

CartellaXlsx LettoreXlsx::leggi(const QString &percorso) const
{
    QZipReader zip(percorso);
    if (!zip.isReadable())
        throw std::runtime_error("Il file non è un workbook XLSX leggibile.");

    QVector<QString> stringhe;
    const QByteArray sharedStrings = zip.fileData(QStringLiteral("xl/sharedStrings.xml"));
    if (!sharedStrings.isNull())
        stringhe = leggiStringheCondivise(sharedStrings);
    const QHash<int, bool> stiliData = leggiStiliData(leggiParte(zip, QStringLiteral("xl/styles.xml")));
    const QHash<QString, QString> relazioni = leggiRelazioni(
        leggiParte(zip, QStringLiteral("xl/_rels/workbook.xml.rels")));
    const QByteArray workbook = leggiParte(zip, QStringLiteral("xl/workbook.xml"));

    CartellaXlsx risultato;
    QXmlStreamReader xml(workbook);
    while (!xml.atEnd()) {
        xml.readNext();
        if (!xml.isStartElement() || xml.name() != QStringLiteral("sheet"))
            continue;
        const auto attributi = xml.attributes();
        const QString nome = attributi.value(QStringLiteral("name")).toString();
        const QString id = attributi.value(
            QStringLiteral("http://schemas.openxmlformats.org/officeDocument/2006/relationships"),
            QStringLiteral("id")).toString();
        const QString target = relazioni.value(id);
        if (nome.isEmpty() || target.isEmpty())
            throw std::runtime_error("File XLSX non valido: riferimento a un foglio mancante.");
        const QString percorsoFoglio = QDir::cleanPath(
            target.startsWith(QLatin1Char('/')) ? target.mid(1)
                                                 : QStringLiteral("xl/") + target);
        FoglioXlsx foglio;
        foglio.nome = nome;
        foglio.righe = leggiRigheFoglio(leggiParte(zip, percorsoFoglio), stringhe, stiliData);
        risultato.fogli.push_back(std::move(foglio));
    }
    if (xml.hasError() || risultato.fogli.isEmpty())
        throw std::runtime_error("File XLSX non valido: elenco dei fogli illeggibile.");
    return risultato;
}

} // namespace bilancio::importazione
