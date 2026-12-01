# CLAUDE.md

App Android personale per il bilancio (entrate, uscite, trasferimenti, investimenti).
Stack: C++17/20, Qt 6 con Qt Quick (QML), CMake, SQLite tramite QtSql.
Build desktop su Windows (MSVC) per sviluppo e prove, target finale Android.

## Fonte di verità

- La specifica completa è in `documentazione/specifica.md`. Leggila per intero prima di iniziare e **rileggi le sezioni pertinenti prima di ogni task**.
- Se questo file e la specifica sono in conflitto, vale la specifica.
- Un prototipo web interattivo (solo riferimento di comportamento e interfaccia) è citato nella sezione 8 della specifica. Non è codice da riusare.

## Primo avvio: analisi dell'ambiente

Prima di scrivere codice segui la sezione 3 della specifica («Primo avvio: analisi dell'ambiente»):
1. Ispeziona il PC e riporta una tabella: strumento, presente o mancante, versione, percorso.
2. Mostra l'elenco di ciò che manca o va aggiornato, con cosa scaricheresti, da dove e dove lo installeresti.
3. **Chiedi conferma prima di scaricare o installare qualsiasi cosa.** Se serve un'azione con privilegi di amministratore, fermati e spiega cosa deve fare l'utente.
4. Dopo l'installazione verifica che tutto funzioni (compilazione di un progetto minimo) e annota il risultato nella sezione «Ambiente di sviluppo» qui sotto.

## Ambiente di sviluppo

> Da compilare dopo l'analisi iniziale: versioni di Qt, CMake, compilatore, JDK, SDK e NDK Android, percorsi, comandi per configurare e compilare.

## Decisione: niente test automatici

L'utente ha deciso di **non scrivere test automatici** e di partire subito con l'implementazione.
- Non creare test unitari, framework di test, `ctest` o cartelle `tests/`.
- I criteri «fatto quando» della specifica (sezione 14) si verificano a mano.
- Resta obbligatoria la **verifica integrata dell'importer** (sezione 9): ricalcolo dei saldi e confronto con i saldi del foglio, con report degli scostamenti. È una funzione dell'importer, non un test.

## Come lavorare

- Procedi **per tappe** (M0, M1, M2…) come nella sezione 14 della specifica. Svolgi **una sola tappa o sotto-tappa per volta** e non anticipare lavoro delle tappe successive.
- Un task è finito quando il progetto **compila senza errori e senza warning nuovi** e il comportamento previsto si può provare a mano. Compila tu stesso e correggi gli errori prima di riportare il risultato.
- **Un commit per tappa o sotto-tappa**, con messaggio in italiano al presente (es. `Aggiunge il calcolo dei saldi per conto`). Non fare commit di codice che non compila.
- Lavora su un ramo dedicato; non toccare `main` direttamente.
- Alla fine di ogni task riporta: cosa hai fatto, **come provarlo a mano** (passi concreti sull'app desktop), eventuali dubbi o decisioni prese.
- Se un requisito è ambiguo o manca una decisione, **non inventare**: usa il default indicato nella sezione 15 della specifica, oppure fermati e chiedi.
- **Non modificare** lo schema del database o le regole di calcolo senza chiedere conferma e senza aggiornare `documentazione/specifica.md` nello stesso commit.
- Per Android l'utente usa Qt Creator con il telefono collegato: tu garantisci che il progetto compili per desktop e che la configurazione Android sia corretta; la prova sul telefono la fa l'utente.

## Lingua

- Identificatori, commenti, messaggi di commit e documentazione in **italiano**.
- Interfaccia utente in italiano (stringhe con `tr()`), formati `it_IT`, valuta euro.
- Per i termini tecnici consolidati (repository, viewmodel, parser, slot…) è ammesso l'anglicismo.
- Nomi di **tabelle, colonne e cartelle** in italiano, esattamente come nella specifica (sezioni 4 e 5).

## Architettura (sintesi, dettagli nella sezione 4)

```
QML → ViewModel → Servizi applicativi → Dominio → Repository (interfacce) → SQLite
```

- Il **dominio è C++ puro**, senza `#include` di Qt: deve compilare da solo.
- La UI parla solo con i ViewModel; i ViewModel solo con i servizi; l'accesso al database passa solo dai repository.
- Le modifiche allo schema sono **migrazioni numerate** (`PRAGMA user_version`), eseguite in transazione.
- Il codice di import del foglio sta separato dall'app (`src/importazione`), è un programma a riga di comando che gira sul PC, riusa dominio e repository e non va incluso nell'APK.

## Regole del dominio da non violare

- **Importi in centesimi** (`int64_t`), mai `double` o `float`. Parsing e formattazione in un'unica classe `Denaro` (o equivalente), che gestisce `12,50` e `12.50`.
- **Date** come testo ISO `AAAA-MM-GG`, data locale senza fuso.
- Importo sempre positivo; il segno deriva dal **tipo** (entrata, uscita, trasferimento) e dalla direzione.
- **I saldi si calcolano, non si memorizzano.** Il saldo del conto corrente si ottiene dai movimenti; il saldo del conto investimenti dalle valutazioni degli strumenti.
- I **trasferimenti non sono mai spesa**. Le uscite effettive escludono i movimenti con il flag di esclusione e sono al netto dei rimborsi collegati.
- **Cancellazione sempre logica** (`eliminato_il`). Ogni record ha `uuid`, `creato_il`, `aggiornato_il`.
- Le ricorrenze devono essere **idempotenti** (vincolo di unicità regola + data di scadenza) e recuperare gli arretrati; il giorno 31 si adatta all'ultimo giorno del mese.
- Il dominio non legge l'orologio di sistema direttamente: usa un orologio iniettabile.

## Qt e QML

- Usa i parent di Qt per la gestione della memoria dei `QObject`; fuori da Qt preferisci `std::unique_ptr`, niente `new`/`delete` espliciti.
- I ViewModel espongono modelli (`QAbstractListModel`) e proprietà; niente logica di business in QML.
- QML mobile-first, layout adattivo (barra inferiore su telefono, barra laterale su desktop). Segui chiaro e scuro del sistema.
- Niente dipendenze esterne oltre a Qt, salvo richiesta esplicita. Grafici custom in QML (Canvas o Shape).
- Verifica che il codice QML non usi API non disponibili su Android.

## Dati e sicurezza

- **Non committare mai dati reali**: la cartella `dati_foglio/` è nel `.gitignore`. Per prove ed esempi usa dati inventati.
- Non committare keystore (`*.jks`, `*.keystore`), file `*.db` né file utente dell'IDE (`CMakeLists.txt.user`).
- Nessuna chiamata di rete, telemetria o servizio esterno nell'app: è solo locale. (Il download degli strumenti di sviluppo, previa conferma, è un'altra cosa.)
- Non inserire nel codice importi, nomi o descrizioni reali presi dal foglio dell'utente.

## Comandi

> Da compilare alla fine di M0, con i preset definiti in `CMakePresets.json`.

```
# configurazione desktop
cmake --preset desktop

# build
cmake --build --preset desktop
```

## Prima di dichiarare un task finito

- [ ] La build desktop compila senza errori né warning nuovi.
- [ ] Il comportamento previsto è stato provato a mano e i passi sono nel resoconto.
- [ ] Il dominio non include header di Qt.
- [ ] Schema o regole cambiati? Specifica aggiornata nello stesso commit.
- [ ] Nessun dato reale o segreto nel commit.
