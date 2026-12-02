#include "mappatura.h"

#include "dominio/investimenti.h"

#include <QFile>
#include <QRegularExpression>

#include <stdexcept>

namespace bilancio::importazione {

namespace {

[[noreturn]] void errore(const QString &file, int riga, const QString &messaggio)
{
    throw std::runtime_error(QStringLiteral("%1, riga %2: %3").arg(file).arg(riga).arg(messaggio).toStdString());
}

// Righe utili del file: numero di riga e campi, senza commenti né intestazione.
QVector<QPair<int, QStringList>> leggiCsv(const QString &percorso, int colonne)
{
    QFile file(percorso);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        throw std::runtime_error(QStringLiteral("Impossibile leggere %1").arg(percorso).toStdString());

    QVector<QPair<int, QStringList>> righe;
    bool intestazione = true;
    int numero = 0;
    const QStringList linee = QString::fromUtf8(file.readAll()).split(QLatin1Char('\n'));
    for (QString linea : linee) {
        ++numero;
        linea = linea.trimmed();
        if (linea.startsWith(QChar(0xFEFF)))
            linea.remove(0, 1);
        if (linea.isEmpty() || linea.startsWith(QLatin1Char('#')))
            continue;
        if (intestazione) {
            intestazione = false;
            continue;
        }
        QStringList campi = linea.split(QLatin1Char(';'));
        if (campi.size() > colonne)
            errore(percorso, numero, QStringLiteral("attese %1 colonne, trovate %2").arg(colonne).arg(campi.size()));
        while (campi.size() < colonne)
            campi.append(QString());
        for (QString &campo : campi)
            campo = campo.trimmed();
        righe.append({numero, campi});
    }
    return righe;
}

QStringList elenco(const QString &testo, QChar separatore)
{
    QStringList risultato;
    for (const QString &parte : testo.split(separatore, Qt::SkipEmptyParts)) {
        const QString pulita = normalizza(parte);
        if (!pulita.isEmpty())
            risultato.append(pulita);
    }
    return risultato;
}

} // namespace

QString normalizza(const QString &testo)
{
    static const QRegularExpression spazi(QStringLiteral("\\s+"));
    return testo.toLower().replace(spazi, QStringLiteral(" ")).trimmed();
}

const RegolaCategoria *Mappatura::regolaPer(const QString &categoriaFoglio, TipoMovimento tipo,
                                            const QString &descrizione) const
{
    const QString categoria = normalizza(categoriaFoglio);
    const QString testo = normalizza(descrizione);
    for (const RegolaCategoria &regola : categorie) {
        if (!regola.categoriaFoglio.isEmpty() && regola.categoriaFoglio != categoria)
            continue;
        if (regola.tipo && *regola.tipo != tipo)
            continue;
        if (regola.soloDescrizioneVuota) {
            if (!testo.isEmpty())
                continue;
        } else if (!regola.paroleChiave.isEmpty()) {
            bool trovata = false;
            for (const QString &parola : regola.paroleChiave)
                trovata = trovata || testo.contains(parola);
            if (!trovata)
                continue;
        }
        return &regola;
    }
    return nullptr;
}

QVector<int> Mappatura::strumentiPer(const QString &descrizione) const
{
    const QString testo = normalizza(descrizione);
    QVector<int> indici;
    for (int i = 0; i < strumenti.size(); ++i)
        if (strumenti[i].descrizioni.contains(testo))
            indici.append(i);
    return indici;
}

Mappatura leggiMappatura(const QString &fileCategorie, const QString &fileStrumenti)
{
    Mappatura mappatura;

    for (const auto &[numero, campi] : leggiCsv(fileCategorie, 5)) {
        RegolaCategoria regola;
        regola.rigaFile = numero;
        if (campi[0] != QStringLiteral("*"))
            regola.categoriaFoglio = normalizza(campi[0]);

        if (campi[1] == QStringLiteral("entrata"))
            regola.tipo = TipoMovimento::Entrata;
        else if (campi[1] == QStringLiteral("uscita"))
            regola.tipo = TipoMovimento::Uscita;
        else if (campi[1] != QStringLiteral("*"))
            errore(fileCategorie, numero, QStringLiteral("tipo «%1» non valido (entrata, uscita o *)").arg(campi[1]));

        if (normalizza(campi[2]) == QStringLiteral("(vuota)"))
            regola.soloDescrizioneVuota = true;
        else
            regola.paroleChiave = elenco(campi[2], QLatin1Char(','));

        if (campi[3] == QStringLiteral("strumento")) {
            regola.versoStrumento = true;
        } else {
            const QStringList parti = campi[3].split(QLatin1Char('/'));
            if (parti.size() != 2 || parti[0].trimmed().isEmpty() || parti[1].trimmed().isEmpty())
                errore(fileCategorie, numero, QStringLiteral("destinazione «%1»: serve Gruppo/Categoria o strumento").arg(campi[3]));
            regola.gruppo = parti[0].trimmed();
            regola.categoria = parti[1].trimmed();
        }

        for (const QString &opzione : elenco(campi[4], QLatin1Char(','))) {
            if (opzione == QStringLiteral("segnala"))
                regola.segnala = true;
            else if (opzione == QStringLiteral("escludi"))
                regola.escludi = true;
            else
                errore(fileCategorie, numero, QStringLiteral("opzione «%1» sconosciuta").arg(opzione));
        }
        mappatura.categorie.append(regola);
    }

    for (const auto &[numero, campi] : leggiCsv(fileStrumenti, 7)) {
        DefinizioneStrumento definizione;
        definizione.rigaFile = numero;
        definizione.nome = campi[0];
        if (definizione.nome.isEmpty())
            errore(fileStrumenti, numero, QStringLiteral("manca il nome"));

        const auto tipo = tipoStrumentoDaTesto(campi[1].toStdString());
        if (!tipo)
            errore(fileStrumenti, numero, QStringLiteral("tipo «%1» non valido").arg(campi[1]));
        definizione.tipo = *tipo;
        const auto custodia = custodiaDaTesto(campi[2].toStdString());
        if (!custodia)
            errore(fileStrumenti, numero, QStringLiteral("custodia «%1» non valida").arg(campi[2]));
        definizione.custodia = *custodia;

        if (campi[3] == QStringLiteral("no"))
            definizione.esclusoDalPatrimonio = true;
        else if (campi[3] != QStringLiteral("si"))
            errore(fileStrumenti, numero, QStringLiteral("patrimonio: «si» o «no»"));

        if (!campi[4].isEmpty()) {
            bool ok = false;
            const int riga = campi[4].toInt(&ok);
            if (!ok || riga <= 1)
                errore(fileStrumenti, numero, QStringLiteral("riga_foglio «%1» non valida").arg(campi[4]));
            definizione.rigaFoglio = riga;
        }

        definizione.descrizioni = elenco(campi[5], QLatin1Char('|'));

        if (!campi[6].isEmpty()) {
            const QStringList parti = campi[6].split(QLatin1Char('@'));
            const auto importo = parti.size() == 2 ? Denaro::analizza(parti[0].toStdString()) : std::nullopt;
            bool ok = false;
            const int giorno = parti.size() == 2 ? parti[1].toInt(&ok) : 0;
            if (!importo || !importo->positivo() || !ok || giorno < 1 || giorno > 31)
                errore(fileStrumenti, numero, QStringLiteral("ricorrenza «%1»: serve importo@giorno").arg(campi[6]));
            definizione.importoRicorrente = importo;
            definizione.giornoRicorrenza = giorno;
        }
        mappatura.strumenti.append(definizione);
    }

    return mappatura;
}

} // namespace bilancio::importazione
