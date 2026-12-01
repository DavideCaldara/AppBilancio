#pragma once

#include <QDate>
#include <QHash>
#include <QString>
#include <QStringView>
#include <QVector>

namespace bilancio::importazione {

enum class TipoCellaXlsx { Vuota, Testo, Numero, Data, Booleano, Errore };

struct CellaXlsx
{
    TipoCellaXlsx tipo = TipoCellaXlsx::Vuota;
    QString testo;
    QString numero; // Testo decimale originale: evita arrotondamenti di double.
    QDate data;
    bool formula = false;
};

struct RigaXlsx
{
    int numero = 0;
    QHash<int, CellaXlsx> celle; // Indici colonna da 1.

    const CellaXlsx &cella(int colonna) const;
};

struct FoglioXlsx
{
    QString nome;
    QVector<RigaXlsx> righe;
};

struct CartellaXlsx
{
    QVector<FoglioXlsx> fogli;
    const FoglioXlsx *foglio(const QString &nome) const;
};

// Lettore minimo OOXML, limitato a valori, tipi, date e risultati memorizzati
// delle formule. Non modifica il workbook e non valuta formule Excel.
class LettoreXlsx
{
public:
    CartellaXlsx leggi(const QString &percorso) const;
};

} // namespace bilancio::importazione
