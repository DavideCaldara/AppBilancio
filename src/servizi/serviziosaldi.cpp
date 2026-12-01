#include "servizi/serviziosaldi.h"

#include <algorithm>
#include <map>
#include <vector>

namespace bilancio {

namespace {

// Movimenti del mese e rimborsi collegati alle sue uscite (di qualunque data).
struct DatiMese
{
    std::vector<Movimento> movimenti;
    std::vector<Movimento> rimborsi;
};

DatiMese datiMese(Archivio &archivio, Mese mese)
{
    DatiMese dati;
    dati.movimenti = archivio.movimenti().nelPeriodo(mese.primoGiorno(), mese.ultimoGiorno());
    std::vector<Id> idUscite;
    for (const Movimento &movimento : dati.movimenti)
        if (movimento.tipo == TipoMovimento::Uscita)
            idUscite.push_back(movimento.id);
    dati.rimborsi = archivio.movimenti().rimborsiDi(idUscite);
    return dati;
}

} // namespace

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
    const DatiMese dati = datiMese(m_archivio, mese);
    const std::vector<Movimento> fino = m_archivio.movimenti().finoA(mese.ultimoGiorno());

    RiepilogoMese riepilogo;
    riepilogo.mese = mese;
    riepilogo.totali = riepilogoPeriodo(contoId, dati.movimenti, dati.rimborsi);
    riepilogo.saldoInizio = bilancio::saldoConto(c, fino, mese.precedente().ultimoGiorno());
    riepilogo.saldoFine = bilancio::saldoConto(c, fino, mese.ultimoGiorno());
    return riepilogo;
}

std::vector<RiepilogoMese> ServizioSaldi::andamento(Id contoId, Mese ultimo, int mesi)
{
    Mese primo = ultimo;
    for (int i = 1; i < mesi; ++i)
        primo = primo.precedente();
    std::vector<RiepilogoMese> risultato;
    for (Mese mese = primo; mese <= ultimo; mese = mese.successivo())
        risultato.push_back(riepilogoMese(contoId, mese));
    return risultato;
}

RiepilogoCategorie ServizioSaldi::riepilogoCategorie(Id contoId, Mese mese)
{
    conto(contoId); // verifica che esista
    const DatiMese dati = datiMese(m_archivio, mese);

    std::map<Id, Categoria> categorie;
    for (Categoria &categoria : m_archivio.categorie().tutte(true))
        categorie.emplace(categoria.id, std::move(categoria));

    RiepilogoCategorie riepilogo;
    riepilogo.mese = mese;
    riepilogo.totali = riepilogoPeriodo(contoId, dati.movimenti, dati.rimborsi);

    // Raggruppa i totali per gruppo, separando uscite ed entrate.
    std::map<std::pair<TipoMovimento, Id>, GruppoRiepilogo> gruppi;
    for (const TotaleCategoria &totale : totaliPerCategoria(contoId, dati.movimenti, dati.rimborsi)) {
        Id idGruppo = 0;
        std::string nomeGruppo = "Senza categoria";
        std::string colore;
        std::string nomeCategoria = "Senza categoria";
        if (const auto categoria = categorie.find(totale.categoriaId); categoria != categorie.end()) {
            nomeCategoria = categoria->second.nome;
            colore = categoria->second.colore.value_or(std::string());
            idGruppo = categoria->second.padreId.value_or(categoria->second.id);
            if (const auto gruppo = categorie.find(idGruppo); gruppo != categorie.end()) {
                nomeGruppo = gruppo->second.nome;
                if (colore.empty())
                    colore = gruppo->second.colore.value_or(std::string());
            }
        }

        GruppoRiepilogo &gruppo = gruppi[{totale.tipo, idGruppo}];
        gruppo.nome = nomeGruppo;
        gruppo.colore = colore;
        gruppo.movimenti += totale.movimenti;
        gruppo.totale += totale.netto;
        gruppo.categorie.push_back({nomeCategoria, totale.movimenti, totale.lordo, totale.rimborsi, totale.netto});
    }

    for (auto &[chiave, gruppo] : gruppi) {
        std::stable_sort(gruppo.categorie.begin(), gruppo.categorie.end(),
                         [](const VoceRiepilogoCategoria &a, const VoceRiepilogoCategoria &b) { return a.netto > b.netto; });
        if (chiave.first == TipoMovimento::Uscita) {
            riepilogo.totaleUscite += gruppo.totale;
            riepilogo.uscite.push_back(std::move(gruppo));
        } else {
            riepilogo.totaleEntrate += gruppo.totale;
            riepilogo.entrate.push_back(std::move(gruppo));
        }
    }
    const auto perTotale = [](const GruppoRiepilogo &a, const GruppoRiepilogo &b) { return a.totale > b.totale; };
    std::stable_sort(riepilogo.uscite.begin(), riepilogo.uscite.end(), perTotale);
    std::stable_sort(riepilogo.entrate.begin(), riepilogo.entrate.end(), perTotale);
    return riepilogo;
}

} // namespace bilancio
