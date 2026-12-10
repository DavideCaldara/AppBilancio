#include "servizi/serviziriconciliazione.h"

#include "dominio/calcolosaldi.h"

namespace bilancio {

Conto ServizioRiconciliazione::contoPrincipale()
{
    std::optional<Conto> conto = m_archivio.conti().principale();
    if (!conto)
        throw ErroreDati("Manca il conto corrente principale.");
    return *conto;
}

Denaro ServizioRiconciliazione::saldoCalcolato(const Conto &conto, Data data)
{
    return conto.saldoApertura + m_archivio.movimenti().effettoFinoA(conto.id, data);
}

VoceRiconciliazione ServizioRiconciliazione::anteprima(Data data, Denaro saldoReale)
{
    const Conto conto = contoPrincipale();
    VoceRiconciliazione voce;
    voce.riconciliazione.contoId = conto.id;
    voce.riconciliazione.data = data;
    voce.riconciliazione.saldoReale = saldoReale;
    voce.saldoCalcolato = saldoCalcolato(conto, data);
    voce.discrepanza = discrepanzaRiconciliazione(voce.saldoCalcolato, saldoReale);
    return voce;
}

std::vector<VoceRiconciliazione> ServizioRiconciliazione::storico()
{
    const Conto conto = contoPrincipale();
    std::vector<VoceRiconciliazione> voci;
    for (Riconciliazione &r : m_archivio.riconciliazioni().delConto(conto.id)) {
        VoceRiconciliazione voce;
        voce.saldoCalcolato = saldoCalcolato(conto, r.data);
        voce.discrepanza = discrepanzaRiconciliazione(voce.saldoCalcolato, r.saldoReale);
        voce.riconciliazione = std::move(r);
        voci.push_back(std::move(voce));
    }
    return voci;
}

std::vector<std::string> ServizioRiconciliazione::registra(Data data, Denaro saldoReale, const std::string &nota)
{
    if (data > oggi())
        return {"La data della riconciliazione non può essere nel futuro."};
    Riconciliazione r;
    r.contoId = contoPrincipale().id;
    r.data = data;
    r.saldoReale = saldoReale;
    if (!nota.empty())
        r.nota = nota;
    m_archivio.riconciliazioni().inserisci(r);
    return {};
}

void ServizioRiconciliazione::elimina(Id id)
{
    m_archivio.riconciliazioni().elimina(id);
}

} // namespace bilancio
