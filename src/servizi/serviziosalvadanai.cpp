#include "servizi/serviziosalvadanai.h"

#include <algorithm>
#include <map>

namespace bilancio {

ElencoSalvadanai ServizioSalvadanai::elenco()
{
    const std::vector<QuotaSalvadanaio> quote = m_archivio.salvadanai().quote();
    const Data adesso = oggi();
    ElencoSalvadanai elenco;
    for (const Salvadanaio &s : m_archivio.salvadanai().tutti()) {
        SituazioneSalvadanaio situazione = situazioneSalvadanaio(s, quote, adesso);
        (s.concluso() ? elenco.conclusi : elenco.aperti).push_back(std::move(situazione));
    }
    std::stable_sort(elenco.conclusi.begin(), elenco.conclusi.end(),
                     [](const SituazioneSalvadanaio &a, const SituazioneSalvadanaio &b) {
                         return *a.salvadanaio.conclusoIl > *b.salvadanaio.conclusoIl;
                     });
    elenco.accantonato = totaleAccantonato(elenco.aperti);
    return elenco;
}

std::optional<SituazioneSalvadanaio> ServizioSalvadanai::situazione(Id id)
{
    const std::optional<Salvadanaio> s = m_archivio.salvadanai().perId(id);
    if (!s)
        return std::nullopt;
    return situazioneSalvadanaio(*s, m_archivio.salvadanai().quote(), oggi());
}

std::vector<QuotaSalvadanaio> ServizioSalvadanai::quote(Id salvadanaioId)
{
    std::vector<QuotaSalvadanaio> risultato = m_archivio.salvadanai().quote();
    std::erase_if(risultato, [salvadanaioId](const QuotaSalvadanaio &q) { return q.salvadanaioId != salvadanaioId; });
    return risultato;
}

std::vector<std::string> ServizioSalvadanai::nomiUsati()
{
    std::map<std::string, int> conteggi;
    for (const QuotaSalvadanaio &q : m_archivio.salvadanai().quote())
        if (q.chi && !q.chi->empty())
            ++conteggi[*q.chi];
    std::vector<std::pair<std::string, int>> ordinati(conteggi.begin(), conteggi.end());
    std::stable_sort(ordinati.begin(), ordinati.end(),
                     [](const auto &a, const auto &b) { return a.second > b.second; });
    std::vector<std::string> nomi;
    for (auto &[nome, conteggio] : ordinati)
        nomi.push_back(nome);
    return nomi;
}

std::optional<Movimento> ServizioSalvadanai::movimento(Id id)
{
    return m_archivio.movimenti().perId(id);
}

std::vector<std::string> ServizioSalvadanai::salva(Salvadanaio &salvadanaio)
{
    std::vector<std::string> errori = verificaSalvadanaio(salvadanaio);
    if (!errori.empty())
        return errori;
    if (salvadanaio.id == 0)
        m_archivio.salvadanai().inserisci(salvadanaio);
    else
        m_archivio.salvadanai().aggiorna(salvadanaio);
    return {};
}

void ServizioSalvadanai::elimina(Id id)
{
    m_archivio.inTransazione([&] { m_archivio.salvadanai().elimina(id); });
}

std::vector<std::string> ServizioSalvadanai::salvaQuota(QuotaSalvadanaio &quota)
{
    const std::optional<Salvadanaio> salvadanaio = m_archivio.salvadanai().perId(quota.salvadanaioId);
    if (!salvadanaio)
        return {"Il salvadanaio non esiste più."};
    if (salvadanaio->concluso())
        return {"Il salvadanaio è concluso: riaprilo per aggiungere o cambiare quote."};
    std::vector<std::string> errori = verificaQuota(quota, oggi());
    if (!errori.empty())
        return errori;
    if (quota.id == 0)
        m_archivio.salvadanai().inserisciQuota(quota);
    else
        m_archivio.salvadanai().aggiornaQuota(quota);
    return {};
}

void ServizioSalvadanai::eliminaQuota(Id id)
{
    m_archivio.salvadanai().eliminaQuota(id);
}

std::vector<std::string> ServizioSalvadanai::concludi(Id id, std::optional<Id> movimentoId)
{
    std::optional<Salvadanaio> salvadanaio = m_archivio.salvadanai().perId(id);
    if (!salvadanaio)
        return {"Il salvadanaio non esiste più."};
    if (movimentoId) {
        const std::optional<Movimento> acquisto = m_archivio.movimenti().perId(*movimentoId);
        if (!acquisto || acquisto->tipo != TipoMovimento::Uscita)
            return {"Il movimento scelto non è un'uscita."};
    }
    salvadanaio->conclusoIl = oggi();
    salvadanaio->movimentoId = movimentoId;
    m_archivio.salvadanai().aggiorna(*salvadanaio);
    return {};
}

void ServizioSalvadanai::riapri(Id id)
{
    std::optional<Salvadanaio> salvadanaio = m_archivio.salvadanai().perId(id);
    if (!salvadanaio)
        return;
    salvadanaio->conclusoIl.reset();
    salvadanaio->movimentoId.reset();
    m_archivio.salvadanai().aggiorna(*salvadanaio);
}

} // namespace bilancio
