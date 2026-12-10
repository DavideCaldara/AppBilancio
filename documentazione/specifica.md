# Specifica implementativa – App Bilancio Personale

Documento di riferimento per lo sviluppo con Claude Code. Raccoglie le decisioni prese finora; dove manca una decisione è indicato un **default proposto** (sezione 15). Lingua dell'interfaccia, del codice, dei commenti, dei commit e dei nomi di tabelle, colonne e cartelle: **italiano**. Non sono previsti test automatici (decisione dell'utente).

## 1. Contesto e obiettivo

Sviluppatore C++/Qt che oggi tiene il bilancio personale in un foglio di calcolo, compilato a mano controllando l'app della banca. Obiettivo: un'app personale **Android** (con build desktop Windows per sviluppo e prove) per registrare entrate, uscite e trasferimenti, consultarli per mese o filtrati, modificarli e analizzarli. L'app parte da zero ma deve **importare lo storico del foglio 2026** (sezione 9). Una volta in uso, il foglio non verrà più compilato.

**Principio guida:** la schermata principale mostra la **liquidità reale disponibile**, cioè il saldo del conto corrente, riconciliabile con la banca. Investimenti e patrimonio sono viste secondarie.

## 2. Ambito

**Prima versione**

- Inserimento manuale di entrate, uscite e trasferimenti
- Lista per mese con filtri e ricerca, modifica ed eliminazione
- Riepilogo mensile e statistiche (grafico a torta, barre per gruppo, ultimi 6 mesi)
- Due conti: conto corrente (principale) e conto investimenti
- Strumenti di investimento (fondi, polizze, certificati) con versato, valore e rendimento
- Spese ricorrenti automatiche
- Riconciliazione del saldo con la banca
- Backup, export e ripristino dei dati
- Import una tantum del foglio attuale

**Aggiunti dopo la prima versione**

- **Salvadanai (M10):** soldi del conto corrente messi da parte per uno scopo, anche da più persone, senza che escano dal conto. È un accantonamento virtuale: saldi, liquidità e statistiche non cambiano. Dettagli nelle sezioni 5, 6 e 8.

**Fuori dalla prima versione (non precludere)**

- Sincronizzazione con il PC (solo locale per ora)
- Import dell'estratto conto bancario
- Budget per categoria
- Crediti e debiti verso persone
- Cifratura del database (SQLCipher), blocco biometrico

## 3. Stack, strumenti e vincoli

| Ambito | Scelta |
| --- | --- |
| Linguaggio | C++17 o C++20 |
| Framework | **Qt 6.12.0** (fissata in M0) con Qt Quick / QML e Qt Quick Controls 2 |
| Build | CMake **3.30.5** (fornito con Qt) con `CMakePresets.json`: preset desktop (NMake Makefiles JOM e MSVC) e preset Android (Ninja) |
| IDE | Qt Creator (kit MSVC desktop e kit Android); su questo PC è installato Qt Creator 21.0.0 |
| Compilatore | Kit Qt desktop `msvc2022_64`; su questo PC Qt Creator compila con Visual Studio 2026 Community, MSVC 14.52.37025 (cl 19.52) |
| Android | **JDK 21**, **NDK r27c (27.2.12479018)**, SDK con `platforms;android-36` e `build-tools;36.0.0`; API minima 28, target 36, ABI `arm64-v8a` (da «Qt for Android» di Qt 6.12); telefono fisico con debug USB |
| Database | SQLite tramite QtSql, migrazioni con `PRAGMA user_version` |
| Grafici | Componenti custom in QML (Canvas o Shape) per torta e barre |
| Localizzazione | Interfaccia in italiano tramite `tr()`, formati `it_IT`, valuta EUR |
| Tema | Chiaro e scuro, segue il sistema |
| Verifica | Nessun test automatico: prove manuali a fine tappa; l'import del foglio (M2, concluso) ha avuto una verifica integrata dei saldi |
| Repository | Git, repository privato su GitHub |

Vincoli: nessuna dipendenza esterna oltre Qt; importi in **centesimi interi** (`int64_t`), mai `double`; date come testo ISO `AAAA-MM-GG` (data locale, senza fuso); ogni record ha `uuid`, `creato_il`, `aggiornato_il` e `eliminato_il` per rendere possibile la sync futura.

**Primo avvio: analisi dell'ambiente (compito di Claude Code).** Prima di scrivere codice, Claude Code ispeziona il PC Windows dell'utente e riporta una tabella con ciò che è presente, la versione e ciò che manca. Non dà per scontato nulla di quanto scritto in questo documento: usa gli strumenti già installati quando sono adeguati e propone la scelta migliore quando ce ne sono più di uno.

- **Ambiente verificato su questo PC:** la build desktop da Qt Creator 21 compila con il kit `msvc2022_64` e Visual Studio 2026/MSVC 14.52. JDK 21, Android SDK API 36, Build Tools 36.0.0, NDK r27c e `adb` sono configurati; Galaxy A52s 5G autorizzato e app avviata. Percorsi e procedura sono in `documentazione/setup-nuovo-pc.md`.
- **Ciò che manca** lo installa o lo scarica Claude Code, **dopo aver mostrato all'utente l'elenco e ricevuto conferma**: cosa si scarica, da dove, dove viene installato. Per Qt si può usare il Qt Online Installer oppure `aqtinstall` da riga di comando, a seconda di cosa è più affidabile sul PC; per SDK e NDK le impostazioni Android di Qt Creator oppure `sdkmanager`.
- **Versioni da fissare** (Qt, NDK, JDK, CMake): scelte consultando la documentazione ufficiale «Qt for Android» della versione di Qt adottata e riportate in questo documento.
- **Risultato dell'analisi:** le versioni trovate o installate e i comandi di build si annotano in una sezione «Ambiente di sviluppo» di `CLAUDE.md`.
- Se un'installazione fallisce o richiede privilegi di amministratore, Claude Code si ferma e spiega cosa deve fare l'utente.

## 4. Architettura

```
QML (UI)
  ↓
ViewModel (QObject, QAbstractListModel)
  ↓
Servizi applicativi (casi d'uso)
  ↓
Dominio (C++ puro: Denaro, Movimento, Conto, Categoria, Strumento, RegolaRicorrente…)
  ↓
Repository (interfacce)
  ↓
SQLite (QtSql) + migrazioni
```

