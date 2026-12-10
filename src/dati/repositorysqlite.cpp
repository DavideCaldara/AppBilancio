#include "dati/repositorysqlite.h"

#include "dati/utilsql.h"
#include "dominio/investimenti.h"
#include "dominio/ricorrenze.h"

#include <QStringList>

namespace bilancio {

using namespace sql;

// ============================================================================
// Conti
// ============================================================================

namespace {

const QString colonneConto = QStringLiteral(
    "id, nome, tipo, valuta, saldo_apertura_centesimi, data_apertura, principale, archiviato,"
    " uuid, creato_il, aggiornato_il, eliminato_il");

Conto leggiConto(const QSqlQuery &q)
{
    Conto conto;
    conto.id = q.value(0).toLongLong();
    conto.nome = stringa(q.value(1));
    const std::string tipo = stringa(q.value(2));
    const auto tipoLetto = tipoContoDaTesto(tipo);
    if (!tipoLetto)
        throw ErroreDati("Tipo di conto sconosciuto: " + tipo);
    conto.tipo = *tipoLetto;
    conto.valuta = stringa(q.value(3));
    conto.saldoApertura = Denaro::daCentesimi(q.value(4).toLongLong());
    conto.dataApertura = dataOpzionale(q.value(5));
    conto.principale = q.value(6).toInt() != 0;
    conto.archiviato = q.value(7).toInt() != 0;
    conto.traccia = leggiTraccia(q, 8);
    return conto;
}

std::vector<Conto> leggiConti(QSqlQuery &q)
{
    esegui(q);
    std::vector<Conto> conti;
    while (q.next())
        conti.push_back(leggiConto(q));
    return conti;
}

template<typename T>
std::optional<T> primo(std::vector<T> elenco)
{
    if (elenco.empty())
        return std::nullopt;
    return std::move(elenco.front());
}

void legaCampiConto(QSqlQuery &q, const Conto &conto)
{
    q.addBindValue(testo(conto.nome));
    q.addBindValue(testo(testo(conto.tipo)));
    q.addBindValue(testo(conto.valuta));
    q.addBindValue(static_cast<qint64>(conto.saldoApertura.centesimi()));
    q.addBindValue(valore(conto.dataApertura));
    q.addBindValue(conto.principale ? 1 : 0);
    q.addBindValue(conto.archiviato ? 1 : 0);
}

} // namespace

std::vector<Conto> RepositorioContiSqlite::tutti()
{
    QSqlQuery q = prepara(m_db, QStringLiteral("SELECT %1 FROM conto WHERE eliminato_il IS NULL ORDER BY principale DESC, id").arg(colonneConto));
    return leggiConti(q);
}

std::optional<Conto> RepositorioContiSqlite::perId(Id id)
{
    QSqlQuery q = prepara(m_db, QStringLiteral("SELECT %1 FROM conto WHERE id = ? AND eliminato_il IS NULL").arg(colonneConto));
    q.addBindValue(static_cast<qint64>(id));
    return primo(leggiConti(q));
}

std::optional<Conto> RepositorioContiSqlite::principale()
{
    QSqlQuery q = prepara(m_db, QStringLiteral("SELECT %1 FROM conto WHERE principale = 1 AND eliminato_il IS NULL ORDER BY id LIMIT 1").arg(colonneConto));
    return primo(leggiConti(q));
}

void RepositorioContiSqlite::inserisci(Conto &conto)
{
    Tracciamento traccia = nuovaTraccia(m_orologio);
    QSqlQuery q = prepara(m_db, QStringLiteral(
        "INSERT INTO conto(nome, tipo, valuta, saldo_apertura_centesimi, data_apertura, principale, archiviato,"
        " uuid, creato_il, aggiornato_il) VALUES(?, ?, ?, ?, ?, ?, ?, ?, ?, ?)"));
    legaCampiConto(q, conto);
    q.addBindValue(testo(traccia.uuid));
    q.addBindValue(testo(traccia.creatoIl));
    q.addBindValue(testo(traccia.aggiornatoIl));
    esegui(q);
    conto.id = q.lastInsertId().toLongLong();
    conto.traccia = std::move(traccia);
}

void RepositorioContiSqlite::aggiorna(Conto &conto)
{
    const std::string adesso = m_orologio.istanteUtc();
    QSqlQuery q = prepara(m_db, QStringLiteral(
        "UPDATE conto SET nome = ?, tipo = ?, valuta = ?, saldo_apertura_centesimi = ?, data_apertura = ?,"
        " principale = ?, archiviato = ?, aggiornato_il = ? WHERE id = ?"));
    legaCampiConto(q, conto);
    q.addBindValue(testo(adesso));
    q.addBindValue(static_cast<qint64>(conto.id));
    esegui(q);
    if (q.numRowsAffected() != 1)
        throw ErroreDati("Conto da aggiornare non trovato: " + std::to_string(conto.id));
    conto.traccia.aggiornatoIl = adesso;
}

// ============================================================================
// Categorie
// ============================================================================

namespace {

const QString colonneCategoria = QStringLiteral(
    "c.id, c.padre_id, c.nome, c.colore, c.natura, c.ordine, c.archiviata,"
    " c.uuid, c.creato_il, c.aggiornato_il, c.eliminato_il, c.icona");

// Ordine: gruppi nel loro ordine, ciascuno seguito dalle sue categorie.
const QString ordineCategorie = QStringLiteral(
    " ORDER BY COALESCE(p.ordine, c.ordine), COALESCE(c.padre_id, c.id), c.padre_id IS NOT NULL, c.ordine, c.id");

Categoria leggiCategoria(const QSqlQuery &q)
{
    Categoria categoria;
    categoria.id = q.value(0).toLongLong();
    categoria.padreId = idOpzionale(q.value(1));
    categoria.nome = stringa(q.value(2));
    categoria.colore = testoOpzionale(q.value(3));
    const std::string natura = stringa(q.value(4));
    const auto naturaLetta = naturaDaTesto(natura);
    if (!naturaLetta)
        throw ErroreDati("Natura di categoria sconosciuta: " + natura);
    categoria.natura = *naturaLetta;
    categoria.ordine = q.value(5).toInt();
    categoria.archiviata = q.value(6).toInt() != 0;
    categoria.traccia = leggiTraccia(q, 7);
    categoria.icona = testoOpzionale(q.value(11));
    return categoria;
}

std::vector<Categoria> leggiCategorie(QSqlQuery &q)
{
    esegui(q);
    std::vector<Categoria> categorie;
    while (q.next())
        categorie.push_back(leggiCategoria(q));
    return categorie;
}

void legaCampiCategoria(QSqlQuery &q, const Categoria &categoria)
{
    q.addBindValue(valore(categoria.padreId));
    q.addBindValue(testo(categoria.nome));
    q.addBindValue(valore(categoria.colore));
    q.addBindValue(testo(testo(categoria.natura)));
    q.addBindValue(categoria.ordine);
    q.addBindValue(categoria.archiviata ? 1 : 0);
    q.addBindValue(valore(categoria.icona));
}

} // namespace

std::vector<Categoria> RepositorioCategorieSqlite::tutte(bool includiArchiviate)
{
    QString testoQuery = QStringLiteral(
        "SELECT %1 FROM categoria c LEFT JOIN categoria p ON p.id = c.padre_id WHERE c.eliminato_il IS NULL").arg(colonneCategoria);
    if (!includiArchiviate)
        testoQuery += QStringLiteral(" AND c.archiviata = 0");
    QSqlQuery q = prepara(m_db, testoQuery + ordineCategorie);
    return leggiCategorie(q);
}

std::optional<Categoria> RepositorioCategorieSqlite::perId(Id id)
{
    QSqlQuery q = prepara(m_db, QStringLiteral(
        "SELECT %1 FROM categoria c LEFT JOIN categoria p ON p.id = c.padre_id"
        " WHERE c.id = ? AND c.eliminato_il IS NULL").arg(colonneCategoria));
    q.addBindValue(static_cast<qint64>(id));
    return primo(leggiCategorie(q));
}

void RepositorioCategorieSqlite::inserisci(Categoria &categoria)
{
    Tracciamento traccia = nuovaTraccia(m_orologio);
    QSqlQuery q = prepara(m_db, QStringLiteral(
        "INSERT INTO categoria(padre_id, nome, colore, natura, ordine, archiviata, icona, uuid, creato_il, aggiornato_il)"
        " VALUES(?, ?, ?, ?, ?, ?, ?, ?, ?, ?)"));
    legaCampiCategoria(q, categoria);
    q.addBindValue(testo(traccia.uuid));
    q.addBindValue(testo(traccia.creatoIl));
    q.addBindValue(testo(traccia.aggiornatoIl));
    esegui(q);
    categoria.id = q.lastInsertId().toLongLong();
    categoria.traccia = std::move(traccia);
}

void RepositorioCategorieSqlite::aggiorna(Categoria &categoria)
{
    const std::string adesso = m_orologio.istanteUtc();
    QSqlQuery q = prepara(m_db, QStringLiteral(
        "UPDATE categoria SET padre_id = ?, nome = ?, colore = ?, natura = ?, ordine = ?, archiviata = ?, icona = ?,"
        " aggiornato_il = ? WHERE id = ?"));
    legaCampiCategoria(q, categoria);
    q.addBindValue(testo(adesso));
    q.addBindValue(static_cast<qint64>(categoria.id));
    esegui(q);
    if (q.numRowsAffected() != 1)
        throw ErroreDati("Categoria da aggiornare non trovata: " + std::to_string(categoria.id));
    categoria.traccia.aggiornatoIl = adesso;
}

void RepositorioCategorieSqlite::elimina(Id id)
{
    const QString adesso = testo(m_orologio.istanteUtc());
    QSqlQuery q = prepara(m_db, QStringLiteral(
        "UPDATE categoria SET eliminato_il = ?, aggiornato_il = ? WHERE id = ? AND eliminato_il IS NULL"));
    q.addBindValue(adesso);
    q.addBindValue(adesso);
    q.addBindValue(static_cast<qint64>(id));
    esegui(q);
    if (q.numRowsAffected() != 1)
        throw ErroreDati("Categoria da eliminare non trovata: " + std::to_string(id));
}

bool RepositorioCategorieSqlite::inUso(Id id)
{
    QSqlQuery q = prepara(m_db, QStringLiteral(
        "SELECT EXISTS(SELECT 1 FROM movimento WHERE categoria_id = ?)"
        " OR EXISTS(SELECT 1 FROM regola_ricorrente WHERE categoria_id = ? AND eliminato_il IS NULL)"));
    q.addBindValue(static_cast<qint64>(id));
    q.addBindValue(static_cast<qint64>(id));
    esegui(q);
    return q.next() && q.value(0).toBool();
}

std::optional<Id> RepositorioCategorieSqlite::speciale(CategoriaSpeciale ruolo)
{
    QSqlQuery q = prepara(m_db, QStringLiteral(
        "SELECT c.id FROM meta_app m JOIN categoria c ON c.uuid = m.valore"
        " WHERE m.chiave = ? AND c.padre_id IS NOT NULL AND c.eliminato_il IS NULL"));
    q.addBindValue(ruolo == CategoriaSpeciale::Rimborsi ? QStringLiteral("categoria_rimborsi")
                                                        : QStringLiteral("categoria_carburante"));
    esegui(q);
    if (!q.next())
        return std::nullopt;
    return static_cast<Id>(q.value(0).toLongLong());
}

// ============================================================================
// Movimenti
// ============================================================================

namespace {

const QString colonneMovimento = QStringLiteral(
    "id, data, importo_centesimi, tipo, conto_id, conto_destinazione_id, categoria_id, strumento_id,"
    " descrizione, nota, rimborsa_movimento_id, esclusa_dalle_statistiche, regola_ricorrente_id,"
    " uuid, creato_il, aggiornato_il, eliminato_il");

const QString ordineMovimenti = QStringLiteral(" ORDER BY data DESC, id DESC");

Movimento leggiMovimento(const QSqlQuery &q)
{
    Movimento movimento;
    movimento.id = q.value(0).toLongLong();
    movimento.data = data(q.value(1));
    movimento.importo = Denaro::daCentesimi(q.value(2).toLongLong());
    const std::string tipo = stringa(q.value(3));
    const auto tipoLetto = tipoMovimentoDaTesto(tipo);
    if (!tipoLetto)
        throw ErroreDati("Tipo di movimento sconosciuto: " + tipo);
    movimento.tipo = *tipoLetto;
    movimento.contoId = idOpzionale(q.value(4));
    movimento.contoDestinazioneId = idOpzionale(q.value(5));
    movimento.categoriaId = idOpzionale(q.value(6));
    movimento.strumentoId = idOpzionale(q.value(7));
    movimento.descrizione = stringa(q.value(8));
    movimento.nota = testoOpzionale(q.value(9));
    movimento.rimborsaMovimentoId = idOpzionale(q.value(10));
    movimento.esclusaDalleStatistiche = q.value(11).toInt() != 0;
    movimento.regolaRicorrenteId = idOpzionale(q.value(12));
    movimento.traccia = leggiTraccia(q, 13);
    return movimento;
}

std::vector<Movimento> leggiMovimenti(QSqlQuery &q)
{
    esegui(q);
    std::vector<Movimento> movimenti;
    while (q.next())
        movimenti.push_back(leggiMovimento(q));
    return movimenti;
}

// «?,?,?»: un segnaposto per ogni valore di un IN (...).
QString segnaposto(std::size_t quanti)
{
    QStringList elenco;
    for (std::size_t i = 0; i < quanti; ++i)
        elenco << QStringLiteral("?");
    return elenco.join(u',');
}

void legaCampiMovimento(QSqlQuery &q, const Movimento &movimento)
{
    q.addBindValue(testo(movimento.data.iso()));
    q.addBindValue(static_cast<qint64>(movimento.importo.centesimi()));
    q.addBindValue(testo(testo(movimento.tipo)));
    q.addBindValue(valore(movimento.contoId));
    q.addBindValue(valore(movimento.contoDestinazioneId));
    q.addBindValue(valore(movimento.categoriaId));
    q.addBindValue(valore(movimento.strumentoId));
    q.addBindValue(testo(movimento.descrizione));
    q.addBindValue(valore(movimento.nota));
    q.addBindValue(valore(movimento.rimborsaMovimentoId));
    q.addBindValue(movimento.esclusaDalleStatistiche ? 1 : 0);
    q.addBindValue(valore(movimento.regolaRicorrenteId));
}

} // namespace

std::optional<Movimento> RepositorioMovimentiSqlite::perId(Id id)
{
    QSqlQuery q = prepara(m_db, QStringLiteral("SELECT %1 FROM movimento WHERE id = ? AND eliminato_il IS NULL").arg(colonneMovimento));
    q.addBindValue(static_cast<qint64>(id));
    return primo(leggiMovimenti(q));
}

std::vector<Movimento> RepositorioMovimentiSqlite::perIds(std::span<const Id> ids)
{
    if (ids.empty())
        return {};
    QSqlQuery q = prepara(m_db, QStringLiteral(
        "SELECT %1 FROM movimento WHERE id IN (%2) AND eliminato_il IS NULL")
            .arg(colonneMovimento, segnaposto(ids.size())) + ordineMovimenti);
    for (Id id : ids)
        q.addBindValue(static_cast<qint64>(id));
    return leggiMovimenti(q);
}

std::vector<Movimento> RepositorioMovimentiSqlite::nelPeriodo(Data da, Data a)
{
    QSqlQuery q = prepara(m_db, QStringLiteral(
        "SELECT %1 FROM movimento WHERE data >= ? AND data <= ? AND eliminato_il IS NULL").arg(colonneMovimento) + ordineMovimenti);
    q.addBindValue(testo(da.iso()));
    q.addBindValue(testo(a.iso()));
    return leggiMovimenti(q);
}

std::vector<Movimento> RepositorioMovimentiSqlite::finoA(Data a)
{
    QSqlQuery q = prepara(m_db, QStringLiteral(
        "SELECT %1 FROM movimento WHERE data <= ? AND eliminato_il IS NULL").arg(colonneMovimento) + ordineMovimenti);
    q.addBindValue(testo(a.iso()));
    return leggiMovimenti(q);
}

std::vector<Movimento> RepositorioMovimentiSqlite::trasferimentiFinoA(Data a)
{
    QSqlQuery q = prepara(m_db, QStringLiteral(
        "SELECT %1 FROM movimento WHERE tipo = 'trasferimento' AND data <= ? AND eliminato_il IS NULL")
            .arg(colonneMovimento) + ordineMovimenti);
    q.addBindValue(testo(a.iso()));
    return leggiMovimenti(q);
}

Denaro RepositorioMovimentiSqlite::effettoFinoA(Id contoId, Data a)
{
    // Stesse regole di effettoSulConto() nel dominio. Un trasferimento può avere
    // il conto sia come origine sia come destinazione: i due effetti si sommano.
    QSqlQuery q = prepara(m_db, QStringLiteral(
        "SELECT COALESCE(SUM("
        " CASE WHEN conto_id = ? THEN"
        "  CASE WHEN tipo = 'entrata' THEN importo_centesimi ELSE -importo_centesimi END"
        " ELSE 0 END"
        " + CASE WHEN tipo = 'trasferimento' AND conto_destinazione_id = ? THEN importo_centesimi ELSE 0 END"
        "), 0) FROM movimento WHERE data <= ? AND eliminato_il IS NULL"));
    q.addBindValue(static_cast<qint64>(contoId));
    q.addBindValue(static_cast<qint64>(contoId));
    q.addBindValue(testo(a.iso()));
    esegui(q);
    return q.next() ? Denaro::daCentesimi(q.value(0).toLongLong()) : Denaro{};
}

std::vector<Movimento> RepositorioMovimentiSqlite::rimborsiDi(std::span<const Id> idSpese)
{
    if (idSpese.empty())
        return {};
    QSqlQuery q = prepara(m_db, QStringLiteral(
        "SELECT %1 FROM movimento WHERE rimborsa_movimento_id IN (%2) AND eliminato_il IS NULL")
            .arg(colonneMovimento, segnaposto(idSpese.size())) + ordineMovimenti);
    for (Id id : idSpese)
        q.addBindValue(static_cast<qint64>(id));
    return leggiMovimenti(q);
}

void RepositorioMovimentiSqlite::inserisci(Movimento &movimento)
{
    Tracciamento traccia = nuovaTraccia(m_orologio);
    QSqlQuery q = prepara(m_db, QStringLiteral(
        "INSERT INTO movimento(data, importo_centesimi, tipo, conto_id, conto_destinazione_id, categoria_id,"
        " strumento_id, descrizione, nota, rimborsa_movimento_id, esclusa_dalle_statistiche, regola_ricorrente_id,"
        " uuid, creato_il, aggiornato_il) VALUES(?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)"));
    legaCampiMovimento(q, movimento);
    q.addBindValue(testo(traccia.uuid));
    q.addBindValue(testo(traccia.creatoIl));
    q.addBindValue(testo(traccia.aggiornatoIl));
    esegui(q);
    movimento.id = q.lastInsertId().toLongLong();
    movimento.traccia = std::move(traccia);
}

void RepositorioMovimentiSqlite::aggiorna(Movimento &movimento)
{
    const std::string adesso = m_orologio.istanteUtc();
    QSqlQuery q = prepara(m_db, QStringLiteral(
        "UPDATE movimento SET data = ?, importo_centesimi = ?, tipo = ?, conto_id = ?, conto_destinazione_id = ?,"
        " categoria_id = ?, strumento_id = ?, descrizione = ?, nota = ?, rimborsa_movimento_id = ?,"
        " esclusa_dalle_statistiche = ?, regola_ricorrente_id = ?, aggiornato_il = ?"
        " WHERE id = ? AND eliminato_il IS NULL"));
    legaCampiMovimento(q, movimento);
    q.addBindValue(testo(adesso));
    q.addBindValue(static_cast<qint64>(movimento.id));
    esegui(q);
    if (q.numRowsAffected() != 1)
        throw ErroreDati("Movimento da aggiornare non trovato: " + std::to_string(movimento.id));
    movimento.traccia.aggiornatoIl = adesso;
}

void RepositorioMovimentiSqlite::elimina(Id id)
{
    const QString adesso = testo(m_orologio.istanteUtc());
    QSqlQuery q = prepara(m_db, QStringLiteral(
        "UPDATE movimento SET eliminato_il = ?, aggiornato_il = ? WHERE id = ? AND eliminato_il IS NULL"));
    q.addBindValue(adesso);
    q.addBindValue(adesso);
    q.addBindValue(static_cast<qint64>(id));
    esegui(q);
    if (q.numRowsAffected() != 1)
        throw ErroreDati("Movimento da eliminare non trovato: " + std::to_string(id));
}

void RepositorioMovimentiSqlite::ripristina(Id id)
{
    QSqlQuery q = prepara(m_db, QStringLiteral(
        "UPDATE movimento SET eliminato_il = NULL, aggiornato_il = ? WHERE id = ? AND eliminato_il IS NOT NULL"));
    q.addBindValue(testo(m_orologio.istanteUtc()));
    q.addBindValue(static_cast<qint64>(id));
    esegui(q);
    if (q.numRowsAffected() != 1)
        throw ErroreDati("Movimento da ripristinare non trovato: " + std::to_string(id));
}

int RepositorioMovimentiSqlite::conteggio()
{
    QSqlQuery q = prepara(m_db, QStringLiteral("SELECT COUNT(*) FROM movimento WHERE eliminato_il IS NULL"));
    esegui(q);
    return q.next() ? q.value(0).toInt() : 0;
}

std::vector<DescrizioneUsata> RepositorioMovimentiSqlite::descrizioniUsate(std::string_view testoCercato, int limite)
{
    // Caratteri speciali di LIKE resi letterali.
    QString cercato = testo(testoCercato).trimmed();
    cercato.replace(u'\\', QStringLiteral("\\\\")).replace(u'%', QStringLiteral("\\%")).replace(u'_', QStringLiteral("\\_"));

    // Per ogni descrizione (senza distinguere maiuscole e minuscole) si prende
    // l'ultimo movimento: da lì vengono categoria e importo abituale.
    QSqlQuery q = prepara(m_db, QStringLiteral(
        "WITH usate AS ("
        "  SELECT lower(descrizione) AS chiave, COUNT(*) AS utilizzi,"
        "         MAX(data || printf('%010d', id)) AS ultimo"
        "  FROM movimento"
        "  WHERE eliminato_il IS NULL AND descrizione <> '' AND descrizione LIKE ? ESCAPE '\\'"
        "  GROUP BY lower(descrizione))"
        " SELECT m.descrizione, m.tipo, m.categoria_id, m.importo_centesimi, u.utilizzi"
        " FROM usate u JOIN movimento m ON m.data || printf('%010d', m.id) = u.ultimo"
        " ORDER BY (u.chiave LIKE ? ESCAPE '\\') DESC, u.utilizzi DESC, u.ultimo DESC"
        " LIMIT ?"));
    q.addBindValue(QStringLiteral("%") + cercato + QStringLiteral("%"));
    q.addBindValue(cercato + QStringLiteral("%"));
    q.addBindValue(limite);
    esegui(q);

    std::vector<DescrizioneUsata> risultato;
    while (q.next()) {
        DescrizioneUsata voce;
        voce.descrizione = stringa(q.value(0));
        voce.tipo = tipoMovimentoDaTesto(stringa(q.value(1))).value_or(TipoMovimento::Uscita);
        voce.categoriaId = idOpzionale(q.value(2));
        voce.ultimoImporto = Denaro::daCentesimi(q.value(3).toLongLong());
        voce.utilizzi = q.value(4).toInt();
        risultato.push_back(std::move(voce));
    }
    return risultato;
}

std::vector<UtilizzoCategoria> RepositorioMovimentiSqlite::utilizzoCategorie(Data da)
{
    QSqlQuery q = prepara(m_db, QStringLiteral(
        "SELECT categoria_id, COUNT(*) FROM movimento"
        " WHERE eliminato_il IS NULL AND categoria_id IS NOT NULL AND data >= ?"
        " GROUP BY categoria_id"));
    q.addBindValue(testo(da.iso()));
    esegui(q);
    std::vector<UtilizzoCategoria> risultato;
    while (q.next())
        risultato.push_back({q.value(0).toLongLong(), q.value(1).toInt()});
    return risultato;
}

// ============================================================================
// Regole ricorrenti
// ============================================================================

namespace {

const QString colonneRegola = QStringLiteral(
    "id, nome, tipo, importo_centesimi, conto_id, conto_destinazione_id, categoria_id, strumento_id,"
    " descrizione, frequenza, intervallo, giorno_del_mese, giorno_settimana, data_inizio, data_fine,"
    " prossima_scadenza, modalita, attiva, uuid, creato_il, aggiornato_il, eliminato_il");

std::optional<int> interoOpzionale(const QVariant &valore)
{
    if (valore.isNull())
        return std::nullopt;
    return valore.toInt();
}

QVariant valoreIntero(const std::optional<int> &valore)
{
    return valore ? QVariant(*valore) : QVariant();
}

RegolaRicorrente leggiRegola(const QSqlQuery &q)
{
    RegolaRicorrente r;
    r.id = q.value(0).toLongLong();
    r.nome = stringa(q.value(1));
    r.tipo = tipoMovimentoDaTesto(stringa(q.value(2))).value_or(TipoMovimento::Uscita);
    r.importo = Denaro::daCentesimi(q.value(3).toLongLong());
    r.contoId = idOpzionale(q.value(4));
    r.contoDestinazioneId = idOpzionale(q.value(5));
    r.categoriaId = idOpzionale(q.value(6));
    r.strumentoId = idOpzionale(q.value(7));
    r.descrizione = stringa(q.value(8));
    r.frequenza = frequenzaDaTesto(stringa(q.value(9))).value_or(Frequenza::Mensile);
    r.intervallo = q.value(10).toInt();
    r.giornoDelMese = interoOpzionale(q.value(11));
    r.giornoSettimana = interoOpzionale(q.value(12));
    r.dataInizio = data(q.value(13));
    r.dataFine = dataOpzionale(q.value(14));
    r.prossimaScadenza = data(q.value(15));
    r.modalita = modalitaDaTesto(stringa(q.value(16))).value_or(ModalitaRicorrenza::Automatica);
    r.attiva = q.value(17).toInt() != 0;
    r.traccia = leggiTraccia(q, 18);
    return r;
}

std::vector<RegolaRicorrente> leggiRegole(QSqlQuery &q)
{
    esegui(q);
    std::vector<RegolaRicorrente> regole;
    while (q.next())
        regole.push_back(leggiRegola(q));
    return regole;
}

void legaCampiRegola(QSqlQuery &q, const RegolaRicorrente &r)
{
    q.addBindValue(testo(r.nome));
    q.addBindValue(testo(testo(r.tipo)));
    q.addBindValue(static_cast<qint64>(r.importo.centesimi()));
    q.addBindValue(valore(r.contoId));
    q.addBindValue(valore(r.contoDestinazioneId));
    q.addBindValue(valore(r.categoriaId));
    q.addBindValue(valore(r.strumentoId));
    q.addBindValue(testo(r.descrizione));
    q.addBindValue(testo(testo(r.frequenza)));
    q.addBindValue(r.intervallo);
    q.addBindValue(valoreIntero(r.giornoDelMese));
    q.addBindValue(valoreIntero(r.giornoSettimana));
    q.addBindValue(testo(r.dataInizio.iso()));
    q.addBindValue(valore(r.dataFine));
    q.addBindValue(testo(r.prossimaScadenza.iso()));
    q.addBindValue(testo(testo(r.modalita)));
    q.addBindValue(r.attiva ? 1 : 0);
}

} // namespace

std::vector<RegolaRicorrente> RepositorioRegoleSqlite::tutte()
{
    QSqlQuery q = prepara(m_db, QStringLiteral(
        "SELECT %1 FROM regola_ricorrente WHERE eliminato_il IS NULL ORDER BY attiva DESC, prossima_scadenza, nome").arg(colonneRegola));
    return leggiRegole(q);
}

std::optional<RegolaRicorrente> RepositorioRegoleSqlite::perId(Id id)
{
    QSqlQuery q = prepara(m_db, QStringLiteral(
        "SELECT %1 FROM regola_ricorrente WHERE id = ? AND eliminato_il IS NULL").arg(colonneRegola));
    q.addBindValue(static_cast<qint64>(id));
    std::vector<RegolaRicorrente> regole = leggiRegole(q);
    if (regole.empty())
        return std::nullopt;
    return regole.front();
}

void RepositorioRegoleSqlite::inserisci(RegolaRicorrente &regola)
{
    Tracciamento traccia = nuovaTraccia(m_orologio);
    QSqlQuery q = prepara(m_db, QStringLiteral(
        "INSERT INTO regola_ricorrente(nome, tipo, importo_centesimi, conto_id, conto_destinazione_id,"
        " categoria_id, strumento_id, descrizione, frequenza, intervallo, giorno_del_mese, giorno_settimana,"
        " data_inizio, data_fine, prossima_scadenza, modalita, attiva, uuid, creato_il, aggiornato_il)"
        " VALUES(?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)"));
    legaCampiRegola(q, regola);
    q.addBindValue(testo(traccia.uuid));
    q.addBindValue(testo(traccia.creatoIl));
    q.addBindValue(testo(traccia.aggiornatoIl));
    esegui(q);
    regola.id = q.lastInsertId().toLongLong();
    regola.traccia = std::move(traccia);
}

void RepositorioRegoleSqlite::aggiorna(RegolaRicorrente &regola)
{
    const std::string adesso = m_orologio.istanteUtc();
    QSqlQuery q = prepara(m_db, QStringLiteral(
        "UPDATE regola_ricorrente SET nome = ?, tipo = ?, importo_centesimi = ?, conto_id = ?,"
        " conto_destinazione_id = ?, categoria_id = ?, strumento_id = ?, descrizione = ?, frequenza = ?,"
        " intervallo = ?, giorno_del_mese = ?, giorno_settimana = ?, data_inizio = ?, data_fine = ?,"
        " prossima_scadenza = ?, modalita = ?, attiva = ?, aggiornato_il = ?"
        " WHERE id = ? AND eliminato_il IS NULL"));
    legaCampiRegola(q, regola);
    q.addBindValue(testo(adesso));
    q.addBindValue(static_cast<qint64>(regola.id));
    esegui(q);
    if (q.numRowsAffected() != 1)
        throw ErroreDati("Regola da aggiornare non trovata: " + std::to_string(regola.id));
    regola.traccia.aggiornatoIl = adesso;
}

void RepositorioRegoleSqlite::elimina(Id id)
{
    const QString adesso = testo(m_orologio.istanteUtc());
    QSqlQuery q = prepara(m_db, QStringLiteral(
        "UPDATE regola_ricorrente SET eliminato_il = ?, aggiornato_il = ? WHERE id = ? AND eliminato_il IS NULL"));
    q.addBindValue(adesso);
    q.addBindValue(adesso);
    q.addBindValue(static_cast<qint64>(id));
    esegui(q);
    if (q.numRowsAffected() != 1)
        throw ErroreDati("Regola da eliminare non trovata: " + std::to_string(id));
}

// ============================================================================
// Occorrenze delle regole ricorrenti
// ============================================================================

namespace {

OccorrenzaRicorrente leggiOccorrenza(const QSqlQuery &q)
{
    OccorrenzaRicorrente o;
    o.id = q.value(0).toLongLong();
    o.regolaId = q.value(1).toLongLong();
    o.scadenza = data(q.value(2));
    o.stato = statoOccorrenzaDaTesto(stringa(q.value(3))).value_or(StatoOccorrenza::InAttesa);
    o.movimentoId = idOpzionale(q.value(4));
    o.traccia.creatoIl = stringa(q.value(5));
    o.traccia.aggiornatoIl = stringa(q.value(6));
    o.traccia.eliminatoIl = testoOpzionale(q.value(7));
    return o;
}

const QString colonneOccorrenza = QStringLiteral(
    "id, regola_id, scadenza, stato, movimento_id, creato_il, aggiornato_il, eliminato_il");

} // namespace

bool RepositorioOccorrenzeSqlite::esiste(Id regolaId, Data scadenza)
{
    QSqlQuery q = prepara(m_db, QStringLiteral(
        "SELECT COUNT(*) FROM occorrenza_ricorrente WHERE regola_id = ? AND scadenza = ?"));
    q.addBindValue(static_cast<qint64>(regolaId));
    q.addBindValue(testo(scadenza.iso()));
    esegui(q);
    return q.next() && q.value(0).toInt() > 0;
}

std::optional<OccorrenzaRicorrente> RepositorioOccorrenzeSqlite::perId(Id id)
{
    QSqlQuery q = prepara(m_db, QStringLiteral(
        "SELECT %1 FROM occorrenza_ricorrente WHERE id = ? AND eliminato_il IS NULL").arg(colonneOccorrenza));
    q.addBindValue(static_cast<qint64>(id));
    esegui(q);
    if (!q.next())
        return std::nullopt;
    return leggiOccorrenza(q);
}

std::vector<OccorrenzaRicorrente> RepositorioOccorrenzeSqlite::inAttesa()
{
    QSqlQuery q = prepara(m_db, QStringLiteral(
        "SELECT %1 FROM occorrenza_ricorrente WHERE stato = 'in_attesa' AND eliminato_il IS NULL"
        " ORDER BY scadenza, id").arg(colonneOccorrenza));
    esegui(q);
    std::vector<OccorrenzaRicorrente> risultato;
    while (q.next())
        risultato.push_back(leggiOccorrenza(q));
    return risultato;
}

void RepositorioOccorrenzeSqlite::inserisci(OccorrenzaRicorrente &occorrenza)
{
    const std::string adesso = m_orologio.istanteUtc();
    QSqlQuery q = prepara(m_db, QStringLiteral(
        "INSERT INTO occorrenza_ricorrente(regola_id, scadenza, stato, movimento_id, creato_il, aggiornato_il)"
        " VALUES(?, ?, ?, ?, ?, ?)"));
    q.addBindValue(static_cast<qint64>(occorrenza.regolaId));
    q.addBindValue(testo(occorrenza.scadenza.iso()));
    q.addBindValue(testo(testo(occorrenza.stato)));
    q.addBindValue(valore(occorrenza.movimentoId));
    q.addBindValue(testo(adesso));
    q.addBindValue(testo(adesso));
    esegui(q);
    occorrenza.id = q.lastInsertId().toLongLong();
    occorrenza.traccia.creatoIl = adesso;
    occorrenza.traccia.aggiornatoIl = adesso;
}

void RepositorioOccorrenzeSqlite::aggiornaStato(Id id, StatoOccorrenza stato, std::optional<Id> movimentoId)
{
    QSqlQuery q = prepara(m_db, QStringLiteral(
        "UPDATE occorrenza_ricorrente SET stato = ?, movimento_id = ?, aggiornato_il = ? WHERE id = ?"));
    q.addBindValue(testo(testo(stato)));
    q.addBindValue(valore(movimentoId));
    q.addBindValue(testo(m_orologio.istanteUtc()));
    q.addBindValue(static_cast<qint64>(id));
    esegui(q);
    if (q.numRowsAffected() != 1)
        throw ErroreDati("Occorrenza non trovata: " + std::to_string(id));
}

// ============================================================================
// Strumenti di investimento
// ============================================================================

namespace {

const QString colonneStrumento = QStringLiteral(
    "id, nome, tipo, custodia, identificativo, versato_iniziale_centesimi, data_apertura, archiviato, escluso_dal_patrimonio,"
    " uuid, creato_il, aggiornato_il, eliminato_il");

Strumento leggiStrumento(const QSqlQuery &q)
{
    Strumento s;
    s.id = q.value(0).toLongLong();
    s.nome = stringa(q.value(1));
    s.tipo = tipoStrumentoDaTesto(stringa(q.value(2))).value_or(TipoStrumento::Altro);
    s.custodia = custodiaDaTesto(stringa(q.value(3))).value_or(Custodia::ContoInvestimenti);
    s.identificativo = testoOpzionale(q.value(4));
    s.versatoIniziale = Denaro::daCentesimi(q.value(5).toLongLong());
    s.dataApertura = dataOpzionale(q.value(6));
    s.archiviato = q.value(7).toInt() != 0;
    s.esclusoDalPatrimonio = q.value(8).toInt() != 0;
    s.traccia = leggiTraccia(q, 9);
    return s;
}

void legaCampiStrumento(QSqlQuery &q, const Strumento &s)
{
    q.addBindValue(testo(s.nome));
    q.addBindValue(testo(testo(s.tipo)));
    q.addBindValue(testo(testo(s.custodia)));
    q.addBindValue(valore(s.identificativo));
    q.addBindValue(static_cast<qint64>(s.versatoIniziale.centesimi()));
    q.addBindValue(valore(s.dataApertura));
    q.addBindValue(s.archiviato ? 1 : 0);
    q.addBindValue(s.esclusoDalPatrimonio ? 1 : 0);
}

} // namespace

std::vector<Strumento> RepositorioStrumentiSqlite::tutti(bool includiArchiviati)
{
    QSqlQuery q = prepara(m_db, QStringLiteral("SELECT %1 FROM strumento WHERE eliminato_il IS NULL%2 ORDER BY archiviato, nome COLLATE NOCASE")
                                    .arg(colonneStrumento, includiArchiviati ? QString() : QStringLiteral(" AND archiviato = 0")));
    esegui(q);
    std::vector<Strumento> strumenti;
    while (q.next())
        strumenti.push_back(leggiStrumento(q));
    return strumenti;
}

std::optional<Strumento> RepositorioStrumentiSqlite::perId(Id id)
{
    QSqlQuery q = prepara(m_db, QStringLiteral("SELECT %1 FROM strumento WHERE id = ? AND eliminato_il IS NULL").arg(colonneStrumento));
    q.addBindValue(static_cast<qint64>(id));
    esegui(q);
    if (!q.next())
        return std::nullopt;
    return leggiStrumento(q);
}

void RepositorioStrumentiSqlite::inserisci(Strumento &strumento)
{
    Tracciamento traccia = nuovaTraccia(m_orologio);
    QSqlQuery q = prepara(m_db, QStringLiteral(
        "INSERT INTO strumento(nome, tipo, custodia, identificativo, versato_iniziale_centesimi, data_apertura,"
        " archiviato, escluso_dal_patrimonio, uuid, creato_il, aggiornato_il) VALUES(?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)"));
    legaCampiStrumento(q, strumento);
    q.addBindValue(testo(traccia.uuid));
    q.addBindValue(testo(traccia.creatoIl));
    q.addBindValue(testo(traccia.aggiornatoIl));
    esegui(q);
    strumento.id = q.lastInsertId().toLongLong();
    strumento.traccia = std::move(traccia);
}

void RepositorioStrumentiSqlite::aggiorna(Strumento &strumento)
{
    const std::string adesso = m_orologio.istanteUtc();
    QSqlQuery q = prepara(m_db, QStringLiteral(
        "UPDATE strumento SET nome = ?, tipo = ?, custodia = ?, identificativo = ?, versato_iniziale_centesimi = ?,"
        " data_apertura = ?, archiviato = ?, escluso_dal_patrimonio = ?, aggiornato_il = ? WHERE id = ? AND eliminato_il IS NULL"));
    legaCampiStrumento(q, strumento);
    q.addBindValue(testo(adesso));
    q.addBindValue(static_cast<qint64>(strumento.id));
    esegui(q);
    if (q.numRowsAffected() != 1)
        throw ErroreDati("Strumento da aggiornare non trovato: " + std::to_string(strumento.id));
    strumento.traccia.aggiornatoIl = adesso;
}

// ============================================================================
// Valutazioni degli strumenti
// ============================================================================

namespace {

const QString colonneValutazione = QStringLiteral(
    "id, strumento_id, data, valore_centesimi, uuid, creato_il, aggiornato_il, eliminato_il");

std::vector<Valutazione> leggiValutazioni(QSqlQuery &q)
{
    esegui(q);
    std::vector<Valutazione> valutazioni;
    while (q.next()) {
        Valutazione v;
        v.id = q.value(0).toLongLong();
        v.strumentoId = q.value(1).toLongLong();
        v.data = data(q.value(2));
        v.valore = Denaro::daCentesimi(q.value(3).toLongLong());
        v.traccia = leggiTraccia(q, 4);
        valutazioni.push_back(std::move(v));
    }
    return valutazioni;
}

} // namespace

std::vector<Valutazione> RepositorioValutazioniSqlite::tutte()
{
    QSqlQuery q = prepara(m_db, QStringLiteral("SELECT %1 FROM valutazione WHERE eliminato_il IS NULL ORDER BY strumento_id, data DESC").arg(colonneValutazione));
    return leggiValutazioni(q);
}

std::vector<Valutazione> RepositorioValutazioniSqlite::delloStrumento(Id strumentoId)
{
    QSqlQuery q = prepara(m_db, QStringLiteral(
        "SELECT %1 FROM valutazione WHERE strumento_id = ? AND eliminato_il IS NULL ORDER BY data DESC").arg(colonneValutazione));
    q.addBindValue(static_cast<qint64>(strumentoId));
    return leggiValutazioni(q);
}

void RepositorioValutazioniSqlite::salva(Valutazione &valutazione)
{
    // Una sola valutazione per strumento e data: se c'è già (anche eliminata) si aggiorna.
    Tracciamento traccia = nuovaTraccia(m_orologio);
    QSqlQuery q = prepara(m_db, QStringLiteral(
        "INSERT INTO valutazione(strumento_id, data, valore_centesimi, uuid, creato_il, aggiornato_il)"
        " VALUES(?, ?, ?, ?, ?, ?)"
        " ON CONFLICT(strumento_id, data) DO UPDATE SET valore_centesimi = excluded.valore_centesimi,"
        " aggiornato_il = excluded.aggiornato_il, eliminato_il = NULL"));
    q.addBindValue(static_cast<qint64>(valutazione.strumentoId));
    q.addBindValue(testo(valutazione.data.iso()));
    q.addBindValue(static_cast<qint64>(valutazione.valore.centesimi()));
    q.addBindValue(testo(traccia.uuid));
    q.addBindValue(testo(traccia.creatoIl));
    q.addBindValue(testo(traccia.aggiornatoIl));
    esegui(q);

    QSqlQuery letta = prepara(m_db, QStringLiteral(
        "SELECT %1 FROM valutazione WHERE strumento_id = ? AND data = ?").arg(colonneValutazione));
    letta.addBindValue(static_cast<qint64>(valutazione.strumentoId));
    letta.addBindValue(testo(valutazione.data.iso()));
    std::vector<Valutazione> salvate = leggiValutazioni(letta);
    if (salvate.empty())
        throw ErroreDati("Valutazione non salvata");
    valutazione = salvate.front();
}

void RepositorioValutazioniSqlite::elimina(Id id)
{
    const QString adesso = testo(m_orologio.istanteUtc());
    QSqlQuery q = prepara(m_db, QStringLiteral(
        "UPDATE valutazione SET eliminato_il = ?, aggiornato_il = ? WHERE id = ? AND eliminato_il IS NULL"));
    q.addBindValue(adesso);
    q.addBindValue(adesso);
    q.addBindValue(static_cast<qint64>(id));
    esegui(q);
    if (q.numRowsAffected() != 1)
        throw ErroreDati("Valutazione da eliminare non trovata: " + std::to_string(id));
}

// ============================================================================
// Riconciliazioni
// ============================================================================

std::vector<Riconciliazione> RepositorioRiconciliazioniSqlite::delConto(Id contoId)
{
    QSqlQuery q = prepara(m_db, QStringLiteral(
        "SELECT id, conto_id, data, saldo_reale_centesimi, nota, uuid, creato_il, aggiornato_il, eliminato_il"
        " FROM riconciliazione WHERE conto_id = ? AND eliminato_il IS NULL ORDER BY data DESC, id DESC"));
    q.addBindValue(static_cast<qint64>(contoId));
    esegui(q);
    std::vector<Riconciliazione> risultato;
    while (q.next()) {
        Riconciliazione r;
        r.id = q.value(0).toLongLong();
        r.contoId = q.value(1).toLongLong();
        r.data = data(q.value(2));
        r.saldoReale = Denaro::daCentesimi(q.value(3).toLongLong());
        r.nota = testoOpzionale(q.value(4));
        r.traccia = leggiTraccia(q, 5);
        risultato.push_back(std::move(r));
    }
    return risultato;
}

void RepositorioRiconciliazioniSqlite::inserisci(Riconciliazione &riconciliazione)
{
    Tracciamento traccia = nuovaTraccia(m_orologio);
    QSqlQuery q = prepara(m_db, QStringLiteral(
        "INSERT INTO riconciliazione(conto_id, data, saldo_reale_centesimi, nota, uuid, creato_il, aggiornato_il)"
        " VALUES(?, ?, ?, ?, ?, ?, ?)"));
    q.addBindValue(static_cast<qint64>(riconciliazione.contoId));
    q.addBindValue(testo(riconciliazione.data.iso()));
    q.addBindValue(static_cast<qint64>(riconciliazione.saldoReale.centesimi()));
    q.addBindValue(valore(riconciliazione.nota));
    q.addBindValue(testo(traccia.uuid));
    q.addBindValue(testo(traccia.creatoIl));
    q.addBindValue(testo(traccia.aggiornatoIl));
    esegui(q);
    riconciliazione.id = q.lastInsertId().toLongLong();
    riconciliazione.traccia = std::move(traccia);
}

void RepositorioRiconciliazioniSqlite::elimina(Id id)
{
    const QString adesso = testo(m_orologio.istanteUtc());
    QSqlQuery q = prepara(m_db, QStringLiteral(
        "UPDATE riconciliazione SET eliminato_il = ?, aggiornato_il = ? WHERE id = ? AND eliminato_il IS NULL"));
    q.addBindValue(adesso);
    q.addBindValue(adesso);
    q.addBindValue(static_cast<qint64>(id));
    esegui(q);
    if (q.numRowsAffected() != 1)
        throw ErroreDati("Riconciliazione da eliminare non trovata: " + std::to_string(id));
}

// ============================================================================
// Salvadanai
// ============================================================================

namespace {

QVariant importoOpzionale(const std::optional<Denaro> &importo)
{
    return importo ? QVariant(static_cast<qint64>(importo->centesimi())) : QVariant();
}

void legaCampiSalvadanaio(QSqlQuery &q, const Salvadanaio &s)
{
    q.addBindValue(testo(s.nome));
    q.addBindValue(importoOpzionale(s.obiettivo));
    q.addBindValue(valore(s.dataObiettivo));
    q.addBindValue(valore(s.icona));
    q.addBindValue(valore(s.colore));
    q.addBindValue(valore(s.conclusoIl));
    q.addBindValue(valore(s.movimentoId));
}

} // namespace

std::vector<Salvadanaio> RepositorioSalvadanaiSqlite::leggi(const QString &condizione, std::optional<Id> id)
{
    QSqlQuery q = prepara(m_db, QStringLiteral(
        "SELECT id, nome, obiettivo_centesimi, data_obiettivo, icona, colore, concluso_il, movimento_id,"
        " uuid, creato_il, aggiornato_il, eliminato_il"
        " FROM salvadanaio WHERE eliminato_il IS NULL%1 ORDER BY nome COLLATE NOCASE, id").arg(condizione));
    if (id)
        q.addBindValue(static_cast<qint64>(*id));
    esegui(q);
    std::vector<Salvadanaio> risultato;
    while (q.next()) {
        Salvadanaio s;
        s.id = q.value(0).toLongLong();
        s.nome = stringa(q.value(1));
        if (!q.value(2).isNull())
            s.obiettivo = Denaro::daCentesimi(q.value(2).toLongLong());
        s.dataObiettivo = dataOpzionale(q.value(3));
        s.icona = testoOpzionale(q.value(4));
        s.colore = testoOpzionale(q.value(5));
        s.conclusoIl = dataOpzionale(q.value(6));
        s.movimentoId = idOpzionale(q.value(7));
        s.traccia = leggiTraccia(q, 8);
        risultato.push_back(std::move(s));
    }
    return risultato;
}

std::vector<Salvadanaio> RepositorioSalvadanaiSqlite::tutti()
{
    return leggi(QString(), std::nullopt);
}

std::optional<Salvadanaio> RepositorioSalvadanaiSqlite::perId(Id id)
{
    std::vector<Salvadanaio> trovati = leggi(QStringLiteral(" AND id = ?"), id);
    if (trovati.empty())
        return std::nullopt;
    return std::move(trovati.front());
}

void RepositorioSalvadanaiSqlite::inserisci(Salvadanaio &salvadanaio)
{
    Tracciamento traccia = nuovaTraccia(m_orologio);
    QSqlQuery q = prepara(m_db, QStringLiteral(
        "INSERT INTO salvadanaio(nome, obiettivo_centesimi, data_obiettivo, icona, colore, concluso_il,"
        " movimento_id, uuid, creato_il, aggiornato_il) VALUES(?, ?, ?, ?, ?, ?, ?, ?, ?, ?)"));
    legaCampiSalvadanaio(q, salvadanaio);
    q.addBindValue(testo(traccia.uuid));
    q.addBindValue(testo(traccia.creatoIl));
    q.addBindValue(testo(traccia.aggiornatoIl));
    esegui(q);
    salvadanaio.id = q.lastInsertId().toLongLong();
    salvadanaio.traccia = std::move(traccia);
}

void RepositorioSalvadanaiSqlite::aggiorna(Salvadanaio &salvadanaio)
{
    const std::string adesso = m_orologio.istanteUtc();
    QSqlQuery q = prepara(m_db, QStringLiteral(
        "UPDATE salvadanaio SET nome = ?, obiettivo_centesimi = ?, data_obiettivo = ?, icona = ?, colore = ?,"
        " concluso_il = ?, movimento_id = ?, aggiornato_il = ? WHERE id = ? AND eliminato_il IS NULL"));
    legaCampiSalvadanaio(q, salvadanaio);
    q.addBindValue(testo(adesso));
    q.addBindValue(static_cast<qint64>(salvadanaio.id));
    esegui(q);
    if (q.numRowsAffected() != 1)
        throw ErroreDati("Salvadanaio da aggiornare non trovato: " + std::to_string(salvadanaio.id));
    salvadanaio.traccia.aggiornatoIl = adesso;
}

void RepositorioSalvadanaiSqlite::elimina(Id id)
{
    const QString adesso = testo(m_orologio.istanteUtc());
    QSqlQuery q = prepara(m_db, QStringLiteral(
        "UPDATE salvadanaio SET eliminato_il = ?, aggiornato_il = ? WHERE id = ? AND eliminato_il IS NULL"));
    q.addBindValue(adesso);
    q.addBindValue(adesso);
    q.addBindValue(static_cast<qint64>(id));
    esegui(q);
    if (q.numRowsAffected() != 1)
        throw ErroreDati("Salvadanaio da eliminare non trovato: " + std::to_string(id));

    QSqlQuery quote = prepara(m_db, QStringLiteral(
        "UPDATE quota_salvadanaio SET eliminato_il = ?, aggiornato_il = ?"
        " WHERE salvadanaio_id = ? AND eliminato_il IS NULL"));
    quote.addBindValue(adesso);
    quote.addBindValue(adesso);
    quote.addBindValue(static_cast<qint64>(id));
    esegui(quote);
}

std::vector<QuotaSalvadanaio> RepositorioSalvadanaiSqlite::quote()
{
    QSqlQuery q = prepara(m_db, QStringLiteral(
        "SELECT id, salvadanaio_id, data, importo_centesimi, chi, nota,"
        " uuid, creato_il, aggiornato_il, eliminato_il"
        " FROM quota_salvadanaio WHERE eliminato_il IS NULL ORDER BY data DESC, id DESC"));
    esegui(q);
    std::vector<QuotaSalvadanaio> risultato;
    while (q.next()) {
        QuotaSalvadanaio quota;
        quota.id = q.value(0).toLongLong();
        quota.salvadanaioId = q.value(1).toLongLong();
        quota.data = data(q.value(2));
        quota.importo = Denaro::daCentesimi(q.value(3).toLongLong());
        quota.chi = testoOpzionale(q.value(4));
        quota.nota = testoOpzionale(q.value(5));
        quota.traccia = leggiTraccia(q, 6);
        risultato.push_back(std::move(quota));
    }
    return risultato;
}

void RepositorioSalvadanaiSqlite::inserisciQuota(QuotaSalvadanaio &quota)
{
    Tracciamento traccia = nuovaTraccia(m_orologio);
    QSqlQuery q = prepara(m_db, QStringLiteral(
        "INSERT INTO quota_salvadanaio(salvadanaio_id, data, importo_centesimi, chi, nota,"
        " uuid, creato_il, aggiornato_il) VALUES(?, ?, ?, ?, ?, ?, ?, ?)"));
    q.addBindValue(static_cast<qint64>(quota.salvadanaioId));
    q.addBindValue(testo(quota.data.iso()));
    q.addBindValue(static_cast<qint64>(quota.importo.centesimi()));
    q.addBindValue(valore(quota.chi));
    q.addBindValue(valore(quota.nota));
    q.addBindValue(testo(traccia.uuid));
    q.addBindValue(testo(traccia.creatoIl));
    q.addBindValue(testo(traccia.aggiornatoIl));
    esegui(q);
    quota.id = q.lastInsertId().toLongLong();
    quota.traccia = std::move(traccia);
}

void RepositorioSalvadanaiSqlite::aggiornaQuota(QuotaSalvadanaio &quota)
{
    const std::string adesso = m_orologio.istanteUtc();
    QSqlQuery q = prepara(m_db, QStringLiteral(
        "UPDATE quota_salvadanaio SET data = ?, importo_centesimi = ?, chi = ?, nota = ?, aggiornato_il = ?"
        " WHERE id = ? AND eliminato_il IS NULL"));
    q.addBindValue(testo(quota.data.iso()));
    q.addBindValue(static_cast<qint64>(quota.importo.centesimi()));
    q.addBindValue(valore(quota.chi));
    q.addBindValue(valore(quota.nota));
    q.addBindValue(testo(adesso));
    q.addBindValue(static_cast<qint64>(quota.id));
    esegui(q);
    if (q.numRowsAffected() != 1)
        throw ErroreDati("Quota da aggiornare non trovata: " + std::to_string(quota.id));
    quota.traccia.aggiornatoIl = adesso;
}

void RepositorioSalvadanaiSqlite::eliminaQuota(Id id)
{
    const QString adesso = testo(m_orologio.istanteUtc());
    QSqlQuery q = prepara(m_db, QStringLiteral(
        "UPDATE quota_salvadanaio SET eliminato_il = ?, aggiornato_il = ? WHERE id = ? AND eliminato_il IS NULL"));
    q.addBindValue(adesso);
    q.addBindValue(adesso);
    q.addBindValue(static_cast<qint64>(id));
    esegui(q);
    if (q.numRowsAffected() != 1)
        throw ErroreDati("Quota da eliminare non trovata: " + std::to_string(id));
}

// ============================================================================
// Rifornimenti
// ============================================================================

std::vector<Rifornimento> RepositorioRifornimentiSqlite::tutti()
{
    QSqlQuery q = prepara(m_db, QStringLiteral(
        "SELECT id, data, km_totali, importo_centesimi, litri, movimento_id, nota,"
        " uuid, creato_il, aggiornato_il, eliminato_il"
        " FROM rifornimento WHERE eliminato_il IS NULL ORDER BY data, id"));
    esegui(q);
    std::vector<Rifornimento> risultato;
    while (q.next()) {
        Rifornimento r;
        r.id = q.value(0).toLongLong();
        r.data = data(q.value(1));
        r.kmTotali = q.value(2).toLongLong();
        r.importo = Denaro::daCentesimi(q.value(3).toLongLong());
        if (!q.value(4).isNull())
            r.litri = q.value(4).toDouble();
        r.movimentoId = idOpzionale(q.value(5));
        r.nota = testoOpzionale(q.value(6));
        r.traccia = leggiTraccia(q, 7);
        risultato.push_back(std::move(r));
    }
    return risultato;
}

void RepositorioRifornimentiSqlite::inserisci(Rifornimento &rifornimento)
{
    Tracciamento traccia = nuovaTraccia(m_orologio);
    QSqlQuery q = prepara(m_db, QStringLiteral(
        "INSERT INTO rifornimento(data, km_totali, importo_centesimi, litri, movimento_id, nota,"
        " uuid, creato_il, aggiornato_il) VALUES(?, ?, ?, ?, ?, ?, ?, ?, ?)"));
    q.addBindValue(testo(rifornimento.data.iso()));
    q.addBindValue(static_cast<qint64>(rifornimento.kmTotali));
    q.addBindValue(static_cast<qint64>(rifornimento.importo.centesimi()));
    q.addBindValue(rifornimento.litri ? QVariant(*rifornimento.litri) : QVariant());
    q.addBindValue(valore(rifornimento.movimentoId));
    q.addBindValue(valore(rifornimento.nota));
    q.addBindValue(testo(traccia.uuid));
    q.addBindValue(testo(traccia.creatoIl));
    q.addBindValue(testo(traccia.aggiornatoIl));
    esegui(q);
    rifornimento.id = q.lastInsertId().toLongLong();
    rifornimento.traccia = std::move(traccia);
}

void RepositorioRifornimentiSqlite::aggiorna(Rifornimento &rifornimento)
{
    const std::string adesso = m_orologio.istanteUtc();
    QSqlQuery q = prepara(m_db, QStringLiteral(
        "UPDATE rifornimento SET data = ?, km_totali = ?, importo_centesimi = ?, litri = ?, movimento_id = ?,"
        " nota = ?, aggiornato_il = ? WHERE id = ? AND eliminato_il IS NULL"));
    q.addBindValue(testo(rifornimento.data.iso()));
    q.addBindValue(static_cast<qint64>(rifornimento.kmTotali));
    q.addBindValue(static_cast<qint64>(rifornimento.importo.centesimi()));
    q.addBindValue(rifornimento.litri ? QVariant(*rifornimento.litri) : QVariant());
    q.addBindValue(valore(rifornimento.movimentoId));
    q.addBindValue(valore(rifornimento.nota));
    q.addBindValue(testo(adesso));
    q.addBindValue(static_cast<qint64>(rifornimento.id));
    esegui(q);
    if (q.numRowsAffected() != 1)
        throw ErroreDati("Rifornimento da aggiornare non trovato: " + std::to_string(rifornimento.id));
    rifornimento.traccia.aggiornatoIl = adesso;
}

void RepositorioRifornimentiSqlite::elimina(Id id)
{
    const QString adesso = testo(m_orologio.istanteUtc());
    QSqlQuery q = prepara(m_db, QStringLiteral(
        "UPDATE rifornimento SET eliminato_il = ?, aggiornato_il = ? WHERE id = ? AND eliminato_il IS NULL"));
    q.addBindValue(adesso);
    q.addBindValue(adesso);
    q.addBindValue(static_cast<qint64>(id));
    esegui(q);
    if (q.numRowsAffected() != 1)
        throw ErroreDati("Rifornimento da eliminare non trovato: " + std::to_string(id));
}

void RepositorioRifornimentiSqlite::ripristina(Id id)
{
    QSqlQuery q = prepara(m_db, QStringLiteral(
        "UPDATE rifornimento SET eliminato_il = NULL, aggiornato_il = ? WHERE id = ? AND eliminato_il IS NOT NULL"));
    q.addBindValue(testo(m_orologio.istanteUtc()));
    q.addBindValue(static_cast<qint64>(id));
    esegui(q);
    if (q.numRowsAffected() != 1)
        throw ErroreDati("Rifornimento da ripristinare non trovato: " + std::to_string(id));
}

std::vector<LetturaKm> RepositorioRifornimentiSqlite::letture()
{
    QSqlQuery q = prepara(m_db, QStringLiteral(
        "SELECT id, data, km_totali, uuid, creato_il, aggiornato_il, eliminato_il"
        " FROM lettura_km WHERE eliminato_il IS NULL ORDER BY data, id"));
    esegui(q);
    std::vector<LetturaKm> risultato;
    while (q.next()) {
        LetturaKm l;
        l.id = q.value(0).toLongLong();
        l.data = data(q.value(1));
        l.km = q.value(2).toLongLong();
        l.traccia = leggiTraccia(q, 3);
        risultato.push_back(std::move(l));
    }
    return risultato;
}

void RepositorioRifornimentiSqlite::inserisciLettura(LetturaKm &lettura)
{
    Tracciamento traccia = nuovaTraccia(m_orologio);
    QSqlQuery q = prepara(m_db, QStringLiteral(
        "INSERT INTO lettura_km(data, km_totali, uuid, creato_il, aggiornato_il) VALUES(?, ?, ?, ?, ?)"));
    q.addBindValue(testo(lettura.data.iso()));
    q.addBindValue(static_cast<qint64>(lettura.km));
    q.addBindValue(testo(traccia.uuid));
    q.addBindValue(testo(traccia.creatoIl));
    q.addBindValue(testo(traccia.aggiornatoIl));
    esegui(q);
    lettura.id = q.lastInsertId().toLongLong();
    lettura.traccia = std::move(traccia);
}

void RepositorioRifornimentiSqlite::aggiornaLettura(LetturaKm &lettura)
{
    const std::string adesso = m_orologio.istanteUtc();
    QSqlQuery q = prepara(m_db, QStringLiteral(
        "UPDATE lettura_km SET data = ?, km_totali = ?, aggiornato_il = ? WHERE id = ? AND eliminato_il IS NULL"));
    q.addBindValue(testo(lettura.data.iso()));
    q.addBindValue(static_cast<qint64>(lettura.km));
    q.addBindValue(testo(adesso));
    q.addBindValue(static_cast<qint64>(lettura.id));
    esegui(q);
    if (q.numRowsAffected() != 1)
        throw ErroreDati("Lettura dei km da aggiornare non trovata: " + std::to_string(lettura.id));
    lettura.traccia.aggiornatoIl = adesso;
}

} // namespace bilancio
