#include "servizi/serviziodatiesempio.h"

#include "servizi/serviziomovimenti.h"

#include <algorithm>
#include <map>
#include <random>

namespace bilancio {

namespace {

// Generatore con seme fisso: stessi dati a ogni esecuzione.
class Casuale
{
public:
    explicit Casuale(unsigned seme) : m_motore(seme) {}

    // Importo casuale tra minimo e massimo (in centesimi, estremi inclusi).
    Denaro importo(std::int64_t minimo, std::int64_t massimo)
    {
        std::uniform_int_distribution<std::int64_t> distribuzione(minimo, massimo);
        return Denaro::daCentesimi(distribuzione(m_motore));
    }

    int intero(int minimo, int massimo)
    {
        std::uniform_int_distribution<int> distribuzione(minimo, massimo);
        return distribuzione(m_motore);
    }

    bool probabilita(int percentuale) { return intero(1, 100) <= percentuale; }

private:
    std::mt19937 m_motore;
};

class Generatore
{
public:
    Generatore(Archivio &archivio, ServizioMovimenti &movimenti, Data oggi)
        : m_movimenti(movimenti), m_oggi(oggi)
    {
        for (const Categoria &categoria : archivio.categorie().tutte(true))
            if (!categoria.gruppo())
                m_categorie.emplace(categoria.nome, categoria.id);
    }

    Id uscita(Mese mese, int giorno, Denaro importo, const std::string &categoria, const std::string &descrizione,
              Id conto, bool esclusa = false)
    {
        return entrataOUscita(TipoMovimento::Uscita, mese, giorno, importo, categoria, descrizione, conto, esclusa);
    }

    Id entrata(Mese mese, int giorno, Denaro importo, const std::string &categoria, const std::string &descrizione,
               Id conto, std::optional<Id> rimborsa = std::nullopt)
    {
        return entrataOUscita(TipoMovimento::Entrata, mese, giorno, importo, categoria, descrizione, conto, false, rimborsa);
    }

    void trasferimento(Mese mese, int giorno, Denaro importo, std::optional<Id> da, std::optional<Id> verso,
                       const std::string &descrizione, std::optional<Id> strumento = std::nullopt)
    {
        const std::optional<Data> data = dataValida(mese, giorno);
        if (!data)
            return;
        Movimento m;
        m.tipo = TipoMovimento::Trasferimento;
        m.data = *data;
        m.importo = importo;
        m.contoId = da;
        m.contoDestinazioneId = verso;
        m.strumentoId = strumento;
        m.descrizione = descrizione;
        salva(m);
    }

    int creati() const { return m_creati; }
    const std::string &errore() const { return m_errore; }

private:
    // Il giorno 31 si adatta all'ultimo del mese; le date future si saltano.
    std::optional<Data> dataValida(Mese mese, int giorno) const
    {
        const int ultimo = Data::giorniNelMese(mese.anno, mese.mese);
        const std::optional<Data> data = Data::crea(mese.anno, mese.mese, std::min(giorno, ultimo));
        if (!data || *data > m_oggi)
            return std::nullopt;
        return data;
    }

    Id entrataOUscita(TipoMovimento tipo, Mese mese, int giorno, Denaro importo, const std::string &categoria,
                      const std::string &descrizione, Id conto, bool esclusa,
                      std::optional<Id> rimborsa = std::nullopt)
    {
        const std::optional<Data> data = dataValida(mese, giorno);
        if (!data)
            return 0;
        Movimento m;
        m.tipo = tipo;
        m.data = *data;
        m.importo = importo;
        m.contoId = conto;
        const auto trovata = m_categorie.find(categoria);
        if (trovata != m_categorie.end())
            m.categoriaId = trovata->second;
        m.descrizione = descrizione;
        m.esclusaDalleStatistiche = esclusa;
        m.rimborsaMovimentoId = rimborsa;
        return salva(m);
    }

    Id salva(Movimento &m)
    {
        const std::vector<std::string> errori = m_movimenti.registra(m);
        if (!errori.empty()) {
            if (m_errore.empty())
                m_errore = m.descrizione + ": " + errori.front();
            return 0;
        }
        ++m_creati;
        return m.id;
    }

