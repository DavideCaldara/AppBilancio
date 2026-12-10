# Database

Bilancio salva tutto in un unico file SQLite, aperto tramite QtSql da `ArchivioSqlite` (`src/dati/archiviosqlite.cpp`). Lo schema nasce e cambia solo con le **migrazioni** di `src/dati/migrazioni.cpp`; la versione raggiunta è in `PRAGMA user_version`.

**Versione attuale dello schema: 8.**

La descrizione di riferimento del modello dati è nella sezione 5 della [specifica](specifica.md#5-modello-dati); questo documento riporta lo schema come risulta dalle migrazioni.

## Dove sta il file

| Piattaforma | Percorso |
| --- | --- |
| Windows | `%APPDATA%\Bilancio\bilancio.db` |
| Android | `bilancio.db` nella cartella privata dell'app (non accessibile alle altre app) |
| Sviluppo | qualsiasi file indicato con `--database <file>` (vedi [sviluppo.md](sviluppo.md)) |

Accanto al database possono comparire per breve tempo i file di segnale `bilancio.db.ripristino-pendente` (backup verificato, da applicare al prossimo avvio) e `bilancio.db.azzeramento-pendente` (azzeramento richiesto). Le preferenze (tema, ultima versione vista, ultimo backup, cartella del backup automatico, interruttore degli strumenti esterni, nomi tolti dai suggerimenti dei salvadanai…) **non** sono nel database ma in `impostazioni.ini`, nella stessa cartella.

## Convenzioni

- Nomi di tabelle e colonne in italiano, al singolare.
- **Importi** in centesimi interi, colonne `*_centesimi` (`INTEGER`). Unica eccezione: `rifornimento.litri` (`REAL`), che non è un importo.
- **Date** di calendario come testo `AAAA-MM-GG` (data locale, senza fuso).
- **Colonne comuni** a tutte le tabelle: `creato_il TEXT NOT NULL`, `aggiornato_il TEXT NOT NULL`, `eliminato_il TEXT` (istanti ISO 8601 in UTC, per esempio `2026-12-01T13:45:12.345Z`). Sono omesse nelle tabelle qui sotto.
- **Cancellazione logica**: un record eliminato ha `eliminato_il` valorizzato e resta nel database.
- **`uuid`** univoco su ogni tabella di dati (tutte tranne `occorrenza_ricorrente` e `meta_app`), per la sincronizzazione futura.
- I booleani sono `INTEGER` 0/1.
- I vincoli tra colonne non esprimibili in SQL (per esempio categoria obbligatoria per entrate e uscite, natura coerente) sono applicati dal dominio, in `src/dominio/regolemovimento.cpp`.
- I saldi **non** sono memorizzati: si calcolano da movimenti e valutazioni.

## Tabelle

### `conto`

| Colonna | Tipo | Note |
| --- | --- | --- |
| `id` | INTEGER PK | |
| `uuid` | TEXT NOT NULL UNIQUE | |
| `nome` | TEXT NOT NULL | |
| `tipo` | TEXT NOT NULL | `corrente` o `investimenti` |
| `valuta` | TEXT NOT NULL | default `EUR` |
| `saldo_apertura_centesimi` | INTEGER NOT NULL | default 0 |
| `data_apertura` | TEXT | |
| `principale` | INTEGER NOT NULL | 1 per il conto corrente principale |
| `archiviato` | INTEGER NOT NULL | default 0 |

La migrazione 2 crea «Conto corrente» (corrente, principale) e «Conto investimenti».

### `categoria`

| Colonna | Tipo | Note |
| --- | --- | --- |
| `id` | INTEGER PK | |
| `uuid` | TEXT NOT NULL UNIQUE | |
| `padre_id` | INTEGER → `categoria(id)` | NULL = gruppo; valorizzato = categoria del gruppo |
| `nome` | TEXT NOT NULL | |
| `colore` | TEXT | `#rrggbb`; usato dai gruppi, le categorie prendono quello del gruppo |
| `natura` | TEXT NOT NULL | `uscita` o `entrata` |
| `ordine` | INTEGER NOT NULL | posizione nel livello |
| `archiviata` | INTEGER NOT NULL | default 0 |
| `icona` | TEXT | nome di un'icona disegnata nell'app; solo categorie (migrazione 5) |

### `movimento`

| Colonna | Tipo | Note |
| --- | --- | --- |
| `id` | INTEGER PK | |
| `uuid` | TEXT NOT NULL UNIQUE | |
| `data` | TEXT NOT NULL | `AAAA-MM-GG` |
| `importo_centesimi` | INTEGER NOT NULL | `> 0`; il segno deriva da tipo e direzione |
| `tipo` | TEXT NOT NULL | `entrata`, `uscita` o `trasferimento` |
| `conto_id` | INTEGER → `conto(id)` | conto di origine; NULL solo per un trasferimento da uno strumento esterno |
| `conto_destinazione_id` | INTEGER → `conto(id)` | solo trasferimenti; NULL se verso uno strumento esterno |
| `categoria_id` | INTEGER → `categoria(id)` | obbligatoria per entrata e uscita, NULL per trasferimento |
| `strumento_id` | INTEGER → `strumento(id)` | strumento coinvolto in un trasferimento |
| `descrizione` | TEXT NOT NULL | default `''` |
| `nota` | TEXT | |
| `rimborsa_movimento_id` | INTEGER → `movimento(id)` | entrata che rimborsa una spesa |
| `esclusa_dalle_statistiche` | INTEGER NOT NULL | default 0 |
| `regola_ricorrente_id` | INTEGER → `regola_ricorrente(id)` | regola che ha generato il movimento |

Indici: `ix_movimento_data(data)`, `ix_movimento_categoria_data(categoria_id, data)`, `ix_movimento_rimborsa(rimborsa_movimento_id)` (migrazione 8).

### `strumento`

| Colonna | Tipo | Note |
| --- | --- | --- |
| `id` | INTEGER PK | |
| `uuid` | TEXT NOT NULL UNIQUE | |
| `nome` | TEXT NOT NULL | |
| `tipo` | TEXT NOT NULL | `fondo`, `certificato`, `polizza`, `previdenza`, `altro` |
| `custodia` | TEXT NOT NULL | `conto_investimenti` o `esterno` |
| `identificativo` | TEXT | ISIN o altro, facoltativo |
| `versato_iniziale_centesimi` | INTEGER NOT NULL | versato prima dell'app, default 0 |
| `data_apertura` | TEXT | |
| `archiviato` | INTEGER NOT NULL | 1 = strumento chiuso |
| `escluso_dal_patrimonio` | INTEGER NOT NULL | default 0 (migrazione 3) |

### `valutazione`

| Colonna | Tipo | Note |
| --- | --- | --- |
| `id` | INTEGER PK | |
| `uuid` | TEXT NOT NULL UNIQUE | |
| `strumento_id` | INTEGER NOT NULL → `strumento(id)` | |
| `data` | TEXT NOT NULL | |
| `valore_centesimi` | INTEGER NOT NULL | valore di mercato alla data |

Vincolo: `UNIQUE(strumento_id, data)` (una valutazione per strumento e giorno).

### `regola_ricorrente`

| Colonna | Tipo | Note |
| --- | --- | --- |
| `id` | INTEGER PK | |
| `uuid` | TEXT NOT NULL UNIQUE | |
| `nome` | TEXT NOT NULL | |
| `tipo` | TEXT NOT NULL | `entrata`, `uscita` o `trasferimento` |
| `importo_centesimi` | INTEGER NOT NULL | `> 0` |
| `conto_id`, `conto_destinazione_id` | INTEGER → `conto(id)` | come in `movimento` |
| `categoria_id` | INTEGER → `categoria(id)` | |
| `strumento_id` | INTEGER → `strumento(id)` | |
| `descrizione` | TEXT NOT NULL | default `''` |
| `frequenza` | TEXT NOT NULL | `giornaliera`, `settimanale`, `mensile`, `annuale` |
| `intervallo` | INTEGER NOT NULL | ogni N periodi, default 1 |
| `giorno_del_mese` | INTEGER | per le mensili; 31 = ultimo giorno nei mesi corti |
| `giorno_settimana` | INTEGER | non usata: le settimanali seguono il giorno della data di inizio |
| `data_inizio` | TEXT NOT NULL | |
| `data_fine` | TEXT | NULL = senza fine |
| `prossima_scadenza` | TEXT NOT NULL | |
| `modalita` | TEXT NOT NULL | `automatica` (default) o `conferma` |
| `attiva` | INTEGER NOT NULL | default 1 |

### `occorrenza_ricorrente`

| Colonna | Tipo | Note |
| --- | --- | --- |
| `id` | INTEGER PK | |
| `regola_id` | INTEGER NOT NULL → `regola_ricorrente(id)` | |
| `scadenza` | TEXT NOT NULL | |
| `stato` | TEXT NOT NULL | `in_attesa`, `registrata` o `saltata` |
| `movimento_id` | INTEGER → `movimento(id)` | movimento creato, se registrata |

Vincolo: `UNIQUE(regola_id, scadenza)`, che rende **idempotente** la generazione delle ricorrenze.

### `riconciliazione`

| Colonna | Tipo | Note |
| --- | --- | --- |
| `id` | INTEGER PK | |
| `uuid` | TEXT NOT NULL UNIQUE | |
| `conto_id` | INTEGER NOT NULL → `conto(id)` | |
| `data` | TEXT NOT NULL | |
| `saldo_reale_centesimi` | INTEGER NOT NULL | saldo della banca, anche negativo |
| `nota` | TEXT | |

Il saldo calcolato e la discrepanza non sono memorizzati: si ricalcolano ogni volta.

### `rifornimento`

| Colonna | Tipo | Note |
| --- | --- | --- |
| `id` | INTEGER PK | |
| `uuid` | TEXT NOT NULL UNIQUE | |
| `data` | TEXT NOT NULL | |
| `km_totali` | INTEGER NOT NULL | km sul contachilometri |
| `importo_centesimi` | INTEGER NOT NULL | |
| `litri` | REAL | facoltativo |
| `movimento_id` | INTEGER → `movimento(id)` | uscita di carburante collegata, se c'è |
| `nota` | TEXT | |

Indice: `ix_rifornimento_movimento(movimento_id)` (migrazione 8).

### `salvadanaio`

| Colonna | Tipo | Note |
| --- | --- | --- |
| `id` | INTEGER PK | |
| `uuid` | TEXT NOT NULL UNIQUE | |
| `nome` | TEXT NOT NULL | |
| `obiettivo_centesimi` | INTEGER | facoltativo, > 0 |
| `data_obiettivo` | TEXT | facoltativa; ultimo giorno del mese obiettivo |
| `icona` | TEXT | come le categorie |
| `colore` | TEXT | `#rrggbb` |
| `concluso_il` | TEXT | data della conclusione; vuota se aperto |
| `movimento_id` | INTEGER → `movimento(id)` | uscita dell'acquisto collegata alla conclusione |

### `quota_salvadanaio`

| Colonna | Tipo | Note |
| --- | --- | --- |
| `id` | INTEGER PK | |
| `uuid` | TEXT NOT NULL UNIQUE | |
| `salvadanaio_id` | INTEGER NOT NULL → `salvadanaio(id)` | indice `idx_quota_salvadanaio` |
| `data` | TEXT NOT NULL | non futura |
| `importo_centesimi` | INTEGER NOT NULL | > 0 |
| `chi` | TEXT | chi l'ha messa, testo libero («Io» se non indicato) |
| `nota` | TEXT | |

Le quote non sono movimenti: non entrano in saldi né statistiche. Eliminare un salvadanaio elimina logicamente anche le sue quote. I nomi tolti dai suggerimenti non stanno nel database ma in `impostazioni.ini` (`salvadanai/nomiNascosti`).

### `lettura_km`

Km letti sul contachilometri senza un rifornimento (migrazione 7), per il valore attuale mostrato nel registro benzina.

| Colonna | Tipo | Note |
| --- | --- | --- |
| `id` | INTEGER PK | |
| `uuid` | TEXT NOT NULL UNIQUE | |
| `data` | TEXT NOT NULL | il giorno della lettura, non futuro; al massimo una per giorno (una seconda la corregge) |
| `km_totali` | INTEGER NOT NULL | > 0; non meno di un rifornimento o di una lettura precedenti, non più di un rifornimento successivo |

Il contachilometri mostrato è la lettura o il rifornimento con la data più recente (a parità di data, i km più alti). Le letture non entrano nei calcoli «da pieno a pieno».

### `meta_app`

| Colonna | Tipo | Note |
| --- | --- | --- |
| `chiave` | TEXT PK | |
| `valore` | TEXT | |

Chiavi:

- `id_dispositivo`: un `uuid` creato dalla migrazione 2, per la sincronizzazione futura;
- `categoria_rimborsi` e `categoria_carburante`: l'`uuid` delle due categorie che l'app deve riconoscere anche se rinominate (migrazione 8). Se una chiave manca o la categoria è stata eliminata, vale il riconoscimento per nome o icona.

## Migrazioni

| Versione | Funzione | Cosa fa |
| --- | --- | --- |
| 1 | `schemaIniziale` | Crea tutte le tabelle e gli indici descritti sopra (senza `escluso_dal_patrimonio` e `icona`). |
| 2 | `datiIniziali` | Crea i due conti, i 13 gruppi con le loro categorie della sezione 7 della specifica (il gruppo Casa archiviato) e `id_dispositivo` in `meta_app`. |
| 3 | `aggiungiEsclusioneDalPatrimonio` | Aggiunge `strumento.escluso_dal_patrimonio`. |
| 4 | `aggiungiCategorieImportazione` | Aggiunge le categorie Cibo › Snack e Altro › Varie, se non esistono già. |
| 5 | `aggiungiIconeCategorie` | Aggiunge `categoria.icona` e assegna un'icona alle categorie con i nomi iniziali e dell'import; le altre restano con l'iniziale del nome. |
| 6 | `aggiungiSalvadanai` | Crea le tabelle `salvadanaio` e `quota_salvadanaio` (M10). |
| 7 | `aggiungiLettureKm` | Crea la tabella `lettura_km` (versione 0.4.0). |
| 8 | `aggiungiCategorieSpecialiEIndici` | Scrive in `meta_app` le chiavi `categoria_rimborsi` e `categoria_carburante`; crea gli indici `ix_movimento_rimborsa` e `ix_rifornimento_movimento` (versione 0.4.4). |

### Come vengono applicate

All'apertura, `applicaMigrazioni` legge `PRAGMA user_version` e applica in ordine tutte le migrazioni con versione maggiore. Ognuna gira **nella propria transazione** insieme all'aggiornamento di `PRAGMA user_version`: se qualcosa fallisce, la transazione viene annullata e il database resta alla versione precedente.

Se il database ha una versione **più recente** di quella che l'app conosce (per esempio un backup creato da una versione successiva), l'apertura fallisce con un errore invece di rischiare di danneggiare i dati. Prima di un ripristino, il backup scelto viene aperto in sola lettura e controllato: `PRAGMA integrity_check` deve dare `ok`, la versione dello schema deve essere compresa tra 1 e quella attuale e devono esserci tutte le tabelle. Se il backup ha una versione più vecchia, le migrazioni mancanti si applicano alla riapertura.

### Come si aggiunge una migrazione

1. **Chiedi conferma** del cambio di schema e aggiorna la sezione 5 di `documentazione/specifica.md` (e questo documento) nello stesso commit.
2. In `src/dati/migrazioni.cpp` scrivi una nuova funzione con la firma `void nome(const QSqlDatabase &db, const Orologio &orologio)`, nel blocco `namespace {}` e con un commento `// --- Migrazione N: …`.
3. Scrivi **SQL autonomo** (`sql::eseguiDiretto`, `sql::prepara`, `sql::esegui`), senza passare dai repository: la migrazione deve restare valida anche quando il codice dei repository cambierà. Le nuove tabelle includono `uuid`, `creato_il`, `aggiornato_il`, `eliminato_il`; per gli istanti usa `orologio.istanteUtc()`, per gli identificativi `sql::nuovoUuid()`.
4. Aggiungi la voce `{N, &nome}` in fondo all'array `migrazioni` e aumenta la sua dimensione (`std::array<Migrazione, N>`). `versioneSchemaAttesa()` segue da sola.
5. **Non modificare mai una migrazione già rilasciata**: per correggerla se ne aggiunge una nuova.
6. Aggiorna entità, repository e servizi che usano le nuove colonne.
7. Prova a mano: avvia l'app su un database esistente (una copia, con `--database`) e su uno nuovo, e controlla in Impostazioni › Database che la versione dello schema sia quella attesa.
