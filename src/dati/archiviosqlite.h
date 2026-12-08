#pragma once

#include "dominio/orologio.h"
#include "dominio/repository.h"

#include <QString>

#include <memory>

namespace bilancio {

class RepositorioContiSqlite;
class RepositorioCategorieSqlite;
class RepositorioMovimentiSqlite;
class RepositorioRiconciliazioniSqlite;
class RepositorioRegoleSqlite;
class RepositorioOccorrenzeSqlite;
class RepositorioStrumentiSqlite;
class RepositorioValutazioniSqlite;
class RepositorioRifornimentiSqlite;
class RepositorioSalvadanaiSqlite;

// Archivio su un file SQLite: apre la connessione, attiva le chiavi esterne,
// applica le migrazioni e possiede i repository.
class ArchivioSqlite final : public Archivio
{
    // Chiave privata: solo apri() può costruire un archivio.
    struct Chiave { explicit Chiave() = default; };

public:
    // Percorso speciale per un database temporaneo in memoria.
    static inline const QString inMemoria = QStringLiteral(":memory:");

    // Apre (o crea) il database e lo porta all'ultima versione dello schema.
    // Solleva ErroreDati in caso di errore.
    static std::unique_ptr<ArchivioSqlite> apri(const QString &percorso, const Orologio &orologio);
    static bool applicaRipristinoPendente(const QString &percorsoDatabase, QString *errore = nullptr);
    // Se è stato preparato un azzeramento, cancella il database (e un eventuale
    // ripristino in attesa) prima che venga aperto. Vero se l'ha applicato.
    static bool applicaAzzeramentoPendente(const QString &percorsoDatabase, QString *errore = nullptr);

    ~ArchivioSqlite() override;

    ArchivioSqlite(const ArchivioSqlite &) = delete;
    ArchivioSqlite &operator=(const ArchivioSqlite &) = delete;

    RepositorioConti &conti() override;
    RepositorioCategorie &categorie() override;
    RepositorioMovimenti &movimenti() override;
    RepositorioRiconciliazioni &riconciliazioni() override;
    RepositorioRegole &regole() override;
    RepositorioOccorrenze &occorrenze() override;
    RepositorioStrumenti &strumenti() override;
    RepositorioValutazioni &valutazioni() override;
    RepositorioRifornimenti &rifornimenti() override;
    RepositorioSalvadanai &salvadanai() override;
    InformazioniArchivio informazioni() override;
    void creaSnapshot(const std::string &percorsoDestinazione) override;
    void preparaRipristino(const std::string &percorsoBackup) override;
    void preparaAzzeramento() override;
    void inTransazione(const std::function<void()> &operazione) override;

    ArchivioSqlite(Chiave, QString nomeConnessione, QString percorso, const Orologio &orologio);

private:
    QString m_nomeConnessione;
    QString m_percorso;
    const Orologio &m_orologio;
    int m_profonditaTransazione = 0;
    std::unique_ptr<RepositorioContiSqlite> m_conti;
    std::unique_ptr<RepositorioCategorieSqlite> m_categorie;
    std::unique_ptr<RepositorioMovimentiSqlite> m_movimenti;
    std::unique_ptr<RepositorioRiconciliazioniSqlite> m_riconciliazioni;
    std::unique_ptr<RepositorioRegoleSqlite> m_regole;
    std::unique_ptr<RepositorioOccorrenzeSqlite> m_occorrenze;
    std::unique_ptr<RepositorioStrumentiSqlite> m_strumenti;
    std::unique_ptr<RepositorioValutazioniSqlite> m_valutazioni;
    std::unique_ptr<RepositorioRifornimentiSqlite> m_rifornimenti;
    std::unique_ptr<RepositorioSalvadanaiSqlite> m_salvadanai;
};

} // namespace bilancio
