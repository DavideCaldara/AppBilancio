#include "servizi/servizioprovacalcoli.h"

#include "dominio/calcolosaldi.h"
#include "servizi/serviziobenzina.h"
#include "servizi/serviziocategorie.h"
#include "servizi/serviziomovimenti.h"
#include "servizi/serviziinvestimenti.h"
#include "servizi/serviziriconciliazione.h"
#include "servizi/servizioricorrenze.h"
#include "servizi/serviziosaldi.h"
#include "servizi/serviziosalvadanai.h"
#include "servizi/serviziostato.h"

#include <algorithm>
#include <sstream>
#include <vector>

namespace bilancio {

namespace {

// Larghezza in caratteri visibili di un testo UTF-8 (conta i code point).
std::size_t larghezza(std::string_view testo)
{
    return static_cast<std::size_t>(std::count_if(testo.begin(), testo.end(), [](char c) {
        return (static_cast<unsigned char>(c) & 0xC0) != 0x80;
    }));
}

std::string aSinistra(std::string_view testo, std::size_t colonne)
{
    std::string risultato(testo);
    for (std::size_t n = larghezza(testo); n < colonne; ++n)
        risultato += ' ';
    return risultato;
}

std::string aDestra(std::string_view testo, std::size_t colonne)
{
    std::string risultato;
    for (std::size_t n = larghezza(testo); n < colonne; ++n)
        risultato += ' ';
    risultato += testo;
    return risultato;
}

Data data(std::string_view iso)
{
    return *Data::daIso(iso);
}

Denaro importo(std::string_view testo)
{
    return *Denaro::analizza(testo);
}

// Contesto con i dati inventati della prova.
class Prova
{
public:
    Prova(Archivio &archivio, const Orologio &orologio) : m_archivio(archivio), m_movimenti(archivio, orologio) {}

    Id categoria(std::string_view nome)
    {
        for (const Categoria &c : m_archivio.categorie().tutte(true))
            if (!c.gruppo() && c.nome == nome)
                return c.id;
        throw ErroreDati("Categoria di prova non trovata: " + std::string(nome));
    }

    Movimento entrataOUscita(TipoMovimento tipo, std::string_view quando, std::string_view quanto,
                             std::string_view nomeCategoria, std::string descrizione, Id conto)
    {
        Movimento m;
        m.tipo = tipo;
        m.data = data(quando);
        m.importo = importo(quanto);
        m.contoId = conto;
        m.categoriaId = categoria(nomeCategoria);
        m.descrizione = std::move(descrizione);
        return m;
    }

    Movimento trasferimento(std::string_view quando, std::string_view quanto, Id da, Id verso, std::string descrizione)
    {
        Movimento m;
        m.tipo = TipoMovimento::Trasferimento;
        m.data = data(quando);
        m.importo = importo(quanto);
        m.contoId = da;
        m.contoDestinazioneId = verso;
        m.descrizione = std::move(descrizione);
        return m;
    }

    // Registra il movimento; gli errori finiscono nel resoconto.
    Id registra(Movimento m)
    {
        const std::vector<std::string> errori = m_movimenti.registra(m);
        for (const std::string &errore : errori)
            m_erroriInattesi.push_back(m.descrizione + ": " + errore);
        if (errori.empty())
            m_registrati.push_back(m);
        return m.id;
    }

    void elimina(Id id)
    {
        m_movimenti.elimina(id);
        for (Movimento &m : m_registrati)
            if (m.id == id)
                m.traccia.eliminatoIl = "eliminato";
    }

    std::vector<std::string> provaNonValido(Movimento m)
    {
        return m_movimenti.registra(m);
    }