    ServizioMovimenti &m_movimenti;
    Data m_oggi;
    std::map<std::string, Id> m_categorie;
    int m_creati = 0;
    std::string m_errore;
};

} // namespace

bool ServizioDatiEsempio::disponibile()
{
    return m_archivio.movimenti().conteggio() == 0;
}

ServizioDatiEsempio::Esito ServizioDatiEsempio::genera()
{
    Esito esito;
    if (!disponibile()) {
        esito.errore = "Il database contiene già dei movimenti: i dati di esempio si generano solo su un database vuoto.";
        return esito;
    }

    try {
        m_archivio.inTransazione([&] {
            const Data oggi = m_orologio.oggi();
            Mese primo = Mese::di(oggi);
            for (int i = 0; i < 5; ++i)
                primo = primo.precedente();

            Conto corrente = *m_archivio.conti().principale();
            Id investimenti = 0;
            for (const Conto &conto : m_archivio.conti().tutti())
                if (conto.tipo == TipoConto::Investimenti)
                    investimenti = conto.id;
            if (corrente.saldoApertura.zero() && !corrente.dataApertura) {
                corrente.saldoApertura = Denaro::daCentesimi(250000);
                corrente.dataApertura = primo.primoGiorno();
                m_archivio.conti().aggiorna(corrente);
            }
            const Id cc = corrente.id;

            ServizioMovimenti movimenti(m_archivio, m_orologio);
            Generatore g(m_archivio, movimenti, oggi);
            Casuale caso(2026);

            // Due strumenti inventati: un fondo nel conto investimenti e una polizza esterna.
            const auto nuovoStrumento = [&](std::string nome, TipoStrumento tipo, Custodia custodia,
                                            std::int64_t versato, std::int64_t valore) {
                Strumento s;
                s.nome = std::move(nome);
                s.tipo = tipo;
                s.custodia = custodia;
                s.versatoIniziale = Denaro::daCentesimi(versato);
                s.dataApertura = primo.primoGiorno();
                m_archivio.strumenti().inserisci(s);
                Valutazione v;
                v.strumentoId = s.id;
                v.data = primo.primoGiorno();
                v.valore = Denaro::daCentesimi(valore);
                m_archivio.valutazioni().salva(v);
                return s.id;
            };
            const Id fondo = nuovoStrumento("Fondo azionario globale", TipoStrumento::Fondo, Custodia::ContoInvestimenti,
                                            300000, 312000);
            const Id polizza = nuovoStrumento("Polizza vita", TipoStrumento::Polizza, Custodia::Esterno, 500000, 525000);
            std::int64_t valoreFondo = 312000;
            const auto valuta = [&](Id strumento, Mese mese, std::int64_t valore) {
                const Data fineMese = mese.ultimoGiorno();
                if (fineMese > oggi)
                    return;
                Valutazione v;
                v.strumentoId = strumento;
                v.data = fineMese;
                v.valore = Denaro::daCentesimi(valore);
                m_archivio.valutazioni().salva(v);
            };

            Id regalo = 0;
            int indice = 0;
            for (Mese mese = primo; mese <= Mese::di(oggi); mese = mese.successivo(), ++indice) {
                g.uscita(mese, 1, Denaro::daCentesimi(2500), "Bus, treni e metro", "Abbonamento bus", cc);
                g.uscita(mese, 2, Denaro::daCentesimi(999), "Telefono", "Ricarica telefono", cc);
                g.uscita(mese, 5, Denaro::daCentesimi(1099), "Abbonamenti", "Abbonamento musica", cc);
                for (int giorno : {3, 10, 17, 24})
                    g.uscita(mese, giorno, caso.importo(3500, 9500), "Spesa",
                             caso.probabilita(70) ? "Supermercato" : "Mercato rionale", cc);
                g.uscita(mese, 8, caso.importo(5000, 7000), "Carburante", "Benzina", cc);
                g.uscita(mese, 22, caso.importo(5000, 7000), "Carburante", "Benzina", cc);
                g.uscita(mese, 12, caso.importo(1500, 3500), "Uscite e locali", "Pizzeria", cc);
                if (caso.probabilita(60))
                    g.uscita(mese, 19, caso.importo(400, 1200), "Uscite e locali", "Aperitivo", cc);
                if (caso.probabilita(50))
                    g.uscita(mese, 14, caso.importo(900, 1200), "Cinema e concerti", "Cinema", cc);
                if (caso.probabilita(50))
                    g.uscita(mese, 20, caso.importo(2000, 6000), "Online", "Ordine online", cc);
                if (indice % 2 == 1)
                    g.uscita(mese, 26, caso.importo(3000, 8000), "Vestiti", "Negozio di abbigliamento", cc);
                if (caso.probabilita(30))
                    g.uscita(mese, 11, caso.importo(3000, 6000), "Salute", "Farmacia", cc);

                g.trasferimento(mese, 15, Denaro::daCentesimi(15000), cc, investimenti, "Piano di accumulo", fondo);
                // Il fondo cresce del versamento e di un andamento di mercato inventato.
                valoreFondo += 15000 + caso.importo(-4000, 9000).centesimi();
                g.entrata(mese, 27, Denaro::daCentesimi(185000), "Stipendio", "Stipendio", cc);

                // Casi particolari per provare rimborsi, esclusioni e prelievi.
                if (indice == 1)
                    regalo = g.uscita(mese, 9, Denaro::daCentesimi(6000), "Regali", "Regalo di compleanno", cc);
                if (indice == 2 && regalo != 0)
                    g.entrata(mese, 4, Denaro::daCentesimi(2000), "Rimborsi", "Quota del regalo rimborsata", cc, regalo);
                if (indice == 3) {
                    g.uscita(mese, 18, Denaro::daCentesimi(45000), "Casa e oggetti", "Lavatrice nuova (straordinaria)", cc, true);
                    g.trasferimento(mese, 21, Denaro::daCentesimi(30000), investimenti, cc, "Prelievo dal fondo", fondo);
                    valoreFondo -= 30000;
                }
                if (indice == 4)
                    g.entrata(mese, 16, Denaro::daCentesimi(8000), "Vendite", "Vendita usato", cc);
                if (indice == 2) {
                    // Premio annuale della polizza: dal conto corrente a uno strumento esterno.
                    g.trasferimento(mese, 10, Denaro::daCentesimi(30000), cc, std::nullopt, "Premio polizza vita", polizza);
                    valuta(polizza, mese, 541000);
                }
                valuta(fondo, mese, valoreFondo);
            }

            // Un salvadanaio inventato con obiettivo e data, e una quota al mese
            // dagli ultimi tre mesi, alternando chi la mette.
            Salvadanaio vacanza;
            vacanza.nome = "Vacanza al mare";
            vacanza.obiettivo = Denaro::daCentesimi(60000);
            vacanza.dataObiettivo = Mese::di(oggi).successivo().successivo().successivo().successivo().ultimoGiorno();
            vacanza.icona = "valigia";
            vacanza.colore = "#0e7c86";
            m_archivio.salvadanai().inserisci(vacanza);
            Mese meseQuota = Mese::di(oggi).precedente().precedente();
            for (int i = 0; i < 3; ++i, meseQuota = meseQuota.successivo()) {
                QuotaSalvadanaio quota;
                quota.salvadanaioId = vacanza.id;
                quota.data = std::min(meseQuota.primoGiorno().piuGiorni(4), oggi);
                quota.importo = Denaro::daCentesimi(5000);
                quota.chi = i % 2 == 0 ? "Io" : "Amica";
                m_archivio.salvadanai().inserisciQuota(quota);
            }

            if (!g.errore().empty())
                throw ErroreDati(g.errore());
            esito.movimenti = g.creati();
        });
    } catch (const std::exception &errore) {
        esito.movimenti = 0;
        esito.errore = std::string("Generazione dei dati di esempio non riuscita: ") + errore.what();
    }
    return esito;
}

} // namespace bilancio
