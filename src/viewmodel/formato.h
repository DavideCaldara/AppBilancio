#pragma once

#include "dominio/data.h"
#include "dominio/denaro.h"

#include <QDate>
#include <QLocale>
#include <QString>

// Conversioni di presentazione comuni ai viewmodel (formati it_IT).
namespace bilancio::formato {

inline QString importo(Denaro valore)
{
    return QString::fromStdString(valore.formatta());
}

// Con il segno esplicito anche quando è positivo: «+1.500,00 €», «-45,30 €».
inline QString importoConSegno(Denaro valore)
{
    return (valore.positivo() ? QStringLiteral("+") : QString()) + importo(valore);
}

inline QDate data(Data valore)
{
    return QDate(valore.anno(), valore.mese(), valore.giorno());
}

inline QString maiuscolaIniziale(QString testo)
{
    if (!testo.isEmpty())
        testo[0] = testo[0].toUpper();
    return testo;
}

// «Lunedì 5 gennaio»
inline QString titoloGiorno(Data valore)
{
    return maiuscolaIniziale(QLocale().toString(data(valore), QStringLiteral("dddd d MMMM")));
}

// «Dicembre 2026»
inline QString titoloMese(Mese mese)
{
    return maiuscolaIniziale(QString::fromStdString(mese.nome()));
}

} // namespace bilancio::formato
