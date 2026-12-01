#pragma once

#include "dominio/data.h"
#include "dominio/denaro.h"
#include "dominio/entita.h"

#include <span>
#include <vector>

namespace bilancio {

// Regole di calcolo della sezione 6. I saldi non si memorizzano: si calcolano
// sempre dai movimenti. I movimenti eliminati logicamente sono ignorati.

// Effetto di un movimento sul saldo del conto indicato: positivo se lo aumenta,
// negativo se lo diminuisce, zero se il conto non è coinvolto.
Denaro effettoSulConto(const Movimento &movimento, Id contoId);

// Saldo del conto a fine giornata della data indicata (compresa):
// saldo di apertura + entrate − uscite − trasferimenti in uscita + trasferimenti in entrata.
// Il flag di esclusione dalle statistiche non conta: il saldo è denaro reale.
Denaro saldoConto(const Conto &conto, std::span<const Movimento> movimenti, Data finoA);

// Totali di un periodo per un conto (di norma il conto corrente principale).
struct RiepilogoPeriodo
{
    // Entrate del conto, esclusi i movimenti esclusi dalle statistiche e le
    // entrate collegate come rimborso a una spesa (contano solo come riduzione).
    Denaro entrate;
    // Uscite del conto non escluse dalle statistiche, al lordo dei rimborsi.
    Denaro usciteLorde;
    // Rimborsi collegati alle uscite del periodo, ovunque cadano nel tempo.
    Denaro rimborsi;
    // usciteLorde − rimborsi: il rimborso si scala nel mese della spesa.
    Denaro usciteEffettive;
    Denaro trasferimentiInUscita;
    Denaro trasferimentiInEntrata;
    // entrate − uscite effettive − trasferimenti in uscita.
    Denaro variazione;
};

// movimentiPeriodo: i movimenti con data nel periodo.
// rimborsiCollegati: le entrate (di qualunque data) con rimborsaMovimentoId che
// punta a un'uscita del periodo. Possono includere anche movimenti già presenti
// in movimentiPeriodo: sono contati una volta sola.
RiepilogoPeriodo riepilogoPeriodo(Id contoId,
                                  std::span<const Movimento> movimentiPeriodo,
                                  std::span<const Movimento> rimborsiCollegati);

// Riconciliazione (sezione 6): discrepanza = saldo calcolato − saldo reale della banca.
// Positiva: l'app conta più soldi della banca; negativa: ne conta meno.
inline Denaro discrepanzaRiconciliazione(Denaro saldoCalcolato, Denaro saldoReale)
{
    return saldoCalcolato - saldoReale;
}

// Totali di una categoria nel periodo, con le stesse regole di riepilogoPeriodo():
// la somma dei netti delle uscite è uguale alle uscite effettive, quella delle
// entrate alle entrate.
struct TotaleCategoria
{
    Id categoriaId = 0;
    TipoMovimento tipo = TipoMovimento::Uscita; // Uscita o Entrata
    int movimenti = 0;
    Denaro lordo;
    Denaro rimborsi;  // solo per le uscite
    Denaro netto;     // lordo − rimborsi
};

std::vector<TotaleCategoria> totaliPerCategoria(Id contoId,
                                                std::span<const Movimento> movimentiPeriodo,
                                                std::span<const Movimento> rimborsiCollegati);

} // namespace bilancio
