#include "servizi/serviziobenzina.h"

#include <algorithm>
#include <map>

namespace bilancio {

RegistroBenzina ServizioBenzina::registro()
{
    RegistroBenzina registro;
    const std::vector<Rifornimento> rifornimenti = m_archivio.rifornimenti().tutti();
    registro.righe = calcolaRegistro(rifornimenti);
    registro.riepilogo = riepilogaRegistro(registro.righe);
    return registro;
}

std::vector<std::pair<Mese, Denaro>> ServizioBenzina::spesaMensile(Mese ultimo, int mesi)
{
    std::map<Mese, Denaro> perMese;
    for (const Rifornimento &rifornimento : m_archivio.rifornimenti().tutti())
        perMese[Mese::di(rifornimento.data)] += rifornimento.importo;

    std::vector<std::pair<Mese, Denaro>> risultato;
    Mese mese = ultimo;
    for (int i = 0; i < mesi; ++i) {
        const auto trovato = perMese.find(mese);
        risultato.emplace_back(mese, trovato != perMese.end() ? trovato->second : Denaro());
        mese = mese.precedente();
    }
    std::reverse(risultato.begin(), risultato.end());
    return risultato;
}

std::optional<Rifornimento> ServizioBenzina::perMovimento(Id movimentoId)
{
    for (Rifornimento &rifornimento : m_archivio.rifornimenti().tutti())
        if (rifornimento.movimentoId == movimentoId)
            return rifornimento;
    return std::nullopt;
}

std::vector<std::string> ServizioBenzina::verifica(const Rifornimento &rifornimento)
{
    const std::vector<Rifornimento> altri = m_archivio.rifornimenti().tutti();
    return verificaRifornimento(rifornimento, altri);
}

std::vector<std::string> ServizioBenzina::salva(Rifornimento &rifornimento)
{
    std::vector<std::string> errori = verifica(rifornimento);
    if (!errori.empty())
        return errori;
    if (rifornimento.id == 0)
        m_archivio.rifornimenti().inserisci(rifornimento);
    else
        m_archivio.rifornimenti().aggiorna(rifornimento);
    return {};
}

void ServizioBenzina::elimina(Id id)
{
    m_archivio.rifornimenti().elimina(id);
}

bool ServizioBenzina::categoriaCarburante(Id categoriaId)
{
    const std::optional<Categoria> categoria = m_archivio.categorie().perId(categoriaId);
    if (!categoria || categoria->gruppo())
        return false;
    if (categoria->icona && *categoria->icona == "carburante")
        return true;
    std::string nome = categoria->nome;
    for (char &c : nome)
        if (c >= 'A' && c <= 'Z')
            c = static_cast<char>(c - 'A' + 'a');
    return nome == "carburante";
}

} // namespace bilancio
