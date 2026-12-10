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

Analisi del 1/12/2026. Qt per desktop e Android è installato e la compilazione desktop da Qt Creator è riuscita. Microsoft OpenJDK 21.0.13.1, Android command-line tools 15859902, Platform Tools 37.0.3, API 36, Build Tools 36.0.0 e NDK r27c sono installati; `JAVA_HOME` punta al JDK. ADB e Qt Creator rilevano il Galaxy A52s 5G (`SM-A528B`). Qt Creator 21 mostra «Android settings are OK», il kit Android `arm64-v8a` è stato rilevato e l'app si è avviata sul telefono. Gli avvisi OpenSSL riguardano la sezione opzionale e l'app non usa SSL.

| Strumento | Versione | Percorso |
| --- | --- | --- |
| Git | 2.55.0 | `C:\Program Files\Git\cmd\git.exe` |
| Visual Studio 2026 Community | 18.12.1, MSVC **14.52.37025** (cl 19.52), Windows SDK 10.0.26100.0 | `C:\Program Files\Microsoft Visual Studio\18\Community` |
| Qt | **6.12.0**, kit `msvc2022_64` e `android_arm64_v8a` | `C:\Qt\6.12.0\…` (gestito da `C:\Qt\MaintenanceTool.exe`) |
| Qt Creator | 21.0.0; kit desktop compilato, kit Android `arm64-v8a` e Galaxy rilevati; app avviata sul telefono | `C:\Qt\Tools\QtCreator` |
| CMake | **3.30.5** (quello di Qt, usato anche da Qt Creator; Qt 6.12 richiede ≥ 3.25) | `C:\Qt\Tools\CMake_64\bin` |
| Ninja | 1.13.2 (fornito con VS 2026; usato dal preset Android) | `…\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe` |
| JDK | Microsoft Build of OpenJDK **21.0.13.1**, installato; `JAVA_HOME` utente configurato | `%LOCALAPPDATA%\Programs\jdk-21` |
| Android SDK | command-line tools **15859902**, Platform Tools **37.0.3**, API 36 e Build Tools 36.0.0 installati; licenze accettate | `%LOCALAPPDATA%\Android\Sdk` |
| Android NDK | **r27c (27.2.12479018)** richiesto da Qt 6.12, installato | `%LOCALAPPDATA%\Android\Sdk\ndk\27.2.12479018` |
| Gradle / AGP | 9.5.1 / 9.2.1, scaricati dal wrapper al primo build Android | `%USERPROFILE%\.gradle` |

Scelte e scostamenti dalla specifica:
- Visual Studio 2026 Community è l'installazione presente. Qt Creator usa MSVC 14.52.37025 e il kit Qt `msvc2022_64`; la compilazione desktop è riuscita con NMake Makefiles JOM. Anche il preset CLI desktop è stato configurato e compilato con JOM; il preset Android usa Ninja di VS 2026.
- Android: API minima 28 (Android 9), target 36 (Android 16), solo `arm64-v8a` (fonte: documentazione Qt 6.12 «Qt for Android», `C:\Qt\Docs\Qt-6.12.0\qtdoc\android.html`).
- `strumenti/ambiente-msvc.ps1` trova da solo Visual Studio (2022 o 2026). Se Qt non è in `C:\Qt`, ogni PC tiene i propri percorsi in `CMakeUserPresets.json`, non versionato (`documentazione/setup-nuovo-pc.md`, sezione 2).
- Nel MaintenanceTool va installato anche il componente **Qt TaskTree** di 6.12.0: senza, la configurazione CMake avvisa `Qt6QmlAssetDownloaderPrivate … Qt6TaskTree could not be found`.
- Avviso noto, solo nel preset `android`: `Qt6Quick3DSpatialAudio … dependency Qt6Quick3D could not be found`. Qt Multimedia è installato per Android ma Qt Quick 3D solo per msvc; il progetto non usa nessuno dei due. Si elimina installando Qt Quick 3D per Android (o togliendo Qt Multimedia) con il MaintenanceTool.
- Componenti Qt installati in più (non usati dal progetto): kit `mingw_64`, `android_armv7`, `android_x86`, `android_x86_64`.

## Decisione: niente test automatici

