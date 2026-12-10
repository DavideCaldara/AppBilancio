#include "dati/migrazioni.h"

#include "dati/utilsql.h"
#include "dominio/repository.h"

#include <QStringList>

#include <array>
#include <initializer_list>

namespace bilancio {

namespace {

// --- Migrazione 1: schema iniziale (sezione 5 della specifica) ---------------
//
// Le migrazioni sono scritte in SQL autonomo, senza passare dai repository:
// devono restare valide anche quando lo schema evolverà.

void schemaIniziale(const QSqlDatabase &db, const Orologio &)
{
    // Colonne comuni a tutte le tabelle (sezione 5).
    const QString comuni = QStringLiteral(
        ", creato_il TEXT NOT NULL, aggiornato_il TEXT NOT NULL, eliminato_il TEXT");

    const QStringList istruzioni = {
        QStringLiteral(
            "CREATE TABLE conto("
            " id INTEGER PRIMARY KEY, uuid TEXT NOT NULL UNIQUE, nome TEXT NOT NULL,"
            " tipo TEXT NOT NULL CHECK(tipo IN ('corrente','investimenti')),"
            " valuta TEXT NOT NULL DEFAULT 'EUR',"
            " saldo_apertura_centesimi INTEGER NOT NULL DEFAULT 0, data_apertura TEXT,"
            " principale INTEGER NOT NULL DEFAULT 0, archiviato INTEGER NOT NULL DEFAULT 0%1)").arg(comuni),
        QStringLiteral(
            "CREATE TABLE categoria("
            " id INTEGER PRIMARY KEY, uuid TEXT NOT NULL UNIQUE,"
            " padre_id INTEGER REFERENCES categoria(id),"
            " nome TEXT NOT NULL, colore TEXT,"
            " natura TEXT NOT NULL CHECK(natura IN ('uscita','entrata')),"
            " ordine INTEGER NOT NULL DEFAULT 0, archiviata INTEGER NOT NULL DEFAULT 0%1)").arg(comuni),
        QStringLiteral(
            "CREATE TABLE strumento("
            " id INTEGER PRIMARY KEY, uuid TEXT NOT NULL UNIQUE, nome TEXT NOT NULL,"
            " tipo TEXT NOT NULL CHECK(tipo IN ('fondo','certificato','polizza','previdenza','altro')),"
            " custodia TEXT NOT NULL CHECK(custodia IN ('conto_investimenti','esterno')),"
            " identificativo TEXT,"
            " versato_iniziale_centesimi INTEGER NOT NULL DEFAULT 0, data_apertura TEXT,"
            " archiviato INTEGER NOT NULL DEFAULT 0%1)").arg(comuni),
        QStringLiteral(
            "CREATE TABLE valutazione("
            " id INTEGER PRIMARY KEY, uuid TEXT NOT NULL UNIQUE,"
            " strumento_id INTEGER NOT NULL REFERENCES strumento(id),"
            " data TEXT NOT NULL, valore_centesimi INTEGER NOT NULL%1,"
            " UNIQUE(strumento_id, data))").arg(comuni),
        QStringLiteral(
            "CREATE TABLE regola_ricorrente("
            " id INTEGER PRIMARY KEY, uuid TEXT NOT NULL UNIQUE, nome TEXT NOT NULL,"
            " tipo TEXT NOT NULL CHECK(tipo IN ('entrata','uscita','trasferimento')),"
            " importo_centesimi INTEGER NOT NULL CHECK(importo_centesimi > 0),"
            " conto_id INTEGER REFERENCES conto(id), conto_destinazione_id INTEGER REFERENCES conto(id),"
            " categoria_id INTEGER REFERENCES categoria(id), strumento_id INTEGER REFERENCES strumento(id),"
            " descrizione TEXT NOT NULL DEFAULT '',"
            " frequenza TEXT NOT NULL CHECK(frequenza IN ('giornaliera','settimanale','mensile','annuale')),"
            " intervallo INTEGER NOT NULL DEFAULT 1, giorno_del_mese INTEGER, giorno_settimana INTEGER,"
            " data_inizio TEXT NOT NULL, data_fine TEXT, prossima_scadenza TEXT NOT NULL,"
            " modalita TEXT NOT NULL CHECK(modalita IN ('automatica','conferma')) DEFAULT 'automatica',"
            " attiva INTEGER NOT NULL DEFAULT 1%1)").arg(comuni),
        QStringLiteral(
            "CREATE TABLE movimento("
            " id INTEGER PRIMARY KEY, uuid TEXT NOT NULL UNIQUE,"
            " data TEXT NOT NULL,"
            " importo_centesimi INTEGER NOT NULL CHECK(importo_centesimi > 0),"
            " tipo TEXT NOT NULL CHECK(tipo IN ('entrata','uscita','trasferimento')),"
            " conto_id INTEGER REFERENCES conto(id),"
            " conto_destinazione_id INTEGER REFERENCES conto(id),"
            " categoria_id INTEGER REFERENCES categoria(id),"
            " strumento_id INTEGER REFERENCES strumento(id),"
            " descrizione TEXT NOT NULL DEFAULT '', nota TEXT,"
            " rimborsa_movimento_id INTEGER REFERENCES movimento(id),"
            " esclusa_dalle_statistiche INTEGER NOT NULL DEFAULT 0,"
            " regola_ricorrente_id INTEGER REFERENCES regola_ricorrente(id)%1)").arg(comuni),
        QStringLiteral("CREATE INDEX ix_movimento_data ON movimento(data)"),
        QStringLiteral("CREATE INDEX ix_movimento_categoria_data ON movimento(categoria_id, data)"),
        QStringLiteral(
            "CREATE TABLE occorrenza_ricorrente("
            " id INTEGER PRIMARY KEY, regola_id INTEGER NOT NULL REFERENCES regola_ricorrente(id),"
            " scadenza TEXT NOT NULL, stato TEXT NOT NULL CHECK(stato IN ('in_attesa','registrata','saltata')),"
            " movimento_id INTEGER REFERENCES movimento(id)%1,"
            " UNIQUE(regola_id, scadenza))").arg(comuni),
        QStringLiteral(
            "CREATE TABLE riconciliazione("
            " id INTEGER PRIMARY KEY, uuid TEXT NOT NULL UNIQUE,"
            " conto_id INTEGER NOT NULL REFERENCES conto(id),"
            " data TEXT NOT NULL, saldo_reale_centesimi INTEGER NOT NULL, nota TEXT%1)").arg(comuni),
        QStringLiteral(
            "CREATE TABLE rifornimento("
            " id INTEGER PRIMARY KEY, uuid TEXT NOT NULL UNIQUE, data TEXT NOT NULL,"
            " km_totali INTEGER NOT NULL, importo_centesimi INTEGER NOT NULL, litri REAL,"
            " movimento_id INTEGER REFERENCES movimento(id), nota TEXT%1)").arg(comuni),
        QStringLiteral("CREATE TABLE meta_app(chiave TEXT PRIMARY KEY, valore TEXT%1)").arg(comuni),
    };

    for (const QString &istruzione : istruzioni)
        sql::eseguiDiretto(db, istruzione);
}

// --- Migrazione 2: conti, categorie iniziali e id del dispositivo ------------

struct GruppoIniziale
{
    const char *nome;
    const char *colore;
    const char *natura;
    bool archiviato;
    std::initializer_list<const char *> categorie;
};

// Sezione 7 della specifica, nell'ordine della tabella.
const std::array<GruppoIniziale, 13> gruppiIniziali{{
    {"Auto", "#dc2626", "uscita", false, {"Rata auto", "Carburante", "Bollo e tasse auto", "Parcheggi e pedaggi"}},
    {"Trasporti", "#2563eb", "uscita", false, {"Bus, treni e metro"}},
    {"Cibo", "#f59e0b", "uscita", false, {"Spesa", "Cibo a domicilio", "Uscite e locali"}},
    {"Svago", "#7c3aed", "uscita", false, {"Cinema e concerti", "Giochi", "Fiere ed eventi", "Attività e parchi"}},
    {"Persone", "#db2777", "uscita", false, {"Regali", "Aiuti e spese condivise"}},
    {"Shopping", "#0d9488", "uscita", false, {"Vestiti", "Online", "Casa e oggetti"}},
    {"Fisse", "#475569", "uscita", false, {"Telefono", "Abbonamenti"}},
    {"Salute e cura", "#38bdf8", "uscita", false, {"Salute", "Cura personale"}},
    {"Tasse e banca", "#92400e", "uscita", false, {"Imposta di bollo e competenze", "Imposte su investimenti"}},
    {"Viaggi", "#84cc16", "uscita", false, {"Vacanze e gite"}},
    {"Entrate", "#16a34a", "entrata", false, {"Stipendio", "Rimborsi", "Famiglia", "Cedole e rendimenti", "Vendite", "Altre entrate"}},
    {"Casa", "#ca8a04", "uscita", true, {"Affitto", "Bollette", "Condominio", "Internet casa", "Arredamento e corredo", "Spese iniziali e notaio"}},
    {"Altro", "#d6d3d1", "uscita", false, {"Non classificato"}},
}};

void datiIniziali(const QSqlDatabase &db, const Orologio &orologio)
{
    const QString adesso = QString::fromStdString(orologio.istanteUtc());

    QSqlQuery conto = sql::prepara(db, QStringLiteral(
        "INSERT INTO conto(uuid, nome, tipo, principale, creato_il, aggiornato_il)"
        " VALUES(?, ?, ?, ?, ?, ?)"));
    const auto inserisciConto = [&](const QString &nome, const QString &tipo, bool principale) {
        conto.addBindValue(sql::nuovoUuid());
        conto.addBindValue(nome);
        conto.addBindValue(tipo);
        conto.addBindValue(principale ? 1 : 0);
        conto.addBindValue(adesso);
        conto.addBindValue(adesso);
        sql::esegui(conto);
    };
    inserisciConto(QStringLiteral("Conto corrente"), QStringLiteral("corrente"), true);
    inserisciConto(QStringLiteral("Conto investimenti"), QStringLiteral("investimenti"), false);

    QSqlQuery categoria = sql::prepara(db, QStringLiteral(
        "INSERT INTO categoria(uuid, padre_id, nome, colore, natura, ordine, archiviata, creato_il, aggiornato_il)"
        " VALUES(?, ?, ?, ?, ?, ?, ?, ?, ?)"));
    int ordineGruppo = 0;
    for (const GruppoIniziale &gruppo : gruppiIniziali) {
        categoria.addBindValue(sql::nuovoUuid());
        categoria.addBindValue(QVariant());
        categoria.addBindValue(QString::fromUtf8(gruppo.nome));
        categoria.addBindValue(QString::fromUtf8(gruppo.colore));
        categoria.addBindValue(QString::fromUtf8(gruppo.natura));
        categoria.addBindValue(++ordineGruppo);
        categoria.addBindValue(gruppo.archiviato ? 1 : 0);
        categoria.addBindValue(adesso);
        categoria.addBindValue(adesso);
        sql::esegui(categoria);
        const QVariant idGruppo = categoria.lastInsertId();

        int ordineCategoria = 0;
        for (const char *nome : gruppo.categorie) {
            categoria.addBindValue(sql::nuovoUuid());
            categoria.addBindValue(idGruppo);
            categoria.addBindValue(QString::fromUtf8(nome));
            categoria.addBindValue(QVariant()); // colore del gruppo
            categoria.addBindValue(QString::fromUtf8(gruppo.natura));
            categoria.addBindValue(++ordineCategoria);
            categoria.addBindValue(gruppo.archiviato ? 1 : 0);
            categoria.addBindValue(adesso);
            categoria.addBindValue(adesso);
            sql::esegui(categoria);
        }
    }

    QSqlQuery meta = sql::prepara(db, QStringLiteral(
        "INSERT INTO meta_app(chiave, valore, creato_il, aggiornato_il) VALUES('id_dispositivo', ?, ?, ?)"));
    meta.addBindValue(sql::nuovoUuid());
    meta.addBindValue(adesso);
    meta.addBindValue(adesso);
    sql::esegui(meta);
}

// --- Migrazione 3: esclusione puntuale dal patrimonio -----------------------
void aggiungiEsclusioneDalPatrimonio(const QSqlDatabase &db, const Orologio &)
{
    sql::eseguiDiretto(db, QStringLiteral(
        "ALTER TABLE strumento ADD COLUMN escluso_dal_patrimonio INTEGER NOT NULL DEFAULT 0"));
}

// --- Migrazione 4: categorie richieste per l'import iniziale ---------------
void aggiungiCategoriaPersonalizzata(const QSqlDatabase &db, const Orologio &orologio,
                                     const QString &nomeGruppo, const QString &nomeCategoria)
{
    QSqlQuery gruppo = sql::prepara(db, QStringLiteral(
        "SELECT id, colore, natura FROM categoria WHERE nome = ? AND padre_id IS NULL AND eliminato_il IS NULL"));
    gruppo.addBindValue(nomeGruppo);
    sql::esegui(gruppo);
    if (!gruppo.next())
        throw ErroreDati("Gruppo di categorie non trovato: " + nomeGruppo.toStdString());
    const qint64 idGruppo = gruppo.value(0).toLongLong();
    const QVariant colore = gruppo.value(1);
    const QString natura = gruppo.value(2).toString();

    QSqlQuery esistente = sql::prepara(db, QStringLiteral(
        "SELECT 1 FROM categoria WHERE padre_id = ? AND nome = ? AND eliminato_il IS NULL"));
    esistente.addBindValue(idGruppo);
    esistente.addBindValue(nomeCategoria);
    sql::esegui(esistente);
    if (esistente.next())
        return;

    QSqlQuery ordine = sql::prepara(db, QStringLiteral(
        "SELECT COALESCE(MAX(ordine), 0) + 1 FROM categoria WHERE padre_id = ?"));
    ordine.addBindValue(idGruppo);
    sql::esegui(ordine);
    ordine.next();

    const QString adesso = QString::fromStdString(orologio.istanteUtc());
    QSqlQuery inserisci = sql::prepara(db, QStringLiteral(
        "INSERT INTO categoria(uuid, padre_id, nome, colore, natura, ordine, archiviata, creato_il, aggiornato_il)"
        " VALUES(?, ?, ?, ?, ?, ?, 0, ?, ?)"));
    inserisci.addBindValue(sql::nuovoUuid());
    inserisci.addBindValue(idGruppo);
    inserisci.addBindValue(nomeCategoria);
    inserisci.addBindValue(colore);
    inserisci.addBindValue(natura);
    inserisci.addBindValue(ordine.value(0).toInt());
    inserisci.addBindValue(adesso);
    inserisci.addBindValue(adesso);
    sql::esegui(inserisci);
}

void aggiungiCategorieImportazione(const QSqlDatabase &db, const Orologio &orologio)
{
    aggiungiCategoriaPersonalizzata(db, orologio, QStringLiteral("Cibo"), QStringLiteral("Snack"));
    aggiungiCategoriaPersonalizzata(db, orologio, QStringLiteral("Altro"), QStringLiteral("Varie"));
}

// --- Migrazione 5: icona delle categorie -----------------------------------
//
// Colonna facoltativa; le categorie con un nome noto (quelle iniziali e quelle
// dell'import del foglio) ricevono un'icona, le altre restano con l'iniziale.
struct IconaIniziale
{
    const char *categoria;
    const char *icona;
};

const std::array<IconaIniziale, 39> iconeIniziali{{
    {"Rata auto", "auto"}, {"Carburante", "carburante"}, {"Bollo e tasse auto", "documento"},
    {"Parcheggi e pedaggi", "parcheggio"}, {"Bus, treni e metro", "bus"},
    {"Spesa", "carrello"}, {"Cibo a domicilio", "pizza"}, {"Uscite e locali", "posate"}, {"Snack", "caffe"},
    {"Cinema e concerti", "film"}, {"Giochi", "gioco"}, {"Fiere ed eventi", "biglietto"}, {"Attività e parchi", "albero"},
    {"Regali", "regalo"}, {"Aiuti e spese condivise", "persone"},
    {"Vestiti", "maglietta"}, {"Online", "pacco"}, {"Casa e oggetti", "lampadina"},
    {"Telefono", "telefono"}, {"Abbonamenti", "ricorrenti"},
    {"Salute", "salute"}, {"Cura personale", "cura"},
    {"Imposta di bollo e competenze", "banca"}, {"Imposte su investimenti", "percentuale"},
    {"Vacanze e gite", "valigia"},
    {"Stipendio", "stipendio"}, {"Rimborsi", "rimborso"}, {"Famiglia", "cuore"},
    {"Cedole e rendimenti", "investimenti"}, {"Vendite", "etichetta"}, {"Altre entrate", "monete"},
    {"Affitto", "casa"}, {"Bollette", "fulmine"}, {"Condominio", "casa"}, {"Internet casa", "wifi"},
    {"Arredamento e corredo", "divano"}, {"Spese iniziali e notaio", "documento"},
    {"Non classificato", "domanda"}, {"Varie", "puntini"},
}};

void aggiungiIconeCategorie(const QSqlDatabase &db, const Orologio &orologio)
{
    sql::eseguiDiretto(db, QStringLiteral("ALTER TABLE categoria ADD COLUMN icona TEXT"));

    const QString adesso = QString::fromStdString(orologio.istanteUtc());
    QSqlQuery query = sql::prepara(db, QStringLiteral(
        "UPDATE categoria SET icona = ?, aggiornato_il = ?"
        " WHERE nome = ? AND padre_id IS NOT NULL AND icona IS NULL"));
    for (const IconaIniziale &voce : iconeIniziali) {
        query.addBindValue(QString::fromUtf8(voce.icona));
        query.addBindValue(adesso);
        query.addBindValue(QString::fromUtf8(voce.categoria));
        sql::esegui(query);
    }
}

// --- Migrazione 6: salvadanai (M10) --------------------------------------------

void aggiungiSalvadanai(const QSqlDatabase &db, const Orologio &)
{
    const QString comuni = QStringLiteral(
        ", creato_il TEXT NOT NULL, aggiornato_il TEXT NOT NULL, eliminato_il TEXT");
    const QStringList istruzioni = {
        QStringLiteral(
            "CREATE TABLE salvadanaio("
            " id INTEGER PRIMARY KEY, uuid TEXT NOT NULL UNIQUE, nome TEXT NOT NULL,"
            " obiettivo_centesimi INTEGER CHECK(obiettivo_centesimi IS NULL OR obiettivo_centesimi > 0),"
            " data_obiettivo TEXT, icona TEXT, colore TEXT, concluso_il TEXT,"
            " movimento_id INTEGER REFERENCES movimento(id)%1)").arg(comuni),
        QStringLiteral(
            "CREATE TABLE quota_salvadanaio("
            " id INTEGER PRIMARY KEY, uuid TEXT NOT NULL UNIQUE,"
            " salvadanaio_id INTEGER NOT NULL REFERENCES salvadanaio(id), data TEXT NOT NULL,"
            " importo_centesimi INTEGER NOT NULL CHECK(importo_centesimi > 0), chi TEXT, nota TEXT%1)").arg(comuni),
        QStringLiteral("CREATE INDEX idx_quota_salvadanaio ON quota_salvadanaio(salvadanaio_id)"),
    };
    for (const QString &istruzione : istruzioni)
        sql::eseguiDiretto(db, istruzione);
}

// --- Migrazione 7: letture del contachilometri ---------------------------------

void aggiungiLettureKm(const QSqlDatabase &db, const Orologio &)
{
    sql::eseguiDiretto(db, QStringLiteral(
        "CREATE TABLE lettura_km("
        " id INTEGER PRIMARY KEY, uuid TEXT NOT NULL UNIQUE, data TEXT NOT NULL,"
        " km_totali INTEGER NOT NULL CHECK(km_totali > 0),"
        " creato_il TEXT NOT NULL, aggiornato_il TEXT NOT NULL, eliminato_il TEXT)"));
}

// --- Migrazione 8: categorie speciali e indici ----------------------------------
//
// meta_app ricorda l'uuid delle categorie Rimborsi e Carburante, che così restano
// riconosciute anche se rinominate. Se il nome iniziale non c'è più si guarda
// l'icona; se non si trova nulla la chiave non viene scritta.

void ricordaCategoriaSpeciale(const QSqlDatabase &db, const QString &adesso, const QString &chiave,
                              const QString &natura, const QString &nome, const QString &icona)
{
    QSqlQuery query = sql::prepara(db, QStringLiteral(
        "INSERT INTO meta_app(chiave, valore, creato_il, aggiornato_il)"
        " SELECT ?, uuid, ?, ? FROM categoria"
        " WHERE padre_id IS NOT NULL AND eliminato_il IS NULL AND natura = ?"
        " AND (lower(nome) = ? OR icona = ?)"
        " ORDER BY lower(nome) = ? DESC, archiviata, id LIMIT 1"));
    query.addBindValue(chiave);
    query.addBindValue(adesso);
    query.addBindValue(adesso);
    query.addBindValue(natura);
    query.addBindValue(nome);
    query.addBindValue(icona);
    query.addBindValue(nome);
    sql::esegui(query);
}

void aggiungiCategorieSpecialiEIndici(const QSqlDatabase &db, const Orologio &orologio)
{
    const QString adesso = QString::fromStdString(orologio.istanteUtc());
    ricordaCategoriaSpeciale(db, adesso, QStringLiteral("categoria_rimborsi"), QStringLiteral("entrata"),
                             QStringLiteral("rimborsi"), QStringLiteral("rimborso"));
    ricordaCategoriaSpeciale(db, adesso, QStringLiteral("categoria_carburante"), QStringLiteral("uscita"),
                             QStringLiteral("carburante"), QStringLiteral("carburante"));

    sql::eseguiDiretto(db, QStringLiteral("CREATE INDEX ix_movimento_rimborsa ON movimento(rimborsa_movimento_id)"));
    sql::eseguiDiretto(db, QStringLiteral("CREATE INDEX ix_rifornimento_movimento ON rifornimento(movimento_id)"));
}

// --- Elenco delle migrazioni ---------------------------------------------------

struct Migrazione
{
    int versione;
    void (*applica)(const QSqlDatabase &, const Orologio &);
};

// Aggiungere qui le nuove migrazioni, con versione crescente. Mai modificare
// una migrazione già rilasciata: si aggiunge una migrazione nuova.
constexpr std::array<Migrazione, 8> migrazioni{{
    {1, &schemaIniziale},
    {2, &datiIniziali},
    {3, &aggiungiEsclusioneDalPatrimonio},
    {4, &aggiungiCategorieImportazione},
    {5, &aggiungiIconeCategorie},
    {6, &aggiungiSalvadanai},
    {7, &aggiungiLettureKm},
    {8, &aggiungiCategorieSpecialiEIndici},
}};

} // namespace

int versioneSchemaAttesa()
{
    return migrazioni.back().versione;
}

int versioneSchema(const QSqlDatabase &db)
{
    QSqlQuery query = sql::prepara(db, QStringLiteral("PRAGMA user_version"));
    sql::esegui(query);
    return query.next() ? query.value(0).toInt() : 0;
}

int applicaMigrazioni(const QSqlDatabase &db, const Orologio &orologio)
{
    int versione = versioneSchema(db);
    if (versione > versioneSchemaAttesa())
        throw ErroreDati("Il database è della versione " + std::to_string(versione)
                         + ", più recente di quella gestita dall'app ("
                         + std::to_string(versioneSchemaAttesa()) + ").");

    QSqlDatabase connessione = db;
    for (const Migrazione &migrazione : migrazioni) {
        if (migrazione.versione <= versione)
            continue;
        if (!connessione.transaction())
            throw ErroreDati("Impossibile aprire la transazione della migrazione "
                             + std::to_string(migrazione.versione));
        try {
            migrazione.applica(db, orologio);
            sql::eseguiDiretto(db, QStringLiteral("PRAGMA user_version = %1").arg(migrazione.versione));
            if (!connessione.commit())
                throw ErroreDati("Commit della migrazione " + std::to_string(migrazione.versione) + " non riuscito");
        } catch (...) {
            connessione.rollback();
            throw;
        }
        versione = migrazione.versione;
    }
    return versione;
}

} // namespace bilancio
