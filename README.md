# Bilancio

App personale per Android per tenere il bilancio di casa: entrate, uscite, trasferimenti e investimenti. Funziona **solo in locale**: i dati stanno in un database SQLite nella cartella privata dell'app, senza account, senza rete e senza telemetria. La build desktop per Windows serve per lo sviluppo e le prove.

Versione attuale: **0.5.0** (tappe M0–M11 concluse).

## Funzionalità

- **Movimenti**: entrate, uscite e trasferimenti verso gli investimenti, lista per mese raggruppata per giorno, ricerca (senza badare a maiuscole e accenti) e filtro per categoria, modifica ed eliminazione con «Annulla».
- **Liquidità disponibile**: in evidenza il saldo del conto corrente a fine mese, calcolato dai movimenti, con variazione del mese, entrate, uscite effettive e versato in investimenti.
- **Inserimento veloce**: tastierino che compone l'importo, descrizioni con autocompletamento che propongono categoria e importo abituali, categorie più usate in evidenza, «Salva e aggiungi un altro».
- **Rimborsi**: un'entrata può essere collegata alla spesa che rimborsa; le statistiche mostrano la spesa netta. I movimenti straordinari si possono escludere dalle statistiche.
- **Statistiche**: torta e barre delle uscite effettive per gruppo e categoria, confronto entrate/uscite degli ultimi 6 mesi, riepilogo mensile.
- **Registro benzina**: rifornimenti con km e litri, contachilometri aggiornabile, costo ogni 100 km e spesa mensile in carburante.
- **Spese ricorrenti**: regole giornaliere, settimanali, mensili o annuali, automatiche o da confermare, con recupero degli arretrati e senza doppioni.
- **Investimenti**: strumenti (fondi, certificati, polizze, previdenza) con versato, valutazioni datate, rendimento e patrimonio totale.
- **Salvadanai**: soldi del conto messi da parte per uno scopo, anche da più persone, con obiettivo, quota suggerita al mese e conclusione collegata all'acquisto. I soldi restano sul conto e i saldi non cambiano.
- **Riconciliazione** del saldo con quello della banca, con discrepanza sempre ricalcolata.
- **Categorie** su due livelli (gruppo › categoria), personalizzabili con colori e icone.
- **Backup e ripristino** del database, **export CSV**, promemoria di backup, azzeramento completo.
- Tema chiaro, scuro o come il dispositivo; layout adattivo (barra inferiore su telefono, barra laterale su schermi larghi).

La guida passo per passo è in [documentazione/guida-utente.md](documentazione/guida-utente.md).

## Stack

| Ambito | Scelta |
| --- | --- |
| Linguaggio | C++20 |
| Interfaccia | Qt 6.12 con Qt Quick (QML) e Qt Quick Controls (stile Material) |
| Build | CMake (≥ 3.25; si usa il 3.30.5 fornito con Qt) con `CMakePresets.json` |
| Database | SQLite tramite QtSql, migrazioni con `PRAGMA user_version` |
| Grafici | Componenti custom in QML, nessuna libreria esterna |
| Piattaforme | Android 9+ (API 28–36, `arm64-v8a`); Windows per lo sviluppo |

Nessuna dipendenza esterna oltre a Qt. Codice, commenti, interfaccia e documentazione sono in italiano.

## Struttura del repository

```
CMakeLists.txt            # target, moduli QML, versione dell'app e impostazioni Android
CMakePresets.json         # preset desktop, desktop-release e android
CLAUDE.md                 # regole di lavoro per lo sviluppo con Claude Code
.github/workflows/        # creazione dell'APK firmato su GitHub
android/                  # manifest, icona e classi Java (condivisione dei file, backup automatico)
Icons/                    # icona dell'app per Windows
documentazione/           # specifica e documenti di progetto
qml/                      # schermate, componenti e novita.json
src/
  dominio/                # C++ puro: Denaro, Data, entità, calcoli, ricorrenze, interfacce dei repository
  dati/                   # SQLite: archivio, repository, migrazioni, orologio di sistema
  servizi/                # casi d'uso (movimenti, saldi, ricorrenze, investimenti, backup…)
  viewmodel/              # QObject e modelli esposti a QML
  main.cpp                # composizione dell'app e opzioni a riga di comando
strumenti/
  ambiente-msvc.ps1       # attiva MSVC x64 e Qt nella sessione PowerShell
```

I dettagli sono in [documentazione/architettura.md](documentazione/architettura.md).

