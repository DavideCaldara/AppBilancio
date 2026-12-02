#include "importatore.h"

#include "lettorexlsx.h"
#include "mappatura.h"

#include "dati/archiviosqlite.h"
#include "dati/orologiosistema.h"
#include "dominio/investimenti.h"
#include "dominio/ricorrenze.h"
#include "servizi/serviziinvestimenti.h"
#include "servizi/serviziomovimenti.h"
#include "servizi/servizioricorrenze.h"
#include "servizi/serviziosaldi.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMap>
#include <QRegularExpression>
#include <QSaveFile>
#include <QTextStream>

#include <algorithm>
#include <array>
#include <cstdlib>
#include <map>
#include <stdexcept>

namespace bilancio::importazione {

namespace {

const std::array<QStringView, 12> nomiMesi{{
    u"gennaio", u"febbraio", u"marzo", u"aprile", u"maggio", u"giugno",
    u"luglio", u"agosto", u"settembre", u"ottobre", u"novembre", u"dicembre"
}};

int numeroMese(const QString &nome)
{
    const QString cercato = normalizza(nome);
    for (std::size_t i = 0; i < nomiMesi.size(); ++i)
        if (cercato == nomiMesi[i])
            return static_cast<int>(i) + 1;
    return 0;
}

QString nomeMese(int mese)
{
    QString nome = nomiMesi[static_cast<std::size_t>(mese - 1)].toString();
    nome[0] = nome[0].toUpper();
    return nome;
}

QString qs(const std::string &testo)
{
    return QString::fromStdString(testo);
}

QString euro(Denaro importo)
{
    return qs(importo.formatta());
}

QString dataIt(const Data &data)
{
    return QStringLiteral("%1/%2/%3").arg(data.giorno(), 2, 10, QLatin1Char('0'))
        .arg(data.mese(), 2, 10, QLatin1Char('0')).arg(data.anno());
}

// --- Lettura dei valori delle celle -------------------------------------------

// Numero di Excel in forma testuale (anche «14.199999999999999» o «1.5E-2»)
// convertito in centesimi con arrotondamento, senza passare da double.
std::optional<Denaro> centesimiDaNumero(QString testo)
{
    testo = testo.trimmed();
    if (testo.isEmpty())
        return std::nullopt;
    bool negativo = false;
    if (testo.startsWith(QLatin1Char('-')) || testo.startsWith(QLatin1Char('+'))) {
        negativo = testo.startsWith(QLatin1Char('-'));
        testo.remove(0, 1);
    }
    int esponente = 0;
    if (const qsizetype e = testo.indexOf(QLatin1Char('e'), 0, Qt::CaseInsensitive); e >= 0) {
        bool ok = false;
        esponente = testo.mid(e + 1).toInt(&ok);
        if (!ok)
            return std::nullopt;
        testo.truncate(e);
    }
    QString cifre;
    int decimali = 0;
    bool punto = false;
    for (const QChar c : testo) {
        if (c == QLatin1Char('.') && !punto) {
            punto = true;
        } else if (c.isDigit()) {
            cifre.append(c);
            if (punto)
                ++decimali;
        } else {
            return std::nullopt;
        }
    }
    if (cifre.isEmpty())
        return std::nullopt;
    decimali -= esponente; // cifre × 10^(−decimali)
    while (decimali < 2) {
        cifre.append(QLatin1Char('0'));
        ++decimali;
    }
    // Tiene due decimali e arrotonda sulla prima cifra scartata.
    const int scartate = decimali - 2;
    bool arrotondaSu = false;
    if (scartate > 0) {
        if (scartate > cifre.size())
            cifre = QString(scartate - cifre.size(), QLatin1Char('0')) + cifre;
        arrotondaSu = cifre.at(cifre.size() - scartate) >= QLatin1Char('5');
        cifre.chop(scartate);
    }
    if (cifre.size() > 17)
        return std::nullopt;
    std::int64_t centesimi = cifre.isEmpty() ? 0 : cifre.toLongLong();
    if (arrotondaSu)
        ++centesimi;
    return Denaro::daCentesimi(negativo ? -centesimi : centesimi);
}

std::optional<Denaro> importoCella(const CellaXlsx &cella)
{
    if (cella.tipo == TipoCellaXlsx::Numero)
        return centesimiDaNumero(cella.numero);
    if (cella.tipo == TipoCellaXlsx::Testo)
        return Denaro::analizza(cella.testo.toStdString());
    return std::nullopt;
}

// Data in una cella data oppure scritta come testo «g/m», «g/m/aa» o «g/m/aaaa».
std::optional<Data> dataCella(const CellaXlsx &cella, int annoPredefinito)
{
    if (cella.tipo == TipoCellaXlsx::Data && cella.data.isValid())
        return Data::crea(cella.data.year(), cella.data.month(), cella.data.day());
    if (cella.tipo != TipoCellaXlsx::Testo)
        return std::nullopt;
    static const QRegularExpression formato(QStringLiteral("^\\s*(\\d{1,2})/(\\d{1,2})(?:/(\\d{2}|\\d{4}))?\\s*$"));
    const QRegularExpressionMatch m = formato.match(cella.testo);
    if (!m.hasMatch())
        return std::nullopt;
    int anno = annoPredefinito;
    if (m.hasCaptured(3)) {
        anno = m.captured(3).toInt();
        if (anno < 100)
            anno += 2000;
    }
    return Data::crea(anno, m.captured(2).toInt(), m.captured(1).toInt());
}

QString testoCella(const CellaXlsx &cella)
{
    if (cella.tipo == TipoCellaXlsx::Testo)
        return cella.testo.trimmed();
    if (cella.tipo == TipoCellaXlsx::Numero)
        return cella.numero;
    return {};
}

bool cellaVuota(const CellaXlsx &cella)
{
    return cella.tipo == TipoCellaXlsx::Vuota || (cella.tipo == TipoCellaXlsx::Testo && cella.testo.trimmed().isEmpty());
}

// --- Righe dei fogli mensili ----------------------------------------------------

struct RigaMese
{
    QString foglio;
    int riga = 0;
    Mese mese;
    int ordine = 0;              // ordine nel foglio, su tutti i mesi
    Data dataLetta;
    Data data;                   // con il mese del foglio
    QString categoria;
    QString descrizione;
    Denaro importo;
    TipoMovimento tipo = TipoMovimento::Uscita;
    std::optional<Denaro> saldoFoglio;
};

struct Report
{
    QStringList anomalie;        // righe con dati da verificare
    QStringList dateCorrette;
    QStringList ignorate;
    QStringList daRivedere;
    QStringList saldiRiga;       // scostamenti del saldo riga per riga
    QStringList saldiMese;
    QStringList strumenti;
    QStringList ricorrenze;
    QStringList rifornimenti;
    QStringList uniti;           // versamenti uniti
    QStringList conteggi;
};

QString origine(const RigaMese &riga)
{
    return QStringLiteral("%1 r.%2").arg(riga.foglio).arg(riga.riga);
}

QString voce(const RigaMese &riga)
{
    return QStringLiteral("%1, %2, «%3», %4 %5")
        .arg(origine(riga), dataIt(riga.data), riga.descrizione,
             riga.tipo == TipoMovimento::Entrata ? QStringLiteral("+") : QStringLiteral("−"), euro(riga.importo));
}

struct FogliMensili
{
    std::vector<RigaMese> righe;
    std::map<Mese, Denaro> saldoFinale;  // ultimo saldo del foglio di ogni mese con righe
    std::optional<Denaro> saldoApertura;
};

int annoDelFoglio(const FoglioXlsx &foglio)
{
    static const QRegularExpression anno(QStringLiteral("(\\d{4})"));
    for (const RigaXlsx &riga : foglio.righe) {
        const QRegularExpressionMatch m = anno.match(testoCella(riga.cella(1)));
        if (m.hasMatch())
            return m.captured(1).toInt();
        if (riga.numero > 3)
            break;
    }
    return 0;
}

FogliMensili leggiMesi(const CartellaXlsx &workbook, Report &report)
{
    FogliMensili risultato;
    std::vector<std::pair<Mese, const FoglioXlsx *>> mesi;
    for (const FoglioXlsx &foglio : workbook.fogli) {
        const int mese = numeroMese(foglio.nome);
        if (mese == 0)
            continue;
        const int anno = annoDelFoglio(foglio);
        if (anno == 0)
            throw std::runtime_error(QStringLiteral("Foglio %1: anno non trovato nel titolo").arg(foglio.nome).toStdString());
        mesi.emplace_back(Mese{anno, mese}, &foglio);
    }
    std::sort(mesi.begin(), mesi.end(), [](const auto &a, const auto &b) { return a.first < b.first; });

    int ordine = 0;
    std::optional<Denaro> saldoPrecedente;
    for (const auto &[mese, foglio] : mesi) {
        int rigaIntestazione = 0;
        for (const RigaXlsx &riga : foglio->righe) {
            if (normalizza(testoCella(riga.cella(1))) == QStringLiteral("data")) {
                rigaIntestazione = riga.numero;
                break;
            }
        }
        if (rigaIntestazione == 0)
            throw std::runtime_error(QStringLiteral("Foglio %1: intestazione «Data» non trovata").arg(foglio->nome).toStdString());

        int righeMese = 0;
        for (const RigaXlsx &riga : foglio->righe) {
            if (riga.numero <= rigaIntestazione)
                continue;
            const CellaXlsx &cData = riga.cella(1);
            const QString categoria = testoCella(riga.cella(2));
            const QString descrizione = testoCella(riga.cella(3)).simplified();
            const std::optional<Denaro> entrata = importoCella(riga.cella(4));
            const std::optional<Denaro> uscita = importoCella(riga.cella(5));
            const std::optional<Denaro> saldo = importoCella(riga.cella(6));
            const QString posizione = QStringLiteral("%1 r.%2").arg(foglio->nome).arg(riga.numero);

            if (normalizza(descrizione).startsWith(QStringLiteral("totale")))
                continue;
            const bool senzaImporti = (!entrata || entrata->zero()) && (!uscita || uscita->zero());
            if (cellaVuota(cData) && categoria.isEmpty() && descrizione.isEmpty() && senzaImporti)
                continue; // riga vuota o con il solo saldo ripetuto
            if (senzaImporti) {
                report.ignorate.append(QStringLiteral("%1: riga senza importo («%2»)").arg(posizione, descrizione));
                continue;
            }
            const std::optional<Data> letta = dataCella(cData, mese.anno);
            if (!letta) {
                report.anomalie.append(QStringLiteral("%1: data mancante o illeggibile («%2»), riga ignorata")
                                           .arg(posizione, testoCella(cData)));
                continue;
            }
            if ((entrata && entrata->negativo()) || (uscita && uscita->negativo())) {
                report.anomalie.append(QStringLiteral("%1: importo negativo, riga ignorata").arg(posizione));
                continue;
            }

            RigaMese base;
            base.foglio = foglio->nome;
            base.riga = riga.numero;
            base.mese = mese;
            base.dataLetta = *letta;
            base.data = *letta;
            base.categoria = categoria;
            base.descrizione = descrizione;
            base.saldoFoglio = saldo;
            if (Mese::di(*letta) != mese) {
                // Il mese del foglio è il riferimento (sezione 9): stesso giorno, mese del foglio.
                const int giorno = std::min(letta->giorno(), Data::giorniNelMese(mese.anno, mese.mese));
                base.data = *Data::crea(mese.anno, mese.mese, giorno);
                report.dateCorrette.append(QStringLiteral("%1: %2 → %3 («%4»)")
                                               .arg(posizione, dataIt(*letta), dataIt(base.data), descrizione));
            }

            // Saldo di apertura: dalla prima riga con saldo.
            Denaro delta;
            if (entrata && entrata->positivo())
                delta += *entrata;
            if (uscita && uscita->positivo())
                delta -= *uscita;
            if (!saldoPrecedente && saldo) {
                risultato.saldoApertura = *saldo - delta;
                saldoPrecedente = risultato.saldoApertura;
            }
            if (saldo && saldoPrecedente) {
                const Denaro atteso = *saldoPrecedente + delta;
                if (atteso != *saldo)
                    report.saldiRiga.append(QStringLiteral("%1: saldo del foglio %2, ricalcolato %3 (differenza %4)")
                                                .arg(posizione, euro(*saldo), euro(atteso), euro(*saldo - atteso)));
                saldoPrecedente = *saldo;
            } else if (saldoPrecedente) {
                saldoPrecedente = *saldoPrecedente + delta;
            }

            if (entrata && entrata->positivo() && uscita && uscita->positivo())
                report.anomalie.append(QStringLiteral("%1: entrata e uscita sulla stessa riga, importate come due movimenti").arg(posizione));
            if (entrata && entrata->positivo()) {
                RigaMese r = base;
                r.ordine = ++ordine;
                r.tipo = TipoMovimento::Entrata;
                r.importo = *entrata;
                risultato.righe.push_back(r);
            }
            if (uscita && uscita->positivo()) {
                RigaMese r = base;
                r.ordine = ++ordine;
                r.tipo = TipoMovimento::Uscita;
                r.importo = *uscita;
                risultato.righe.push_back(r);
            }
            ++righeMese;
        }
        if (righeMese > 0 && saldoPrecedente)
            risultato.saldoFinale[mese] = *saldoPrecedente;
        report.conteggi.append(QStringLiteral("%1 %2: %3 righe con importo").arg(nomeMese(mese.mese)).arg(mese.anno).arg(righeMese));
    }
    return risultato;
}

// Saldi di fine mese del foglio «Riepilogo mensile» (colonna Saldo), se c'è.
std::map<int, Denaro> leggiRiepilogo(const CartellaXlsx &workbook)
{
    std::map<int, Denaro> saldi;
    for (const FoglioXlsx &foglio : workbook.fogli) {
        if (!normalizza(foglio.nome).startsWith(QStringLiteral("riepilogo")))
            continue;
        int colonnaSaldo = 0;
        for (const RigaXlsx &riga : foglio.righe) {
            if (colonnaSaldo == 0) {
                for (auto it = riga.celle.cbegin(); it != riga.celle.cend(); ++it)
                    if (normalizza(testoCella(it.value())).startsWith(QStringLiteral("saldo")))
                        colonnaSaldo = it.key();
                continue;
            }
            const int mese = numeroMese(testoCella(riga.cella(1)));
            if (const auto saldo = importoCella(riga.cella(colonnaSaldo)); mese > 0 && saldo)
                saldi[mese] = *saldo;
        }
    }
    return saldi;
}

// --- Movimenti da importare ------------------------------------------------------

struct DaImportare
{
    Movimento movimento;
    int ordine = 0;
    QString origine;
    std::optional<int> strumento;   // indice nella mappatura
};

struct ChiaveGruppo
{
    QVector<int> strumenti;
    Mese mese;
    bool operator<(const ChiaveGruppo &altra) const
    {
        if (mese != altra.mese)
            return mese < altra.mese;
        return std::lexicographical_compare(strumenti.cbegin(), strumenti.cend(),
                                            altra.strumenti.cbegin(), altra.strumenti.cend());
    }
};

struct GruppoVersamenti
{
    Denaro totale;
    Data ultimaData;
    int ultimoOrdine = 0;
    QStringList origini;
};

struct RigaBenzina
{
    QString origine;
    Data data;
    std::int64_t km = 0;
    Denaro importo;
    QString nota;
};

std::vector<RigaBenzina> leggiBenzina(const CartellaXlsx &workbook, int anno, Report &report)
{
    std::vector<RigaBenzina> risultato;
    const FoglioXlsx *foglio = nullptr;
    for (const FoglioXlsx &f : workbook.fogli)
        if (normalizza(f.nome) == QStringLiteral("benzina"))
            foglio = &f;
    if (!foglio)
        return risultato;
    for (const RigaXlsx &riga : foglio->righe) {
        if (riga.numero == 1)
            continue;
        const QString posizione = QStringLiteral("Benzina r.%1").arg(riga.numero);
        const std::optional<Data> data = dataCella(riga.cella(1), anno);
        const std::optional<Denaro> importo = importoCella(riga.cella(3));
        const std::optional<Denaro> km = importoCella(riga.cella(4)); // intero letto come importo
        if (!data && !importo && !km)
            continue;
        if (!data || !importo || !km || km->centesimi() % 100 != 0) {
            report.rifornimenti.append(QStringLiteral("%1: data, importo o km illeggibili, riga ignorata").arg(posizione));
            continue;
        }
        RigaBenzina r;
        r.origine = posizione;
        r.data = *data;
        r.km = km->centesimi() / 100;
        r.importo = *importo;
        r.nota = testoCella(riga.cella(5));
        if (riga.cella(1).tipo == TipoCellaXlsx::Testo)
            report.rifornimenti.append(QStringLiteral("%1: data scritta come testo «%2», letta %3")
                                           .arg(posizione, testoCella(riga.cella(1)), dataIt(r.data)));
        risultato.push_back(r);
    }
    // I km crescono: una data che precede il rifornimento precedente è un errore
    // di digitazione. Se il mese successivo la rimette in ordine si propone quello.
    for (std::size_t i = 1; i < risultato.size(); ++i) {
        RigaBenzina &r = risultato[i];
        const Data precedente = risultato[i - 1].data;
        if (r.data >= precedente)
            continue;
        const Mese successivo = Mese::di(r.data).successivo();
        const std::optional<Data> proposta = Data::crea(successivo.anno, successivo.mese,
            std::min(r.data.giorno(), Data::giorniNelMese(successivo.anno, successivo.mese)));
        const bool primaDelSeguente = i + 1 >= risultato.size() || (proposta && *proposta <= risultato[i + 1].data);
        if (proposta && *proposta >= precedente && primaDelSeguente) {
            report.rifornimenti.append(QStringLiteral("%1: data %2 precede il rifornimento precedente (%3) con più km: corretta in %4")
                                           .arg(r.origine, dataIt(r.data), dataIt(precedente), dataIt(*proposta)));
            r.data = *proposta;
        } else {
            report.rifornimenti.append(QStringLiteral("%1: data %2 precede il rifornimento precedente (%3), lasciata com'è")
                                           .arg(r.origine, dataIt(r.data), dataIt(precedente)));
        }
    }
    return risultato;
}

struct ValoriFoglio
{
    QString nome;
    Denaro versato;
    Denaro valore;
};

std::map<int, ValoriFoglio> leggiInvestimenti(const CartellaXlsx &workbook)
{
    std::map<int, ValoriFoglio> righe;
    for (const FoglioXlsx &foglio : workbook.fogli) {
        if (normalizza(foglio.nome) != QStringLiteral("investimenti"))
            continue;
        for (const RigaXlsx &riga : foglio.righe) {
            const auto versato = importoCella(riga.cella(2));
            const auto valore = importoCella(riga.cella(3));
            if (versato && valore)
                righe[riga.numero] = {testoCella(riga.cella(1)), *versato, *valore};
        }
    }
    return righe;
}

QString elencoMarkdown(const QStringList &voci, const QString &seVuoto)
{
    if (voci.isEmpty())
        return seVuoto + QStringLiteral("\n");
    QString testo;
    for (const QString &v : voci)
        testo += QStringLiteral("- ") + v + QLatin1Char('\n');
    return testo;
}

} // namespace

EsitoImportazione importa(const OpzioniImportazione &opzioni)
{
    EsitoImportazione esito;
    Report report;

    if (QFileInfo::exists(opzioni.fileDatabase))
        throw std::runtime_error(QStringLiteral("Il database %1 esiste già: indica un file nuovo")
                                     .arg(QDir::toNativeSeparators(opzioni.fileDatabase)).toStdString());

    const Mappatura mappatura = leggiMappatura(opzioni.fileCategorie, opzioni.fileStrumenti);
    const CartellaXlsx workbook = LettoreXlsx{}.leggi(opzioni.fileFoglio);

    FogliMensili mesi = leggiMesi(workbook, report);
    if (mesi.righe.empty() || !mesi.saldoApertura)
        throw std::runtime_error("Nessuna riga con importo e saldo nei fogli mensili.");
    const Mese primoMese = mesi.righe.front().mese;
    const Mese ultimoMese = mesi.saldoFinale.rbegin()->first;
    const Data dataSituazione = opzioni.dataSituazione.value_or(ultimoMese.ultimoGiorno());

    // --- Database nuovo, scritto in un file temporaneo -------------------------
    const QString temporaneo = opzioni.fileDatabase + QStringLiteral(".in-corso");
    QFile::remove(temporaneo);
    const OrologioDiSistema orologio;
    {
        std::unique_ptr<ArchivioSqlite> archivio = ArchivioSqlite::apri(temporaneo, orologio);
        ServizioMovimenti servizioMovimenti(*archivio, orologio);
        ServizioInvestimenti servizioInvestimenti(*archivio, orologio);
        ServizioRicorrenze servizioRicorrenze(*archivio, orologio);
        ServizioSaldi servizioSaldi(*archivio);

        std::optional<Conto> corrente;
        std::optional<Conto> investimenti;
        for (const Conto &conto : archivio->conti().tutti()) {
            if (conto.tipo == TipoConto::Corrente && conto.principale)
                corrente = conto;
            else if (conto.tipo == TipoConto::Investimenti)
                investimenti = conto;
        }
        if (!corrente || !investimenti)
            throw std::runtime_error("Conti iniziali non trovati nel database nuovo.");
        corrente->saldoApertura = *mesi.saldoApertura;
        corrente->dataApertura = primoMese.primoGiorno();
        archivio->conti().aggiorna(*corrente);

        // Categorie per «gruppo/categoria».
        std::map<QString, Categoria> categorie;
        {
            std::map<Id, QString> gruppi;
            const std::vector<Categoria> tutte = archivio->categorie().tutte(true);
            for (const Categoria &c : tutte)
                if (c.gruppo())
                    gruppi[c.id] = normalizza(qs(c.nome));
            for (const Categoria &c : tutte)
                if (!c.gruppo())
                    categorie[gruppi[*c.padreId] + QLatin1Char('/') + normalizza(qs(c.nome))] = c;
        }
        const auto categoria = [&](const QString &gruppo, const QString &nome, int rigaFile) -> const Categoria & {
            const auto trovata = categorie.find(normalizza(gruppo) + QLatin1Char('/') + normalizza(nome));
            if (trovata == categorie.end())
                throw std::runtime_error(QStringLiteral("mappatura-categorie, riga %1: la categoria %2/%3 non esiste nell'app")
                                             .arg(rigaFile).arg(gruppo, nome).toStdString());
            return trovata->second;
        };

        // --- Classificazione delle righe --------------------------------------
        std::vector<DaImportare> daImportare;
        std::map<ChiaveGruppo, GruppoVersamenti> gruppi;
        std::map<QString, int> perRegola;
        for (const RigaMese &riga : mesi.righe) {
            const RegolaCategoria *regola = mappatura.regolaPer(riga.categoria, riga.tipo, riga.descrizione);
            DaImportare d;
            d.ordine = riga.ordine;
            d.origine = origine(riga);
            Movimento &m = d.movimento;
            m.data = riga.data;
            m.importo = riga.importo;
            m.descrizione = riga.descrizione.toStdString();
            if (riga.data != riga.dataLetta)
                m.nota = QStringLiteral("Nel foglio con data %1").arg(dataIt(riga.dataLetta)).toStdString();

            if (regola && regola->versoStrumento) {
                if (riga.tipo != TipoMovimento::Uscita) {
                    report.anomalie.append(QStringLiteral("%1: un'entrata non può essere un versamento (regola riga %2), importata come Altre entrate")
                                               .arg(voce(riga)).arg(regola->rigaFile));
                    regola = nullptr;
                } else {
                    const QVector<int> strumenti = mappatura.strumentiPer(riga.descrizione);
                    if (strumenti.size() > 1) {
                        GruppoVersamenti &g = gruppi[{strumenti, riga.mese}];
                        g.totale += riga.importo;
                        if (riga.ordine > g.ultimoOrdine) {
                            g.ultimoOrdine = riga.ordine;
                        }
                        g.ultimaData = std::max(g.ultimaData, riga.data);
                        g.origini.append(QStringLiteral("%1 «%2» %3").arg(origine(riga), riga.descrizione, euro(riga.importo)));
                        continue;
                    }
                    m.tipo = TipoMovimento::Trasferimento;
                    if (strumenti.size() == 1) {
                        const DefinizioneStrumento &s = mappatura.strumenti[strumenti.front()];
                        const ContiTrasferimento conti = contiTrasferimento(true, corrente->id, investimenti->id, s.custodia);
                        m.contoId = conti.origine;
                        m.contoDestinazioneId = conti.destinazione;
                        d.strumento = strumenti.front();
                    } else {
                        m.contoId = corrente->id;
                        m.contoDestinazioneId = investimenti->id;
                        report.daRivedere.append(QStringLiteral("%1 → versamento sul conto investimenti senza strumento (descrizione non in mappatura-strumenti)")
                                                     .arg(voce(riga)));
                    }
                    if (regola->escludi)
                        m.esclusaDalleStatistiche = true;
                    daImportare.push_back(std::move(d));
                    continue;
                }
            }

            m.tipo = riga.tipo;
            m.contoId = corrente->id;
            QString destinazione;
            bool segnala = false;
            if (regola) {
                m.categoriaId = categoria(regola->gruppo, regola->categoria, regola->rigaFile).id;
                m.esclusaDalleStatistiche = regola->escludi;
                destinazione = regola->gruppo + QStringLiteral(" › ") + regola->categoria;
                segnala = regola->segnala;
                ++perRegola[destinazione];
            } else {
                const bool entrata = riga.tipo == TipoMovimento::Entrata;
                const QString gruppo = entrata ? QStringLiteral("Entrate") : QStringLiteral("Altro");
                const QString nome = entrata ? QStringLiteral("Altre entrate") : QStringLiteral("Non classificato");
                m.categoriaId = categoria(gruppo, nome, 0).id;
                destinazione = gruppo + QStringLiteral(" › ") + nome + QStringLiteral(" (nessuna regola)");
                segnala = true;
            }
            if (segnala)
                report.daRivedere.append(QStringLiteral("%1 [%2] → %3").arg(voce(riga), riga.categoria, destinazione));
            if (m.esclusaDalleStatistiche)
                report.anomalie.append(QStringLiteral("%1 → esclusa dalle statistiche").arg(voce(riga)));
            daImportare.push_back(std::move(d));
        }

        // Versamenti dello stesso piano scritti su più righe: un versamento per
        // strumento e mese, in parti uguali, alla data dell'ultima riga.
        for (const auto &[chiave, gruppo] : gruppi) {
            const auto parti = static_cast<std::int64_t>(chiave.strumenti.size());
            const std::int64_t quota = gruppo.totale.centesimi() / parti;
            const std::int64_t resto = gruppo.totale.centesimi() % parti;
            QStringList nomi;
            for (int i = 0; i < chiave.strumenti.size(); ++i) {
                const DefinizioneStrumento &s = mappatura.strumenti[chiave.strumenti[i]];
                nomi.append(s.nome);
                DaImportare d;
                d.ordine = gruppo.ultimoOrdine;
                d.origine = gruppo.origini.join(QStringLiteral(", "));
                d.strumento = chiave.strumenti[i];
                Movimento &m = d.movimento;
                m.tipo = TipoMovimento::Trasferimento;
                m.data = gruppo.ultimaData;
                m.importo = Denaro::daCentesimi(quota + (i == 0 ? resto : 0));
                const ContiTrasferimento conti = contiTrasferimento(true, corrente->id, investimenti->id, s.custodia);
                m.contoId = conti.origine;
                m.contoDestinazioneId = conti.destinazione;
                m.descrizione = s.nome.toStdString();
                m.nota = QStringLiteral("Dal foglio: %1 righe (%2 in totale)")
                             .arg(gruppo.origini.size()).arg(euro(gruppo.totale)).toStdString();
                daImportare.push_back(std::move(d));
            }
            report.uniti.append(QStringLiteral("%1 %2: %3 righe, %4 → %5 a %6 il %7%8")
                                    .arg(nomeMese(chiave.mese.mese)).arg(chiave.mese.anno)
                                    .arg(gruppo.origini.size()).arg(euro(gruppo.totale))
                                    .arg(euro(Denaro::daCentesimi(quota)), nomi.join(QStringLiteral(" e ")), dataIt(gruppo.ultimaData),
                                         resto ? QStringLiteral(" (resto di %1 al primo)").arg(euro(Denaro::daCentesimi(resto))) : QString()));
        }

        // Data, poi ordine originale (sezione 9): gli id seguono quest'ordine.
        std::stable_sort(daImportare.begin(), daImportare.end(), [](const DaImportare &a, const DaImportare &b) {
            if (a.movimento.data != b.movimento.data)
                return a.movimento.data < b.movimento.data;
            return a.ordine < b.ordine;
        });
        {
            int fuoriOrdine = 0;
            for (const RigaMese &riga : mesi.righe)
                if (&riga != &mesi.righe.front() && riga.data < (&riga - 1)->data)
                    ++fuoriOrdine;
            if (fuoriOrdine > 0)
                report.conteggi.append(QStringLiteral("%1 righe non in ordine cronologico nel foglio: riordinate per data").arg(fuoriOrdine));
        }

        // --- Strumenti -----------------------------------------------------
        const std::map<int, ValoriFoglio> valoriFoglio = leggiInvestimenti(workbook);
        std::vector<Denaro> versamenti2026(static_cast<std::size_t>(mappatura.strumenti.size()));
        std::vector<std::optional<Data>> primoVersamento(versamenti2026.size());
        for (const DaImportare &d : daImportare) {
            if (!d.strumento)
                continue;
            const auto i = static_cast<std::size_t>(*d.strumento);
            versamenti2026[i] += d.movimento.importo;
            if (!primoVersamento[i] || d.movimento.data < *primoVersamento[i])
                primoVersamento[i] = d.movimento.data;
        }
        std::vector<Id> idStrumenti(versamenti2026.size());
        for (std::size_t i = 0; i < idStrumenti.size(); ++i) {
            const DefinizioneStrumento &def = mappatura.strumenti[static_cast<int>(i)];
            Strumento s;
            s.nome = def.nome.toStdString();
            s.tipo = def.tipo;
            s.custodia = def.custodia;
            s.esclusoDalPatrimonio = def.esclusoDalPatrimonio;
            std::optional<Denaro> valore;
            QString dettaglio;
            if (def.rigaFoglio) {
                const auto trovata = valoriFoglio.find(*def.rigaFoglio);
                if (trovata == valoriFoglio.end())
                    throw std::runtime_error(QStringLiteral("mappatura-strumenti, riga %1: la riga %2 del foglio Investimenti non ha versato e valore")
                                                 .arg(def.rigaFile).arg(*def.rigaFoglio).toStdString());
                const Denaro iniziale = trovata->second.versato - versamenti2026[i];
                if (iniziale.negativo())
                    report.anomalie.append(QStringLiteral("%1: i versamenti importati (%2) superano il versato del foglio (%3); versato iniziale messo a zero")
                                               .arg(def.nome, euro(versamenti2026[i]), euro(trovata->second.versato)));
                s.versatoIniziale = iniziale.negativo() ? Denaro() : iniziale;
                valore = trovata->second.valore;
                dettaglio = QStringLiteral("foglio «%1» r.%2: versato %3 − versamenti importati %4 = versato iniziale %5; valore %6 al %7")
                                .arg(trovata->second.nome).arg(*def.rigaFoglio).arg(euro(trovata->second.versato), euro(versamenti2026[i]),
                                     euro(s.versatoIniziale), euro(*valore), dataIt(dataSituazione));
            } else {
                dettaglio = QStringLiteral("non nel foglio Investimenti: versato iniziale 0, versamenti importati %1, nessuna valutazione")
                                .arg(euro(versamenti2026[i]));
            }
            // Senza versato iniziale lo strumento nasce col primo versamento; altrimenti la data non è nota.
            if (s.versatoIniziale.zero() && primoVersamento[i])
                s.dataApertura = primoVersamento[i];
            const std::vector<std::string> errori = servizioInvestimenti.salva(s, std::nullopt);
            if (!errori.empty())
                throw std::runtime_error(def.nome.toStdString() + ": " + errori.front());
            idStrumenti[i] = s.id;
            if (valore) {
                const std::vector<std::string> erroriValore = servizioInvestimenti.aggiornaValore(s.id, dataSituazione, *valore);
                if (!erroriValore.empty())
                    throw std::runtime_error(def.nome.toStdString() + ": " + erroriValore.front());
            }
            report.strumenti.append(QStringLiteral("**%1** (%2, %3%4): %5")
                                        .arg(def.nome, qs(nomeTipoStrumento(def.tipo)),
                                             def.custodia == Custodia::Esterno ? QStringLiteral("esterno") : QStringLiteral("conto investimenti"),
                                             def.esclusoDalPatrimonio ? QStringLiteral(", escluso dal patrimonio") : QString(),
                                             dettaglio));
        }

        // --- Movimenti -----------------------------------------------------
        std::vector<Movimento> carburante;
        for (DaImportare &d : daImportare) {
            if (d.strumento)
                d.movimento.strumentoId = idStrumenti[static_cast<std::size_t>(*d.strumento)];
            const std::vector<std::string> errori = servizioMovimenti.registra(d.movimento);
            if (!errori.empty()) {
                report.anomalie.append(QStringLiteral("%1: movimento non valido (%2), non importato")
                                           .arg(d.origine, qs(errori.front())));
                continue;
            }
            ++esito.movimenti;
        }
        const auto idCarburante = categorie.find(QStringLiteral("auto/carburante"));
        if (idCarburante != categorie.end())
            for (const Movimento &m : archivio->movimenti().finoA(*Data::crea(9999, 12, 31)))
                if (m.categoriaId == idCarburante->second.id)
                    carburante.push_back(m);

        // --- Ricorrenze -----------------------------------------------------
        const Data primoGiornoDopo = dataSituazione.piuGiorni(1);
        for (std::size_t i = 0; i < idStrumenti.size(); ++i) {
            const DefinizioneStrumento &def = mappatura.strumenti[static_cast<int>(i)];
            if (!def.importoRicorrente)
                continue;
            Mese mese = Mese::di(primoGiornoDopo);
            Data inizio = *Data::crea(mese.anno, mese.mese, std::min(def.giornoRicorrenza, Data::giorniNelMese(mese.anno, mese.mese)));
            if (inizio < primoGiornoDopo) {
                mese = mese.successivo();
                inizio = *Data::crea(mese.anno, mese.mese, std::min(def.giornoRicorrenza, Data::giorniNelMese(mese.anno, mese.mese)));
            }
            RegolaRicorrente regola;
            regola.nome = def.nome.toStdString();
            regola.tipo = TipoMovimento::Trasferimento;
            regola.importo = *def.importoRicorrente;
            const ContiTrasferimento conti = contiTrasferimento(true, corrente->id, investimenti->id, def.custodia);
            regola.contoId = conti.origine;
            regola.contoDestinazioneId = conti.destinazione;
            regola.strumentoId = idStrumenti[i];
            regola.descrizione = def.nome.toStdString();
            regola.frequenza = Frequenza::Mensile;
            regola.giornoDelMese = def.giornoRicorrenza;
            regola.dataInizio = inizio;
            regola.modalita = ModalitaRicorrenza::Automatica;
            const std::vector<std::string> errori = servizioRicorrenze.salva(regola);
            if (!errori.empty())
                throw std::runtime_error(def.nome.toStdString() + " (ricorrenza): " + errori.front());
            report.ricorrenze.append(QStringLiteral("%1: %2 %3, automatica, prima scadenza %4")
                                         .arg(def.nome, euro(regola.importo), qs(descrizioneFrequenza(regola)), dataIt(regola.prossimaScadenza)));
        }

        // --- Rifornimenti -------------------------------------------------
        std::vector<bool> usato(carburante.size(), false);
        int abbinati = 0;
        for (const RigaBenzina &r : leggiBenzina(workbook, primoMese.anno, report)) {
            Rifornimento rifornimento;
            rifornimento.data = r.data;
            rifornimento.kmTotali = r.km;
            rifornimento.importo = r.importo;
            if (!r.nota.isEmpty())
                rifornimento.nota = r.nota.toStdString();
            std::optional<std::size_t> migliore;
            for (std::size_t i = 0; i < carburante.size(); ++i) {
                if (usato[i] || carburante[i].data != r.data)
                    continue;
                const auto distanza = [&](std::size_t j) { return std::llabs((carburante[j].importo - r.importo).centesimi()); };
                if (!migliore || distanza(i) < distanza(*migliore))
                    migliore = i;
            }
            if (migliore) {
                usato[*migliore] = true;
                rifornimento.movimentoId = carburante[*migliore].id;
                ++abbinati;
                if (carburante[*migliore].importo != r.importo)
                    report.rifornimenti.append(QStringLiteral("%1 del %2: %3 nel registro, %4 nel movimento abbinato (differenza %5)")
                                                   .arg(r.origine, dataIt(r.data), euro(r.importo), euro(carburante[*migliore].importo),
                                                        euro(r.importo - carburante[*migliore].importo)));
            } else {
                report.rifornimenti.append(QStringLiteral("%1 del %2 (%3%4): nessun movimento di carburante nella stessa data, non abbinato")
                                               .arg(r.origine, dataIt(r.data), euro(r.importo),
                                                    r.nota.isEmpty() ? QString() : QStringLiteral(", «") + r.nota + QStringLiteral("»")));
            }
            archivio->rifornimenti().inserisci(rifornimento);
        }
        for (std::size_t i = 0; i < carburante.size(); ++i)
            if (!usato[i])
                report.rifornimenti.append(QStringLiteral("Movimento di carburante del %1 (%2, «%3») senza riga nel registro benzina")
                                               .arg(dataIt(carburante[i].data), euro(carburante[i].importo), qs(carburante[i].descrizione)));
        report.conteggi.append(QStringLiteral("%1 rifornimenti, %2 abbinati a un movimento").arg(archivio->rifornimenti().tutti().size()).arg(abbinati));

        // --- Verifica dei saldi di fine mese con le regole dell'app -----------
        const std::map<int, Denaro> riepilogo = leggiRiepilogo(workbook);
        bool coincidono = true;
        for (const auto &[mese, saldoFoglio] : mesi.saldoFinale) {
            const Denaro calcolato = servizioSaldi.saldoConto(corrente->id, mese.ultimoGiorno());
            QString riga = QStringLiteral("| %1 %2 | %3 | %4 |").arg(nomeMese(mese.mese)).arg(mese.anno).arg(euro(saldoFoglio), euro(calcolato));
            QString esitoRiga = calcolato == saldoFoglio ? QStringLiteral("ok") : QStringLiteral("**differenza %1**").arg(euro(calcolato - saldoFoglio));
            if (const auto r = riepilogo.find(mese.mese); r != riepilogo.end() && r->second != saldoFoglio)
                esitoRiga += QStringLiteral("; Riepilogo mensile: %1").arg(euro(r->second));
            coincidono = coincidono && calcolato == saldoFoglio;
            report.saldiMese.append(riga + QLatin1Char(' ') + esitoRiga + QStringLiteral(" |"));
        }
        esito.saldiCoincidono = coincidono && report.saldiRiga.isEmpty();

        // Versato degli strumenti calcolato dall'app = versato del foglio.
        for (const SituazioneStrumento &s : servizioInvestimenti.situazione(true).strumenti) {
            for (std::size_t i = 0; i < idStrumenti.size(); ++i) {
                const DefinizioneStrumento &def = mappatura.strumenti[static_cast<int>(i)];
                if (idStrumenti[i] != s.strumento.id || !def.rigaFoglio)
                    continue;
                const Denaro atteso = valoriFoglio.at(*def.rigaFoglio).versato;
                if (s.versato != atteso) {
                    report.anomalie.append(QStringLiteral("%1: versato calcolato dall'app %2, nel foglio %3")
                                               .arg(def.nome, euro(s.versato), euro(atteso)));
                    esito.saldiCoincidono = false;
                }
            }
        }

        const SituazioneInvestimenti situazione = servizioInvestimenti.situazione(false);
        report.conteggi.append(QStringLiteral("Saldo di apertura del conto corrente al %1: %2 (ricavato dalla prima riga del foglio)")
                                   .arg(dataIt(primoMese.primoGiorno()), euro(*mesi.saldoApertura)));
        report.conteggi.append(QStringLiteral("%1 movimenti importati, %2 strumenti, %3 ricorrenze")
                                   .arg(esito.movimenti).arg(idStrumenti.size()).arg(report.ricorrenze.size()));
        report.conteggi.append(QStringLiteral("Patrimonio al %1 (senza strumenti esterni): liquidità %2 + conto investimenti %3 = %4")
                                   .arg(dataIt(orologio.oggi()), euro(situazione.patrimonio.liquidita),
                                        euro(situazione.patrimonio.contoInvestimenti), euro(situazione.patrimonio.totale)));
        QMap<QString, int> ordinate;
        for (const auto &[nome, numero] : perRegola)
            ordinate.insert(nome, numero);
        QStringList distribuzione;
        for (auto it = ordinate.cbegin(); it != ordinate.cend(); ++it)
            distribuzione.append(QStringLiteral("%1: %2").arg(it.key()).arg(it.value()));
        report.conteggi.append(QStringLiteral("Movimenti per categoria: ") + distribuzione.join(QStringLiteral("; ")));
    }

    // L'archivio è chiuso: il database diventa definitivo solo ora.
    if (!QFile::rename(temporaneo, opzioni.fileDatabase))
        throw std::runtime_error(QStringLiteral("Impossibile rinominare %1").arg(temporaneo).toStdString());
    esito.database = true;
    esito.daRivedere = static_cast<int>(report.daRivedere.size());
    esito.anomalie = static_cast<int>(report.anomalie.size() + report.saldiRiga.size());

    // --- Report -------------------------------------------------------------
    QString testo;
    QTextStream out(&testo);
    out << "# Report di importazione del foglio\n\n"
        << "Foglio: `" << QFileInfo(opzioni.fileFoglio).fileName() << "` (letto in sola lettura)  \n"
        << "Database: `" << QFileInfo(opzioni.fileDatabase).fileName() << "`  \n"
        << "Situazione degli investimenti e partenza delle ricorrenze: " << dataIt(dataSituazione) << "\n\n"
        << "**Esito della verifica dei saldi: " << (esito.saldiCoincidono ? "tutti i saldi coincidono" : "CI SONO SCOSTAMENTI") << "**\n\n"
        << "## Riepilogo\n\n" << elencoMarkdown(report.conteggi, {})
        << "\n## Saldi di fine mese\n\nSaldo dell'ultima riga di ogni foglio mensile confrontato con il saldo del conto corrente "
           "calcolato dall'app dai movimenti importati.\n\n| Mese | Foglio | App | Esito |\n| --- | ---: | ---: | --- |\n";
    for (const QString &r : report.saldiMese)
        out << r << '\n';
    out << "\n## Saldo riga per riga\n\n"
        << elencoMarkdown(report.saldiRiga, QStringLiteral("Ogni riga del foglio torna con il saldo della riga precedente più entrata meno uscita."))
        << "\n## Strumenti\n\n" << elencoMarkdown(report.strumenti, QStringLiteral("Nessuno strumento."))
        << "\n## Versamenti uniti\n\nRighe dello stesso piano scritte in modo diverso nei mesi, unite in un versamento per strumento e mese.\n\n"
        << elencoMarkdown(report.uniti, QStringLiteral("Nessuno."))
        << "\n## Ricorrenze\n\n" << elencoMarkdown(report.ricorrenze, QStringLiteral("Nessuna."))
        << "\n## Date corrette\n\nRighe con una data fuori dal mese del foglio: si tiene il mese del foglio, il giorno resta quello scritto. "
           "La data originale è nella nota del movimento.\n\n" << elencoMarkdown(report.dateCorrette, QStringLiteral("Nessuna."))
        << "\n## Anomalie\n\n" << elencoMarkdown(report.anomalie, QStringLiteral("Nessuna."))
        << "\n## Da rivedere\n\nMovimenti importati con una categoria da confermare (regola con «segnala» o nessuna regola). "
           "Si correggono dall'app o aggiungendo una regola a `mappatura-categorie.csv` e rieseguendo l'import.\n\n"
        << elencoMarkdown(report.daRivedere, QStringLiteral("Nessuno."))
        << "\n## Registro benzina\n\n" << elencoMarkdown(report.rifornimenti, QStringLiteral("Tutti i rifornimenti sono abbinati con lo stesso importo."))
        << "\n## Righe ignorate\n\n" << elencoMarkdown(report.ignorate, QStringLiteral("Nessuna."));
    out.flush();

    QSaveFile file(opzioni.fileReport);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text) || file.write(testo.toUtf8()) < 0 || !file.commit())
        throw std::runtime_error(QStringLiteral("Impossibile scrivere il report %1").arg(opzioni.fileReport).toStdString());

    return esito;
}

} // namespace bilancio::importazione
