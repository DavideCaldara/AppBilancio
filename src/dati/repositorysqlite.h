#pragma once

#include "dominio/orologio.h"
#include "dominio/repository.h"

#include <QSqlDatabase>

namespace bilancio {

// Implementazioni SQLite dei repository. Ricevono la connessione e l'orologio
// dall'ArchivioSqlite che le possiede.

class RepositorioContiSqlite final : public RepositorioConti
{
public:
    RepositorioContiSqlite(QSqlDatabase db, const Orologio &orologio) : m_db(std::move(db)), m_orologio(orologio) {}

    std::vector<Conto> tutti() override;
    std::optional<Conto> perId(Id id) override;
    std::optional<Conto> principale() override;
    void inserisci(Conto &conto) override;
    void aggiorna(Conto &conto) override;

private:
    QSqlDatabase m_db;
    const Orologio &m_orologio;
};

class RepositorioCategorieSqlite final : public RepositorioCategorie
{
public:
    RepositorioCategorieSqlite(QSqlDatabase db, const Orologio &orologio) : m_db(std::move(db)), m_orologio(orologio) {}

    std::vector<Categoria> tutte(bool includiArchiviate) override;
    std::optional<Categoria> perId(Id id) override;
    void inserisci(Categoria &categoria) override;
    void aggiorna(Categoria &categoria) override;
    void elimina(Id id) override;
    bool inUso(Id id) override;
    std::optional<Id> speciale(CategoriaSpeciale ruolo) override;

private:
    QSqlDatabase m_db;
    const Orologio &m_orologio;
};

class RepositorioMovimentiSqlite final : public RepositorioMovimenti
{
public:
    RepositorioMovimentiSqlite(QSqlDatabase db, const Orologio &orologio) : m_db(std::move(db)), m_orologio(orologio) {}

    int conteggio() override;
    std::optional<Movimento> perId(Id id) override;
    std::vector<Movimento> perIds(std::span<const Id> ids) override;
    std::vector<Movimento> nelPeriodo(Data da, Data a) override;
    std::vector<Movimento> finoA(Data a) override;
    std::vector<Movimento> trasferimentiFinoA(Data a) override;
    Denaro effettoFinoA(Id contoId, Data a) override;
    std::vector<Movimento> rimborsiDi(std::span<const Id> idSpese) override;
    void inserisci(Movimento &movimento) override;
    void aggiorna(Movimento &movimento) override;
    void elimina(Id id) override;
    void ripristina(Id id) override;
    std::vector<DescrizioneUsata> descrizioniUsate(std::string_view testo, int limite) override;
    std::vector<UtilizzoCategoria> utilizzoCategorie(Data da) override;

private:
    QSqlDatabase m_db;
    const Orologio &m_orologio;
};

class RepositorioRiconciliazioniSqlite final : public RepositorioRiconciliazioni
{
public:
    RepositorioRiconciliazioniSqlite(QSqlDatabase db, const Orologio &orologio) : m_db(std::move(db)), m_orologio(orologio) {}

    std::vector<Riconciliazione> delConto(Id contoId) override;
    void inserisci(Riconciliazione &riconciliazione) override;
    void elimina(Id id) override;

private:
    QSqlDatabase m_db;
    const Orologio &m_orologio;
};

class RepositorioRegoleSqlite final : public RepositorioRegole
{
public:
    RepositorioRegoleSqlite(QSqlDatabase db, const Orologio &orologio) : m_db(std::move(db)), m_orologio(orologio) {}

    std::vector<RegolaRicorrente> tutte() override;
    std::optional<RegolaRicorrente> perId(Id id) override;
    void inserisci(RegolaRicorrente &regola) override;
    void aggiorna(RegolaRicorrente &regola) override;
    void elimina(Id id) override;

private:
    QSqlDatabase m_db;
    const Orologio &m_orologio;
};

class RepositorioOccorrenzeSqlite final : public RepositorioOccorrenze
{
public:
    RepositorioOccorrenzeSqlite(QSqlDatabase db, const Orologio &orologio) : m_db(std::move(db)), m_orologio(orologio) {}

    bool esiste(Id regolaId, Data scadenza) override;
    std::optional<OccorrenzaRicorrente> perId(Id id) override;
    std::vector<OccorrenzaRicorrente> inAttesa() override;
    void inserisci(OccorrenzaRicorrente &occorrenza) override;
    void aggiornaStato(Id id, StatoOccorrenza stato, std::optional<Id> movimentoId) override;

private:
    QSqlDatabase m_db;
    const Orologio &m_orologio;
};

class RepositorioStrumentiSqlite final : public RepositorioStrumenti
{
public:
    RepositorioStrumentiSqlite(QSqlDatabase db, const Orologio &orologio) : m_db(std::move(db)), m_orologio(orologio) {}

    std::vector<Strumento> tutti(bool includiArchiviati) override;
    std::optional<Strumento> perId(Id id) override;
    void inserisci(Strumento &strumento) override;
    void aggiorna(Strumento &strumento) override;

private:
    QSqlDatabase m_db;
    const Orologio &m_orologio;
};

class RepositorioValutazioniSqlite final : public RepositorioValutazioni
{
public:
    RepositorioValutazioniSqlite(QSqlDatabase db, const Orologio &orologio) : m_db(std::move(db)), m_orologio(orologio) {}

    std::vector<Valutazione> tutte() override;
    std::vector<Valutazione> delloStrumento(Id strumentoId) override;
    void salva(Valutazione &valutazione) override;
    void elimina(Id id) override;

private:
    QSqlDatabase m_db;
    const Orologio &m_orologio;
};

class RepositorioSalvadanaiSqlite final : public RepositorioSalvadanai
{
public:
    RepositorioSalvadanaiSqlite(QSqlDatabase db, const Orologio &orologio) : m_db(std::move(db)), m_orologio(orologio) {}

    std::vector<Salvadanaio> tutti() override;
    std::optional<Salvadanaio> perId(Id id) override;
    void inserisci(Salvadanaio &salvadanaio) override;
    void aggiorna(Salvadanaio &salvadanaio) override;
    void elimina(Id id) override;
    std::vector<QuotaSalvadanaio> quote() override;
    void inserisciQuota(QuotaSalvadanaio &quota) override;
    void aggiornaQuota(QuotaSalvadanaio &quota) override;
    void eliminaQuota(Id id) override;

private:
    std::vector<Salvadanaio> leggi(const QString &condizione, std::optional<Id> id);

    QSqlDatabase m_db;
    const Orologio &m_orologio;
};

class RepositorioRifornimentiSqlite final : public RepositorioRifornimenti
{
public:
    RepositorioRifornimentiSqlite(QSqlDatabase db, const Orologio &orologio) : m_db(std::move(db)), m_orologio(orologio) {}

    std::vector<Rifornimento> tutti() override;
    void inserisci(Rifornimento &rifornimento) override;
    void aggiorna(Rifornimento &rifornimento) override;
    void elimina(Id id) override;
    void ripristina(Id id) override;

    std::vector<LetturaKm> letture() override;
    void inserisciLettura(LetturaKm &lettura) override;
    void aggiornaLettura(LetturaKm &lettura) override;

private:
    QSqlDatabase m_db;
    const Orologio &m_orologio;
};

} // namespace bilancio