    const std::vector<Movimento> &registrati() const { return m_registrati; }
    const std::vector<std::string> &erroriInattesi() const { return m_erroriInattesi; }

private:
    Archivio &m_archivio;
    ServizioMovimenti m_movimenti;
    std::vector<Movimento> m_registrati;
    std::vector<std::string> m_erroriInattesi;
};

void sezioneImporti(std::ostringstream &out)
{
    out << "2. Lettura e formattazione degli importi\n";
    for (std::string_view testo : {"12,50", "12.50", "12,5", "1.234,56 \xE2\x82\xAC", "1,234.56", "1.234",
                                   "0,1", "-7,5", "12,3,4", "1,234", "abc"}) {
        const std::optional<Denaro> letto = Denaro::analizza(testo);
        out << "   " << aSinistra("\xC2\xAB" + std::string(testo) + "\xC2\xBB", 16) << " -> "
            << (letto ? letto->formatta() : std::string("non valido")) << '\n';
    }
    out << '\n';
}

// Una riga con il valore calcolato e, se non torna, quello atteso.
void confronta(std::ostringstream &out, std::string_view etichetta, const std::string &calcolato, std::string_view atteso)
{
    out << "   " << aSinistra(etichetta, 44) << aDestra(calcolato, 14);
    if (calcolato != atteso)
        out << "   DIVERSO: doveva essere " << atteso;
    out << '\n';
}

// Una riga per un dato che il servizio deve rifiutare.
void confrontaRifiuto(std::ostringstream &out, std::string_view etichetta, const std::vector<std::string> &problemi)
{
    out << "   " << etichetta << ": "
        << (problemi.empty() ? std::string("ACCETTATO (errore!)") : "rifiutato - " + problemi.front()) << '\n';
}

// Segnala i problemi di un salvataggio che doveva riuscire.
void confrontaSalvato(std::ostringstream &out, std::string_view etichetta, const std::vector<std::string> &problemi)
{
    if (!problemi.empty())
        out << "   ERRORE inatteso, " << etichetta << ": " << problemi.front() << '\n';
}

std::string testoOppureVuoto(const std::optional<Denaro> &valore)
{
    return valore ? valore->formatta() : std::string("n.d.");
}

template <typename Intero>
std::string testoOppureVuoto(const std::optional<Intero> &valore)
{
    return valore ? std::to_string(*valore) : std::string("n.d.");
}

void sezioneBenzina(std::ostringstream &out, Archivio &archivio, const Orologio &orologio)
{
    out << "12. Registro benzina\n";
    ServizioBenzina benzina(archivio, orologio);
    const auto rifornimento = [](std::string_view quando, std::int64_t km, std::string_view quanto) {
        Rifornimento r;
        r.data = data(quando);
        r.kmTotali = km;
        r.importo = importo(quanto);
        return r;
    };
    for (Rifornimento r : {rifornimento("2026-01-10", 10000, "50,00"), rifornimento("2026-01-25", 10600, "60,00"),
                           rifornimento("2026-02-15", 11200, "54,00")})
        confrontaSalvato(out, "rifornimento", benzina.salva(r));

    const RegistroBenzina registro = benzina.registro();
    confronta(out, "rifornimenti", std::to_string(registro.righe.size()), "3");
    if (registro.righe.size() == 3) {
        confronta(out, "secondo: km parziali", testoOppureVuoto(registro.righe[1].kmParziali), "600");
        confronta(out, "secondo: costo ogni 100 km", testoOppureVuoto(registro.righe[1].costoPer100Km),
                  importo("10,00").formatta());
        confronta(out, "terzo: km parziali", testoOppureVuoto(registro.righe[2].kmParziali), "600");
        confronta(out, "terzo: costo ogni 100 km", testoOppureVuoto(registro.righe[2].costoPer100Km),
                  importo("9,00").formatta());
    }
    confronta(out, "km percorsi", std::to_string(registro.riepilogo.kmPercorsi), "1200");
    confronta(out, "costo medio ogni 100 km", testoOppureVuoto(registro.riepilogo.costoMedioPer100Km),
              importo("9,50").formatta());
    confronta(out, "km medi tra un pieno e l'altro", testoOppureVuoto(registro.riepilogo.kmMediTraPieni), "600");

    Rifornimento indietro = rifornimento("2026-02-20", 11000, "40,00");
    confrontaRifiuto(out, "rifornimento del 2026-02-20 con 11.000 km", benzina.salva(indietro));

    confrontaSalvato(out, "lettura di 11.500 km", benzina.aggiornaContachilometri(11500));
    const std::optional<Contachilometri> attuale = benzina.contachilometri();
    confronta(out, "contachilometri", attuale ? std::to_string(attuale->km) : std::string("n.d."), "11500");
    confronta(out, "viene da un rifornimento", attuale && attuale->daRifornimento ? "si" : "no", "no");
    confrontaRifiuto(out, "lettura di 11.100 km", benzina.aggiornaContachilometri(11100));
    out << '\n';
}

void sezioneSalvadanai(std::ostringstream &out, Archivio &archivio, const Orologio &orologio)
{
    out << "13. Salvadanai\n";
    ServizioSalvadanai salvadanai(archivio, orologio);
    Salvadanaio viaggio;
    viaggio.nome = "Viaggio";
    viaggio.obiettivo = importo("600,00");
    viaggio.dataObiettivo = data("2026-06-30");
    confrontaSalvato(out, "salvadanaio Viaggio", salvadanai.salva(viaggio));
    Salvadanaio bicicletta; // senza obiettivo, resta aperto
    bicicletta.nome = "Bicicletta";
    confrontaSalvato(out, "salvadanaio Bicicletta", salvadanai.salva(bicicletta));

    const auto aggiungiQuota = [&](Id salvadanaioId, std::string_view quando, std::string_view quanto) {
        QuotaSalvadanaio quota;
        quota.salvadanaioId = salvadanaioId;
        quota.data = data(quando);
        quota.importo = importo(quanto);
        return salvadanai.salvaQuota(quota);
    };
    confrontaSalvato(out, "quota di gennaio", aggiungiQuota(viaggio.id, "2026-01-10", "100,00"));
    confrontaSalvato(out, "quota di febbraio", aggiungiQuota(viaggio.id, "2026-02-10", "50,00"));
    confrontaSalvato(out, "quota della bicicletta", aggiungiQuota(bicicletta.id, "2026-02-12", "80,00"));

    const auto mostra = [&](std::string_view accantonato, std::string_view mancante, std::string_view permille,
                            std::string_view mesi, std::string_view quotaSuggerita) {
        const SituazioneSalvadanaio s = salvadanai.situazione(viaggio.id).value_or(SituazioneSalvadanaio{});
        confronta(out, "accantonato", s.accantonato.formatta(), importo(accantonato).formatta());
        confronta(out, "mancante", testoOppureVuoto(s.mancante), importo(mancante).formatta());
        confronta(out, "avanzamento (millesimi)", testoOppureVuoto(s.permille), permille);
        confronta(out, "mesi rimanenti", testoOppureVuoto(s.mesiRimanenti), mesi);
        confronta(out, "quota suggerita", testoOppureVuoto(s.quotaSuggerita), importo(quotaSuggerita).formatta());
    };
    mostra("150,00", "450,00", "250", "4", "112,50");
    out << "   dopo una quota di 50,00 del 2026-03-01\n";
    confrontaSalvato(out, "quota di marzo", aggiungiQuota(viaggio.id, "2026-03-01", "50,00"));
    mostra("200,00", "400,00", "333", "3", "133,34");

    confrontaRifiuto(out, "quota con data futura", aggiungiQuota(viaggio.id, "2026-03-02", "10,00"));
    confronta(out, "messo da parte in tutto", salvadanai.elenco().accantonato.formatta(), importo("280,00").formatta());
    confrontaSalvato(out, "conclusione", salvadanai.concludi(viaggio.id, std::nullopt));
    confrontaRifiuto(out, "quota in un salvadanaio concluso", aggiungiQuota(viaggio.id, "2026-03-01", "10,00"));
    confronta(out, "messo da parte, senza il concluso", salvadanai.elenco().accantonato.formatta(),
              importo("80,00").formatta());
    out << '\n';
}

void sezioneCategorie(std::ostringstream &out, Archivio &archivio, const Orologio &orologio)
{
    out << "14. Categorie\n";
    ServizioCategorie categorie(archivio);
    ServizioBenzina benzina(archivio, orologio);
    const auto trova = [&](std::string_view nome) {
        for (const Categoria &c : archivio.categorie().tutte(true))
            if (!c.gruppo() && c.nome == nome)
                return c.id;
        throw ErroreDati("Categoria di prova non trovata: " + std::string(nome));
    };
    const Id rimborsi = trova("Rimborsi");
    const Id carburante = trova("Carburante");
    confrontaSalvato(out, "rinomina di Rimborsi", categorie.rinomina(rimborsi, "Soldi restituiti"));
    confrontaSalvato(out, "rinomina di Carburante", categorie.rinomina(carburante, "Pieno"));
    confrontaSalvato(out, "icona di Carburante", categorie.impostaIcona(carburante, "strada"));
    confronta(out, "Rimborsi riconosciuta se rinominata", categorie.categoriaRimborsi() == rimborsi ? "si" : "no", "si");
    confronta(out, "Carburante riconosciuta se rinominata", benzina.categoriaCarburante(carburante) ? "si" : "no", "si");
    confrontaRifiuto(out, "rinomina di Spesa in \xC2\xABUsc\xC3\xACte e LOCALI\xC2\xBB",
                     categorie.rinomina(trova("Spesa"), "Usc\xC3\xACte e LOCALI"));
}

} // namespace

std::string ServizioProvaCalcoli::esegui()
{
    std::ostringstream out;
    const OrologioFisso orologio(data("2026-03-01"), "2026-03-01T09:00:00.000Z");

    std::unique_ptr<Archivio> archivio;
    try {
        archivio = m_creaArchivioVuoto(orologio);
    } catch (const std::exception &errore) {
        return std::string("ERRORE nella creazione del database di prova: ") + errore.what();
    }

    try {
        out << "Prova dei calcoli su un database nuovo, in memoria, con dati INVENTATI.\n"
               "Il database dell'app non viene toccato.\n\n";

        // --- 1. Migrazioni e dati iniziali ------------------------------------
        ServizioStato servizioStato(*archivio);
        const StatoArchivio stato = servizioStato.stato();
        out << "1. Migrazioni e dati iniziali\n"
            << "   Versione dello schema: " << stato.informazioni.versioneSchema << '\n'
            << "   Conti:";
        for (const Conto &conto : stato.conti)
            out << ' ' << conto.nome << (conto.principale ? " (principale)" : "") << ';';
        out << "\n   Gruppi: " << stato.gruppi << " (archiviati " << stato.gruppiArchiviati << ")"
            << ", categorie: " << stato.categorie << " (archiviate " << stato.categorieArchiviate << ")\n\n";

        sezioneImporti(out);

        // --- 3. Movimenti inventati -------------------------------------------
        Conto corrente = *archivio->conti().principale();
        corrente.saldoApertura = importo("1.000,00");
        corrente.dataApertura = data("2026-01-01");
        archivio->conti().aggiorna(corrente);
        Id investimenti = 0;
        for (const Conto &conto : archivio->conti().tutti())
            if (conto.tipo == TipoConto::Investimenti)
                investimenti = conto.id;

        Prova prova(*archivio, orologio);
        const Id cc = corrente.id;
        using enum TipoMovimento;

        prova.registra(prova.entrataOUscita(Uscita, "2026-01-05", "45,30", "Spesa", "Supermercato", cc));
        prova.registra(prova.entrataOUscita(Entrata, "2026-01-10", "1.500,00", "Stipendio", "Stipendio gennaio", cc));
        prova.registra(prova.entrataOUscita(Uscita, "2026-01-12", "60,00", "Carburante", "Benzina", cc));
        prova.registra(prova.trasferimento("2026-01-15", "200,00", cc, investimenti, "Versamento sul conto investimenti"));
        const Id regalo = prova.registra(prova.entrataOUscita(Uscita, "2026-01-20", "80,00", "Regali", "Regalo di compleanno", cc));
        Movimento caparra = prova.entrataOUscita(Uscita, "2026-01-25", "300,00", "Vacanze e gite", "Caparra viaggio", cc);
        caparra.esclusaDalleStatistiche = true;
        prova.registra(caparra);
        const Id pizzeria = prova.registra(prova.entrataOUscita(Uscita, "2026-01-28", "12,50", "Uscite e locali", "Pizzeria (poi eliminata)", cc));
        prova.elimina(pizzeria);

        Movimento rimborso = prova.entrataOUscita(Entrata, "2026-02-03", "30,00", "Rimborsi", "Quota del regalo rimborsata", cc);
        rimborso.rimborsaMovimentoId = regalo;
        prova.registra(rimborso);
        prova.registra(prova.entrataOUscita(Entrata, "2026-02-10", "1.500,00", "Stipendio", "Stipendio febbraio", cc));
        prova.registra(prova.entrataOUscita(Uscita, "2026-02-14", "25,00", "Cinema e concerti", "Cinema", cc));
        prova.registra(prova.trasferimento("2026-02-20", "100,00", investimenti, cc, "Prelievo dal conto investimenti"));
        prova.registra(prova.entrataOUscita(Uscita, "2026-02-27", "9,99", "Telefono", "Ricarica telefono", cc));

        out << "3. Movimenti inventati sul conto corrente (saldo di apertura "
            << corrente.saldoApertura.formatta() << " al " << corrente.dataApertura->iso() << ")\n"
            << "   " << aSinistra("data", 11) << aSinistra("tipo", 14) << aDestra("importo", 13)
            << aDestra("saldo", 14) << "   descrizione\n";

        std::vector<Movimento> ordinati = prova.registrati();
        std::ranges::stable_sort(ordinati, [](const Movimento &a, const Movimento &b) {
            return a.data != b.data ? a.data < b.data : a.id < b.id;
        });
        Denaro progressivo = corrente.saldoApertura;
        for (const Movimento &m : ordinati) {
            const Denaro effetto = effettoSulConto(m, cc);
            progressivo += effetto;
            std::string note;
            if (m.traccia.eliminato()) note += " [eliminato: non conta]";
            if (m.esclusaDalleStatistiche) note += " [escluso dalle statistiche]";
            if (m.rimborsaMovimentoId) note += " [rimborsa il movimento " + std::to_string(*m.rimborsaMovimentoId) + "]";
            out << "   " << aSinistra(m.data.iso(), 11) << aSinistra(std::string(testo(m.tipo)), 14)
                << aDestra((m.traccia.eliminato() ? Denaro{} : effetto).formatta(), 13)
                << aDestra(progressivo.formatta(), 14) << "   #" << m.id << ' ' << m.descrizione << note << '\n';
        }
        out << '\n';

        // --- 4. Riepiloghi calcolati dal database --------------------------------
        ServizioSaldi saldi(*archivio);
        out << "4. Riepilogo per mese del conto corrente (calcolato dal database)\n";
        for (const Mese mese : {Mese{2026, 1}, Mese{2026, 2}}) {
            const RiepilogoMese r = saldi.riepilogoMese(cc, mese);
            const auto riga = [&out](std::string_view etichetta, Denaro valore) {
                out << "   " << aSinistra(etichetta, 30) << aDestra(valore.formatta(), 14) << '\n';
            };
            out << "   " << mese.nome() << '\n';
            riga("saldo a inizio mese", r.saldoInizio);
            riga("entrate", r.totali.entrate);
            riga("uscite (lorde, non escluse)", r.totali.usciteLorde);
            riga("rimborsi collegati", r.totali.rimborsi);
            riga("uscite effettive", r.totali.usciteEffettive);
            riga("trasferimenti in uscita", r.totali.trasferimentiInUscita);
            riga("trasferimenti in entrata", r.totali.trasferimentiInEntrata);
            riga("variazione del mese", r.totali.variazione);
            riga("liquidità a fine mese", r.saldoFine);
        }
        const Denaro saldoFinale = saldi.saldoConto(cc, data("2026-02-28"));
        out << "   Saldo al 2026-02-28 dal database: " << saldoFinale.formatta()
            << (saldoFinale == progressivo ? "  (coincide con il saldo progressivo)" : "  (DIVERSO dal saldo progressivo!)")
            << "\n\n";

        // --- 5. Movimenti non validi ---------------------------------------------
        out << "5. Movimenti non validi (devono essere rifiutati)\n";
        const auto provaRifiuto = [&](std::string_view titolo, Movimento m) {
            const std::vector<std::string> errori = prova.provaNonValido(std::move(m));
            out << "   " << titolo << ": " << (errori.empty() ? "ACCETTATO (errore!)" : "rifiutato") << '\n';
            for (const std::string &errore : errori)
                out << "      - " << errore << '\n';
        };
        provaRifiuto("uscita con categoria di entrata",
                     prova.entrataOUscita(Uscita, "2026-02-28", "10,00", "Stipendio", "Prova", cc));
        Movimento senzaConti = prova.trasferimento("2026-02-28", "10,00", cc, cc, "Prova");
        senzaConti.contoId.reset();
        senzaConti.contoDestinazioneId.reset();
        provaRifiuto("trasferimento senza conti", senzaConti);
        Movimento zero = prova.entrataOUscita(Uscita, "2026-02-28", "1,00", "Spesa", "Prova", cc);
        zero.importo = Denaro{};
        provaRifiuto("uscita di importo zero", zero);
        out << '\n';

        // --- 6. Eliminazione di una spesa rimborsata e annullamento ------------
        ServizioMovimenti movimenti(*archivio, orologio);
        const auto totaliGennaioFebbraio = [&](std::string_view titolo) {
            const RiepilogoMese gennaio = saldi.riepilogoMese(cc, Mese{2026, 1});
            const RiepilogoMese febbraio = saldi.riepilogoMese(cc, Mese{2026, 2});
            out << "   " << aSinistra(titolo, 34)
                << "uscite eff. gennaio " << aDestra(gennaio.totali.usciteEffettive.formatta(), 11)
                << "   entrate febbraio " << aDestra(febbraio.totali.entrate.formatta(), 11) << '\n';
        };
        out << "6. Eliminazione della spesa rimborsata (#" << regalo << ") e annullamento\n";
        totaliGennaioFebbraio("prima");
        const EliminazioneMovimento eliminazione = movimenti.elimina(regalo);
        out << "   rimborsi scollegati: " << eliminazione.rimborsiScollegati.size() << '\n';
        totaliGennaioFebbraio("dopo l'eliminazione");
        movimenti.ripristina(eliminazione);
        totaliGennaioFebbraio("dopo l'annullamento");
        out << '\n';

        // --- 7. Riepilogo per categoria -------------------------------------------
        out << "7. Riepilogo per categoria di gennaio 2026\n";
        const RiepilogoCategorie perCategoria = saldi.riepilogoCategorie(cc, Mese{2026, 1});
        for (const GruppoRiepilogo &gruppo : perCategoria.uscite)
            for (const VoceRiepilogoCategoria &voce : gruppo.categorie)
                out << "   uscita  " << aSinistra(gruppo.nome + " > " + voce.nome, 34) << aDestra(voce.netto.formatta(), 12)
                    << (voce.rimborsi.zero() ? "" : "   (lordo " + voce.lordo.formatta() + ", rimborsi " + voce.rimborsi.formatta() + ")")
                    << '\n';
        for (const GruppoRiepilogo &gruppo : perCategoria.entrate)
            for (const VoceRiepilogoCategoria &voce : gruppo.categorie)
                out << "   entrata " << aSinistra(gruppo.nome + " > " + voce.nome, 34) << aDestra(voce.netto.formatta(), 12) << '\n';
        out << "   somma uscite per categoria " << perCategoria.totaleUscite.formatta()
            << (perCategoria.totaleUscite == perCategoria.totali.usciteEffettive ? " = uscite effettive" : " DIVERSA dalle uscite effettive!")
            << "; somma entrate " << perCategoria.totaleEntrate.formatta()
            << (perCategoria.totaleEntrate == perCategoria.totali.entrate ? " = entrate" : " DIVERSA dalle entrate!") << '\n';
        out << '\n';

        // --- 8. Riconciliazione -----------------------------------------------------
        out << "8. Riconciliazione (discrepanza = saldo calcolato - saldo reale)\n";
        ServizioRiconciliazione riconciliazione(*archivio, orologio);
        riconciliazione.registra(data("2026-01-31"), importo("1.814,70"), "estratto conto di gennaio");
        riconciliazione.registra(data("2026-02-28"), importo("3.400,00"), "app della banca");
        riconciliazione.registra(data("2026-02-10"), importo("3.350,00"), "");
        for (const VoceRiconciliazione &voce : riconciliazione.storico())
            out << "   " << voce.riconciliazione.data.iso()
                << "   banca " << aDestra(voce.riconciliazione.saldoReale.formatta(), 11)
                << "   app " << aDestra(voce.saldoCalcolato.formatta(), 11)
                << "   discrepanza " << aDestra(voce.discrepanza.formatta(), 9) << '\n';
        const std::vector<std::string> futura = riconciliazione.registra(data("2026-03-02"), importo("1,00"), "");
        out << "   riconciliazione con data futura: " << (futura.empty() ? "ACCETTATA (errore!)" : "rifiutata") << '\n';
        out << '\n';

        // --- 9. Andamento degli ultimi mesi (statistiche) ----------------------------
        out << "9. Andamento dei 3 mesi fino a febbraio 2026 (confronto con il riepilogo di ogni mese)\n";
        for (const RiepilogoMese &r : saldi.andamento(cc, Mese{2026, 2}, 3)) {
            const RiepilogoCategorie c = saldi.riepilogoCategorie(cc, r.mese);
            const bool coincide = c.totaleUscite == r.totali.usciteEffettive && c.totaleEntrate == r.totali.entrate;
            out << "   " << aSinistra(r.mese.nome(), 16)
                << "entrate " << aDestra(r.totali.entrate.formatta(), 11)
                << "   uscite effettive " << aDestra(r.totali.usciteEffettive.formatta(), 10)
                << (coincide ? "   = somma delle categorie" : "   DIVERSO dalla somma delle categorie!") << '\n';
        }
        out << '\n';

        // --- 10. Spese ricorrenti -----------------------------------------------------
        out << "10. Spese ricorrenti (oggi per la prova: " << orologio.oggi().iso() << ")\n";
        ServizioRicorrenze ricorrenze(*archivio, orologio);
        const auto regola = [&](std::string nome, TipoMovimento tipo, std::string_view quanto, Frequenza frequenza,
                                std::string_view inizio, std::optional<int> giorno, ModalitaRicorrenza modalita) {
            RegolaRicorrente r;
            r.nome = std::move(nome);
            r.tipo = tipo;
            r.importo = importo(quanto);
            r.frequenza = frequenza;
            r.dataInizio = data(inizio);
            r.giornoDelMese = giorno;
            r.modalita = modalita;
            r.contoId = cc;
            return r;
        };
        RegolaRicorrente telefono = regola("Telefono (giorno 31)", Uscita, "9,99", Frequenza::Mensile, "2025-12-31", 31,
                                           ModalitaRicorrenza::Automatica);
        telefono.categoriaId = prova.categoria("Telefono");
        RegolaRicorrente palestra = regola("Palestra (da confermare)", Uscita, "35,00", Frequenza::Mensile, "2026-01-05",
                                           std::nullopt, ModalitaRicorrenza::Conferma);
        palestra.categoriaId = prova.categoria("Attività e parchi");
        RegolaRicorrente bisestile = regola("Assicurazione (29 febbraio)", Uscita, "120,00", Frequenza::Annuale,
                                            "2024-02-29", std::nullopt, ModalitaRicorrenza::Automatica);
        bisestile.categoriaId = prova.categoria("Bollo e tasse auto");
        RegolaRicorrente piano = regola("Piano di accumulo", Trasferimento, "50,00", Frequenza::Settimanale,
                                        "2026-02-09", std::nullopt, ModalitaRicorrenza::Automatica);
        piano.contoDestinazioneId = investimenti;

        for (RegolaRicorrente *r : {&telefono, &palestra, &bisestile, &piano}) {
            const AnteprimaRegola anteprima = ricorrenze.anteprima(*r);
            const std::vector<std::string> errori = ricorrenze.salva(*r);
            out << "   regola «" << r->nome << "»: " << anteprima.frequenza << ", arretrati " << anteprima.arretrati
                << (errori.empty() ? "" : "  ERRORE: " + errori.front()) << '\n';
        }

        const EsitoGenerazione prima = ricorrenze.genera();
        out << "   prima generazione: " << prima.registrati << " movimenti registrati, " << prima.daConfermare
            << " da confermare" << (prima.errori.empty() ? "" : ", errori: " + prima.errori.front()) << '\n';
        for (const Movimento &m : archivio->movimenti().finoA(orologio.oggi()))
            if (m.regolaRicorrenteId)
                out << "      " << m.data.iso() << "  " << aSinistra(m.descrizione, 30) << aDestra(m.importo.formatta(), 10) << '\n';
        const EsitoGenerazione seconda = ricorrenze.genera();
        out << "   seconda generazione (riapertura dell'app): " << seconda.registrati << " registrati, "
            << seconda.daConfermare << " da confermare" << (seconda.registrati + seconda.daConfermare == 0 ? " (nessun doppione)" : "  DOPPIONI!") << '\n';

        const std::vector<VoceOccorrenza> inAttesa = ricorrenze.daConfermare();
        out << "   in attesa di conferma: " << inAttesa.size() << '\n';
        if (inAttesa.size() == 2) {
            const std::vector<std::string> errori = ricorrenze.conferma(inAttesa[0].occorrenza.id);
            ricorrenze.salta(inAttesa[1].occorrenza.id);
            out << "   confermata quella del " << inAttesa[0].occorrenza.scadenza.iso()
                << (errori.empty() ? "" : " ERRORE: " + errori.front())
                << ", saltata quella del " << inAttesa[1].occorrenza.scadenza.iso()
                << "; restano in attesa: " << ricorrenze.daConfermare().size() << '\n';
        }
        const EsitoGenerazione terza = ricorrenze.genera();
        out << "   terza generazione: " << terza.registrati + terza.daConfermare << " nuove occorrenze\n";
        for (const VoceRegola &voce : ricorrenze.regole())
            out << "   prossima scadenza di «" << voce.regola.nome << "»: "
                << (voce.prossima ? voce.prossima->iso() : std::string("nessuna")) << '\n';
        out << '\n';

        // --- 11. Investimenti -----------------------------------------------------------
        out << "11. Investimenti: versato, rendimento, patrimonio\n";
        ServizioInvestimenti investimentiServizio(*archivio, orologio);
        Strumento fondo;
        fondo.nome = "Fondo azionario";
        fondo.tipo = TipoStrumento::Fondo;
        fondo.custodia = Custodia::ContoInvestimenti;
        fondo.versatoIniziale = importo("1.000,00");
        fondo.dataApertura = data("2025-06-01");
        investimentiServizio.salva(fondo, importo("1.050,00"));
        Strumento polizza;
        polizza.nome = "Polizza vita";
        polizza.tipo = TipoStrumento::Polizza;
        polizza.custodia = Custodia::Esterno;
        polizza.versatoIniziale = importo("5.000,00");
        polizza.dataApertura = data("2024-01-01");
        investimentiServizio.salva(polizza, importo("5.000,00"));

        const auto versamento = [&](std::string_view quando, std::string_view quanto, std::optional<Id> da,
                                    std::optional<Id> verso, Id strumento, std::string descrizione) {
            Movimento m;
            m.tipo = TipoMovimento::Trasferimento;
            m.data = data(quando);
            m.importo = importo(quanto);
            m.contoId = da;
            m.contoDestinazioneId = verso;
            m.strumentoId = strumento;
            m.descrizione = std::move(descrizione);
            prova.registra(m);
        };
        versamento("2026-01-20", "150,00", cc, investimenti, fondo.id, "Versamento fondo");
        versamento("2026-02-20", "150,00", cc, investimenti, fondo.id, "Versamento fondo");
        versamento("2026-02-25", "100,00", investimenti, cc, fondo.id, "Prelievo dal fondo");
        versamento("2026-02-15", "200,00", cc, std::nullopt, polizza.id, "Premio polizza");
        investimentiServizio.aggiornaValore(fondo.id, data("2026-02-28"), importo("1.300,00"));
        investimentiServizio.aggiornaValore(fondo.id, data("2026-02-28"), importo("1.320,00")); // sostituisce
        investimentiServizio.aggiornaValore(polizza.id, data("2026-02-28"), importo("5.150,00"));
        out << "   valutazioni del fondo: " << investimentiServizio.valutazioni(fondo.id).size()
            << " (la seconda del 28 febbraio sostituisce la prima)\n";

        const auto percento = [](std::optional<std::int64_t> centesimi) {
            if (!centesimi)
                return std::string("n.d.");
            const std::int64_t assoluto = *centesimi < 0 ? -*centesimi : *centesimi;
            const std::string decimali = std::to_string(assoluto % 100);
            return std::string(*centesimi < 0 ? "-" : "") + std::to_string(assoluto / 100) + ","
                + (decimali.size() == 1 ? "0" : "") + decimali + " %";
        };
        for (const bool includiEsterni : {false, true}) {
            const SituazioneInvestimenti s = investimentiServizio.situazione(includiEsterni);
            if (!includiEsterni) {
                for (const SituazioneStrumento &st : s.strumenti)
                    out << "   " << aSinistra(st.strumento.nome, 18) << "versato " << aDestra(st.versato.formatta(), 11)
                        << "   valore " << aDestra(st.valore.formatta(), 11)
                        << "   rendimento " << aDestra(st.rendimento.formatta(), 10)
                        << "   " << aDestra(percento(st.rendimentoCentesimiDiPunto), 8) << '\n';
                out << "   trasferimenti senza strumento: " << s.trasferimentiSenzaStrumento
                    << " per " << s.importoSenzaStrumento.formatta() << " netti\n";
            }
            const Patrimonio &p = s.patrimonio;
            const Denaro atteso = p.liquidita + p.contoInvestimenti + (includiEsterni ? p.esterni : Denaro{});
            out << "   patrimonio " << (includiEsterni ? "con gli esterni   " : "senza gli esterni ")
                << aDestra(p.totale.formatta(), 12) << "  = liquidità " << p.liquidita.formatta()
                << " + conto investimenti " << p.contoInvestimenti.formatta()
                << (includiEsterni ? " + esterni " + p.esterni.formatta() : std::string())
                << (p.totale == atteso ? "" : "  ERRORE!") << '\n';
        }

        // Il saldo dal database (SQL) deve coincidere con quello calcolato in C++.
        out << "   saldi dal database e saldi calcolati dai movimenti:";
        int saldiSbagliati = 0;
        for (const Conto &conto : archivio->conti().tutti())
            for (const std::string_view giorno : {"2025-12-31", "2026-01-15", "2026-01-31", "2026-02-15", "2026-02-28", "2026-03-01"}) {
                const Data al = data(giorno);
                const Denaro daSql = saldi.saldoConto(conto.id, al);
                const Denaro daMovimenti = saldoConto(conto, archivio->movimenti().finoA(al), al);
                if (daSql != daMovimenti) {
                    ++saldiSbagliati;
                    out << "\n      DIVERSO: " << conto.nome << " al " << giorno << ", database " << daSql.formatta()
                        << ", movimenti " << daMovimenti.formatta();
                }
            }
        out << (saldiSbagliati == 0 ? " coincidono\n" : "\n") << '\n';

        sezioneBenzina(out, *archivio, orologio);
        sezioneSalvadanai(out, *archivio, orologio);

        sezioneCategorie(out, *archivio, orologio);

        if (!prova.erroriInattesi().empty()) {
            out << "\nERRORI INATTESI nella registrazione dei dati di prova:\n";
            for (const std::string &errore : prova.erroriInattesi())
                out << "   - " << errore << '\n';
        }
    } catch (const std::exception &errore) {
        out << "\nERRORE durante la prova: " << errore.what() << '\n';
    }
    return out.str();
}

} // namespace bilancio
