#include "servizi/serviziinvestimenti.h"

namespace bilancio {

Id ServizioInvestimenti::contoInvestimenti()
{
    for (const Conto &conto : m_archivio.conti().tutti())
        if (conto.tipo == TipoConto::Investimenti)
            return conto.id;
    return 0;
}

SituazioneInvestimenti ServizioInvestimenti::situazione(bool includiEsterni)
{
    const Data oggi = m_orologio.oggi();
    const Id investimenti = contoInvestimenti();
    // Il versato dipende solo dai trasferimenti.
    const std::vector<Movimento> movimenti = m_archivio.movimenti().trasferimentiFinoA(oggi);
    const std::vector<Valutazione> valutazioni = m_archivio.valutazioni().tutte();

    SituazioneInvestimenti risultato;
    for (const Strumento &strumento : m_archivio.strumenti().tutti(true))
        risultato.strumenti.push_back(situazioneStrumento(strumento, movimenti, valutazioni, investimenti, oggi));

    for (const Movimento &movimento : movimenti) {
        if (movimento.tipo != TipoMovimento::Trasferimento || movimento.strumentoId)
            continue;
        if (movimento.contoDestinazioneId == investimenti) {
            ++risultato.trasferimentiSenzaStrumento;
            risultato.importoSenzaStrumento += movimento.importo;
        } else if (movimento.contoId == investimenti) {
            ++risultato.trasferimentiSenzaStrumento;
            risultato.importoSenzaStrumento -= movimento.importo;
        }
    }

    Denaro liquidita;
    if (const std::optional<Conto> principale = m_archivio.conti().principale())
        liquidita = principale->saldoApertura + m_archivio.movimenti().effettoFinoA(principale->id, oggi);
    risultato.patrimonio = calcolaPatrimonio(liquidita, risultato.strumenti, includiEsterni);
    return risultato;
}

std::optional<SituazioneStrumento> ServizioInvestimenti::situazioneDi(Id strumentoId)
{
    const std::optional<Strumento> strumento = m_archivio.strumenti().perId(strumentoId);
    if (!strumento)
        return std::nullopt;
    const Data oggi = m_orologio.oggi();
    const std::vector<Movimento> movimenti = m_archivio.movimenti().trasferimentiFinoA(oggi);
    const std::vector<Valutazione> valutazioni = m_archivio.valutazioni().delloStrumento(strumentoId);
    return situazioneStrumento(*strumento, movimenti, valutazioni, contoInvestimenti(), oggi);
}

std::vector<Strumento> ServizioInvestimenti::strumenti(bool includiArchiviati)
{
    return m_archivio.strumenti().tutti(includiArchiviati);
}

std::optional<Strumento> ServizioInvestimenti::perId(Id id)
{
    return m_archivio.strumenti().perId(id);
}

std::vector<Valutazione> ServizioInvestimenti::valutazioni(Id strumentoId)
{
    return m_archivio.valutazioni().delloStrumento(strumentoId);
}

std::vector<std::string> ServizioInvestimenti::salva(Strumento &strumento, std::optional<Denaro> valoreIniziale)
{
    std::vector<std::string> errori;
    if (strumento.nome.empty())
        errori.emplace_back("Dai un nome allo strumento.");
    if (strumento.versatoIniziale.negativo())
        errori.emplace_back("Il versato iniziale non può essere negativo.");
    if (strumento.dataApertura && *strumento.dataApertura > m_orologio.oggi())
        errori.emplace_back("La data di apertura non può essere nel futuro.");
    if (valoreIniziale && valoreIniziale->negativo())
        errori.emplace_back("Il valore non può essere negativo.");
    if (!errori.empty())
        return errori;

    m_archivio.inTransazione([&] {
        if (strumento.id == 0) {
            m_archivio.strumenti().inserisci(strumento);
            if (valoreIniziale) {
                Valutazione prima;
                prima.strumentoId = strumento.id;
                prima.data = strumento.dataApertura.value_or(m_orologio.oggi());
                prima.valore = *valoreIniziale;
                m_archivio.valutazioni().salva(prima);
            }
        } else {
            m_archivio.strumenti().aggiorna(strumento);
        }
    });
    return {};
}

std::vector<std::string> ServizioInvestimenti::aggiornaValore(Id strumentoId, Data data, Denaro valore)
{
    if (data > m_orologio.oggi())
        return {"La data della valutazione non può essere nel futuro."};
    if (valore.negativo())
        return {"Il valore non può essere negativo."};
    if (!m_archivio.strumenti().perId(strumentoId))
        return {"Lo strumento non esiste."};
    Valutazione valutazione;
    valutazione.strumentoId = strumentoId;
    valutazione.data = data;
    valutazione.valore = valore;
    m_archivio.valutazioni().salva(valutazione);
    return {};
}

void ServizioInvestimenti::eliminaValutazione(Id idValutazione)
{
    m_archivio.valutazioni().elimina(idValutazione);
}

} // namespace bilancio
