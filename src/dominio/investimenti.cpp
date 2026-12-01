#include "dominio/investimenti.h"

namespace bilancio {

std::string_view testo(TipoStrumento valore)
{
    switch (valore) {
    case TipoStrumento::Fondo: return "fondo";
    case TipoStrumento::Certificato: return "certificato";
    case TipoStrumento::Polizza: return "polizza";
    case TipoStrumento::Previdenza: return "previdenza";
    case TipoStrumento::Altro: return "altro";
    }
    return {};
}

std::string_view testo(Custodia valore)
{
    return valore == Custodia::Esterno ? "esterno" : "conto_investimenti";
}

std::optional<TipoStrumento> tipoStrumentoDaTesto(std::string_view valore)
{
    if (valore == "fondo") return TipoStrumento::Fondo;
    if (valore == "certificato") return TipoStrumento::Certificato;
    if (valore == "polizza") return TipoStrumento::Polizza;
    if (valore == "previdenza") return TipoStrumento::Previdenza;
    if (valore == "altro") return TipoStrumento::Altro;
    return std::nullopt;
}

std::optional<Custodia> custodiaDaTesto(std::string_view valore)
{
    if (valore == "conto_investimenti") return Custodia::ContoInvestimenti;
    if (valore == "esterno") return Custodia::Esterno;
    return std::nullopt;
}

std::string nomeTipoStrumento(TipoStrumento valore)
{
    switch (valore) {
    case TipoStrumento::Fondo: return "Fondo";
    case TipoStrumento::Certificato: return "Certificato";
    case TipoStrumento::Polizza: return "Polizza";
    case TipoStrumento::Previdenza: return "Previdenza";
    case TipoStrumento::Altro: return "Altro";
    }
    return {};
}

ContiTrasferimento contiTrasferimento(bool versamento, Id contoCorrente, Id contoInvestimenti,
                                      std::optional<Custodia> custodiaStrumento)
{
    const std::optional<Id> latoStrumento = custodiaStrumento == Custodia::Esterno
        ? std::nullopt : std::optional<Id>(contoInvestimenti);
    return versamento ? ContiTrasferimento{contoCorrente, latoStrumento}
                      : ContiTrasferimento{latoStrumento, contoCorrente};
}

Direzione direzioneRispetto(const Movimento &movimento, const Strumento &strumento, Id contoInvestimenti)
{
    if (movimento.traccia.eliminato() || movimento.tipo != TipoMovimento::Trasferimento
        || movimento.strumentoId != strumento.id)
        return Direzione::Nessuna;
    // Dove «sta» lo strumento: il conto investimenti, oppure nessun conto se esterno.
    const std::optional<Id> posizione = strumento.custodia == Custodia::ContoInvestimenti
        ? std::optional<Id>(contoInvestimenti) : std::nullopt;
    if (movimento.contoDestinazioneId == posizione && movimento.contoId != posizione)
        return Direzione::VersoLoStrumento;
    if (movimento.contoId == posizione && movimento.contoDestinazioneId != posizione)
        return Direzione::DalloStrumento;
    return Direzione::Nessuna;
}

Denaro versatoStrumento(const Strumento &strumento, std::span<const Movimento> movimenti, Id contoInvestimenti)
{
    Denaro versato = strumento.versatoIniziale;
    for (const Movimento &movimento : movimenti) {
        switch (direzioneRispetto(movimento, strumento, contoInvestimenti)) {
        case Direzione::VersoLoStrumento: versato += movimento.importo; break;
        case Direzione::DalloStrumento: versato -= movimento.importo; break;
        case Direzione::Nessuna: break;
        }
    }
    return versato;
}

std::optional<Valutazione> ultimaValutazione(std::span<const Valutazione> valutazioni, Id strumentoId, Data finoA)
{
    std::optional<Valutazione> ultima;
    for (const Valutazione &valutazione : valutazioni) {
        if (valutazione.traccia.eliminato() || valutazione.strumentoId != strumentoId || valutazione.data > finoA)
            continue;
        if (!ultima || valutazione.data > ultima->data)
            ultima = valutazione;
    }
    return ultima;
}

std::optional<std::int64_t> rendimentoPercentuale(Denaro rendimento, Denaro versato)
{
    if (!versato.positivo())
        return std::nullopt;
    // rendimento / versato × 10000, arrotondato al più vicino (metà lontano da zero).
    const std::int64_t numeratore = rendimento.centesimi() * 10000;
    const std::int64_t denominatore = versato.centesimi();
    const std::int64_t meta = denominatore / 2;
    return numeratore >= 0 ? (numeratore + meta) / denominatore : (numeratore - meta) / denominatore;
}

SituazioneStrumento situazioneStrumento(const Strumento &strumento, std::span<const Movimento> movimenti,
                                        std::span<const Valutazione> valutazioni, Id contoInvestimenti, Data finoA)
{
    SituazioneStrumento situazione;
    situazione.strumento = strumento;
    situazione.versato = versatoStrumento(strumento, movimenti, contoInvestimenti);
    situazione.ultima = ultimaValutazione(valutazioni, strumento.id, finoA);
    situazione.valore = situazione.ultima ? situazione.ultima->valore : Denaro{};
    if (situazione.ultima) {
        situazione.rendimento = situazione.valore - situazione.versato;
        situazione.rendimentoCentesimiDiPunto = rendimentoPercentuale(situazione.rendimento, situazione.versato);
    }
    return situazione;
}

Patrimonio calcolaPatrimonio(Denaro liquidita, std::span<const SituazioneStrumento> strumenti, bool includiEsterni)
{
    Patrimonio patrimonio;
    patrimonio.liquidita = liquidita;
    patrimonio.includeEsterni = includiEsterni;
    for (const SituazioneStrumento &situazione : strumenti) {
        if (situazione.strumento.archiviato || situazione.strumento.esclusoDalPatrimonio
            || situazione.strumento.traccia.eliminato())
            continue;
        if (situazione.strumento.custodia == Custodia::ContoInvestimenti)
            patrimonio.contoInvestimenti += situazione.valore;
        else
            patrimonio.esterni += situazione.valore;
    }
    patrimonio.totale = liquidita + patrimonio.contoInvestimenti + (includiEsterni ? patrimonio.esterni : Denaro{});
    return patrimonio;
}

} // namespace bilancio
