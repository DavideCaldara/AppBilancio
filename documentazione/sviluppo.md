# Sviluppo

Come si compila, si prova e si rilascia Bilancio. Per l'installazione degli strumenti su un PC nuovo vedi [setup-nuovo-pc.md](setup-nuovo-pc.md); per l'APK Release firmato [rilascio-android.md](rilascio-android.md); per l'organizzazione del codice [architettura.md](architettura.md); per lo schema [database.md](database.md). Le regole di lavoro complete sono in `CLAUDE.md` e nella sezione 16 della [specifica](specifica.md).

## Ambiente

Versioni fissate in M0 e verificate sul PC di sviluppo:

| Strumento | Versione |
| --- | --- |
| Qt | **6.12.0**, kit `msvc2022_64` e `android_arm64_v8a`, più il componente **Qt TaskTree** |
| Qt Creator | 21.0.0 |
| Visual Studio | 2026 Community, MSVC 14.52.37025 (cl 19.52), Windows SDK 10.0.26100.0 |
| CMake | 3.30.5 (quello di Qt, `C:\Qt\Tools\CMake_64\bin`); il progetto richiede ≥ 3.25 |
| Generatori | NMake Makefiles JOM (desktop, `jom` di Qt Creator), Ninja 1.13.2 di Visual Studio (Android) |
| JDK | Microsoft OpenJDK 21, con `JAVA_HOME` impostato |
| Android SDK | Platform Tools, API 36, Build Tools 36.0.0 |
| Android NDK | r27c (27.2.12479018) |
| Gradle / AGP | 9.5.1 / 9.2.1, scaricati dal wrapper al primo build Android |

Target Android: API minima 28 (Android 9), target 36, solo `arm64-v8a`, pacchetto `it.personale.bilancio`.

