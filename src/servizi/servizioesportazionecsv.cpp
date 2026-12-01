#include "servizi/servizioesportazionecsv.h"

#include <map>
#include <optional>
#include <string_view>
#include <vector>

namespace bilancio {

namespace {

void aggiungiCampo(std::string &riga, std::string_view campo)
{
    riga.push_back('"');
    for (const char carattere : campo) {
        if (carattere == '"')
            riga.push_back('"');
        riga.push_back(carattere);
    }
    riga.push_back('"');
}

void aggiungiRiga(std::string &csv, const std::vector<std::string> &campi)
{
    for (std::size_t indice = 0; indice < campi.size(); ++indice) {
        if (indice > 0)
            csv.push_back(';');
        aggiungiCampo(csv, campi[indice]);
    }
    csv += "\r\n";
}

std::string nome(const std::map<Id, std::string> &nomi, std::optional<Id> id)
{
    if (!id)
        return {};
    const auto elemento = nomi.find(*id);
    return elemento == nomi.end() ? std::string{} : elemento->second;
}

} // namespace

std::string ServizioEsportazioneCsv::genera() const
{
    const std::vector<Categoria> categorie = m_archivio.categorie().tutte(true);
    const std::vector<Conto> conti = m_archivio.conti().tutti();
    const std::vector<Strumento> strumenti = m_archivio.strumenti().tutti(true);

    std::map<Id, std::string> nomiCategorie;
    std::map<Id, std::string> nomiGruppi;
    std::map<Id, std::optional<Id>> gruppoPerCategoria;
    for (const Categoria &categoria : categorie) {
        if (categoria.padreId)
            nomiCategorie.emplace(categoria.id, categoria.nome);
        else
            nomiGruppi.emplace(categoria.id, categoria.nome);
        gruppoPerCategoria.emplace(categoria.id, categoria.padreId);
    }
    std::map<Id, std::string> nomiConti;
    for (const Conto &conto : conti)
        nomiConti.emplace(conto.id, conto.nome);
    std::map<Id, std::string> nomiStrumenti;
    for (const Strumento &strumento : strumenti)
        nomiStrumenti.emplace(strumento.id, strumento.nome);

    const Data dataMassima = *Data::crea(9999, 12, 31);
    const std::vector<Movimento> movimenti = m_archivio.movimenti().finoA(dataMassima);
    std::map<Id, const Movimento *> movimentiPerId;
    for (const Movimento &movimento : movimenti)
        movimentiPerId.emplace(movimento.id, &movimento);

    std::string csv;
    aggiungiRiga(csv, {"data", "tipo", "conto_origine", "conto_destinazione", "gruppo_categoria",
                       "categoria", "strumento", "descrizione", "importo_eur", "nota",
                       "spesa_rimborsata", "esclusa_dalle_statistiche"});

    for (const Movimento &movimento : movimenti) {
        std::string gruppo;
        if (movimento.categoriaId) {
            const auto padre = gruppoPerCategoria.find(*movimento.categoriaId);
            if (padre != gruppoPerCategoria.end())
                gruppo = nome(nomiGruppi, padre->second);
        }

        std::string descrizioneRimborsata;
        if (movimento.rimborsaMovimentoId) {
            const auto spesa = movimentiPerId.find(*movimento.rimborsaMovimentoId);
            if (spesa != movimentiPerId.end())
                descrizioneRimborsata = spesa->second->descrizione;
        }

        aggiungiRiga(csv, {movimento.data.iso(), std::string(testo(movimento.tipo)),
                           nome(nomiConti, movimento.contoId), nome(nomiConti, movimento.contoDestinazioneId),
                           gruppo, nome(nomiCategorie, movimento.categoriaId),
                           nome(nomiStrumenti, movimento.strumentoId), movimento.descrizione,
                           movimento.importo.formattaSenzaSimbolo(), movimento.nota.value_or(std::string{}),
                           descrizioneRimborsata, movimento.esclusaDalleStatistiche ? "si" : "no"});
    }
    return csv;
}

} // namespace bilancio
