#include "dominio/benzina.h"

#include <algorithm>

namespace bilancio {

namespace {

// Centesimi per 100 km, arrotondati, con soli interi.
Denaro costoPer100(Denaro spesa, std::int64_t km)
{
    return Denaro::daCentesimi((spesa.centesimi() * 100 + km / 2) / km);
}

std::string conPunti(std::int64_t numero)
{
    std::string cifre = std::to_string(numero);
    for (auto i = static_cast<std::ptrdiff_t>(cifre.size()) - 3; i > 0; i -= 3)
        cifre.insert(static_cast<std::size_t>(i), ".");
    return cifre;
}

std::string dataLeggibile(const Data &data)
{
    const auto due = [](int n) { return (n < 10 ? "0" : "") + std::to_string(n); };
    return due(data.giorno()) + "/" + due(data.mese()) + "/" + std::to_string(data.anno());
}

} // namespace

std::vector<Rifornimento> ordinaRifornimenti(std::span<const Rifornimento> rifornimenti)
{
    std::vector<Rifornimento> ordinati(rifornimenti.begin(), rifornimenti.end());
    std::stable_sort(ordinati.begin(), ordinati.end(), [](const Rifornimento &a, const Rifornimento &b) {
        if (a.data != b.data)
            return a.data < b.data;
        if (a.kmTotali != b.kmTotali)
            return a.kmTotali < b.kmTotali;
        return a.id < b.id;
    });
    return ordinati;
}

std::vector<RigaRegistro> calcolaRegistro(std::span<const Rifornimento> rifornimenti)
{
    std::vector<RigaRegistro> righe;
    const std::vector<Rifornimento> ordinati = ordinaRifornimenti(rifornimenti);
    for (std::size_t i = 0; i < ordinati.size(); ++i) {
        RigaRegistro riga;
        riga.rifornimento = ordinati[i];
        if (i > 0) {
            const std::int64_t km = ordinati[i].kmTotali - ordinati[i - 1].kmTotali;
            riga.kmParziali = km;
            if (km > 0)
                riga.costoPer100Km = costoPer100(ordinati[i].importo, km);
        }
        righe.push_back(std::move(riga));
    }
    return righe;
}

RiepilogoBenzina riepilogaRegistro(std::span<const RigaRegistro> righe)
{
    RiepilogoBenzina riepilogo;
    riepilogo.rifornimenti = static_cast<int>(righe.size());
    Denaro spesaDopoIlPrimo;
    for (std::size_t i = 0; i < righe.size(); ++i) {
        riepilogo.spesa += righe[i].rifornimento.importo;
        if (i > 0)
            spesaDopoIlPrimo += righe[i].rifornimento.importo;
    }
    if (righe.size() >= 2) {
        riepilogo.kmPercorsi = righe.back().rifornimento.kmTotali - righe.front().rifornimento.kmTotali;
        if (riepilogo.kmPercorsi > 0) {
            riepilogo.costoMedioPer100Km = costoPer100(spesaDopoIlPrimo, riepilogo.kmPercorsi);
            const auto intervalli = static_cast<std::int64_t>(righe.size() - 1);
            riepilogo.kmMediTraPieni = (riepilogo.kmPercorsi + intervalli / 2) / intervalli;
        }
    }
    return riepilogo;
}

std::vector<std::string> verificaRifornimento(const Rifornimento &rifornimento,
                                              std::span<const Rifornimento> altri)
{
    std::vector<std::string> errori;
    if (rifornimento.kmTotali <= 0)
        errori.emplace_back("Scrivi i km del contachilometri.");
    if (!rifornimento.importo.positivo())
        errori.emplace_back("L'importo deve essere maggiore di zero.");
    if (rifornimento.litri && *rifornimento.litri <= 0)
        errori.emplace_back("I litri devono essere più di zero.");
    if (!errori.empty())
        return errori;

    // Si cita il rifornimento in contrasto più vicino nel tempo: il più recente
    // tra i precedenti con più km, o il più vecchio tra i successivi con meno km.
    const Rifornimento *precedente = nullptr;
    const Rifornimento *successivo = nullptr;
    for (const Rifornimento &altro : altri) {
        if (altro.id != 0 && altro.id == rifornimento.id)
            continue;
        if (altro.data < rifornimento.data && altro.kmTotali > rifornimento.kmTotali
            && (!precedente || altro.data > precedente->data))
            precedente = &altro;
        if (altro.data > rifornimento.data && altro.kmTotali < rifornimento.kmTotali
            && (!successivo || altro.data < successivo->data))
            successivo = &altro;
    }
    if (precedente)
        errori.emplace_back("I km sono meno di quelli del rifornimento del " + dataLeggibile(precedente->data) + " ("
                            + conPunti(precedente->kmTotali) + " km): controlla la cifra.");
    else if (successivo)
        errori.emplace_back("I km sono più di quelli del rifornimento successivo, del " + dataLeggibile(successivo->data)
                            + " (" + conPunti(successivo->kmTotali) + " km): controlla la cifra o la data.");
    return errori;
}

} // namespace bilancio
