# Architettura

Come è organizzato il codice di Bilancio. La fonte di verità per requisiti e regole resta la [specifica](specifica.md) (sezioni 4, 5 e 6); qui si descrive come quelle regole sono realizzate nel codice di `main` (versione 0.5.0).

## Livelli

```
QML (qml/)                      schermate e componenti, nessuna logica di business
  ↓  proprietà, segnali, Q_INVOKABLE
ViewModel (src/viewmodel/)      QObject e QAbstractListModel esposti a QML
  ↓
Servizi (src/servizi/)          casi d'uso, C++ puro
  ↓
Dominio (src/dominio/)          C++ puro: Denaro, Data, entità, calcoli, interfacce dei repository
  ↑  implementa le interfacce
Dati (src/dati/)                SQLite tramite QtSql, repository, migrazioni, orologio di sistema
```

Regole:

- **La UI parla solo con i ViewModel**, i ViewModel solo con i servizi, i servizi con il dominio e con le **interfacce** dei repository (`src/dominio/repository.h`). L'accesso al database passa solo dai repository.
- **Il dominio non include header di Qt** e compila da solo. Anche i servizi sono C++ puro.
- Le modifiche allo schema sono **migrazioni numerate** (vedi [database.md](database.md)).

Le dipendenze sono imposte da `CMakeLists.txt`, che divide il codice in librerie statiche:

| Target | Cartella | Dipende da | Note |
| --- | --- | --- | --- |
| `bilancio_dominio` | `src/dominio` | nessuno | senza Qt, `AUTOMOC` disattivato |
| `bilancio_servizi` | `src/servizi` | `bilancio_dominio` | senza Qt |
| `bilancio_dati` | `src/dati` | `bilancio_dominio`, Qt Core e Sql | implementa i repository |
| `bilancio` (eseguibile) | `src/main.cpp`, `src/viewmodel`, `qml` | tutte le librerie, Qt Quick e QuickControls2 | modulo QML `Bilancio` |

Poiché `bilancio_dominio` e `bilancio_servizi` non sono collegati a Qt, un `#include` di Qt in quelle cartelle non compila.

## Composizione: `src/main.cpp`

`main.cpp` costruisce tutto a mano, senza contenitori di dipendenze:

