#pragma once

#include <QString>

// Composizione di un importo dal tastierino, un carattere alla volta:
// cifre e virgola (anche il punto vale come virgola), al massimo due decimali
// e nove cifre intere. Restituisce il testo aggiornato (uguale se il carattere
// non è ammesso).
namespace bilancio::tastierino {

inline constexpr int cifreInteriMassime = 9;

inline QString aggiungi(const QString &testo, const QString &carattere)
{
    // Il segno resta davanti e non conta tra le cifre.
    if (testo.startsWith(u'-')) {
        const QString resto = aggiungi(testo.mid(1), carattere);
        return QStringLiteral("-") + resto;
    }
    QString risultato = testo;
    const qsizetype virgola = risultato.indexOf(u',');

    if (carattere == QStringLiteral(",") || carattere == QStringLiteral(".")) {
        if (virgola >= 0)
            return testo;
        risultato += risultato.isEmpty() ? QStringLiteral("0,") : QStringLiteral(",");
        return risultato;
    }
    if (carattere.size() != 1 || !carattere.at(0).isDigit())
        return testo;
    if (virgola >= 0)
        return risultato.size() - virgola - 1 >= 2 ? testo : risultato + carattere;
    if (risultato == QStringLiteral("0"))
        risultato.clear();
    if (risultato.size() >= cifreInteriMassime)
        return testo;
    return risultato + carattere;
}

inline QString cancella(const QString &testo)
{
    if (testo == QStringLiteral("-"))
        return QString();
    return testo.isEmpty() ? testo : testo.chopped(1);
}

// Cambia il segno dell'importo (per un saldo negativo): il meno sta davanti.
inline QString cambiaSegno(const QString &testo)
{
    return testo.startsWith(u'-') ? testo.mid(1) : QStringLiteral("-") + testo;
}

} // namespace bilancio::tastierino
