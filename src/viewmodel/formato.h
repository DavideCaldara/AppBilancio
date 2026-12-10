#pragma once

#include "dominio/data.h"
#include "dominio/denaro.h"
#include "dominio/entita.h"

#include <QDate>
#include <QLocale>
#include <QString>

#include <algorithm>
#include <optional>
#include <string_view>

// Conversioni di presentazione comuni ai viewmodel (formati it_IT).
namespace bilancio::formato {

// Km del contachilometri da un testo come «58.691», «58691» o «58.691 km»;
// vuoto se non è un numero.
inline std::optional<qint64> km(QString testo)
{
    testo.remove(QLatin1Char('.')).remove(QLatin1Char(' ')).remove(QStringLiteral("km"), Qt::CaseInsensitive);
    bool ok = false;
    const qint64 valore = testo.trimmed().toLongLong(&ok);
    return ok ? std::optional<qint64>(valore) : std::nullopt;
}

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

// Percentuale da centesimi di punto: 1234 → «+12,34 %», -96 → «-0,96 %».
inline QString percentualeDaCentesimi(std::int64_t centesimi)
{
    const std::int64_t assoluto = centesimi < 0 ? -centesimi : centesimi;
    const QString segno = centesimi > 0 ? QStringLiteral("+") : (centesimi < 0 ? QStringLiteral("-") : QString());
    return QStringLiteral("%1%2,%3 %").arg(segno).arg(assoluto / 100).arg(assoluto % 100, 2, 10, QLatin1Char('0'));
}

// Percentuale intera arrotondata, calcolata sui centesimi (niente virgola mobile
// sugli importi); vuota se il totale non è positivo.
inline QString percentuale(Denaro parte, Denaro totale)
{
    if (!totale.positivo())
        return QString();
    const std::int64_t p = (parte.centesimi() * 100 + totale.centesimi() / 2) / totale.centesimi();
    return QStringLiteral("%1 %").arg(p);
}

// Rapporto tra 0 e 1, solo per disegnare (lunghezze e angoli): gli importi restano interi.
inline double rapporto(Denaro parte, Denaro totale)
{
    if (!totale.positivo() || !parte.positivo())
        return 0.0;
    return std::min(1.0, static_cast<double>(parte.centesimi()) / static_cast<double>(totale.centesimi()));
}

// «entrata», «uscita» o «trasferimento», come nel database e in QML.
inline QString testoTipo(TipoMovimento tipo)
{
    const std::string_view t = testo(tipo);
    return QString::fromUtf8(t.data(), static_cast<qsizetype>(t.size()));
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