Regole: il dominio non dipende da Qt; la UI parla solo con i ViewModel; i ViewModel solo con i servizi; il database è dietro interfacce di repository; le modifiche di schema passano da migrazioni numerate.

```
bilancio/
  CMakeLists.txt
  CMakePresets.json
  CLAUDE.md
  documentazione/
    specifica.md
  src/
    dominio/         # Denaro, entità, regole di ricorrenza, calcolo saldi
    dati/            # repository SQLite, migrazioni
    servizi/         # casi d'uso (aggiungi movimento, riepilogo, riconciliazione…)
    viewmodel/       # modelli esposti a QML
  qml/               # schermate e componenti
  strumenti/         # script di sviluppo (ambiente MSVC per la riga di comando)
  dati_foglio/       # export del foglio, fuori dal controllo di versione
```

## 5. Modello dati

Tutte le tabelle hanno anche `creato_il`, `aggiornato_il` (ISO UTC) ed `eliminato_il` (NULL se attivo); sono omesse sotto per brevità.

```sql
CREATE TABLE conto(
  id INTEGER PRIMARY KEY, uuid TEXT NOT NULL UNIQUE, nome TEXT NOT NULL,
  tipo TEXT NOT NULL CHECK(tipo IN ('corrente','investimenti')),
  valuta TEXT NOT NULL DEFAULT 'EUR',
  saldo_apertura_centesimi INTEGER NOT NULL DEFAULT 0, data_apertura TEXT,
  principale INTEGER NOT NULL DEFAULT 0, archiviato INTEGER NOT NULL DEFAULT 0);

CREATE TABLE categoria(
  id INTEGER PRIMARY KEY, uuid TEXT NOT NULL UNIQUE,
  padre_id INTEGER REFERENCES categoria(id),   -- NULL = gruppo, valorizzato = categoria
  nome TEXT NOT NULL, colore TEXT,
  natura TEXT NOT NULL CHECK(natura IN ('uscita','entrata')),
  ordine INTEGER NOT NULL DEFAULT 0, archiviata INTEGER NOT NULL DEFAULT 0,
  icona TEXT);                                   -- solo categorie; aggiunta dalla migrazione 5

CREATE TABLE strumento(
  id INTEGER PRIMARY KEY, uuid TEXT NOT NULL UNIQUE, nome TEXT NOT NULL,
  tipo TEXT NOT NULL CHECK(tipo IN ('fondo','certificato','polizza','previdenza','altro')),
  custodia TEXT NOT NULL CHECK(custodia IN ('conto_investimenti','esterno')),
  identificativo TEXT,                          -- ISIN o altro, opzionale
  versato_iniziale_centesimi INTEGER NOT NULL DEFAULT 0, data_apertura TEXT,
  archiviato INTEGER NOT NULL DEFAULT 0,
  escluso_dal_patrimonio INTEGER NOT NULL DEFAULT 0);

CREATE TABLE valutazione(
  id INTEGER PRIMARY KEY, uuid TEXT NOT NULL UNIQUE,
  strumento_id INTEGER NOT NULL REFERENCES strumento(id),
  data TEXT NOT NULL, valore_centesimi INTEGER NOT NULL,
  UNIQUE(strumento_id, data));

CREATE TABLE regola_ricorrente(
  id INTEGER PRIMARY KEY, uuid TEXT NOT NULL UNIQUE, nome TEXT NOT NULL,
  tipo TEXT NOT NULL CHECK(tipo IN ('entrata','uscita','trasferimento')),
  importo_centesimi INTEGER NOT NULL CHECK(importo_centesimi > 0),
  conto_id INTEGER REFERENCES conto(id), conto_destinazione_id INTEGER REFERENCES conto(id),
  categoria_id INTEGER REFERENCES categoria(id), strumento_id INTEGER REFERENCES strumento(id),
  descrizione TEXT NOT NULL DEFAULT '',
  frequenza TEXT NOT NULL CHECK(frequenza IN ('giornaliera','settimanale','mensile','annuale')),
  intervallo INTEGER NOT NULL DEFAULT 1, giorno_del_mese INTEGER, giorno_settimana INTEGER,
  data_inizio TEXT NOT NULL, data_fine TEXT, prossima_scadenza TEXT NOT NULL,
  modalita TEXT NOT NULL CHECK(modalita IN ('automatica','conferma')) DEFAULT 'automatica',
  attiva INTEGER NOT NULL DEFAULT 1);

CREATE TABLE movimento(
  id INTEGER PRIMARY KEY, uuid TEXT NOT NULL UNIQUE,
  data TEXT NOT NULL,                                        -- AAAA-MM-GG
  importo_centesimi INTEGER NOT NULL CHECK(importo_centesimi > 0),
  tipo TEXT NOT NULL CHECK(tipo IN ('entrata','uscita','trasferimento')),
  conto_id INTEGER REFERENCES conto(id),                     -- conto di origine; NULL solo per trasferimento da strumento esterno
  conto_destinazione_id INTEGER REFERENCES conto(id),        -- solo trasferimenti; NULL se verso strumento esterno
  categoria_id INTEGER REFERENCES categoria(id),             -- obbligatoria per entrata/uscita, NULL per trasferimento
  strumento_id INTEGER REFERENCES strumento(id),             -- strumento coinvolto in un trasferimento
  descrizione TEXT NOT NULL DEFAULT '', nota TEXT,
  rimborsa_movimento_id INTEGER REFERENCES movimento(id),    -- entrata che rimborsa una spesa
  esclusa_dalle_statistiche INTEGER NOT NULL DEFAULT 0,
  regola_ricorrente_id INTEGER REFERENCES regola_ricorrente(id));
CREATE INDEX ix_movimento_data ON movimento(data);
CREATE INDEX ix_movimento_categoria_data ON movimento(categoria_id, data);
CREATE INDEX ix_movimento_rimborsa ON movimento(rimborsa_movimento_id);  -- migrazione 8

CREATE TABLE occorrenza_ricorrente(
  id INTEGER PRIMARY KEY, regola_id INTEGER NOT NULL REFERENCES regola_ricorrente(id),
  scadenza TEXT NOT NULL, stato TEXT NOT NULL CHECK(stato IN ('in_attesa','registrata','saltata')),
  movimento_id INTEGER REFERENCES movimento(id), UNIQUE(regola_id, scadenza));

CREATE TABLE riconciliazione(
  id INTEGER PRIMARY KEY, uuid TEXT NOT NULL UNIQUE,
  conto_id INTEGER NOT NULL REFERENCES conto(id),
  data TEXT NOT NULL, saldo_reale_centesimi INTEGER NOT NULL, nota TEXT);

CREATE TABLE rifornimento(
  id INTEGER PRIMARY KEY, uuid TEXT NOT NULL UNIQUE, data TEXT NOT NULL,
  km_totali INTEGER NOT NULL, importo_centesimi INTEGER NOT NULL, litri REAL,
  movimento_id INTEGER REFERENCES movimento(id), nota TEXT);
CREATE INDEX ix_rifornimento_movimento ON rifornimento(movimento_id);  -- migrazione 8

CREATE TABLE lettura_km(                      -- migrazione 7
  id INTEGER PRIMARY KEY, uuid TEXT NOT NULL UNIQUE, data TEXT NOT NULL,
  km_totali INTEGER NOT NULL CHECK(km_totali > 0));  -- km letti senza rifornimento

CREATE TABLE salvadanaio(                     -- migrazione 6 (M10)
  id INTEGER PRIMARY KEY, uuid TEXT NOT NULL UNIQUE, nome TEXT NOT NULL,
  obiettivo_centesimi INTEGER CHECK(obiettivo_centesimi IS NULL OR obiettivo_centesimi > 0),
  data_obiettivo TEXT,                          -- ultimo giorno del mese obiettivo
  icona TEXT, colore TEXT,
  concluso_il TEXT,                             -- data della conclusione
  movimento_id INTEGER REFERENCES movimento(id));  -- l'acquisto collegato

CREATE TABLE quota_salvadanaio(               -- migrazione 6 (M10)
  id INTEGER PRIMARY KEY, uuid TEXT NOT NULL UNIQUE,
  salvadanaio_id INTEGER NOT NULL REFERENCES salvadanaio(id), data TEXT NOT NULL,
  importo_centesimi INTEGER NOT NULL CHECK(importo_centesimi > 0),
  chi TEXT, nota TEXT);                         -- chi: testo libero, «Io» se non indicato

CREATE TABLE meta_app(chiave TEXT PRIMARY KEY, valore TEXT);  -- id_dispositivo; categoria_rimborsi e categoria_carburante (migrazione 8)
```