`strumenti/ambiente-msvc.ps1` trova da solo Visual Studio, qualunque edizione sia installata, e mette nel PATH CMake, jom e Ninja. Se su un PC Qt non è in `C:\Qt`, i percorsi si cambiano solo lì, senza toccare i file versionati ([setup-nuovo-pc.md, sezione 2](setup-nuovo-pc.md#2-percorsi-degli-strumenti)).

Avvisi noti e innocui in configurazione:

- senza il componente Qt TaskTree: `Qt6QmlAssetDownloaderPrivate … Qt6TaskTree could not be found` (si risolve installandolo con il MaintenanceTool);
- solo nel preset `android`: `Qt6Quick3DSpatialAudio … dependency Qt6Quick3D could not be found` (il progetto non usa Qt Quick 3D né Qt Multimedia).

## Preset CMake

Definiti in `CMakePresets.json`; la cartella di build è `build/<preset>`.

| Preset | Tipo | Descrizione |
| --- | --- | --- |
| `desktop` | configure + build | Windows, Qt `msvc2022_64`, Debug, NMake Makefiles JOM. Richiede l'ambiente MSVC x64 attivo. |
| `desktop-release` | configure + build | Come `desktop`, in Release. |
| `android` | configure + build | Android `arm64-v8a`, Debug, Ninja, toolchain di Qt per Android. Serve Ninja nel PATH (lo aggiunge lo script). |
| `android-apk` | build | Usa il preset `android` e costruisce il target `apk`. |

### Desktop

```powershell
# in ogni nuovo terminale: ambiente MSVC x64 + Qt
. .\strumenti\ambiente-msvc.ps1
cmake --preset desktop
cmake --build --preset desktop
.\build\desktop\bilancio.exe
```

Il progetto compila con `/W4 /permissive- /utf-8` (MSVC) o `-Wall -Wextra -Wpedantic` (altri compilatori). L'unico avviso disattivato è C4702 nell'eseguibile, generato dagli header di Qt nel C++ prodotto da `qmlcachegen`. La build deve finire **senza errori né warning nuovi**.

In Qt Creator basta aprire `CMakeLists.txt` e scegliere il kit desktop MSVC.

### Android

```powershell
. .\strumenti\ambiente-msvc.ps1   # per avere CMake e Ninja nel PATH
cmake --preset android
cmake --build --preset android-apk
# APK di debug: build\android\android-build\build\outputs\apk\debug\
```

Per installare e avviare l'app sul telefono si usa Qt Creator con il kit **Android Qt 6.12.0 arm64-v8a**, il telefono collegato con il debug USB attivo e il pulsante Esegui.

Per l'APK **Release firmato** da installare sul telefono (keystore nuovo o creato su un altro PC, installazione anche senza cavo, passaggio da Debug a Release senza perdere i dati) vedi [rilascio-android.md](rilascio-android.md).

## Opzioni a riga di comando

Servono per lo sviluppo e le prove; sono gestite in `src/main.cpp`. Su Windows l'eseguibile è un'app grafica: per attendere la fine e leggere l'output si usa `Start-Process … -Wait -NoNewWindow`.

| Opzione | Effetto |
| --- | --- |
| `--database <file>` | Usa il file indicato invece di `%APPDATA%\Bilancio\bilancio.db`. Utile per provare senza toccare il database dell'app. Si combina con le altre opzioni. |
| `--dati-esempio` | Riempie il database (solo se non contiene movimenti) con sei mesi di movimenti **inventati** fino a oggi, più un fondo con versamenti mensili, una polizza esterna e un salvadanaio con obiettivo e tre quote mensili; stampa quanti movimenti ha creato e termina. Lo stesso comando è in Impostazioni › Dati di esempio. |
| `--tema chiaro\|scuro` | Forza il tema per questa esecuzione, senza salvarlo nelle preferenze (qualsiasi valore diverso da `scuro` vale chiaro). |
| `--prova-calcoli` | Applica le migrazioni a un database nuovo **in memoria**, registra dati inventati fissi, calcola saldi, riepiloghi, rimborsi, riconciliazione, ricorrenze e investimenti e stampa un resoconto su stdout; il database dell'app non viene toccato. Lo stesso comando è in Impostazioni › Prova dei calcoli. |

Esempi:

```powershell
# riempie il database di sviluppo (se senza movimenti)
Start-Process .\build\desktop\bilancio.exe -ArgumentList '--dati-esempio' -Wait -NoNewWindow

# usa un altro file di database
Start-Process .\build\desktop\bilancio.exe -ArgumentList '--database','C:\percorso\prova.db','--dati-esempio' -Wait -NoNewWindow

# forza il tema scuro
Start-Process .\build\desktop\bilancio.exe -ArgumentList '--tema','scuro'

# prova dei calcoli, resoconto in prova.txt (da non committare)
Start-Process .\build\desktop\bilancio.exe -ArgumentList '--prova-calcoli' -RedirectStandardOutput prova.txt -Wait -NoNewWindow
```

I valori attesi della prova dei calcoli sono elencati in [setup-nuovo-pc.md, sezione 3.3](setup-nuovo-pc.md#33-prova-dei-calcoli). Controllo rapido: questo comando non deve trovare nulla.

```powershell
Select-String -Path prova.txt -Pattern 'ERRORE|DIVERS|DOPPIONI|ACCETTAT'
```

## qmllint

`qt_add_qml_module` crea il target **`bilancio_qmllint`**, che analizza tutti i file QML del modulo `Bilancio`:

```powershell
cmake --build --preset desktop --target bilancio_qmllint
```

Oggi dà **zero avvisi**: un avviso nuovo va corretto prima del commit.

## Verifica

Non ci sono test automatici, per decisione del progetto: niente framework di test, `ctest` o cartelle `tests/`. Ogni tappa o modifica si verifica a mano:

1. build desktop senza errori né warning nuovi;
2. `bilancio_qmllint` senza avvisi;
3. prova a mano del comportamento sull'app desktop, meglio su un database di prova (`--database` + `--dati-esempio`), in tema chiaro e scuro e con finestra stretta (layout telefono) e larga (oltre 900 px, layout desktop);
4. per i calcoli, `--prova-calcoli`;
5. la prova sul telefono la fa l'utente da Qt Creator.

## Procedura di rilascio

A ogni versione da provare sul telefono:

1. In `CMakeLists.txt` aumenta `VERSION` in `project(Bilancio VERSION x.y.z …)`. È l'unica fonte della versione: diventa `BILANCIO_VERSIONE` nel codice e `QT_ANDROID_VERSION_NAME` su Android.
2. Il codice versione di Android non si tocca: CMake lo ricava dalla versione (0.4.4 diventa `404`), quindi cresce da solo. MINOR e PATCH devono restare sotto 100.
3. In **`qml/novita.json`** aggiungi **in testa** all'array `versioni` la nuova voce:

   ```json
   {
       "versione": "0.2.2",
       "data": "AAAA-MM-GG",
       "titolo": "Titolo breve della versione",
       "novita": [
           {
               "icona": "movimenti",
               "titolo": "Titolo della novità",
               "testo": "Descrizione scritta per chi usa l'app, non per chi la sviluppa."
           }
       ]
   }
   ```

   `icona` è il nome di un'icona disegnata in `qml/Icona.qml`. La `versione` deve coincidere con quella di `project()`.
4. Compila desktop e Android (APK Release firmato: [rilascio-android.md](rilascio-android.md)) e controlla che alla prima apertura compaia la pagina «Novità» (l'ultima versione vista è ricordata in `impostazioni.ini`; si può rivedere da Impostazioni › Novità e versioni).
5. Un commit per il rilascio, con messaggio in italiano al presente.
6. Per far creare l'APK a GitHub, invia il commit e poi un tag uguale alla versione (`v0.5.0`, oppure `v0.5.0-prova1` per una prova). **I soli commit non creano nessun APK.** Istruzioni in [rilascio-android.md, sezione 11](rilascio-android.md#11-in-alternativa-apk-creato-da-github).

## Regole del repository

- **Lingua**: identificatori, commenti, messaggi di commit e documentazione in italiano; interfaccia in italiano con `tr()`/`qsTr()`, formati `it_IT`, euro. Nomi di tabelle, colonne e cartelle esattamente come nella specifica. Gli anglicismi tecnici consolidati (repository, viewmodel, parser, slot…) sono ammessi.
- **Rami**: si lavora su un ramo dedicato, mai direttamente su `main`.
- **Commit**: uno per tappa o sotto-tappa, messaggio al presente (es. `Aggiunge il calcolo dei saldi per conto`), mai codice che non compila.
- **Schema e regole di calcolo**: non si cambiano senza conferma e senza aggiornare `documentazione/specifica.md` nello stesso commit.
- **Specifica**: `documentazione/specifica.md` è la fonte di verità; in caso di conflitto con altri documenti vale la specifica.
- **Dati**: mai committare dati reali. `dati_foglio/` è esclusa da Git; niente file `*.db` (e relativi `-journal`, `-wal`, `-shm`), keystore (`*.jks`, `*.keystore`), file utente degli IDE (`CMakeLists.txt.user`, `CMakeUserPresets.json`). Per esempi e prove si usano solo dati inventati; nessun importo, nome o descrizione reale nel codice.
- **Rete**: nessuna chiamata di rete, telemetria o servizio esterno nell'app.
- **Dipendenze**: solo Qt. Grafici custom in QML (Canvas o Shape).
- **Memoria**: parent di Qt per i `QObject`; fuori da Qt `std::unique_ptr`, niente `new`/`delete` espliciti.
- **QML**: niente logica di business; solo API disponibili su Android; layout mobile-first e adattivo; tema chiaro e scuro.

### Prima di dichiarare finito un lavoro

- [ ] La build desktop compila senza errori né warning nuovi.
- [ ] `bilancio_qmllint` non dà avvisi.
- [ ] Il comportamento è stato provato a mano e i passi sono nel resoconto.
- [ ] Il dominio non include header di Qt.
- [ ] Schema o regole cambiati? Specifica aggiornata nello stesso commit.
- [ ] Nessun dato reale o segreto nel commit.