## Compilare e avviare

### Requisiti

- Windows con **Visual Studio 2026 o 2022** (strumenti C++) e **Qt 6.12.0** con i kit `msvc2022_64` e `android_arm64_v8a` (più il componente Qt TaskTree), Qt Creator, CMake 3.30.5 fornito con Qt.
- Per Android: **JDK 21**, Android SDK (Platform Tools, API 36, Build Tools 36.0.0), **NDK r27c** (27.2.12479018), un telefono con il debug USB attivo.

Lo script `strumenti/ambiente-msvc.ps1` trova da solo Visual Studio; i preset cercano Qt in `C:\Qt`. La procedura completa è in [documentazione/setup-nuovo-pc.md](documentazione/setup-nuovo-pc.md).

### Desktop (Windows)

```powershell
# attiva l'ambiente MSVC x64 + Qt nella sessione PowerShell
. .\strumenti\ambiente-msvc.ps1
cmake --preset desktop
cmake --build --preset desktop
.\build\desktop\bilancio.exe
```

In alternativa si apre `CMakeLists.txt` in Qt Creator con il kit desktop MSVC.

Il database dell'app su desktop è `%APPDATA%\Bilancio\bilancio.db`. Per provare l'app senza dati reali:

```powershell
Start-Process .\build\desktop\bilancio.exe -ArgumentList '--database','C:\percorso\prova.db','--dati-esempio' -Wait -NoNewWindow
```

Le altre opzioni a riga di comando sono descritte in [documentazione/sviluppo.md](documentazione/sviluppo.md).

### Android

```powershell
cmake --preset android
cmake --build --preset android-apk
# APK: build\android\android-build\build\outputs\apk\debug\
```

Per installare e avviare l'app sul telefono si usa Qt Creator con il kit Android Qt 6.12.0 `arm64-v8a` e il pulsante Esegui.

L'APK Release firmato può crearlo anche GitHub: parte solo quando si invia un tag di versione (per esempio `v0.5.0`), non a ogni commit. Vedi [Rilascio Android, sezione 11](documentazione/rilascio-android.md#11-in-alternativa-apk-creato-da-github).

## Stato del progetto

Lo sviluppo procede per tappe, descritte nella sezione 14 della specifica.

| Tappa | Contenuto | Stato |
| --- | --- | --- |
| M0 | Ambiente, preset CMake, finestra di prova | conclusa |
| M1 | Dominio, schema SQLite, migrazioni, repository, categorie iniziali | conclusa |
| M2 | Import una tantum del foglio di calcolo (programma poi rimosso) | conclusa |
| M3 | Backup, ripristino, export CSV | conclusa |
| M4 | Movimenti e home con liquidità | conclusa |
| M5 | Filtri, ricerca, riepilogo mensile, riconciliazione | conclusa |
| M6 | Statistiche e grafici | conclusa |
| M7 | Spese ricorrenti | conclusa |
| M8 | Investimenti, valutazioni, rendimenti, patrimonio | conclusa |
| M9 | Rifiniture, tema, categorie, registro benzina, promemoria di backup | conclusa (0.2.1) |
| M10 | Salvadanai | conclusa (0.3.0) |
| M11 | Backup automatico | conclusa (0.5.0) |

Idee per dopo la prima versione: sincronizzazione con il PC, import dell'estratto conto, budget per categoria, crediti e debiti, cifratura del database.

## Documentazione

- [Specifica](documentazione/specifica.md): fonte di verità su requisiti, modello dati e regole di calcolo.
- [Guida utente](documentazione/guida-utente.md): come si usa l'app, sezione per sezione.
- [Architettura](documentazione/architettura.md): livelli, cartelle, regole del dominio, come aggiungere una funzione.
- [Database](documentazione/database.md): schema attuale e migrazioni.
- [Sviluppo](documentazione/sviluppo.md): ambiente, preset, opzioni a riga di comando, qmllint, rilascio, regole del repository.
- [Preparare un nuovo PC](documentazione/setup-nuovo-pc.md): installazione passo per passo degli strumenti.
- [Rilascio Android](documentazione/rilascio-android.md): APK Release firmato, keystore nuovo o da un altro PC, installazione sul telefono.

## Dati e privacy

L'app non fa chiamate di rete. Nel repository non ci sono dati reali: la cartella `dati_foglio/`, i file `*.db` e i keystore sono esclusi da Git. Per le prove si usano dati inventati (`--dati-esempio`).