**Vincoli applicati dal dominio** (non tutti esprimibili in SQL):

- `entrata` e `uscita`: `conto_id` obbligatorio, `categoria_id` obbligatoria con `natura` coerente, `conto_destinazione_id` e `strumento_id` NULL.
- `trasferimento`: nessuna categoria; almeno uno tra `conto_id` e `conto_destinazione_id` valorizzato; `strumento_id` valorizzato quando c'è uno strumento.
- Importo sempre positivo: il segno deriva dal tipo e dalla direzione.

## 6. Regole di calcolo

- **Saldo del conto corrente** a una data = saldo di apertura + entrate − uscite − trasferimenti in uscita + trasferimenti in entrata. Non è memorizzato, si calcola.
- **Liquidità disponibile** = saldo calcolato del conto principale a fine del mese selezionato.
- **Riconciliazione:** si registra il saldo reale della banca a una data; la discrepanza = saldo calcolato − saldo reale, mostrata all'utente. Il saldo calcolato è quello a fine giornata della data indicata (compresa), che non può essere futura. Il saldo reale può essere negativo: sul telefono, dove l'importo si compone con il tastierino, il tasto «±» accanto al campo ne cambia il segno (M9). Nello storico la discrepanza si ricalcola sempre con i movimenti attuali, così correggendo un movimento si vede subito se la differenza si chiude.
- **Saldo del conto investimenti** = somma dell'ultima valutazione di ogni strumento con `custodia = 'conto_investimenti'`. Non deriva dai movimenti.
- **Versato di uno strumento** = `versato_iniziale_centesimi` + trasferimenti verso lo strumento − trasferimenti dallo strumento.
- **Rendimento** = ultimo valore di mercato − versato; **rendimento %** = rendimento / versato.
- **Patrimonio** = liquidità + valore degli strumenti nel conto investimenti + (opzionale, interruttore) valore degli strumenti esterni, come le polizze. Gli strumenti con `escluso_dal_patrimonio = 1` non entrano mai in nessun totale patrimoniale, ma restano visibili e possono avere versamenti e valutazioni. Senza una valutazione non si mostra un rendimento: valore e rendimento sono indicati come da inserire/non disponibili.
  - Dettagli decisi in M8: un trasferimento con uno strumento è un **versamento** se arriva dove sta lo strumento (il conto investimenti, oppure nessun conto per uno strumento esterno) e un **prelievo** se parte da lì. Il **rendimento %** si calcola in centesimi di punto con interi (arrotondato). La **liquidità** del patrimonio è il saldo del conto corrente a oggi. Gli strumenti **chiusi** (archiviati) non entrano nel patrimonio. Una nuova valutazione nella stessa data sostituisce la precedente. Un nuovo strumento parte con una prima valutazione alla data di apertura (di default pari al versato iniziale). L'interruttore «includi strumenti esterni» è ricordato tra un avvio e l'altro (file `impostazioni.ini` nella cartella dell'app).
  - I trasferimenti verso il conto investimenti senza strumento non entrano nel versato di nessuno strumento: la sezione Investimenti li segnala.
- **Uscite effettive** = movimenti `uscita` con `esclusa_dalle_statistiche = 0`, al netto degli eventuali rimborsi collegati (`rimborsa_movimento_id`). I trasferimenti non sono mai spesa.
  - Il rimborso collegato si scala **nel mese della spesa**, anche se arriva in un mese successivo (le statistiche mostrano la spesa netta). Non si limita a zero: un rimborso superiore alla spesa la rende negativa, così il totale complessivo resta coerente.
  - Un'entrata collegata come rimborso **non conta tra le entrate**: vale solo come riduzione della spesa, per non contarla due volte nella variazione del mese.
  - Un rimborso conta solo se né il rimborso né la spesa sono esclusi dalle statistiche.
  - Una spesa può avere più rimborsi; se la superano il salvataggio è permesso con un avviso. Una spesa con rimborsi collegati deve restare un'uscita.
  - Eliminando una spesa con rimborsi collegati, i rimborsi vengono **scollegati** e tornano entrate normali; annullando l'eliminazione vengono ricollegati.
- **Entrate** del mese = movimenti `entrata` del conto con `esclusa_dalle_statistiche = 0`, esclusi i rimborsi collegati.
- Il flag di esclusione non tocca i **saldi**, che restano denaro reale.
- **Variazione del mese** = entrate − uscite effettive − trasferimenti in uscita dal conto corrente.
- **Ordinamento** movimenti: data decrescente, poi `id` decrescente.
- **Cancellazione:** sempre logica (`eliminato_il`).
- **Importi:** parsing di `12,50` e `12.50`, formattazione `it_IT` con simbolo €.
- **Salvadanai (M10):** le quote sono un'annotazione, non movimenti: non toccano saldi, liquidità, entrate, uscite o statistiche. Quando un'altra persona passa la sua quota (per esempio via PayPal e poi sul conto), l'arrivo sul conto si registra come entrata normale e la quota a parte.
  - Accantonato = somma delle quote; totale messo da parte = somma dei salvadanai non conclusi.
  - Con un obiettivo: mancante = obiettivo − accantonato (non sotto zero) e avanzamento in millesimi, al massimo 1000.
  - Con obiettivo e data (un mese): mesi rimanenti = mesi dal mese in corso a quello della data, contando il mese in corso solo se non ha ancora una quota, e almeno 1 fino al mese della data (0 se la data è passata). Quota suggerita = mancante / mesi rimanenti, arrotondata per eccesso al centesimo.
  - La data di una quota non può essere futura; un salvadanaio concluso non accetta quote finché non si riapre. Eliminare un salvadanaio elimina (logicamente) anche le sue quote.

## 7. Categorie

Due livelli: gruppo › categoria. I gruppi hanno `padre_id` NULL. Colori dei gruppi (modificabili; rivisti in M1 perché alcuni erano troppo simili tra loro): Auto `#dc2626`, Cibo `#f59e0b`, Trasporti `#2563eb`, Svago `#7c3aed`, Persone `#db2777`, Shopping `#0d9488`, Fisse `#475569`, Viaggi `#84cc16`, Entrate `#16a34a`, Salute e cura `#38bdf8`, Tasse e banca `#92400e`, Casa `#ca8a04`, Altro `#d6d3d1`. Le categorie usano il colore del proprio gruppo.

| Gruppo | Categorie |
| --- | --- |
| Auto | Rata auto · Carburante · Bollo e tasse auto · Parcheggi e pedaggi |
| Trasporti | Bus, treni e metro |
| Cibo | Spesa · Cibo a domicilio · Uscite e locali · Snack |
| Svago | Cinema e concerti · Giochi · Fiere ed eventi · Attività e parchi |
| Persone | Regali · Aiuti e spese condivise |
| Shopping | Vestiti · Online · Casa e oggetti |
| Fisse | Telefono · Abbonamenti |
| Salute e cura | Salute · Cura personale |
| Tasse e banca | Imposta di bollo e competenze · Imposte su investimenti |
| Viaggi | Vacanze e gite |
| Entrate (natura entrata) | Stipendio · Rimborsi · Famiglia · Cedole e rendimenti · Vendite · Altre entrate |
| Casa (create e archiviate) | Affitto · Bollette · Condominio · Internet casa · Arredamento e corredo · Spese iniziali e notaio |
| Altro | Non classificato · Varie |

**Eliminate rispetto al foglio:** Investimenti (ora sono trasferimenti attribuiti a uno strumento), Bonifico, Varie (sostituita da Altro e dalle nuove categorie), Pranzi al lavoro, Collezionismo e gadget.

L'utente deve poter aggiungere, rinominare, riordinare, archiviare ed eliminare categorie dalle impostazioni; una categoria con movimenti si archivia, non si elimina.

Dettagli decisi in M9:

- La gestione è una pagina «Categorie» che si apre dalle impostazioni, divisa tra uscite ed entrate. Per gruppi e categorie: aggiungi, rinomina, sposta su o giù, archivia o ripristina, elimina; il colore si sceglie solo per i gruppi (le categorie usano quello del gruppo).
- Una categoria è **in uso** se la usa un movimento, anche eliminato (l'eliminazione si può annullare), o una regola ricorrente non eliminata: allora si archivia e non si elimina. Un gruppo si elimina, con le sue categorie, solo se nessuna è in uso. L'eliminazione è logica.
- I nomi sono obbligatori, al massimo 40 caratteri e unici nello stesso livello (gruppi della stessa natura, categorie dello stesso gruppo), senza distinguere maiuscole, minuscole e lettere accentate («Città» e «Citta» sono lo stesso nome); i nomi già esistenti restano come sono.
- Nei moduli del movimento e della regola la scelta mostra prima le categorie più usate, poi i gruppi: toccandone uno si aprono solo le sue categorie. Le archiviate non compaiono.
- Il colore di un gruppo si sceglie tra quelli proposti oppure libero (tinta e luminosità, o codice `#rrggbb`).
- Ogni **categoria** (non il gruppo) può avere un'icona tra una serie predefinita disegnata nell'app; senza icona si vede l'iniziale del nome. L'icona compare nel cerchio della lista dei movimenti e delle ricorrenti, nelle capsule della scelta della categoria e nella pagina Categorie; statistiche e riepilogo restano con i pallini colorati. La migrazione 5 aggiunge la colonna `icona` e assegna un'icona alle categorie con i nomi iniziali e dell'import.

## 8. Interfaccia

Mobile-first, navigazione con barra inferiore; sul desktop (larghezza maggiore di circa 900 px) barra laterale e tabella più ricca. Un prototipo web interattivo, usato come riferimento di comportamento, è qui: https://claude.ai/artifact/MkewAuXGQ8E9vwRZgjBPwA

**Movimenti (home)**

- Selettore del mese con frecce.
- In evidenza la **liquidità disponibile a fine mese**; sotto variazione del mese, entrate, uscite effettive e versato in investimenti.
- Ricerca testuale e filtro per categoria. La ricerca non distingue maiuscole, minuscole e lettere accentate («È», «è» ed «e» si equivalgono; deciso in M9).
- Lista raggruppata per giorno; tocco per aprire il movimento, da cui si modifica o si elimina (con «Annulla» in home). Importo con segno e colore (uscita, entrata, trasferimento).
- Su telefono lo scorrimento orizzontale passa alla sezione accanto (deciso in M9: sostituisce lo scorrimento per eliminare).
- Pulsante flottante «+» per aggiungere.

**Aggiungi movimento** (obiettivo: pochi tocchi)

- Selettore Uscita / Entrata / Investimento (trasferimento).
- Importo per primo, con tastierino numerico che compone l'importo cifra per cifra.
- Descrizione con **autocompletamento** dalle voci già inserite; selezionando una descrizione nota si preselezionano categoria e importo abituale.
- Categorie come chip, con le più usate in evidenza; data preimpostata a oggi.
- Per il trasferimento: scelta dello strumento (e del conto di destinazione).
- Salvataggio e opzione «aggiungi un altro».

**Statistiche**

- Grafico a torta delle uscite effettive per gruppo del mese, con legenda a colori.
- Barre per gruppo con importo e percentuale.
- Confronto entrate e uscite effettive degli ultimi 6 mesi.
- Tocco su un gruppo per scendere alle sue categorie.
- In fondo, un collegamento discreto al **registro benzina** (deciso in M9): riepilogo (contachilometri, costo ogni 100 km, km medi tra un pieno e l'altro, ultimo rifornimento), spesa in carburante per mese negli ultimi 12 mesi ed elenco dei rifornimenti, da aggiungere, correggere o eliminare. I calcoli sono «da pieno a pieno»: il carburante di un rifornimento ha coperto i km dal rifornimento precedente, quindi per ogni riga km parziali = km − km del precedente e costo ogni 100 km = importo × 100 / km parziali; nel riepilogo il costo medio esclude l'importo del primo rifornimento. Interi in centesimi, arrotondati. I km devono crescere con la data. Il **contachilometri** mostra i km attuali dell'auto: la lettura o il rifornimento con la data più recente (a parità di data, i km più alti), con la data e la provenienza. Si aggiorna anche senza rifornimento con «Aggiorna»: la lettura vale per oggi (una seconda lettura nello stesso giorno corregge la prima, in `lettura_km`), non può avere meno km di un rifornimento o di una lettura dello stesso giorno o precedenti né più di un rifornimento successivo, e non entra nei calcoli «da pieno a pieno». Il rifornimento si registra di solito dal movimento: per un'uscita nella categoria del carburante (quella registrata in `meta_app`, riconosciuta anche se rinominata, oppure con l'icona della pompa o il nome «Carburante») il modulo chiede km e litri facoltativi e crea o aggiorna il rifornimento collegato, con data e importo del movimento. Se il movimento viene modificato togliendo i km o spostandolo fuori dalla categoria del carburante, il rifornimento collegato viene eliminato; se il movimento viene eliminato, lo è anche il rifornimento, e «Annulla» ripristina entrambi.

**Ricorrenti:** elenco regole, prossime scadenze, occorrenze da confermare.

**Investimenti:** elenco strumenti con valore, versato, rendimento e rendimento %; aggiornamento del valore con valutazione datata; patrimonio totale con interruttore «includi strumenti esterni».

**Salvadanai (M10):** riquadro nella sezione Investimenti, sotto il patrimonio, con il totale messo da parte (sempre sul conto corrente) e una riga per salvadanaio aperto: icona, nome, «accantonato di obiettivo», barra di avanzamento, quanto manca ed entro quando; i conclusi si mostrano con un interruttore. La home non cambia. La pagina del salvadanaio mostra avanzamento e quota suggerita al mese, le quote (si aggiungono a mano con il tastierino, si toccano per modificarle o eliminarle) e i dati: nome, obiettivo e mese facoltativi, icona (predefinita il porcellino) e colore (predefinito rosa) scelti come per le categorie. «Chi l'ha messa» è un testo libero con i nomi già usati come scorciatoie; vuoto vale «Io». Tenendo premuto un nome lo si toglie dai suggerimenti (le quote non cambiano; l'elenco dei nomi nascosti sta in `impostazioni.ini` e un nome riscritto in una quota torna). «Concludi» chiude il salvadanaio a oggi, collegando facoltativamente l'uscita dell'acquisto scelta tra quelle degli ultimi sei mesi; «Riapri» lo riporta tra gli aperti.

**Novità:** dopo un aggiornamento, alla prima apertura compare la pagina «Novità» con le novità della versione; la cronologia delle versioni resta consultabile dalle impostazioni. Le novità stanno in `qml/novita.json`; la versione viene da `project(... VERSION ...)` in `CMakeLists.txt`, l'ultima vista si ricorda in `impostazioni.ini`.

**Impostazioni:** novità e versioni, categorie, conti, riconciliazione, backup/export/import, tema (come il dispositivo, chiaro o scuro; ricordato in `impostazioni.ini`), azzeramento completo.

## 9. Import del foglio attuale

**Concluso il 2/12/2026.** L'import è stato eseguito una sola volta con un programma separato a riga di comando, solo PC, che usava dominio e repository. Ha prodotto il database iniziale, convalidato dall'utente e conservato fuori dal repository; si carica sul telefono con il ripristino da file (M3). Dopo la convalida il programma è stato rimosso: non ci sono altri fogli da convertire. Il codice resta recuperabile dalla storia Git (commit `cceacf1`, cartella `src/importazione`). Il resto della sezione documenta le regole applicate.

**Struttura sorgente**

- Un foglio per mese (Gennaio … Novembre 2026) con colonne `Data, Categoria, Descrizione, Entrata (€), Uscita (€), Saldo (€)`, seguite sulla destra da un riepilogo per categoria, da **ignorare** (serve come riferimento per i controlli).
- Formato italiano: date `g/m/aaaa`, numeri `1.234,56 €`.
- Da saltare: righe «Totale mese», righe vuote e righe con il solo saldo ripetuto.
- Fogli ulteriori: Investimenti (strumenti con importo, valore, piano mensile), Benzina (rifornimenti e km), Categorie (elenco e colori).
- **Esclusi dall'import:** il foglio «Archivio ContoCorrente» (duplicato dei mensili, fermo ad agosto), il foglio di dicembre (vuoto) e la tabellina a lato nel foglio Investimenti.
- Gli export (CSV o XLSX) stanno in `dati_foglio/`, fuori dal controllo di versione.

**Anomalie note da segnalare, non correggere in silenzio**

- Righe con data fuori dal mese del foglio, per errori di digitazione (esempi: righe di Aprile con data `5/6/2026`, di Marzo con `20/2/2026`, di Maggio con `9/4/2026`, di Luglio con `28/6/2026`, di Giugno con `15/5/2026`). Il **mese del foglio è il riferimento**: l'importer propone la data con il mese corretto e scrive la riga nel report.
- Righe non in ordine cronologico: usare data e poi ordine originale.
- Categorie incoerenti tra mesi (Giochi/Svago, Abbonamenti/Telefono per Iliad, TPer sotto Spesa).
- Importi del registro benzina che differiscono di pochi centesimi dal movimento corrispondente.

**Rimappatura delle categorie** (regole in un file dati modificabile, non nel codice; ciò che non corrisponde va in una **coda di revisione**, mai assegnato a caso)

| Categoria foglio | Regola |
| --- | --- |
| Abbonamenti, Telefono | Fisse › Abbonamenti / Telefono (Iliad sempre Telefono) |
| Auto | benzina → Carburante; rata → Rata auto; bollo auto → Bollo e tasse auto; autostrada, parcheggio → Parcheggi e pedaggi |
| Cibo | «pizza» → Cibo a domicilio; macchinetta del lavoro → Snack; il resto → Uscite e locali |
| Spesa | Cibo › Spesa; eccezioni (es. biglietti TPer) → Trasporti |
| Viaggi | Flixbus, Itabus, Marinobus, TPer, pullman, treno, metro, bus → Trasporti; autostrada, parcheggio, benzina → Auto; il resto in revisione, di norma Vacanze e gite |
| Svago, Giochi, Concerti | per parola chiave verso Cinema e concerti, Giochi, Fiere ed eventi, Attività e parchi |
| Imposte | bollo e competenze → Imposta di bollo e competenze; capital gain → Imposte su investimenti |
| Stipendio | Entrate › Stipendio |
| Bonifico | entrate da familiari → Famiglia; rimborsi → Rimborsi |
| Varie | per parola chiave: «rimborso» (entrate) → Rimborsi; «regalo», «torta» → Regali; «aiuto» → Aiuti e spese condivise; «amazon» → Online; «cinema» → Cinema e concerti; «parcheggio» → Parcheggi e pedaggi; vendite (es. Vinted) → Vendite; resto → Altro con segnalazione |
| Vestiti | Shopping › Vestiti |
| Salute, Visite, Paypal | Salute e cura › Salute o revisione manuale |
| Investimenti | diventano **trasferimenti** (vedi sotto); le cedole (entrate) → Cedole e rendimenti |

**Investimenti**

- Righe «Piano di accumulo N», «Piano Accumulo N», «Fondo pensione», «Japan JPM», «Anima …» → trasferimento dal conto corrente al conto investimenti, attribuito a uno strumento.
- Dal foglio Investimenti si creano gli strumenti (nome, tipo, importo versato, valore di mercato, piano mensile) con una prima valutazione datata.
- Le **polizze** sono strumenti con `custodia = 'esterno'` ed **escluse dal patrimonio** (decisione del 2/12/2026).
- «Piano di accumulo 1…4» e «Piano Accumulo 1…2» sono due PAC scritti a pezzi: nel mese le righe si sommano e diventano un versamento di pari importo per ciascuno dei due strumenti, alla data dell'ultima riga. Il saldo di fine mese non cambia.
- La corrispondenza tra descrizioni e strumenti sta in un file di mapping compilato dall'utente (`dati_foglio/mappatura-strumenti.csv`); le regole delle categorie in `dati_foglio/mappatura-categorie.csv`. I due file sono stati eliminati dopo l'import.
- Il versato attuale di ogni strumento è quello del foglio Investimenti; le valutazioni sono datate all'ultimo giorno dell'ultimo mese importato.
- **Ricorrenze create dall'import**, automatiche, dal mese successivo: un versamento mensile per ogni PAC (il 15) e per il fondo pensione (il 20), con gli importi del mapping locale.
- **Versato iniziale per strumento** = versato attuale del foglio meno i versamenti 2026 importati, per non contarli due volte.

**Benzina:** ogni rifornimento diventa una riga di `rifornimento`, collegata al movimento con stessa data e importo più vicino; i non abbinati finiscono nel report.

**Saldo iniziale e verifica integrata** (conclusa il 2/12/2026)

- Il saldo di apertura del conto corrente al 1 gennaio 2026 è stato ricavato dalla prima riga del foglio.
- A fine import il programma ha ricalcolato il saldo riga per riga e lo ha confrontato con la colonna Saldo del foglio, riportando ogni scostamento.
- Criterio di accettazione: i saldi di fine mese (gennaio-novembre 2026) coincidono con quelli del foglio. Esito: 11 su 11. I valori di riferimento restano nel foglio, fuori dal repository.
- Righe senza descrizione o con categoria non riconosciuta si importano comunque (servono a far tornare i saldi) e finiscono nella coda «Da rivedere» del report.

Nota: la colonna «Effettivi (senza fondi)» del foglio sottrae ogni mese un importo fisso che sembra includere investimenti e rata dell'auto. Non va replicata: l'app calcola le uscite effettive con la definizione della sezione 6 (la gestione della rata rimborsata è una decisione aperta).

**Passaggio definitivo dal foglio all'app.** Dopo la messa in uso l'utente non compilerà più il foglio, che resta come archivio in sola lettura: l'app diventa l'unica fonte dei dati. Di conseguenza l'import va eseguito una sola volta sui dati aggiornati alla data del passaggio, con report e verifica dei saldi senza scostamenti. Prima del passaggio l'app deve coprire tutto ciò che faceva il foglio (riepiloghi mensili e per categoria, registro benzina, investimenti) e la tappa di backup e ripristino (M3) deve essere completata, perché non esisterà più un'altra copia dei dati. Ciò che l'import esclude, come la tabellina a lato nel foglio Investimenti, va ricollocato nell'app o lasciato solo nell'archivio: da decidere.

## 10. Spese ricorrenti

- **Regola:** frequenza giornaliera, settimanale, mensile o annuale con intervallo; per le mensili giorno del mese (se non esiste, ultimo giorno del mese); data di inizio, fine opzionale, `prossima_scadenza`.
- **Modalità:** `automatica` crea subito il movimento; `conferma` crea un'occorrenza `in_attesa` da approvare o saltare.
- **Generazione:** all'avvio dell'app e al ritorno in primo piano si generano tutte le occorrenze con scadenza fino a oggi, **recuperando gli arretrati**. L'**idempotenza** è garantita dal vincolo `UNIQUE(regola_id, scadenza)`.
- I movimenti generati sono normali movimenti, modificabili singolarmente; modificare una regola vale dalle occorrenze future.
- Supportate anche regole di tipo `trasferimento` (versamenti periodici verso uno strumento).
- **Calcolo delle scadenze (deciso in M7):** ogni scadenza si ricava dalla data di inizio, non dalla precedente: una mensile del 31 cade il 31 o l'ultimo giorno dei mesi più corti e torna al 31 nei mesi lunghi; un'annuale del 29 febbraio cade il 28 negli anni non bisestili. Le settimanali si ripetono nel giorno della settimana della data di inizio (`giorno_settimana` resta inutilizzato); le annuali nel giorno e mese della data di inizio.
- **Regola nuova:** parte dalla data di inizio e, se questa è passata, registra subito gli arretrati; il modulo mostra prima quanti saranno e le prossime scadenze. **Regola modificata:** vale dalle scadenze successive a oggi. **Regola eliminata** (cancellazione logica): le sue occorrenze in attesa diventano `saltata`.
- Se il movimento di una regola automatica non è valido (per esempio la categoria non è più coerente), la regola non avanza e si riprova alla generazione successiva; l'errore è segnalato in home.
- Da un movimento esistente si può creare una regola mensile («Rendi ricorrente»), che parte dal mese successivo.
- Notifiche e servizi in background: fuori dalla prima versione.
- **Candidate da proporre dopo l'import:** rata auto (mensile, intorno al 15), telefono (mensile, fine mese), abbonamento musicale (mensile), piani di accumulo (mensili, intorno al 15), fondo pensione (mensile).

## 11. Rimborsi e movimenti straordinari

Un'entrata nella categoria Rimborsi può essere **collegata alla spesa originale** (`rimborsa_movimento_id`): le statistiche mostrano la spesa netta. Il collegamento si crea dalla spesa («Aggiungi rimborso di questa spesa», che preseleziona la categoria Rimborsi anche se rinominata) o dall'entrata («Collega alla spesa rimborsata»). Caso tipico: si paga per più persone e una restituisce la sua quota via PayPal, poi spostata sul conto corrente; il rimborso si registra con la data di arrivo sul conto corrente, così il saldo resta riconciliabile con la banca (nelle statistiche conta comunque nel mese della spesa). Se un trasferimento da PayPal copre più spese, si registrano più rimborsi dello stesso giorno. Un flag **escludi dalle statistiche** (`esclusa_dalle_statistiche`) permette di togliere dai grafici i movimenti straordinari. Esempio: nel foglio la maxi rata del finanziamento dell'auto e il relativo rimborso hanno distorto entrate e uscite di settembre. Il finanziamento dell'auto è stato saldato a dicembre 2026: la questione della rata rimborsata è chiusa (sezione 15).

## 12. Backup, export e sicurezza

- Esportazione e ripristino del **file del database** (con snapshot coerente tramite `VACUUM INTO`) ed export CSV, condivisibili con il menu di condivisione di Android.
- **Promemoria periodico di backup (M9):** la data dell'ultimo backup riuscito (creato o condiviso) è nelle preferenze dell'app. Se ha più di 30 giorni, o se un backup non è mai stato fatto da 30 giorni dal primo avvio con il promemoria, in cima alla home compare un avviso con il pulsante «Backup», che apre le impostazioni sulla sezione del backup; chiudendo l'avviso ricompare dopo 7 giorni. Le impostazioni mostrano quando è stato fatto l'ultimo backup. Senza notifiche di sistema né servizi in background.
- **Backup automatico (M11, solo Android):** dalle impostazioni si sceglie una volta una cartella del telefono (selettore di Android, con permesso permanente). All'apertura o al ritorno nell'app, se sono passati almeno 7 giorni dall'ultima copia automatica, l'app vi salva uno snapshot `bilancio-automatico-AAAAMMGG-HHMMSS.db`, lo rilegge per verificarlo e poi elimina le copie oltre la quinta, riconoscendole dal nome: gli altri file non si toccano. Di ogni giorno resta solo la copia più recente. Si può fare subito una copia, cambiare cartella o disattivarlo (le copie restano). Se una copia non riesce, in home compare un avviso e si riprova alla successiva apertura. Le copie sono sul telefono e non cifrate, perciò **non spengono il promemoria** dei 30 giorni. Cartella e data dell'ultima copia stanno in `impostazioni.ini`.
- Database nella cartella privata dell'app.
- **Azzeramento completo** dalle impostazioni, con due conferme (la prima suggerisce un backup): l'app si chiude e alla riapertura cancella database e preferenze, ripartendo come appena installata (conti e categorie iniziali). Come il ripristino, si applica all'avvio, prima di aprire il database.
- Dopo la prima versione: cifratura con SQLCipher e blocco con biometria.

## 13. Predisposizione alla sincronizzazione

Non si implementa ora. Si predispone: identificativi `uuid`, `aggiornato_il`, cancellazioni logiche, `id_dispositivo` in `meta_app`, logica di business solo in dominio e servizi. Strategia prevista: API REST con risoluzione *last-write-wins* per record, da progettare quando servirà.

## 14. Roadmap e criteri di completamento

Una tappa è finita quando compila senza errori e il comportamento previsto si prova a mano.

| Tappa | Contenuto | Fatto quando |
| --- | --- | --- |
| M0 | Analisi dell'ambiente e installazione di ciò che manca (sezione 3), repository Git privato, `CMakePresets.json` (desktop e Android), finestra QML di prova | l'app parte su Windows e sul telefono |
| M1 | Dominio (Denaro, entità, calcolo saldi), schema SQLite con migrazioni, repository, categorie iniziali | l'app crea il database e applica le migrazioni; i saldi su dati inventati tornano |
| M2 | Importer del foglio (riga di comando, PC) con report e verifica saldi | i saldi di fine mese coincidono con quelli del foglio |
| M3 | Backup e ripristino da file, export CSV | il database importato sul PC si ripristina sul telefono |
| M4 | Movimenti: aggiungi, lista per mese, modifica, elimina; home con liquidità | flusso completo su telefono |
| M5 | Filtri, ricerca, riepilogo mensile, riconciliazione | la discrepanza di riconciliazione è calcolata correttamente |
| M6 | Statistiche e grafici (torta, barre, ultimi 6 mesi) | i totali coincidono con il riepilogo mensile |
| M7 | Ricorrenti | giorno 31, arretrati e riapertura dell'app senza doppioni |
| M8 | Investimenti, valutazioni, rendimenti, patrimonio | rendimento e patrimonio corretti con strumenti esterni inclusi ed esclusi |
| M9 | Rifiniture, tema, promemoria di backup | uso quotidiano senza intoppi (conclusa il 2/12/2026, versione 0.2.1) |
| M10 | Salvadanai (dopo la prima versione) | quote, avanzamento e quota suggerita corretti; conclusione con l'acquisto collegato; saldi invariati (versione 0.3.0) |
| M11 | Backup automatico in una cartella del telefono | copia ogni 7 giorni, cinque copie conservate, permesso mantenuto dopo il riavvio del telefono (versione 0.5.0) |

**Ordine di lavoro deciso in M1:** prima si costruisce tutta la logica e l'interfaccia usando **dati fittizi**; il foglio reale si importa solo quando l'app è funzionante. Le tappe mantengono il loro codice, ma si svolgono in quest'ordine: M0, M1, M4, M5, M6, M7, M8, poi M3 (backup e ripristino) e M2 (importer), quindi il passaggio definitivo e M9. Fino a M2 le prove si fanno con dati inventati generati dall'app (mai con dati del foglio).

Il passaggio definitivo dal foglio all'app avviene dopo M8, M3 e M2. Dopo: sync con il PC, import da banca, budget, crediti e debiti, salvadanaio (realizzato in M10).

**Verifiche manuali di riferimento:** inserimento di importi con virgola e punto; trasferimento verso uno strumento che non cambia le spese effettive; ricorrenza al 31 e riapertura dell'app dopo giorni; riconciliazione con saldo diverso; ripristino del database su un telefono pulito.

## 15. Decisioni

**Prese**

- Tutto in italiano: interfaccia, codice, commenti, commit, nomi di tabelle, colonne e cartelle.
- Nessun test automatico.
- Strumenti: Qt Creator, repository Git privato su GitHub, sviluppo con Claude Code.
- Due conti (corrente principale e investimenti); polizze come strumenti esterni.
- Grafici custom in QML.
- Cibo › Snack per le spese della macchinetta del lavoro.
- Altro › Varie per le spese residue mappabili ma prive di una classificazione più precisa; righe senza descrizione o con categoria incerta si importano in Altro › Non classificato (o Entrate › Altre entrate) e sono segnalate nel report.
- Le due polizze sono ferme, restano strumenti esterni e sono escluse dal patrimonio; due altri strumenti non hanno versamenti. Tre strumenti sono PAC (versamento il 15) e c'è un fondo pensione assente dal foglio Investimenti (versamento il 20). Il fondo pensione è uno strumento esterno escluso dal patrimonio, con i soli versamenti 2026 e senza valutazione. Le ricorrenze sono automatiche (decisione del 2/12/2026, sostituisce «richiedono conferma»). Nomi e importi puntuali restano nel mapping locale escluso da Git. Senza valutazione il rendimento non è mostrato.

**Aperte (con default)**

1. ~~**Rimborsi e rata auto:** resta da decidere se la rata rimborsata conti come spesa effettiva.~~ Chiusa il 2/12/2026: il finanziamento dell'auto è saldato e la rata non c'è più. Rimborsi collegabili e flag di esclusione restano disponibili (M5, sezione 6).
2. **Categorie facoltative:** «Manutenzione e assicurazione» in Auto e «Boba, gelati e snack» in Cibo; default, non incluse.
3. ~~**Versione di Qt e toolchain Android (NDK/SDK):** da fissare in M0.~~ Fissata e configurata in M0: Qt 6.12.0, CMake 3.30.5, JDK 21, NDK r27c, SDK API 36. Su questo PC il desktop usa Qt Creator 21 e Visual Studio 2026 Community con MSVC 14.52.37025; l'app è stata avviata sul Galaxy A52s 5G.
4. **Nome del progetto** e convenzioni del repository.
5. ~~**Tabellina a lato del foglio Investimenti:** ricollocarla nell'app o lasciarla solo nell'archivio.~~ Chiusa il 2/12/2026: era un accantonamento a quote per un acquisto e diventa un salvadanaio (M10), da inserire a mano nell'app.

## 16. Modalità di lavoro con Claude Code

- Procedere **per tappe** (M0, M1…), un commit per tappa o sotto-tappa, con il progetto che compila.
- Prima di cambiare lo schema o una regola di calcolo di questo documento, **chiedere conferma** e aggiornare il documento.
- Mantenere il dominio privo di dipendenze Qt. Nomi di classi, funzioni, variabili, commenti e messaggi di commit in italiano.
- Nessun test automatico: a fine tappa riportare **come provare a mano** il risultato.
- In caso di ambiguità tra questo documento e il prototipo web, **vale il documento**.
- Dati reali e sensibili del foglio non vanno committati: la cartella `dati_foglio/` va esclusa dal controllo di versione.