L'utente ha deciso di **non scrivere test automatici** e di partire subito con l'implementazione.
- Non creare test unitari, framework di test, `ctest` o cartelle `tests/`.
- I criteri «fatto quando» della specifica (sezione 14) si verificano a mano.
- L'import del foglio (M2) è concluso: la sua verifica integrata dei saldi è stata eseguita e il programma rimosso (sezione 9).

## Come lavorare

- Procedi **per tappe** (M0, M1, M2…) come nella sezione 14 della specifica. Svolgi **una sola tappa o sotto-tappa per volta** e non anticipare lavoro delle tappe successive.
- Un task è finito quando il progetto **compila senza errori e senza warning nuovi** e il comportamento previsto si può provare a mano. Compila tu stesso e correggi gli errori prima di riportare il risultato.
- **Un commit per tappa o sotto-tappa**, con messaggio in italiano al presente (es. `Aggiunge il calcolo dei saldi per conto`). Non fare commit di codice che non compila.
- Lavora su un ramo dedicato; non toccare `main` direttamente.
- Alla fine di ogni task riporta: cosa hai fatto, **come provarlo a mano** (passi concreti sull'app desktop), eventuali dubbi o decisioni prese.
- Se un requisito è ambiguo o manca una decisione, **non inventare**: usa il default indicato nella sezione 15 della specifica, oppure fermati e chiedi.
- **Non modificare** lo schema del database o le regole di calcolo senza chiedere conferma e senza aggiornare `documentazione/specifica.md` nello stesso commit.
- **A ogni rilascio** (versione da provare sul telefono): aumenta `VERSION` in `project()` di `CMakeLists.txt` (il codice versione di Android si ricava da lì), e aggiungi in testa a `qml/novita.json` la nuova versione con le novità scritte per chi usa l'app. Alla prima apertura l'app mostra la pagina «Novità».
- **APK da GitHub**: lo crea il workflow `.github/workflows/apk.yml` solo quando si invia un tag `vX.Y.Z` (o `vX.Y.Z-provaN`) uguale a `VERSION`; i commit non lo fanno partire. Crea e invia tag solo se l'utente lo chiede. Dettagli in `documentazione/rilascio-android.md`, sezione 11.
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
- L'import del foglio è concluso e il suo programma è stato rimosso; il database iniziale convalidato sta fuori dal repository.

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

Preset definiti in `CMakePresets.json`: `desktop` (Debug), `desktop-release`, `android` (arm64-v8a, Debug); build preset `android-apk` per produrre l'APK.

```powershell
# desktop: attiva prima l'ambiente MSVC x64 + Qt nella sessione PowerShell
. .\strumenti\ambiente-msvc.ps1
cmake --preset desktop
cmake --build --preset desktop
.\build\desktop\bilancio.exe

# riempie il database di sviluppo (se senza movimenti) con sei mesi di movimenti inventati
Start-Process .\build\desktop\bilancio.exe -ArgumentList '--dati-esempio' -Wait -NoNewWindow

# usa un altro file di database (per prove senza toccare quello dell'app)
Start-Process .\build\desktop\bilancio.exe -ArgumentList '--database','C:\percorso\prova.db','--dati-esempio' -Wait -NoNewWindow

# forza il tema chiaro o scuro invece di seguire il sistema (per provare entrambi)
Start-Process .\build\desktop\bilancio.exe -ArgumentList '--tema','scuro'

# prova dei calcoli su dati inventati (database in memoria), resoconto su stdout
Start-Process .\build\desktop\bilancio.exe -ArgumentList '--prova-calcoli' -RedirectStandardOutput prova.txt -Wait -NoNewWindow

# android (serve lo script sopra, per avere Ninja nel PATH)
cmake --preset android
cmake --build --preset android-apk
# APK: build\android\android-build\build\outputs\apk\debug\
```

Database dell'app su desktop: `%APPDATA%\Bilancio\bilancio.db` (su Android nella cartella privata dell'app).

Sul telefono si prova da Qt Creator (kit Android Qt 6.12.0 arm64-v8a, pulsante Esegui).

## Prima di dichiarare un task finito

- [ ] La build desktop compila senza errori né warning nuovi.
- [ ] Il comportamento previsto è stato provato a mano e i passi sono nel resoconto.
- [ ] Il dominio non include header di Qt.
- [ ] Schema o regole cambiati? Specifica aggiornata nello stesso commit.
- [ ] Nessun dato reale o segreto nel commit.
