#include "servizi/serviziosaldi.h"

#include <vector>

namespace bilancio {

Conto ServizioSaldi::conto(Id contoId)
{
    std::optional<Conto> trovato = m_archivio.conti().perId(contoId);
    if (!trovato)
        throw ErroreDati("Conto inesistente: " + std::to_string(contoId));
    return *trovato;
}

Denaro ServizioSaldi::saldoConto(Id contoId, Data finoA)
{
    const Conto c = conto(contoId);
    const std::vector<Movimento> movimenti = m_archivio.movimenti().finoA(finoA);
    return bilancio::saldoConto(c, movimenti, finoA);
}

RiepilogoMese ServizioSaldi::riepilogoMese(Id contoId, Mese mese)
{
    const Conto c = conto(contoId);
    const std::vector<Movimento> movimentiPeriodo = m_archivio.movimenti().nelPeriodo(mese.primoGiorno(), mese.ultimoGiorno());

    std::vector<Id> idUscite;
    for (const Movimento &movimento : movimentiPeriodo)
        if (movimento.tipo == TipoMovimento::Uscita)
            idUscite.push_back(movimento.id);
    const std::vector<Movimento> rimborsi = m_archivio.movimenti().rimborsiDi(idUscite);

    const std::vector<Movimento> fino = m_archivio.movimenti().finoA(mese.ultimoGiorno());

    RiepilogoMese riepilogo;
    riepilogo.mese = mese;
    riepilogo.totali = riepilogoPeriodo(contoId, movimentiPeriodo, rimborsi);
    riepilogo.saldoInizio = bilancio::saldoConto(c, fino, mese.precedente().ultimoGiorno());
    riepilogo.saldoFine = bilancio::saldoConto(c, fino, mese.ultimoGiorno());
    return riepilogo;
}

} // namespace bilancio
