# Preparare un nuovo PC di sviluppo

Guida passo passo per ricreare da zero, su un altro PC Windows (10 o 11, x64), l'ambiente di sviluppo dell'app Bilancio e riprendere il lavoro con Claude Code da dove si era fermato.

Le versioni e i percorsi indicati qui sono quelli di `CLAUDE.md` (sezione «Ambiente di sviluppo»), di `CMakePresets.json` e di `strumenti/ambiente-msvc.ps1`. Se questa guida e quei file non coincidono, valgono i file.

## Indice

1. [Prerequisiti e ordine di installazione](#1-prerequisiti-e-ordine-di-installazione)
2. [Percorsi assoluti da adattare](#2-percorsi-assoluti-da-adattare)
3. [Verifica che tutto funzioni](#3-verifica-che-tutto-funzioni)
4. [Riprendere il lavoro con Claude Code](#4-riprendere-il-lavoro-con-claude-code)
5. [Note sui dati](#5-note-sui-dati)
6. [Proposta: preset indipendenti dalla macchina](#6-proposta-preset-indipendenti-dalla-macchina-non-implementata)

## Riepilogo delle versioni

| Strumento | Versione | Percorso previsto |
| --- | --- | --- |
| Git | 2.55 o successiva | `C:\Program Files\Git` |
| Visual Studio Community 2026 | 18.12.1, MSVC **14.52.37025** (cl 19.52), Windows SDK 10.0.26100.0 | `C:\Program Files\Microsoft Visual Studio\18\Community` |
| Ninja | 1.13.2, fornito con gli strumenti CMake di Visual Studio | `…\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe` |
| Qt | **6.12.0**, kit `msvc2022_64` e `android_arm64_v8a` | `C:\Qt\6.12.0\…` |
| Qt Creator | 21.0.0; impostazioni Android OK, kit `arm64-v8a` e Galaxy rilevati; app avviata sul telefono | `C:\Qt\Tools\QtCreator` |
| CMake | **3.30.5**, quello fornito da Qt | `C:\Qt\Tools\CMake_64\bin` |
| JDK | **21.0.13.1** (Microsoft Build of OpenJDK), installato | `%LOCALAPPDATA%\Programs\jdk-21` |
| Android SDK | command-line tools **15859902**, Platform Tools **37.0.3**, API 36 e Build Tools 36.0.0 installati; licenze accettate | `%LOCALAPPDATA%\Android\Sdk` |
| Android NDK | **r27c (27.2.12479018)**, installato | `%LOCALAPPDATA%\Android\Sdk\ndk\27.2.12479018` |
| Gradle / AGP | 9.5.1 / 9.2.1, scaricati in automatico al primo build Android | `%USERPROFILE%\.gradle` |

Questo è l'ambiente rilevato sul PC corrente. La build desktop in Qt Creator 21 è riuscita usando MSVC 14.52.37025 con il kit Qt `msvc2022_64`. JDK 21, Android SDK API 36, Build Tools 36.0.0 e NDK r27c sono installati; il Galaxy A52s 5G (`SM-A528B`) è autorizzato in ADB e compare in Qt Creator. Il kit Android `arm64-v8a` è stato rilevato e l'app è stata avviata correttamente sul telefono. Gli avvisi OpenSSL sono opzionali per questo progetto.

---

## 1. Prerequisiti e ordine di installazione

L'ordine conta: Visual Studio prima di Qt (Qt usa il suo compilatore), il JDK prima dell'SDK Android (`sdkmanager` è un programma Java), e Qt Creator si configura per ultimo.

### 1.1 Git e clonazione del repository

1. Scarica Git per Windows da <https://git-scm.com/download/win> (installer a 64 bit) e installalo con le opzioni predefinite in `C:\Program Files\Git`.
2. Configura nome ed email (gli stessi del vecchio PC):

   ```powershell
   git config --global user.name "<il tuo nome>"
   ```

   ```powershell
   git config --global user.email "<la tua email>"
   ```

3. Scegli la cartella di lavoro (sul vecchio PC era `C:\Users\<utente>\Documents\AppBilancio`) e clona il repository privato, ramo `main`. Al primo accesso Git apre il browser per l'autenticazione a GitHub (Git Credential Manager):

   ```powershell
   git clone --branch main https://github.com/<utente>/AppBilancio.git "$env:USERPROFILE\Documents\AppBilancio"
   ```

Su GitHub c'è solo `main`, che contiene già M0, M1 e M4–M8. I rami `sviluppo/mN` del vecchio PC sono confluiti in `main` e sono stati eliminati: non servono.

### 1.2 Visual Studio 2026

Va bene qualsiasi edizione; la Community è gratuita per uso personale.

1. Visual Studio Community 2026 è già installato su questo PC.
2. Nel carico di lavoro **«Sviluppo di applicazioni desktop con C++»** verifica che siano selezionati:
   - **Strumenti di compilazione MSVC x64/x86** (installata la versione 14.52.37025);
   - **Strumenti CMake C++ per Windows** (includono Ninja 1.13.2);
   - **Windows 11 SDK** (o Windows 10 SDK), già incluso di default.
3. Percorso installato: `C:\Program Files\Microsoft Visual Studio\18\Community`.
4. Serve un account amministratore per l'installazione.

Il kit Qt si chiama `msvc2022_64`, ma su questo PC Qt Creator ha compilato correttamente usando MSVC 14.52 di Visual Studio 2026. La toolchain è in `C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.52.37025`.

### 1.3 Qt 6.12.0 e Qt Creator

1. Scarica il **Qt Online Installer** per Windows da <https://www.qt.io/download-qt-installer> e accedi con l'account Qt (open source).
2. Installa in **`C:\Qt`** (il percorso che usano i preset).
3. Scegli l'installazione personalizzata e seleziona, sotto **Qt → Qt 6.12.0**:
   - **MSVC 2022 64-bit** (`msvc2022_64`);
   - **Android ARM64-v8a** (`android_arm64_v8a`);
   - in **Additional Libraries**: **Qt TaskTree**. Senza, la configurazione CMake avvisa `Qt6QmlAssetDownloaderPrivate … Qt6TaskTree could not be found`;
   - facoltativo: **Qt Quick 3D** anche per Android. Elimina l'avviso, innocuo, `Qt6Quick3DSpatialAudio … dependency Qt6Quick3D could not be found` del preset `android`. Il progetto non usa Qt Quick 3D;
   - facoltativo ma consigliato: **Qt Documentation** (contiene «Qt for Android», `C:\Qt\Docs\Qt-6.12.0\qtdoc\android.html`, fonte delle scelte su API e NDK).
4. Sotto **Developer and Designer Tools** seleziona:
   - **Qt Creator 21**;
   - **CMake 3.30.5** (finisce in `C:\Qt\Tools\CMake_64`; Qt 6.12 richiede almeno 3.25).
   Il build desktop da Qt Creator e dal preset CLI è riuscito con NMake Makefiles JOM. Il preset Android usa Ninja di Visual Studio 2026.
5. Componenti che sul vecchio PC c'erano ma **non servono**: `mingw_64`, `android_armv7`, `android_x86`, `android_x86_64`.

In seguito il **MaintenanceTool** (`C:\Qt\MaintenanceTool.exe`) aggiunge o toglie componenti.

### 1.4 JDK 21

Si usa lo zip della Microsoft Build of OpenJDK, senza installer.

1. Scarica <https://aka.ms/download-jdk/microsoft-jdk-21-windows-x64.zip> e, nella stessa pagina dei download, il checksum <https://aka.ms/download-jdk/microsoft-jdk-21-windows-x64.zip.sha256sum.txt>.
2. Verifica il checksum: il valore stampato deve coincidere con quello del file `.sha256sum.txt`.

   ```powershell
   (Get-FileHash "$env:USERPROFILE\Downloads\microsoft-jdk-21-windows-x64.zip" -Algorithm SHA256).Hash
   ```

3. Estrai lo zip. Contiene una cartella `jdk-21.0.x+y`: rinominala e spostala in modo che il percorso finale sia **`%LOCALAPPDATA%\Programs\jdk-21`** (deve contenere direttamente `bin\java.exe`).
4. Imposta `JAVA_HOME` a livello utente (non servono privilegi di amministratore) e apri un nuovo terminale:

   ```powershell
   [Environment]::SetEnvironmentVariable('JAVA_HOME', "$env:LOCALAPPDATA\Programs\jdk-21", 'User')
   ```

5. Verifica in un nuovo terminale (atteso `openjdk 21.0.x … Microsoft`):

   ```powershell
   & "$env:JAVA_HOME\bin\java.exe" -version
   ```

### 1.5 Android SDK e NDK

Tutto va in **`%LOCALAPPDATA%\Android\Sdk`**. Non serve Android Studio.

1. Scarica i command-line tools: <https://dl.google.com/android/repository/commandlinetools-win-15859902_latest.zip>. Lo SHA-256 atteso è:

   ```text
   90ae805d20434428bffcb699c290860f19bb5f66a67e6b330067e3de801fb04a
   ```

   ```powershell
   (Get-FileHash "$env:USERPROFILE\Downloads\commandlinetools-win-15859902_latest.zip" -Algorithm SHA256).Hash
   ```

2. Lo zip contiene una cartella `cmdline-tools` con dentro `bin`, `lib`, ecc. Va estratto in modo che il percorso finale sia **`%LOCALAPPDATA%\Android\Sdk\cmdline-tools\latest\bin\sdkmanager.bat`** (cioè il contenuto di `cmdline-tools` dello zip va dentro una cartella chiamata `latest`):

   ```powershell
   $sdk = "$env:LOCALAPPDATA\Android\Sdk"
   Expand-Archive "$env:USERPROFILE\Downloads\commandlinetools-win-15859902_latest.zip" "$sdk\tmp-cmdline"
   New-Item -ItemType Directory -Force "$sdk\cmdline-tools" | Out-Null
   Move-Item "$sdk\tmp-cmdline\cmdline-tools" "$sdk\cmdline-tools\latest"
   Remove-Item "$sdk\tmp-cmdline"
   ```

3. Accetta le licenze. **Va fatto a mano**: `sdkmanager` mostra il testo di ogni licenza e chiede `y`:

   ```powershell
   & "$env:LOCALAPPDATA\Android\Sdk\cmdline-tools\latest\bin\sdkmanager.bat" --sdk_root="$env:LOCALAPPDATA\Android\Sdk" --licenses
   ```

4. Installa i pacchetti (circa 2–3 GB, l'NDK è la parte più grossa):

   ```powershell
   & "$env:LOCALAPPDATA\Android\Sdk\cmdline-tools\latest\bin\sdkmanager.bat" --sdk_root="$env:LOCALAPPDATA\Android\Sdk" "platform-tools" "platforms;android-36" "build-tools;36.0.0" "ndk;27.2.12479018"
   ```

5. Verifica:

   ```powershell
   & "$env:LOCALAPPDATA\Android\Sdk\cmdline-tools\latest\bin\sdkmanager.bat" --sdk_root="$env:LOCALAPPDATA\Android\Sdk" --list_installed
   ```

   Devono comparire i cinque pacchetti del punto 4 e `ndk\27.2.12479018` deve esistere.

6. Driver USB facoltativo: il pacchetto `extras;google;usb_driver` serve solo se `adb devices` non rileva il telefono. Se necessario, installalo con `sdkmanager "extras;google;usb_driver"`; poi da Gestione dispositivi → aggiorna driver → «Cerca il driver nel computer» indica `%LOCALAPPDATA%\Android\Sdk\extras\google\usb_driver` (serve un account amministratore). Su questo PC ADB rileva già il Galaxy, quindi il driver extra non serve.

`sdkmanager` non richiede che `ANDROID_HOME` o `ANDROID_SDK_ROOT` siano impostate: i preset CMake passano i percorsi esplicitamente.

### 1.6 Qt Creator: impostazioni Android

1. Avvia Qt Creator (`C:\Qt\Tools\QtCreator\bin\qtcreator.exe`).
2. **Modifica → Preferenze → Dispositivi → Android** (nelle versioni recenti la stessa pagina può trovarsi in **Preferenze → SDK → Android**):
   - **JDK location**: `C:\Users\<utente>\AppData\Local\Programs\jdk-21`;
   - **Android SDK location**: `C:\Users\<utente>\AppData\Local\Android\Sdk`;
   - nell'elenco degli NDK deve comparire `27.2.12479018`; se non è predefinito, selezionalo e premi «Make Default».
   Tutte le spunte di verifica devono diventare verdi. Se Qt Creator propone di scaricare altri pacchetti dell'SDK, non serve: ci sono già quelli del punto 1.5.
3. **Preferenze → Kit**: devono esistere, rilevati in automatico, i kit **Desktop Qt 6.12.0 MSVC2022 64bit** e **Android Qt 6.12.0 Clang arm64-v8a**.
4. Apri il progetto con **File → Apri file o progetto → `CMakeLists.txt`**. Qt Creator riconosce i preset di `CMakePresets.json` (`desktop`, `desktop-release`, `android`) e li propone come configurazioni.

### 1.7 Claude Code

Installa Claude Code (app desktop o CLI, vedi <https://claude.com/claude-code>) e accedi con lo stesso account del vecchio PC: così si ritrova la pagina del piano (Artifact) descritta nella [sezione 4](#4-riprendere-il-lavoro-con-claude-code). Apri come cartella di lavoro quella del repository clonato.

---

## 2. Percorsi assoluti da adattare

I percorsi assoluti del repository sono aggiornati per Visual Studio Community 2026 in `C:\Program Files\Microsoft Visual Studio\18\Community` e Qt in `C:\Qt`.

I percorsi che usano `%LOCALAPPDATA%` (JDK, SDK, NDK) si adattano da soli all'utente Windows e non vanno toccati, se si sono rispettate le cartelle della sezione 1.

### 2.1 `CMakePresets.json`

| Preset | Chiave | Valore attuale | Quando cambiarlo |
| --- | --- | --- | --- |
| `base` (ereditato da tutti) | `CMAKE_MAKE_PROGRAM` | `C:/Program Files/Microsoft Visual Studio/18/Community/Common7/IDE/CommonExtensions/Microsoft/CMake/Ninja/ninja.exe` | Visual Studio installato altrove |
| `desktop` | `CMAKE_MAKE_PROGRAM` | `C:/Qt/Tools/QtCreator/bin/jom/jom.exe` | Qt Creator installato altrove |
| `desktop` | `CMAKE_PREFIX_PATH` | `C:/Qt/6.12.0/msvc2022_64` | Qt non in `C:\Qt` |
| `android` | `toolchainFile` | `C:/Qt/6.12.0/android_arm64_v8a/lib/cmake/Qt6/qt.toolchain.cmake` | Qt non in `C:\Qt` |
| `android` | `QT_HOST_PATH` | `C:/Qt/6.12.0/msvc2022_64` | Qt non in `C:\Qt` |
| `android` | `JAVA_HOME`, `ANDROID_SDK_ROOT`, `ANDROID_NDK_ROOT` | `$env{LOCALAPPDATA}/…` | solo se JDK, SDK o NDK sono in altre cartelle |

Il percorso corrente di `CMAKE_MAKE_PROGRAM` corrisponde a Visual Studio Community 2026:

```json
"CMAKE_MAKE_PROGRAM": "C:/Program Files/Microsoft Visual Studio/18/Community/Common7/IDE/CommonExtensions/Microsoft/CMake/Ninja/ninja.exe",
```

In JSON i percorsi usano la barra `/`.

### 2.2 `strumenti/ambiente-msvc.ps1`

| Riga | Contenuto attuale | Quando cambiarla |
| --- | --- | --- |
| `$vs = …` | `'C:\Program Files\Microsoft Visual Studio\18\Community'` | Visual Studio installato altrove |
| `$qt = …` | `'C:\Qt\6.12.0\msvc2022_64'` | Qt non in `C:\Qt` |
| `Enter-VsDevShell … -vcvars_ver=14.52` | toolset MSVC 14.52 | se cambia la versione MSVC installata |
| `$env:PATH = "C:\Qt\Tools\CMake_64\bin;…"` | CMake di Qt | Qt non in `C:\Qt` |

Valore corrente:

```powershell
$vs = 'C:\Program Files\Microsoft Visual Studio\18\Community'
```

La riga che aggiunge `${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer` al PATH (per `vswhere.exe`) è uguale per tutte le edizioni.

### 2.3 Altri file

- `CMakeLists.txt` non contiene percorsi assoluti.
- `CLAUDE.md`, sezione «Ambiente di sviluppo»: aggiorna la tabella con versioni e percorsi del nuovo PC, così Claude Code lavora con i dati giusti.

---

## 3. Verifica che tutto funzioni

Tutti i comandi si danno da PowerShell nella cartella del repository.

### 3.1 Build desktop

1. Attiva l'ambiente MSVC x64 e Qt nella sessione PowerShell (va ripetuto in ogni nuovo terminale; deve stampare in verde «Ambiente MSVC x64 e Qt 6.12.0 attivo.»):

   ```powershell
   . .\strumenti\ambiente-msvc.ps1
   ```

   Se PowerShell blocca lo script per i criteri di esecuzione, consentilo solo per la sessione corrente:

   ```powershell
   Set-ExecutionPolicy -Scope Process -ExecutionPolicy Bypass
   ```

2. Controlla che si usino gli strumenti giusti: `cmake --version` deve dire **3.30.5** e `cl` deve rispondere con la versione **19.52**.

   ```powershell
   cmake --version
   ```

3. Configura e compila:

   ```powershell
   cmake --preset desktop
   ```

   ```powershell
   cmake --build --preset desktop
   ```

   La configurazione non deve mostrare l'avviso su `Qt6TaskTree` (se compare, manca il componente Qt TaskTree: vedi 1.3). La compilazione deve finire **senza errori né warning** (il progetto usa `/W4`).

4. Avvia l'app:

   ```powershell
   .\build\desktop\bilancio.exe
   ```

   Si apre la finestra con la navigazione laterale (Movimenti, Statistiche, Ricorrenti, Investimenti, Impostazioni) e la home (liquidità, riepilogo del mese, movimenti per giorno). Al primo avvio l'app crea il database in `%APPDATA%\Bilancio\bilancio.db` e applica le migrazioni.

### 3.2 Dati di esempio

Riempie il database di sviluppo con sei mesi di movimenti **inventati**, solo se non contiene ancora movimenti:

```powershell
Start-Process .\build\desktop\bilancio.exe -ArgumentList '--dati-esempio' -Wait -NoNewWindow
```

Poi riapri `bilancio.exe`: la home e la lista dei movimenti mostrano i dati di esempio. Oltre ai movimenti vengono creati un fondo nel conto investimenti (con i versamenti mensili del «Piano di accumulo» collegati e una valutazione a fine mese) e una polizza esterna, così la sezione Investimenti ha già qualcosa da mostrare. Lo stesso comando è disponibile anche dalla pagina Impostazioni dell'app.

Per provare senza toccare il database dell'app si può indicare un altro file con `--database`:

```powershell
Start-Process .\build\desktop\bilancio.exe -ArgumentList '--database',"$env:TEMP\prova.db",'--dati-esempio' -Wait -NoNewWindow
```

e poi aprire l'app su quel file con `.\build\desktop\bilancio.exe --database "$env:TEMP\prova.db"`. Nota: su Windows Qt non usa la variabile `APPDATA` per trovare la cartella dati, quindi per cambiare database serve questa opzione.

### 3.3 Prova dei calcoli

Esegue i calcoli su un database nuovo **in memoria** con dati inventati fissi (non tocca `bilancio.db`) e scrive un resoconto:

```powershell
Start-Process .\build\desktop\bilancio.exe -ArgumentList '--prova-calcoli' -RedirectStandardOutput prova.txt -Wait -NoNewWindow
```

Apri `prova.txt` (non va committato). Nella sezione «4. Riepilogo per mese del conto corrente» i valori attesi della riga **«liquidità a fine mese»** sono:

| Mese | Liquidità a fine mese |
| --- | --- |
| gennaio 2026 | **1.814,70 €** |
| febbraio 2026 | **3.409,71 €** |

Inoltre:

- la riga «Saldo al 2026-02-28 dal database» deve dire «coincide con il saldo progressivo»;
- nella sezione 5 tutti i movimenti non validi devono risultare «rifiutato»;
- sezioni 6–9 (rimborsi, riepilogo per categoria, riconciliazione, andamento): nessuna riga con «DIVERSO» o «ACCETTATA (errore!)»; a gennaio 2026 la somma delle categorie è 155,30 € = uscite effettive;
- sezione 10 (ricorrenti): la regola del giorno 31 genera 31 dicembre, 31 gennaio e 28 febbraio e la prossima scadenza è il 31 marzo; la seconda generazione dice «nessun doppione»;
- sezione 11 (investimenti): il fondo ha versato 1.200,00 €, valore 1.320,00 €, rendimento 120,00 € (10,00 %); la polizza rendimento −50,00 € (−0,96 %); il patrimonio non riporta «ERRORE!»; i saldi dal database e quelli calcolati dai movimenti «coincidono»;
- sezione 12 (registro benzina): due intervalli di 600 km a 10,00 € e 9,00 € ogni 100 km; 1.200 km percorsi, costo medio 9,50 € ogni 100 km, 600 km medi tra un pieno e l'altro; contachilometri 11.500 km, non da un rifornimento; rifiutati il rifornimento del 20 febbraio con 11.000 km e la lettura di 11.100 km;
- sezione 13 (salvadanai): prima 150,00 € accantonati, 450,00 € mancanti, 250 millesimi, 4 mesi, quota suggerita 112,50 €; dopo la quota di marzo 200,00 €, 400,00 €, 333 millesimi, 3 mesi, 133,34 €; rifiutate la quota futura e quella nel salvadanaio concluso; messi da parte 280,00 €, poi 80,00 € senza il concluso;
- in fondo non deve comparire «ERRORI INATTESI».

Controllo rapido: `Select-String -Path prova.txt -Pattern 'ERRORE|DIVERS|DOPPIONI|ACCETTAT'` non deve trovare nulla. La stessa prova si lancia anche dalla pagina Impostazioni dell'app («Esegui la prova»).

### 3.4 Build Android

Non serve l'ambiente MSVC: va bene un terminale PowerShell nuovo.

```powershell
cmake --preset android
```

```powershell
cmake --build --preset android-apk
```

Se `cmake` non è nel PATH di sistema, usa quello di Qt: `& C:\Qt\Tools\CMake_64\bin\cmake.exe --preset android` (idem per il build).

- Il **primo** build Android scarica Gradle 9.5.1 (e il plugin Android 9.2.1) in `%USERPROFILE%\.gradle`: serve la rete e richiede qualche minuto.
- Avviso atteso e innocuo in configurazione, se non si è installato Qt Quick 3D per Android: `Qt6Quick3DSpatialAudio … dependency Qt6Quick3D could not be found`.
- L'APK di debug si trova in `build\android\android-build\build\outputs\apk\debug\`.

### 3.5 Prova sul telefono da Qt Creator

1. Sul telefono attiva le **Opzioni sviluppatore** (Impostazioni → Info sul telefono → tocca sette volte «Numero build») e poi il **Debug USB**.
2. Collega il telefono via USB e autorizza il PC quando il telefono lo chiede. Verifica:

   ```powershell
   & "$env:LOCALAPPDATA\Android\Sdk\platform-tools\adb.exe" devices
   ```

   Il telefono deve comparire con lo stato `device` (non `unauthorized`).
3. In Qt Creator, con il progetto aperto, seleziona il kit **Android Qt 6.12.0 Clang arm64-v8a** (o il preset `android`) e come dispositivo il telefono.
4. Premi **Esegui** (triangolo verde). Qt Creator compila, installa l'APK e avvia l'app «Bilancio» sul telefono.
5. L'avvio dell'app è stato verificato sul nuovo PC. Prove funzionali ancora da fare sul telefono (M0, M1, M4–M8 sono state provate solo su desktop):
   - l'app parte e crea il database (M0, M1);
   - dalla pagina Impostazioni si caricano i dati di esempio;
   - home: liquidità e riepilogo; aggiunta con il tastierino, modifica, eliminazione con scorrimento e «Annulla»; tasto indietro di Android che chiude il modulo (M4);
   - importi con la virgola e con il punto (`12,50` e `12.50`);
   - «Cerca» nella barra in alto, filtro per categoria, riepilogo per categoria con la torta, riconciliazione con il tastierino (M5);
   - Statistiche: torta, barre, discesa nel gruppo, ultimi 6 mesi (M6);
   - Ricorrenti: regola con arretrati, chiusura e riapertura dell'app senza doppioni, avviso in home (M7);
   - Investimenti: patrimonio con interruttore, nuovo strumento, aggiornamento del valore (M8);
   - tema chiaro e scuro seguendo il sistema; layout con barra inferiore.

---

## 4. Riprendere il lavoro con Claude Code

La **memoria di Claude Code è locale al PC** (`%USERPROFILE%\.claude\projects\…\memory\`) e non viaggia con il repository. Sul nuovo PC Claude Code legge `CLAUDE.md` e la specifica, ma non sa nulla di quanto segue: va ridetto nel primo messaggio (vedi 4.6) e Claude Code lo può salvare di nuovo nella sua memoria.

### 4.1 Pagina del piano di avanzamento

- Il piano operativo è `documentazione/piano-implementazione.html`, apribile in Codex e modificabile direttamente nel repository.
- Va **aggiornato alla fine di ogni tappa o sotto-tappa**, insieme allo stato in questo file.
- Nel piano non vanno mai inseriti dati reali del foglio.

### 4.2 Ordine delle tappe

Deciso durante M1 e scritto nella sezione 14 della specifica: prima tutta la logica e l'interfaccia con **dati fittizi**, il foglio reale solo alla fine.

**M0 → M1 → M4 → M5 → M6 → M7 → M8** (fatte) **→ M3 → M2 → passaggio definitivo → M9**

Fino a M2 (importer del foglio) si usano solo dati inventati generati dall'app: né Claude Code né le prove devono usare o chiedere dati del foglio.

### 4.3 Stato al momento del passaggio

- **M0, M1, M4, M5, M6, M7 e M8 sono completate e in `main`**, provate a mano su desktop dall'utente. Cosa contengono:
  - M5: rimborsi collegati alle spese, ricerca e filtro per categoria (anche in tutti i mesi), riepilogo per categoria con torta, riconciliazione con il saldo della banca;
  - M6: sezione Statistiche (torta, barre per gruppo, discesa nelle categorie, ultimi 6 mesi);
  - M7: spese ricorrenti (regole, arretrati, idempotenza, scadenze da confermare, «Rendi ricorrente»);
  - M8: investimenti (strumenti, valutazioni, versato, rendimento, patrimonio con interruttore per gli esterni, strumento nei trasferimenti e nelle regole).
- **M3 è completata e confermata dall'utente**, inclusi backup, ripristino, export CSV, condivisione Android e prova sul Galaxy A52s 5G. Commit sul ramo `sviluppo/m3`: `bed98fa`.
- **M2 è completata** (ramo `sviluppo/m2`): il foglio è stato importato una sola volta, i saldi di fine mese coincidono e l'utente ha convalidato il database iniziale (`bilancio-iniziale.db`). Lo copia a mano tra i PC e lo carica sul Galaxy con «Ripristina da backup». Il programma di import è stato poi rimosso. Restano il passaggio definitivo e M9.
- La prova funzionale Android di M0/M1/M4–M8 resta da fare; M3 è stata verificata sul telefono.
- **Lavoro rimandato a M9 (rifiniture)**: icone nella barra di navigazione (ora solo testo); avvisi di stile di `qmllint` (`cmake --build --preset desktop --target bilancio_qmllint`): accessi non qualificati, dimensioni fissate dentro i layout, tipi dei modelli C++ non risolti; tasto «±» per un saldo bancario negativo nel tastierino; ricerca che non distingue le maiuscole accentate.
- Il database di sviluppo del vecchio PC non aveva strumenti: sul nuovo PC, con `--dati-esempio` su un database vuoto, si parte direttamente con fondo e polizza di esempio.

### 4.4 Indicazioni di lavoro emerse finora

- **Rimborsi:** il caso d'uso principale (spese pagate per più persone, quote restituite in un secondo momento) è descritto nelle sezioni 6 e 11 della specifica; il flusso «Aggiungi rimborso di questa spesa» deve restare rapido.
- **Piani di accumulo:** ogni piano è uno strumento con una regola ricorrente di tipo Investimento. In M2 le righe «Piano di accumulo 1…4» del foglio andranno attribuite agli strumenti tramite un file di mapping da compilare a mano (sezione 9 della specifica).
- **Grafici:** la torta è la vista principale dei riepiloghi; i colori delle categorie devono restare ben distinguibili.
- **Prove:** ogni tappa si prova a mano prima del merge in `main`, che si fa dopo l'«ok».

### 4.5 Regole di lavoro principali (da `CLAUDE.md`)

- Un ramo **`sviluppo/mN`** per tappa (per la prossima: `sviluppo/m2`), mai lavoro diretto su `main`.
- Una tappa o sotto-tappa per volta, senza anticipare le successive; **un commit per sotto-tappa**, in italiano al presente, con il progetto che compila senza errori e senza warning nuovi.
- **Merge in `main` solo dopo la prova a mano dell'utente.**
- Niente test automatici; a fine task il resoconto dice come provare a mano sull'app desktop.
- Schema del database o regole di calcolo: non si cambiano senza conferma e senza aggiornare `documentazione/specifica.md` nello stesso commit.
- Dominio in C++ puro senza header di Qt; importi in centesimi `int64_t`; saldi calcolati, mai memorizzati.
- Nessun dato reale o segreto nei commit.

### 4.6 Primo messaggio da dare a Claude Code sul nuovo PC

Da adattare (per esempio se l'edizione di Visual Studio è diversa):

```text
Riprendiamo lo sviluppo dell'app Bilancio su un nuovo PC. Leggi CLAUDE.md,
documentazione/specifica.md (soprattutto sezioni 3, 14 e 15) e
documentazione/setup-nuovo-pc.md.

1. Verifica l'ambiente come da sezione 3 di setup-nuovo-pc.md: versioni e percorsi
   di VS 2026 Community, Qt 6.12.0, CMake 3.30.5, JDK 21,
   SDK e NDK. Non installare nulla senza chiedermelo. Se i percorsi in
   CMakePresets.json o strumenti/ambiente-msvc.ps1 non corrispondono, proponimi la
   modifica e aggiorna la sezione «Ambiente di sviluppo» di CLAUDE.md.
2. Compila il preset desktop ed esegui --prova-calcoli e controlla i valori attesi
   della sezione 3.3 di setup-nuovo-pc.md. Poi compila l'APK con il preset android.

Contesto da ricordare (salvalo nella tua memoria, sul vecchio PC c'era):
- Piano operativo: documentazione/piano-implementazione.html, da aggiornare a fine
  di ogni tappa o sotto-tappa.
- Ordine delle tappe: M0, M1, M4, M5, M6, M7, M8 (fatte), poi M3, M2, passaggio
  definitivo, M9. Fino a M2 solo dati inventati, niente dati del foglio.
- M3 è stata completata e provata sul Galaxy; prossima tappa M2 sul ramo sviluppo/m2.
- Le prove funzionali Android di M0/M1/M4–M8 restano da fare.
- Le indicazioni di lavoro emerse finora e il lavoro
  rimandato a M9 sono nelle sezioni 4.3 e 4.4 di setup-nuovo-pc.md.
```

---

## 5. Note sui dati

- La cartella **`dati_foglio/`** (il foglio reale dell'utente) e i file **`*.db`** sono nel `.gitignore`: non sono nel repository e **non vanno copiati dentro il repository** né committati. Se servono sul nuovo PC (per M2, alla fine), si copiano a mano fuori dal controllo di versione, nella cartella `dati_foglio/` del clone, che Git ignora.
- Il database di sviluppo del vecchio PC (`%APPDATA%\Bilancio\bilancio.db`) contiene **solo dati di esempio inventati**: non serve trasferirlo. Sul nuovo PC lo crea l'app al primo avvio e si riempie con `--dati-esempio` (sezione 3.2).
- Restano fuori dal repository anche keystore (`*.jks`, `*.keystore`), le cartelle `build*/`, `CMakeLists.txt.user` e `CMakeUserPresets.json`.

---

## 6. Proposta: preset indipendenti dalla macchina (non implementata)

Oggi passare a un'edizione diversa di Visual Studio o a un'altra cartella di Qt richiede di modificare file versionati (sezione 2). Due modifiche possibili, da decidere con l'utente in una tappa a parte:

1. **`CMakeUserPresets.json` locale.** È già nel `.gitignore`. In `CMakePresets.json` resterebbero i preset con i valori comuni, e ogni PC avrebbe un `CMakeUserPresets.json` che li eredita e imposta solo i percorsi propri. Per esempio:

   ```json
   {
     "version": 6,
     "configurePresets": [
       {
         "name": "desktop-locale",
         "inherits": "desktop",
         "cacheVariables": {
           "CMAKE_MAKE_PROGRAM": "C:/Program Files/Microsoft Visual Studio/18/Community/Common7/IDE/CommonExtensions/Microsoft/CMake/Ninja/ninja.exe"
         }
       }
     ]
   }
   ```

   In alternativa, i preset versionati potrebbero leggere i percorsi da variabili d'ambiente (`$env{QT_DIR}`, `$env{VS_DIR}`) impostate una volta per utente.

2. **vswhere nello script.** `strumenti/ambiente-msvc.ps1` potrebbe trovare Visual Studio 2026 da solo invece di avere `$vs` fisso, per esempio con
   `vswhere -version "[18.0,19.0)" -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`.
   Siccome lo script mette già nel PATH le cartelle di VS e di Ninja, nel preset `base` basterebbe allora `"CMAKE_MAKE_PROGRAM": "ninja"`, togliendo il percorso di Ninja (per il preset `android`, che gira senza lo script, servirebbe comunque un Ninja nel PATH o in `CMakeUserPresets.json`).
