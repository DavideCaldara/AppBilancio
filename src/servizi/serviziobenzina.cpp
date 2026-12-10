#include "servizi/serviziobenzina.h"

#include "servizi/serviziomovimenti.h"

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

std::vector<std::string> ServizioBenzina::salvaMovimento(Movimento &movimento,
                                                         std::optional<Rifornimento> &rifornimento,
                                                         std::optional<Id> rifornimentoDaEliminare)
{
    ServizioMovimenti movimenti(m_archivio, m_orologio);
    std::vector<std::string> errori = movimenti.verifica(movimento);
    if (rifornimento)
        for (std::string &errore : verifica(*rifornimento))
            errori.push_back(std::move(errore));
    if (!errori.empty())
        return errori;

    // Tutto è già verificato: si scrive direttamente sui repository.
    m_archivio.inTransazione([&] {
        if (movimento.id == 0)
            m_archivio.movimenti().inserisci(movimento);
        else
            m_archivio.movimenti().aggiorna(movimento);
        if (rifornimento) {
            rifornimento->movimentoId = movimento.id;
            if (rifornimento->id == 0)
                m_archivio.rifornimenti().inserisci(*rifornimento);
            else
                m_archivio.rifornimenti().aggiorna(*rifornimento);
        } else if (rifornimentoDaEliminare) {
            m_archivio.rifornimenti().elimina(*rifornimentoDaEliminare);
        }
    });
    return {};
}

std::optional<Contachilometri> ServizioBenzina::contachilometri()
{
    RepositorioRifornimenti &repository = m_archivio.rifornimenti();
    return bilancio::contachilometri(repository.tutti(), repository.letture());
}

std::vector<std::string> ServizioBenzina::aggiornaContachilometri(std::int64_t km)
{
    RepositorioRifornimenti &repository = m_archivio.rifornimenti();
    const Data oggi = m_orologio.oggi();

    const std::vector<LetturaKm> letture = repository.letture();
    LetturaKm lettura;
    for (const LetturaKm &esistente : letture)
        if (esistente.data == oggi)
            lettura = esistente;
    lettura.data = oggi;
    lettura.km = km;

    std::vector<std::string> errori = verificaLettura(lettura, repository.tutti(), letture, oggi);
    if (!errori.empty())
        return errori;
    if (lettura.id == 0)
        repository.inserisciLettura(lettura);
    else
        repository.aggiornaLettura(lettura);
    return {};
}

bool ServizioBenzina::categoriaCarburante(Id categoriaId)
{
    const std::optional<Categoria> categoria = m_archivio.categorie().perId(categoriaId);
    if (!categoria || categoria->gruppo())
        return false;
    if (m_archivio.categorie().speciale(CategoriaSpeciale::Carburante) == categoriaId)
        return true;
    if (categoria->icona && *categoria->icona == "carburante")
        return true;
    std::string nome = categoria->nome;
    for (char &c : nome)
        if (c >= 'A' && c <= 'Z')
            c = static_cast<char>(c - 'A' + 'a');
    return nome == "carburante";
}

} // namespace bilancio
