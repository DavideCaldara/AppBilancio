#include "dominio/calcolosaldi.h"

#include <map>
#include <set>
#include <utility>

namespace bilancio {

namespace {

bool rimborsoValido(const Movimento &movimento)
{
    return !movimento.traccia.eliminato()
        && movimento.tipo == TipoMovimento::Entrata
        && movimento.rimborsaMovimentoId.has_value()
        && !movimento.esclusaDalleStatistiche;
}

} // namespace

Denaro effettoSulConto(const Movimento &movimento, Id contoId)
{
    if (movimento.traccia.eliminato())
        return {};

    switch (movimento.tipo) {
    case TipoMovimento::Entrata:
        return movimento.contoId == contoId ? movimento.importo : Denaro{};
    case TipoMovimento::Uscita:
        return movimento.contoId == contoId ? -movimento.importo : Denaro{};
    case TipoMovimento::Trasferimento: {
        Denaro effetto;
        if (movimento.contoId == contoId)
            effetto -= movimento.importo;
        if (movimento.contoDestinazioneId == contoId)
            effetto += movimento.importo;
        return effetto;
    }
    }
    return {};
}

Denaro saldoConto(const Conto &conto, std::span<const Movimento> movimenti, Data finoA)
{
    Denaro saldo = conto.saldoApertura;
    for (const Movimento &movimento : movimenti)
        if (movimento.data <= finoA)
            saldo += effettoSulConto(movimento, conto.id);
    return saldo;
}

RiepilogoPeriodo riepilogoPeriodo(Id contoId,
                                  std::span<const Movimento> movimentiPeriodo,
                                  std::span<const Movimento> rimborsiCollegati)
{
    RiepilogoPeriodo riepilogo;

    // Uscite del periodo che contano nelle statistiche: solo i rimborsi
    // collegati a queste riducono le uscite effettive.
    std::set<Id> usciteConteggiate;

    for (const Movimento &movimento : movimentiPeriodo) {
        if (movimento.traccia.eliminato())
            continue;

        switch (movimento.tipo) {
        case TipoMovimento::Entrata:
            if (movimento.contoId == contoId && !movimento.esclusaDalleStatistiche && !movimento.rimborsaMovimentoId)
                riepilogo.entrate += movimento.importo;
            break;
        case TipoMovimento::Uscita:
            if (movimento.contoId == contoId && !movimento.esclusaDalleStatistiche) {
                riepilogo.usciteLorde += movimento.importo;
                usciteConteggiate.insert(movimento.id);
            }
            break;
        case TipoMovimento::Trasferimento:
            if (movimento.contoId == contoId)
                riepilogo.trasferimentiInUscita += movimento.importo;
            if (movimento.contoDestinazioneId == contoId)
                riepilogo.trasferimentiInEntrata += movimento.importo;
            break;
        }
    }

    // Ogni rimborso una volta sola, anche se compare in entrambi gli elenchi.
    std::set<Id> rimborsiVisti;
    auto conteggiaRimborso = [&](const Movimento &movimento) {
        if (!rimborsoValido(movimento) || !usciteConteggiate.contains(*movimento.rimborsaMovimentoId))
            return;
        if (movimento.id != 0 && !rimborsiVisti.insert(movimento.id).second)
            return;
        riepilogo.rimborsi += movimento.importo;
    };
    for (const Movimento &movimento : movimentiPeriodo)
        conteggiaRimborso(movimento);
    for (const Movimento &movimento : rimborsiCollegati)
        conteggiaRimborso(movimento);

    riepilogo.usciteEffettive = riepilogo.usciteLorde - riepilogo.rimborsi;
    riepilogo.variazione = riepilogo.entrate - riepilogo.usciteEffettive - riepilogo.trasferimentiInUscita;
    return riepilogo;
}

std::vector<TotaleCategoria> totaliPerCategoria(Id contoId,
                                                std::span<const Movimento> movimentiPeriodo,
                                                std::span<const Movimento> rimborsiCollegati)
{
    // Stessi criteri di riepilogoPeriodo(), ripartiti per categoria.
    std::map<std::pair<TipoMovimento, Id>, TotaleCategoria> totali;
    std::map<Id, Id> categoriaDellaSpesa; // uscite conteggiate -> loro categoria

    for (const Movimento &movimento : movimentiPeriodo) {
        if (movimento.traccia.eliminato() || movimento.contoId != contoId || movimento.esclusaDalleStatistiche)
            continue;
        if (movimento.tipo == TipoMovimento::Trasferimento)
            continue;
        if (movimento.tipo == TipoMovimento::Entrata && movimento.rimborsaMovimentoId)
            continue;
        const Id categoria = movimento.categoriaId.value_or(0);
        TotaleCategoria &totale = totali[{movimento.tipo, categoria}];
        totale.categoriaId = categoria;
        totale.tipo = movimento.tipo;
        ++totale.movimenti;
        totale.lordo += movimento.importo;
        if (movimento.tipo == TipoMovimento::Uscita)
            categoriaDellaSpesa[movimento.id] = categoria;
    }

    std::set<Id> rimborsiVisti;
    auto conteggiaRimborso = [&](const Movimento &movimento) {
        if (!rimborsoValido(movimento))
            return;
        const auto spesa = categoriaDellaSpesa.find(*movimento.rimborsaMovimentoId);
        if (spesa == categoriaDellaSpesa.end())
            return;
        if (movimento.id != 0 && !rimborsiVisti.insert(movimento.id).second)
            return;
        totali[{TipoMovimento::Uscita, spesa->second}].rimborsi += movimento.importo;
    };
    for (const Movimento &movimento : movimentiPeriodo)
        conteggiaRimborso(movimento);
    for (const Movimento &movimento : rimborsiCollegati)
        conteggiaRimborso(movimento);

    std::vector<TotaleCategoria> risultato;
    risultato.reserve(totali.size());
    for (auto &[chiave, totale] : totali) {
        totale.netto = totale.lordo - totale.rimborsi;
        risultato.push_back(totale);
    }
    return risultato;
}

} // namespace bilancio
