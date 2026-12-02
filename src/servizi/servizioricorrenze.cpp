#include "servizi/servizioricorrenze.h"

#include "dominio/ricorrenze.h"
#include "servizi/serviziomovimenti.h"

#include <algorithm>
#include <map>

namespace bilancio {

EsitoGenerazione ServizioRicorrenze::genera()
{
    EsitoGenerazione esito;
    const Data oggi = m_orologio.oggi();
    ServizioMovimenti movimenti(m_archivio, m_orologio);

    for (RegolaRicorrente regola : m_archivio.regole().tutte()) {
        if (!regola.attiva)
            continue;
        try {
            // Una transazione per regola: un errore su una non blocca le altre.
            m_archivio.inTransazione([&] {
                std::optional<Data> scadenza = primaScadenzaDa(regola, regola.prossimaScadenza);
                while (scadenza && *scadenza <= oggi) {
                    if (!m_archivio.occorrenze().esiste(regola.id, *scadenza)) {
                        OccorrenzaRicorrente occorrenza;
                        occorrenza.regolaId = regola.id;
                        occorrenza.scadenza = *scadenza;
                        if (regola.modalita == ModalitaRicorrenza::Automatica) {
                            Movimento movimento = movimentoDaRegola(regola, *scadenza);
                            const std::vector<std::string> errori = movimenti.registra(movimento);
                            if (!errori.empty())
                                throw ErroreDati(regola.nome + ": " + errori.front());
                            occorrenza.stato = StatoOccorrenza::Registrata;
                            occorrenza.movimentoId = movimento.id;
                            ++esito.registrati;
                        } else {
                            occorrenza.stato = StatoOccorrenza::InAttesa;
                            ++esito.daConfermare;
                        }
                        m_archivio.occorrenze().inserisci(occorrenza);
                    }
                    regola.prossimaScadenza = scadenza->piuGiorni(1);
                    scadenza = primaScadenzaDa(regola, regola.prossimaScadenza);
                }
                if (scadenza)
                    regola.prossimaScadenza = *scadenza;
                m_archivio.regole().aggiorna(regola);
            });
        } catch (const std::exception &errore) {
            // La transazione della regola è annullata: si riproverà alla prossima generazione.
            esito.errori.emplace_back(errore.what());
        }
    }
    return esito;
}

std::vector<VoceRegola> ServizioRicorrenze::regole()
{
    std::map<Id, Categoria> categorie;
    for (Categoria &categoria : m_archivio.categorie().tutte(true))
        categorie.emplace(categoria.id, std::move(categoria));
    std::map<Id, std::string> conti;
    for (const Conto &conto : m_archivio.conti().tutti())
        conti.emplace(conto.id, conto.nome);

    std::vector<VoceRegola> voci;
    for (RegolaRicorrente &regola : m_archivio.regole().tutte()) {
        VoceRegola voce;
        voce.frequenza = descrizioneFrequenza(regola);
        voce.prossima = primaScadenzaDa(regola, regola.prossimaScadenza);
        if (regola.tipo == TipoMovimento::Trasferimento) {
            const std::string da = regola.contoId ? conti[*regola.contoId] : "Esterno";
            const std::string verso = regola.contoDestinazioneId ? conti[*regola.contoDestinazioneId] : "Esterno";
            voce.nomeCategoria = da + " → " + verso;
        } else if (regola.categoriaId) {
            if (const auto categoria = categorie.find(*regola.categoriaId); categoria != categorie.end()) {
                voce.nomeCategoria = categoria->second.nome;
                voce.colore = categoria->second.colore.value_or(std::string());
                voce.icona = categoria->second.icona.value_or(std::string());
                if (voce.colore.empty() && categoria->second.padreId) {
                    if (const auto gruppo = categorie.find(*categoria->second.padreId); gruppo != categorie.end())
                        voce.colore = gruppo->second.colore.value_or(std::string());
                }
            }
        }
        voce.regola = std::move(regola);
        voci.push_back(std::move(voce));
    }
    return voci;
}

std::optional<RegolaRicorrente> ServizioRicorrenze::perId(Id id)
{
    return m_archivio.regole().perId(id);
}

std::vector<VoceOccorrenza> ServizioRicorrenze::daConfermare()
{
    std::vector<VoceOccorrenza> voci;
    for (OccorrenzaRicorrente &occorrenza : m_archivio.occorrenze().inAttesa()) {
        std::optional<RegolaRicorrente> regola = m_archivio.regole().perId(occorrenza.regolaId);
        if (!regola)
            continue; // regola eliminata: l'occorrenza non va più proposta
        voci.push_back({std::move(occorrenza), std::move(*regola)});
    }
    return voci;
}

AnteprimaRegola ServizioRicorrenze::anteprima(const RegolaRicorrente &regola)
{
    AnteprimaRegola anteprima;
    anteprima.frequenza = descrizioneFrequenza(regola);
    const Data oggi = m_orologio.oggi();
    // Una regola nuova recupera gli arretrati dalla data di inizio; una
    // modificata riparte da domani.
    if (regola.id == 0 && regola.dataInizio <= oggi)
        anteprima.arretrati = static_cast<int>(scadenzeTra(regola, regola.dataInizio, oggi).size());
    anteprima.prossime = scadenzeTra(regola, oggi.piuGiorni(1), *Data::crea(9999, 12, 31), 3);
    return anteprima;
}

std::vector<std::string> ServizioRicorrenze::salva(RegolaRicorrente &regola)
{
    std::vector<std::string> errori = verificaRegola(regola);
    ServizioMovimenti movimenti(m_archivio, m_orologio);
    for (std::string &errore : movimenti.verifica(movimentoDaRegola(regola, regola.dataInizio)))
        errori.push_back(std::move(errore));
    if (!errori.empty())
        return errori;

    const Data oggi = m_orologio.oggi();
    const Data partenza = regola.id == 0 ? regola.dataInizio : std::max(oggi.piuGiorni(1), regola.dataInizio);
    const std::optional<Data> prima = primaScadenzaDa(regola, partenza);
    if (regola.id == 0 && !prima)
        return {"Con queste date la regola non ha nessuna scadenza."};
    regola.prossimaScadenza = prima.value_or(regola.dataFine.value_or(regola.dataInizio));

    if (regola.id == 0)
        m_archivio.regole().inserisci(regola);
    else
        m_archivio.regole().aggiorna(regola);
    return {};
}

void ServizioRicorrenze::elimina(Id id)
{
    m_archivio.inTransazione([&] {
        for (const OccorrenzaRicorrente &occorrenza : m_archivio.occorrenze().inAttesa())
            if (occorrenza.regolaId == id)
                m_archivio.occorrenze().aggiornaStato(occorrenza.id, StatoOccorrenza::Saltata, std::nullopt);
        m_archivio.regole().elimina(id);
    });
}

std::vector<std::string> ServizioRicorrenze::conferma(Id idOccorrenza)
{
    const std::optional<OccorrenzaRicorrente> occorrenza = m_archivio.occorrenze().perId(idOccorrenza);
    if (!occorrenza || occorrenza->stato != StatoOccorrenza::InAttesa)
        return {"Questa scadenza non è più in attesa."};
    const std::optional<RegolaRicorrente> regola = m_archivio.regole().perId(occorrenza->regolaId);
    if (!regola)
        return {"La regola di questa scadenza è stata eliminata."};

    std::vector<std::string> errori;
    m_archivio.inTransazione([&] {
        ServizioMovimenti movimenti(m_archivio, m_orologio);
        Movimento movimento = movimentoDaRegola(*regola, occorrenza->scadenza);
        errori = movimenti.registra(movimento);
        if (errori.empty())
            m_archivio.occorrenze().aggiornaStato(occorrenza->id, StatoOccorrenza::Registrata, movimento.id);
    });
    return errori;
}

void ServizioRicorrenze::salta(Id idOccorrenza)
{
    m_archivio.occorrenze().aggiornaStato(idOccorrenza, StatoOccorrenza::Saltata, std::nullopt);
}

} // namespace bilancio