1. imposta nome, versione (`BILANCIO_VERSIONE`, da `project(... VERSION ...)`), locale `it_IT` e stile Material;
2. sceglie il file del database (cartella privata dell'app, oppure `--database`);
3. applica un **azzeramento** o un **ripristino** pendenti, prima di aprire il database;
4. apre l'`ArchivioSqlite` (che applica le migrazioni) con l'`OrologioDiSistema`;
5. gestisce le opzioni `--dati-esempio` e `--prova-calcoli`, che stampano un resoconto e terminano;
6. crea i servizi, poi i ViewModel, e collega i segnali tra ViewModel (per esempio una regola salvata fa generare le ricorrenze, che aggiornano la home);
7. genera le spese ricorrenti scadute **prima** di mostrare la home, e di nuovo a ogni ritorno in primo piano;
8. passa i ViewModel a `Main.qml` come proprietà iniziali (`stato`, `home`, `modulo`, `riepilogo`, `riconciliazione`, `statistiche`, `ricorrenti`, `regola`, `investimenti`, `strumento`, `preferenze`, `categorie`, `novita`, `benzina`, `salvadanai`, `salvadanaio`).

Se il database non si apre, l'app carica solo `FinestraErrore.qml` con il messaggio.

## Cartelle

### `src/dominio/` — C++ puro

| File | Contenuto |
| --- | --- |
| `denaro.h/.cpp` | `Denaro`: importo in centesimi `int64_t`; parsing di `12,50` e `12.50`, formattazione `it_IT` con €. |
| `data.h/.cpp` | `Data` (giorno locale, testo ISO `AAAA-MM-GG`) e `Mese`. |
| `entita.h/.cpp` | Entità (`Conto`, `Categoria`, `Movimento`, `Strumento`, `Valutazione`, `RegolaRicorrente`, `OccorrenzaRicorrente`, `Riconciliazione`, `Rifornimento`, `LetturaKm`, `Salvadanaio`, `QuotaSalvadanaio`), enumerazioni con il testo usato nel database, `Tracciamento` (`uuid`, `creato_il`, `aggiornato_il`, `eliminato_il`). |
| `regolemovimento.h/.cpp` | Vincoli su un movimento non esprimibili in SQL (sezione 5 della specifica). |
| `testo.h/.cpp` | `chiaveConfronto`: il criterio unico per confrontare e cercare testi (maiuscole e accenti non contano). |
| `calcolosaldi.h/.cpp` | Saldi, entrate, uscite effettive con i rimborsi, variazione del mese, totali per categoria (sezione 6). |
| `investimenti.h/.cpp` | Direzione dei trasferimenti con uno strumento, versato, rendimento, patrimonio. |
| `ricorrenze.h/.cpp` | Calcolo delle scadenze delle regole (giorno 31, 29 febbraio, intervalli). |
| `benzina.h/.cpp` | Calcoli del registro benzina «da pieno a pieno». |
| `salvadanai.h/.cpp` | Situazione di un salvadanaio: accantonato, mancante, avanzamento, mesi rimanenti e quota suggerita; verifiche di salvadanaio e quota. |
| `orologio.h` | Interfaccia `Orologio` e `OrologioFisso` per dati di prova. |
| `repository.h` | Interfacce dei repository, `Archivio` (accesso unitario, snapshot, ripristino, azzeramento, transazioni) ed `ErroreDati`. |

### `src/dati/` — SQLite

| File | Contenuto |
| --- | --- |
| `archiviosqlite.h/.cpp` | `ArchivioSqlite`: apre la connessione, attiva le chiavi esterne, applica le migrazioni, possiede i repository. Crea gli snapshot con `VACUUM INTO`, verifica i backup con `PRAGMA integrity_check`, applica ripristino e azzeramento all'avvio tramite i file di segnale `.ripristino-pendente` e `.azzeramento-pendente` accanto al database. Supporta un database in memoria per la prova dei calcoli. |
| `migrazioni.h/.cpp` | Elenco delle migrazioni e loro applicazione (vedi [database.md](database.md)). |
| `repositorysqlite.h/.cpp` | Implementazioni SQLite delle interfacce di `repository.h`. |
| `utilsql.h/.cpp` | Preparazione ed esecuzione delle query con errori trasformati in `ErroreDati`, conversioni tra tipi del dominio e valori SQL, nuovi `uuid`. |
| `orologiosistema.h/.cpp` | `OrologioDiSistema`, l'orologio reale basato su `QDate`/`QDateTime`. |

### `src/servizi/` — casi d'uso

| Servizio | Compito |
| --- | --- |
| `ServizioMovimenti` | Elenco del mese con filtri e ricerca, registrazione, modifica, eliminazione e ripristino, rimborsi, suggerimenti delle descrizioni. |
| `ServizioSaldi` | Saldo dei conti, riepiloghi mensili, totali per gruppo e categoria, andamento degli ultimi mesi. |
| `ServizioCategorie` | Elenco e gestione delle categorie (aggiungi, rinomina, ordina, archivia, elimina, colore, icona) e categorie più usate. |
| `ServizioRiconciliazione` | Riconciliazioni con la discrepanza ricalcolata. |
| `ServizioRicorrenze` | Regole, generazione idempotente delle occorrenze, conferma o salto. |
| `ServizioInvestimenti` | Strumenti, valutazioni, versato, rendimento, patrimonio. |
| `ServizioBenzina` | Rifornimenti e registro, collegamento al movimento di carburante. |
| `ServizioSalvadanai` | Salvadanai e quote, nomi già usati, conclusione con l'acquisto collegato e riapertura. |
| `ServizioBackup` | Snapshot e preparazione di ripristino e azzeramento, senza dipendere da SQLite. |
| `ServizioEsportazioneCsv` | Export CSV dei movimenti attivi. |
| `ServizioStato` | Informazioni sul database (percorso, versione dello schema, conti, categorie). |
| `ServizioDatiEsempio` | Sei mesi di movimenti inventati in un database senza movimenti. |
| `ServizioProvaCalcoli` | Prova dei calcoli su un database in memoria con dati inventati; restituisce un resoconto testuale. |

### `src/viewmodel/` — ponte verso QML

| ViewModel / modello | Pagine QML |
| --- | --- |
| `HomeViewModel`, `ModelloMovimenti` | `PaginaMovimenti`, `RiepilogoMese`, `BarraFiltri`, `RigaMovimento` |
| `ModuloMovimentoViewModel` con `ModelloCategorie` (scelta della categoria) e `ModelloSpese` (spese da collegare a un rimborso) | `PaginaModulo`, `Tastierino`, `SceltaCategoria`, `SceltaStrumento`, `DialogoSpese` |
| `RiepilogoViewModel` | `PaginaRiepilogo`, `GraficoTorta` |
| `StatisticheViewModel` | `PaginaStatistiche`, `GraficoTorta`, `GraficoAndamento` |
| `BenzinaViewModel` | `PaginaBenzina` |
| `RicorrentiViewModel`, `RegolaViewModel` (con `ModelloCategorie`) | `PaginaRicorrenti`, `PaginaRegola` |
| `InvestimentiViewModel`, `StrumentoViewModel` | `PaginaInvestimenti`, `PaginaStrumento` |
| `SalvadanaiViewModel`, `SalvadanaioViewModel` (con `ModelloSpese` per l'acquisto) | riquadro in `PaginaInvestimenti`, `PaginaSalvadanaio`, `DialogoSpese`, `SceltaIcona`, `TavolozzaColori` |
| `BackupAutomaticoViewModel` | `PaginaImpostazioni`, `PaginaMovimenti` (copia periodica nella cartella scelta, solo Android) |
| `RiconciliazioneViewModel` | `PaginaRiconciliazione` |
| `CategorieViewModel` | `PaginaCategorie`, `IconaCategoria` |
| `StatoViewModel` | `PaginaImpostazioni` (database, backup, export, dati di esempio, prova dei calcoli, azzeramento, promemoria di backup) |
| `PreferenzeViewModel`, `preferenze` | tema; `preferenze` gestisce il file `impostazioni.ini` nella cartella dell'app |
| `NovitaViewModel` | `PaginaNovita` (legge `qml/novita.json`, ricorda l'ultima versione vista) |

`formato.h` raccoglie le funzioni di formattazione per la UI (importi, percentuali, date, titoli di giorno e mese); `tastierinoimporto.h` le regole con cui il tastierino compone l'importo (al massimo due decimali e nove cifre intere).

### `qml/`

- `Main.qml`: finestra, navigazione (barra inferiore sotto i 900 px di larghezza, barra laterale sopra), scorrimento orizzontale tra le sezioni, pila delle pagine secondarie, tasto indietro.
- `Pagina*.qml`: le schermate.
- Componenti riutilizzabili: `Gruppo`, `CampoTesto`, `Tendina`, `SceltaSegmentata`, `DialogoBase` (la base di tutti i dialoghi), `DialogoData`, `DialogoMese`, `Icona` (icone disegnate nell'app), `IconaCategoria`, `SceltaIcona`, `TavolozzaColori`, `DialogoSpese`, `GraficoTorta`, `GraficoAndamento` (grafici custom).
- `Stile.qml`: singleton con colori, misure e tema chiaro/scuro.
- `novita.json`: novità delle versioni, incluso come risorsa del modulo.

### `android/`

`AndroidManifest.xml`, l'icona `portafoglio.png` `CondivisioneFile.java`, usata per condividere backup e CSV con il menu di condivisione di Android, e `CartellaBackup.java`, che salva le copie del backup automatico nella cartella scelta dall'utente.

## Regole del dominio

Queste regole non vanno violate (vedi anche `CLAUDE.md` e la sezione 6 della specifica).

- **Importi in centesimi** (`int64_t`), mai `double` o `float`. Parsing e formattazione stanno solo in `Denaro`. L'importo di un movimento è sempre positivo: il segno deriva dal tipo (entrata, uscita, trasferimento) e dalla direzione.
- **Date** come testo ISO `AAAA-MM-GG`, data locale senza fuso (`Data`). Gli istanti di tracciamento (`creato_il`, `aggiornato_il`, `eliminato_il`) sono ISO 8601 in UTC.
- **I saldi si calcolano, non si memorizzano.** Il saldo del conto corrente viene dai movimenti; quello del conto investimenti dall'ultima valutazione di ogni strumento custodito lì.
- **I trasferimenti non sono mai spesa.** Le uscite effettive escludono i movimenti con `esclusa_dalle_statistiche` e sono al netto dei rimborsi collegati, contati nel mese della spesa.
- **Cancellazione sempre logica** (`eliminato_il`). Ogni record ha `uuid`, `creato_il`, `aggiornato_il`, per la sincronizzazione futura.
- **Ricorrenze idempotenti**: il vincolo `UNIQUE(regola_id, scadenza)` impedisce i doppioni; la generazione recupera gli arretrati; le scadenze si calcolano dalla data di inizio, così il giorno 31 diventa l'ultimo giorno dei mesi corti e torna al 31 nei mesi lunghi.
- **Orologio iniettabile**: il dominio e i servizi chiedono la data a un `Orologio` ricevuto dall'esterno, mai al sistema. In produzione è `OrologioDiSistema`; per dati di prova `OrologioFisso`.

## Come si aggiunge una funzione nuova

1. **Rileggi la specifica** nelle sezioni pertinenti. Se la funzione cambia lo schema o una regola di calcolo, chiedi conferma e aggiorna `documentazione/specifica.md` nello stesso commit.
2. **Dominio**: aggiungi entità, campi e calcoli in `src/dominio/`, senza Qt. Se servono nuovi dati, aggiungi i metodi all'interfaccia del repository in `repository.h` (e, per un repository nuovo, all'`Archivio`).
3. **Schema**: se servono tabelle o colonne, aggiungi una **nuova migrazione** in `src/dati/migrazioni.cpp` (vedi [database.md](database.md)); non modificare quelle esistenti.
4. **Dati**: implementa i nuovi metodi in `repositorysqlite.cpp`, con le query preparate di `utilsql.h`. Le letture escludono i record con `eliminato_il` valorizzato, salvo dove serve il contrario.
5. **Servizio**: scrivi il caso d'uso in `src/servizi/` (C++ puro), usando `Archivio::inTransazione` per le operazioni che toccano più record. Registra i nuovi file nel target `bilancio_servizi` di `CMakeLists.txt`.
6. **ViewModel**: esponi proprietà, segnali, metodi `Q_INVOKABLE` o un `QAbstractListModel` in `src/viewmodel/`. Le stringhe per l'utente passano da `tr()` e i formati da `formato.h`. Aggiungi i file al target `bilancio`.
7. **Composizione**: crea servizio e ViewModel in `src/main.cpp`, collega i segnali necessari (per esempio per aggiornare la home) e passa il ViewModel a QML con `setInitialProperties`.
8. **QML**: aggiungi la pagina o il componente in `qml/` e in `QML_FILES` di `qt_add_qml_module`. Nessuna logica di business in QML; usa solo API disponibili anche su Android; verifica tema chiaro e scuro e layout stretto e largo.
9. **Verifica**: build desktop senza errori né warning nuovi, `bilancio_qmllint` pulito, prova a mano (con `--database` e `--dati-esempio` su un file di prova). Vedi [sviluppo.md](sviluppo.md).
10. Se la funzione va nel prossimo rilascio, aggiorna versione e novità (procedura di rilascio in [sviluppo.md](sviluppo.md#procedura-di-rilascio)).
