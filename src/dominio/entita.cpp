#include "dominio/entita.h"

namespace bilancio {

std::string_view testo(TipoConto valore)
{
    switch (valore) {
    case TipoConto::Corrente: return "corrente";
    case TipoConto::Investimenti: return "investimenti";
    }
    return {};
}

std::string_view testo(Natura valore)
{
    switch (valore) {
    case Natura::Uscita: return "uscita";
    case Natura::Entrata: return "entrata";
    }
    return {};
}

std::string_view testo(TipoMovimento valore)
{
    switch (valore) {
    case TipoMovimento::Entrata: return "entrata";
    case TipoMovimento::Uscita: return "uscita";
    case TipoMovimento::Trasferimento: return "trasferimento";
    }
    return {};
}

std::optional<TipoConto> tipoContoDaTesto(std::string_view valore)
{
    if (valore == "corrente") return TipoConto::Corrente;
    if (valore == "investimenti") return TipoConto::Investimenti;
    return std::nullopt;
}

std::optional<Natura> naturaDaTesto(std::string_view valore)
{
    if (valore == "uscita") return Natura::Uscita;
    if (valore == "entrata") return Natura::Entrata;
    return std::nullopt;
}

std::optional<TipoMovimento> tipoMovimentoDaTesto(std::string_view valore)
{
    if (valore == "entrata") return TipoMovimento::Entrata;
    if (valore == "uscita") return TipoMovimento::Uscita;
    if (valore == "trasferimento") return TipoMovimento::Trasferimento;
    return std::nullopt;
}

} // namespace bilancio
