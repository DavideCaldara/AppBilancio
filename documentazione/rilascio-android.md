# Rilascio Android: build Release e APK firmato

Come si costruisce l'APK **Release firmato** di Bilancio da installare sul telefono, sia la prima volta (con un keystore nuovo) sia su un altro PC (con il keystore già creato). Per installare gli strumenti su un PC nuovo vedi [setup-nuovo-pc.md](setup-nuovo-pc.md); per i passi di versione e novità vedi la [procedura di rilascio](sviluppo.md#procedura-di-rilascio).

## Indice

1. [Concetti in breve](#1-concetti-in-breve)
2. [Prima di iniziare](#2-prima-di-iniziare)
3. [Preparare la nuova versione](#3-preparare-la-nuova-versione)
4. [Configurare la build Release in Qt Creator](#4-configurare-la-build-release-in-qt-creator)
5. [Firma: keystore nuovo oppure esistente](#5-firma-keystore-nuovo-oppure-esistente)
6. [Costruire l'APK](#6-costruire-lapk)
7. [Controllare l'APK](#7-controllare-lapk)
8. [Installare sul telefono](#8-installare-sul-telefono)
9. [Primo passaggio da Debug a Release, o cambio di keystore](#9-primo-passaggio-da-debug-a-release-o-cambio-di-keystore)
10. [In alternativa: da riga di comando](#10-in-alternativa-da-riga-di-comando)
11. [In alternativa: APK creato da GitHub](#11-in-alternativa-apk-creato-da-github)
12. [Problemi incontrati](#12-problemi-incontrati)

## 1. Concetti in breve

| Cosa | Cos'è | Dove si imposta |
| --- | --- | --- |
| **Versione** (0.4.0…) | Etichetta per chi usa l'app; non cambia come si compila. Il **codice versione** (`QT_ANDROID_VERSION_CODE`, ricavato dalla versione) è un intero che Android usa per capire se un APK è più nuovo. | `CMakeLists.txt` |
| **Debug / Release** | Come si compila. Debug è più lenta, più pesante e ha il debug QML attivo; Release è ottimizzata ed è quella da usare ogni giorno. | Configurazione di build in Qt Creator |
| **APK** | Il file che si installa sul telefono. L'AAB serve solo per il Play Store e qui non si usa. | Qt Creator lo produce |
| **Firma** | Android installa solo app firmate e accetta un **aggiornamento** solo se ha **la stessa firma** di quella installata. | Il **keystore** |

Il **keystore** è un file che contiene la chiave di firma, identificata da un **alias**. Per firmare servono quattro dati, sempre insieme:

1. il file del keystore (`android_release.keystore`);
2. la password del keystore;
3. l'alias della chiave: `bilancio`;
4. la password della chiave (uguale a quella del keystore se alla creazione si è spuntato «Use Keystore password»).

> **Importante.** Tutte le versioni Release vanno firmate con **lo stesso keystore**, da qualunque PC. Con un keystore diverso il telefono rifiuta l'aggiornamento e bisogna disinstallare l'app, cioè perdere i dati se non c'è un backup (vedi la [sezione 9](#9-primo-passaggio-da-debug-a-release-o-cambio-di-keystore)). Se il keystore o la sua password vanno persi, non si può più aggiornare l'app installata.

**Dove tenerlo.** Mai nel repository: `.gitignore` esclude già `*.keystore` e `*.jks`. Il modo più semplice è allegare il file alla voce di KeePass che contiene le password e l'alias, così sta in un posto cifrato e con un backup. Sul PC tienilo in una cartella stabile (per esempio `Documenti\chiavi\`), non in Download.

## 2. Prima di iniziare

Sul PC servono Qt 6.12.0 con il kit `android_arm64_v8a`, JDK 21, Android SDK con NDK r27c e Qt Creator: vedi [setup-nuovo-pc.md](setup-nuovo-pc.md), sezioni 1.3–1.6. Il telefono **non** serve collegato: l'APK si può portare sul telefono anche senza cavo (sezione 8).

Controllo in Qt Creator:

1. **Preferences › SDKs › Android** (nelle versioni meno recenti: **Preferences › Devices › Android**):
   - **JDK location**: `C:\Users\<utente>\AppData\Local\Programs\jdk-21`. Se è vuoto, la creazione del keystore fallisce con «The program "keytool.exe" does not exist or is not executable».
   - **Android SDK location**: `C:\Users\<utente>\AppData\Local\Android\Sdk`.
   - Nell'elenco NDK: `27.2.12479018`.
   - Deve comparire **«Android settings are OK»**. Se Qt Creator propone di installare pacchetti SDK mancanti, accetta.
   - Gli errori rossi della sezione **Android OpenSSL Settings (Optional)** si ignorano: Bilancio non usa la rete né SSL. Non serve «Download OpenSSL».
2. Apri il progetto (`CMakeLists.txt`) e vai su **Projects**. Nell'elenco dei kit a sinistra, se **Qt 6.12.0 for Android arm64-v8a** è grigio con il «+» davanti, cliccalo per attivarlo nel progetto. Gli altri kit Android (armeabi-v7a, x86, x86_64) non servono.

## 3. Preparare la nuova versione

Se stai rilasciando una versione nuova, prima della build segui la [procedura di rilascio](sviluppo.md#procedura-di-rilascio):

1. aumenta `VERSION` in `project()` di `CMakeLists.txt`;
2. il codice versione di Android si ricava da solo (0.4.4 diventa `404`): deve essere **maggiore** di quello installato sul telefono, e lo è se la versione aumenta;
3. aggiungi in testa a `qml/novita.json` la voce della nuova versione;
4. commit su `main` (o su un ramo poi unito) e, sull'altro PC, `git pull` prima di costruire. Se l'APK lo crea GitHub, il secondo PC non serve: vedi la [sezione 11](#11-in-alternativa-apk-creato-da-github).

Per ricostruire una versione già rilasciata (per esempio su un nuovo PC) questi passi non servono.

## 4. Configurare la build Release in Qt Creator

In **Projects**, sotto il kit **Qt 6.12.0 for Android arm64-v8a**, apri **Build** (scheda **Build Settings**):

1. **Active build configuration**: scegli **Release**. Se non c'è, **Add › Release**: Qt Creator crea una cartella di build separata (`build\Qt_6_12_0_for_Android_arm64_v8a_Release`), la Debug resta com'è.
2. **QML debugging and profiling**: **Disable** (l'avviso giallo «Might make your application vulnerable» riguarda proprio questa opzione).
3. Scorri fino a **Build Steps › Build Android APK** e premi **Details**: qui c'è la sezione **Application Signature** della sezione 5.

In basso a sinistra, nel selettore sopra il pulsante ▶, controlla che siano scelti il kit Android e **Release**.

## 5. Firma: keystore nuovo oppure esistente

Segui **una sola** delle due strade.

### 5A. Keystore nuovo (solo la prima volta in assoluto)

> Da fare **una volta sola**. Se un keystore esiste già (su questo o su un altro PC), usa la [5B](#5b-keystore-esistente-creato-su-un-altro-pc): un keystore nuovo produrrebbe APK che il telefono non accetta come aggiornamento.

In **Build Android APK › Application Signature** premi **Create…** e compila:

| Campo | Valore |
| --- | --- |
| **Keystore › Password** e **Retype password** | una password robusta, da salvare subito in KeePass. Lascia **tolta** la spunta «Show password» (soprattutto se fai screenshot). |
| **Alias name** | `bilancio` |
| **Keysize** | `2048` (proposto) |
| **Validity (days)** | `10000` (circa 27 anni: se la chiave scade non si può più aggiornare l'app) |
| **Use Keystore password** | spuntato, così la password della chiave è la stessa del keystore |
| **First and last name** | il tuo nome |
| **Organizational unit, Organization, City, State** | si possono lasciare vuoti |
| **Two-letter country code** | `IT` (se vuoto compare «Invalid country code» e non si può salvare) |

Premi **Save** e scegli dove salvare il file: per esempio `C:\Users\<utente>\Documents\chiavi\android_release.keystore`, **fuori** dalla cartella del progetto.

Subito dopo:

1. allega il file alla voce di KeePass e annota lì password e alias `bilancio`;
2. spunta **Sign package**.

### 5B. Keystore esistente, creato su un altro PC

1. **Copia il file** `android_release.keystore` sul PC (da KeePass, da una chiavetta…) in una cartella stabile fuori dal progetto, per esempio `C:\Users\<utente>\Documents\chiavi\android_release.keystore`.
2. In **Build Android APK › Application Signature**:
   - **Keystore**: premi **Choose…** (non «Create…») e scegli il file;
   - inserisci la **password del keystore** quando la chiede;
   - **Certificate alias**: scegli `bilancio` dal menu (se il menu è vuoto, la password è sbagliata o il file non è quello giusto);
   - spunta **Sign package**.

Qt Creator ricorda il percorso del keystore nel file `CMakeLists.txt.user`, che è solo del PC e non va nel repository. Le **password non le salva**: le richiede a ogni nuova sessione di Qt Creator, alla prima build firmata.

Se sposti il file del keystore, ripeti **Choose…** con il nuovo percorso.

## 6. Costruire l'APK

**Build › Build Project "Bilancio"** (oppure l'icona del martello in basso a sinistra). Non serve nessun dispositivo collegato. La prima build Release richiede qualche minuto: Gradle scarica le sue dipendenze.

Nella scheda **Compile Output** la build è riuscita se, verso la fine, compaiono:

```text
BUILD SUCCESSFUL in …
Number of signers: 1
Android package built successfully in … ms.
  -- File: …/build/outputs/apk/release/android-build-bilancio-release-signed.apk
```

L'APK firmato è in:

```text
build\Qt_6_12_0_for_Android_arm64_v8a_Release\android-build-bilancio\build\outputs\apk\release\android-build-bilancio-release-signed.apk
```

Se nella cartella c'è solo un file `…-release-unsigned.apk`, **Sign package** non era spuntato: l'APK non firmato non si installa. Spunta e ricostruisci.

Avvisi del log che si possono ignorare:

- `Setting the namespace via the package attribute in the source AndroidManifest.xml is no longer supported` (raccomandazione di Gradle, senza effetti sull'app);
- `Verified using v1 scheme … false`, `v2 … false`, `v3 … true`: la firma v3 basta da Android 9, che è il minimo dell'app;
- un APK di circa 70 MB è normale: contiene le librerie di Qt.

## 7. Controllare l'APK

Facoltativo, ma utile prima di installarlo: da PowerShell, con gli strumenti dell'SDK (`build-tools\36.0.0`):

```powershell
$apk = "build\Qt_6_12_0_for_Android_arm64_v8a_Release\android-build-bilancio\build\outputs\apk\release\android-build-bilancio-release-signed.apk"
$bt = "$env:LOCALAPPDATA\Android\Sdk\build-tools\36.0.0"
& "$bt\aapt.exe" dump badging $apk | Select-String "^package:"
& "$bt\apksigner.bat" verify --print-certs $apk | Select-String "certificate DN"
```

Deve risultare:

- `package: name='it.personale.bilancio' versionCode='…' versionName='…'` con la versione e il codice appena impostati;
- `Signer #1 certificate DN: CN=<tuo nome>, … C=IT`, cioè la tua chiave e non quella di debug (`CN=Android Debug`).

## 8. Installare sul telefono

**Senza cavo** (il modo normale):

1. manda l'APK sul telefono: Telegram («Messaggi salvati»), OneDrive, email…;
2. sul telefono aprilo: Android chiede di consentire l'installazione da quell'app (origini sconosciute); consenti e installa;
3. se sul telefono c'è già una Release firmata con lo stesso keystore e con codice versione più basso, l'installazione **aggiorna** l'app e i dati restano.

**Con il cavo**, se il telefono è collegato con il debug USB attivo:

```powershell
& "$env:LOCALAPPDATA\Android\Sdk\platform-tools\adb.exe" install -r "build\Qt_6_12_0_for_Android_arm64_v8a_Release\android-build-bilancio\build\outputs\apk\release\android-build-bilancio-release-signed.apk"
```

(`-r` aggiorna l'app esistente conservando i dati.) In alternativa, con la configurazione Release scelta, il pulsante ▶ di Qt Creator compila, installa e avvia.

Alla prima apertura di una versione nuova l'app mostra la pagina **Novità**; le migrazioni del database si applicano da sole.

## 9. Primo passaggio da Debug a Release, o cambio di keystore

Android non installa un APK sopra un'app con **firma diversa**: succede la prima volta che si passa dalla versione di debug (installata da Qt Creator con la chiave di debug) alla Release, e se un giorno si dovesse usare un keystore nuovo. In quel caso bisogna disinstallare, e la disinstallazione **cancella il database** (sta nella cartella privata dell'app). Procedura:

1. nell'app installata: **Impostazioni › Backup**, e salva il file in una cartella del telefono (per esempio Download);
2. disinstalla Bilancio;
3. installa il nuovo APK (sezione 8);
4. apri Bilancio: **Impostazioni › Ripristino**, scegli il file di backup; l'app si chiude per applicarlo;
5. riaprila e controlla che i dati ci siano.

Dopo questo passaggio le versioni successive, firmate con lo stesso keystore, si installano sopra senza perdere nulla.

Debug e Release hanno lo stesso nome di pacchetto (`it.personale.bilancio`) e non possono convivere sullo stesso telefono: installare da Qt Creator la versione di debug sopra la Release richiede di nuovo di disinstallare. Per le prove in Debug conviene un emulatore, oppure accettare di ripetere backup e ripristino.

## 10. In alternativa: da riga di comando

Senza Qt Creator, con il preset `android` e le variabili d'ambiente di firma lette da `androiddeployqt` (documentazione Qt: `QT_ANDROID_SIGN_APK`). Attiva prima l'ambiente con `. .\strumenti\ambiente-msvc.ps1`, che mette CMake e Ninja nel PATH. Le password si chiedono a ogni sessione e restano solo nel terminale aperto:

```powershell
$env:QT_ANDROID_KEYSTORE_PATH = "C:\Users\<utente>\Documents\chiavi\android_release.keystore"
$env:QT_ANDROID_KEYSTORE_ALIAS = "bilancio"
$pw = Read-Host "Password del keystore" -AsSecureString
$env:QT_ANDROID_KEYSTORE_STORE_PASS = [Runtime.InteropServices.Marshal]::PtrToStringAuto([Runtime.InteropServices.Marshal]::SecureStringToBSTR($pw))
$env:QT_ANDROID_KEYSTORE_KEY_PASS = $env:QT_ANDROID_KEYSTORE_STORE_PASS
```

```powershell
cmake --preset android -B build\android-release -DCMAKE_BUILD_TYPE=Release -DQT_ANDROID_SIGN_APK=ON
```

```powershell
cmake --build build\android-release --target apk
```

L'APK firmato è in `build\android-release\android-build\build\outputs\apk\release\android-build-release-signed.apk` (nome e cartella diversi da quelli di Qt Creator). Il log finisce con `Number of signers: 1` e `Android package built successfully`; il controllo della sezione 7 vale anche qui, con questo percorso.

## 11. In alternativa: APK creato da GitHub

Il workflow `.github/workflows/apk.yml` compila, firma e pubblica l'APK sui server di GitHub: non serve un PC con Android installato.

### Quando parte

**Solo quando si invia un tag di versione**, cioè un nome che inizia con `v` e un numero. I commit, anche inviati su GitHub, non fanno partire nulla: così si decide quando creare un APK e non si consumano minuti di GitHub Actions a ogni modifica.

| Tag | Risultato nella scheda Releases |
| --- | --- |
| `v0.5.0` | la versione definitiva |
| `v0.5.0-prova1` | una versione di prova («pre-release») |

Il numero deve essere uguale a `VERSION` di `CMakeLists.txt`, altrimenti la compilazione si ferma subito con un errore.

### Configurazione, una volta sola

In GitHub apri **Settings › Secrets and variables › Actions › New repository secret** e crea:

| Nome | Valore |
| --- | --- |
| `KEYSTORE_BASE64` | il file del keystore convertito in testo (comando qui sotto) |
| `KEYSTORE_PASSWORD` | la password del keystore |
| `KEYSTORE_ALIAS` | l'alias della chiave (`bilancio`) |
| `KEY_PASSWORD` | solo se la chiave ha una password diversa da quella del keystore |

Questo comando copia negli appunti il testo da incollare in `KEYSTORE_BASE64`:

```powershell
[Convert]::ToBase64String([IO.File]::ReadAllBytes("$env:USERPROFILE\Documents\chiavi\android_release.keystore")) | Set-Clipboard
```

Dopo averlo incollato svuota gli appunti (e la voce nella cronologia, Win+V):

```powershell
Set-Clipboard -Value " "
```

- Il keystore deve essere **lo stesso dell'app installata** (sezione 1).
- Da GitHub i secret non si possono rileggere: conserva l'originale.
- Chi può modificare il repository può usare i secret: tienilo privato.

### A ogni versione

1. Prepara la versione come nella [sezione 3](#3-preparare-la-nuova-versione) e invia il commit su GitHub.
2. Dal commit da pubblicare crea il tag e invialo (esempio con la 0.5.0):

   ```powershell
   git tag v0.5.0
   ```

   ```powershell
   git push origin v0.5.0
   ```

3. Segui la compilazione nella scheda **Actions**, workflow «APK firmato».
4. Sul telefono fai un backup dall'app, poi apri la scheda **Releases** con il tuo account GitHub, scarica l'APK e aprilo.

### Se qualcosa non va

- **La compilazione è rossa:** apri il passaggio con la ✗ e leggi le ultime righe. Se l'errore è nel codice, correggilo con un nuovo commit e usa un tag nuovo, per esempio `v0.5.0-prova2`: un tag già inviato resta legato al vecchio commit. Se è sbagliato un secret, correggilo e premi **Re-run jobs**.
- **Non compare nessuna compilazione:** controlla che il tag inizi con `v` e un numero e che le Actions siano abilitate in Settings › Actions › General.
- **Il telefono segnala «App non installata» o un conflitto:** **non disinstallare**, perderesti i dati. Di solito il keystore non è quello dell'app installata: vedi la [sezione 9](#9-primo-passaggio-da-debug-a-release-o-cambio-di-keystore).

## 12. Problemi incontrati

| Sintomo | Causa e rimedio |
| --- | --- |
| Nei Build Steps non c'è «Build Android APK» | Il kit Android non è attivo nel progetto: in **Projects** clicca il kit **Qt 6.12.0 for Android arm64-v8a** (grigio con il «+») per attivarlo. |
| Creando il keystore: «The program "keytool.exe" does not exist or is not executable» | In **Preferences › SDKs › Android** il campo **JDK location** è vuoto: indica `…\AppData\Local\Programs\jdk-21`. Il keystore non viene creato, si può ripetere. |
| Creando il keystore: «Invalid country code» | Scrivi `IT` nell'ultimo campo. |
| In **Preferences › Devices** non c'è nessuna voce Android | Nelle versioni recenti di Qt Creator la pagina è **Preferences › SDKs › Android**. |
| Errori rossi in «Android OpenSSL Settings (Optional)» | Si ignorano: l'app non usa SSL. |
| L'APK si chiama `…-release-unsigned.apk` | **Sign package** non spuntato. |
| Sul telefono: «App non installata» o conflitto con il pacchetto esistente | Firma diversa da quella installata (Debug ↔ Release, o keystore diverso): sezione 9. Oppure codice versione non maggiore di quello installato: aumenta `QT_ANDROID_VERSION_CODE`. |
| Menu «Certificate alias» vuoto dopo **Choose…** | Password del keystore sbagliata o file sbagliato. |
