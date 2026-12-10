# Guida utente

Questa guida spiega come si usa **Bilancio** (versione 0.5.0). L'app tiene il bilancio personale: quanto entra, quanto esce, quanto metti da parte negli investimenti. Tutti i dati restano sul telefono: l'app non usa internet e non ha account.

Gli esempi di questa guida sono inventati.

## Indice

- [Come è fatta l'app](#come-è-fatta-lapp)
- [Movimenti](#movimenti)
- [Aggiungere o modificare un movimento](#aggiungere-o-modificare-un-movimento)
- [Rimborsi e movimenti straordinari](#rimborsi-e-movimenti-straordinari)
- [Statistiche e riepilogo](#statistiche-e-riepilogo)
- [Registro benzina](#registro-benzina)
- [Ricorrenti](#ricorrenti)
- [Investimenti](#investimenti)
- [Salvadanai](#salvadanai)
- [Impostazioni](#impostazioni)
- [Domande frequenti](#domande-frequenti)

## Come è fatta l'app

L'app ha cinque sezioni: **Movimenti**, **Statistiche**, **Ricorrenti**, **Investimenti** e **Impostazioni**.

- Sul telefono le sezioni sono nella barra in basso. Puoi anche **scorrere a destra o a sinistra** per passare alla sezione accanto. Il tasto indietro del telefono torna alla sezione precedente invece di chiudere l'app.
- Su uno schermo largo (dal PC, o una finestra più larga di circa 900 punti) le sezioni sono in una barra laterale.
- I conti sono due e vengono creati da soli: il **Conto corrente**, che è il conto principale, e il **Conto investimenti**.

Alcune parole che userai spesso:

| Parola | Significato |
| --- | --- |
| Uscita | Una spesa dal conto corrente. |
| Entrata | Denaro che arriva sul conto corrente (stipendio, rimborsi, regali ricevuti…). |
| Investimento | Un trasferimento tra il conto corrente e gli investimenti. **Non è una spesa**: i soldi cambiano posto, non spariscono. |
| Uscite effettive | Le spese del mese al netto dei rimborsi collegati, senza i movimenti esclusi dalle statistiche. |
| Liquidità disponibile | Il saldo del conto corrente a fine mese, calcolato dai movimenti. |

## Movimenti

È la schermata principale.

**In alto** c'è il mese, con le frecce per andare al mese precedente o successivo. Tocca il nome del mese per sceglierne un altro al volo; «Oggi» torna al mese corrente.

**Il riquadro del mese** mostra:

- la **liquidità disponibile a fine mese**, cioè quanti soldi hai sul conto corrente alla fine del mese scelto;
- la **variazione del mese** (entrate meno uscite effettive meno versamenti in investimenti);
- le **entrate**, le **uscite effettive** e il **versato in investimenti**;
- il collegamento «Riepilogo per categoria ›», che apre il riepilogo del mese (vedi [Statistiche e riepilogo](#statistiche-e-riepilogo)).

**Ricerca e filtro.** Sopra la lista puoi cercare per testo e filtrare per categoria. La ricerca non bada a maiuscole e accenti: «È», «è» ed «e» sono la stessa cosa. Con la ricerca attiva puoi scegliere di cercare «In tutti i mesi» invece che nel solo mese scelto. «Azzera filtri» toglie ricerca e filtro.

**La lista** è raggruppata per giorno, dal più recente. Ogni movimento mostra l'icona della categoria, la descrizione e l'importo con segno e colore diversi per uscite, entrate e investimenti. I movimenti esclusi dalle statistiche lo indicano sotto la descrizione.

**Avvisi in cima alla lista** (compaiono solo quando servono):

- le spese ricorrenti: quanti movimenti sono stati appena registrati in automatico, le scadenze da confermare ed eventuali regole che non è stato possibile applicare. «Vedi» apre la sezione Ricorrenti;
- il [promemoria di backup](#promemoria-di-backup), con il pulsante «Backup» e la possibilità di chiuderlo («Ricordamelo più tardi»).

Il pulsante **«+»** in basso aggiunge un movimento.

## Aggiungere o modificare un movimento

Tocca «+» per un movimento nuovo, oppure tocca un movimento della lista per aprirlo.

1. **Tipo**: scegli in alto tra Uscita, Entrata e Investimento.
2. **Importo**: si scrive per primo. Sul telefono il tastierino compone l'importo cifra per cifra; puoi usare la virgola o il punto per i decimali (`12,50` e `12.50` valgono uguale). Nella casella le migliaia sono separate dal punto mentre scrivi (`1.900,50`).
3. **Descrizione**: mentre scrivi, l'app propone le descrizioni che hai già usato. Se ne scegli una, l'app preseleziona la categoria e l'importo abituali.
4. **Categoria** (per uscite ed entrate): in cima ci sono le categorie **più usate**; sotto i **gruppi**. Tocca un gruppo per vedere solo le sue categorie.
5. **Data**: è già impostata a oggi; le frecce passano al giorno prima o dopo, oppure tocca la data per sceglierla dal calendario.
6. **Salva**, oppure **«Salva e aggiungi un altro»** per inserire subito un altro movimento.

**Investimento (trasferimento).** Scegli lo strumento coinvolto e la direzione:

- **Versamento**: dal conto corrente allo strumento (o al conto investimenti);
- **Prelievo**: dallo strumento verso il conto corrente.

Un versamento fa crescere il **versato** dello strumento, un prelievo lo riduce. I trasferimenti non contano mai come spesa.

**Altre opzioni** (tocca «Altre opzioni»): nota, esclusione dalle statistiche, collegamento ai rimborsi e «Rendi ricorrente», che crea una regola mensile a partire da questo movimento e la fa partire dal mese successivo.

**Carburante.** Se registri un'uscita nella categoria del carburante, il modulo chiede anche i **km sul contachilometri** e, se vuoi, i **litri**. Così il rifornimento compare nel [registro benzina](#registro-benzina) con la stessa data e lo stesso importo del movimento.

**Eliminare.** Apri il movimento e tocca «Elimina». Nella schermata Movimenti compare la barra «Annulla» per ripensarci.

## Rimborsi e movimenti straordinari

**Rimborsi.** Se paghi una spesa anche per altri e qualcuno ti restituisce la sua parte, puoi collegare l'entrata del rimborso alla spesa originale:

- dalla spesa: «Aggiungi rimborso di questa spesa»;
- dall'entrata (categoria Rimborsi): «Collega alla spesa rimborsata», poi scegli la spesa nella finestra di ricerca (mostra le spese degli ultimi sei mesi). «Togli il collegamento» lo annulla.

Registra il rimborso con la data in cui i soldi **arrivano sul conto corrente**, così il saldo resta uguale a quello della banca. Nelle statistiche il rimborso conta comunque nel mese della spesa e la riduce: per esempio una cena da 60 € con un rimborso collegato di 20 € conta come 40 € di spesa. Un rimborso collegato non conta tra le entrate, per non contarlo due volte.

Una spesa può avere più rimborsi. Se eliminata, i suoi rimborsi tornano entrate normali (e si ricollegano se annulli l'eliminazione).

**Escludi dalle statistiche.** Per un movimento straordinario che falserebbe i grafici (per esempio una spesa eccezionale poi rimborsata per intero) attiva «Escludi dalle statistiche». Il movimento resta nel saldo, perché i soldi si sono mossi davvero, ma non entra in entrate, uscite effettive e grafici.

## Statistiche e riepilogo

**Statistiche** mostra, per il mese scelto:

- la **torta** delle uscite effettive per gruppo, con la legenda a colori;
- le **barre per gruppo** con importo e percentuale. Tocca un gruppo per vedere le sue categorie; «‹ Tutti i gruppi» torna indietro;
- il confronto di **entrate e uscite effettive degli ultimi 6 mesi**;
- in fondo, il collegamento al **Registro benzina**.

**Riepilogo** (dal riquadro della home, «Riepilogo per categoria ›») mostra entrate, uscite effettive e variazione del mese, con il dettaglio per gruppo e categoria. Tocca una fetta o un gruppo per vedere le sue categorie.

I totali di statistiche e riepilogo coincidono con quelli della schermata Movimenti.

## Registro benzina

Si apre dal collegamento in fondo alle Statistiche. Mostra:

- un **riepilogo**: il **contachilometri** (i km attuali dell'auto, da aggiornare con **Aggiorna** anche senza fare benzina), costo ogni 100 km, km medi tra un pieno e l'altro, ultimo rifornimento;
- la **spesa in carburante per mese** negli ultimi 12 mesi;
- l'elenco dei **rifornimenti**, ognuno con i km percorsi dal precedente.

I calcoli sono «da pieno a pieno»: il carburante di un rifornimento ha coperto i km fatti dal rifornimento precedente. Per questo il costo medio non tiene conto dell'importo del primo rifornimento.

Il modo più comodo per riempire il registro è scrivere i km quando registri l'uscita del carburante (vedi sopra). Dal registro puoi anche aggiungere un rifornimento a mano («+ Aggiungi»), correggerlo o eliminarlo. I km devono crescere con la data. Un rifornimento aggiunto a mano non ha un movimento collegato e lo indica con «senza movimento».

## Ricorrenti

Le **regole ricorrenti** registrano da sole i movimenti periodici: affitto, telefono, abbonamenti, versamenti mensili in un fondo.

La sezione mostra:

- **Da confermare**: le scadenze delle regole che chiedono conferma. Per ognuna scegli «Registra» o «Salta»;
- **Regole**: ogni regola con la prossima scadenza; quelle sospese sono «in pausa», quelle finite «terminata».

**Creare una regola**: «+ Nuova regola», oppure apri un movimento e scegli «Rendi ricorrente». Nel modulo indichi:

- nome (es. «Telefono»), tipo (Uscita, Entrata, Investimento con versamento o prelievo), importo, categoria o strumento, descrizione;
- **quando si ripete**: ogni N giorni, settimane, mesi o anni. Per le mensili scegli il giorno del mese: **31 vuol dire ultimo giorno** nei mesi più corti (e il mese dopo torna al 31). Le settimanali si ripetono nel giorno della settimana della data di inizio; le annuali nello stesso giorno e mese;
- data di inizio e, se serve, di fine;
- **«Chiedi conferma prima di registrare»**: se attivo, la scadenza aspetta in «Da confermare»; altrimenti il movimento si registra da solo;
- «Regola attiva» per metterla in pausa senza eliminarla.

Prima di salvare, il modulo mostra le prossime scadenze e quanti movimenti arretrati verranno registrati se la data di inizio è nel passato.

**Come funziona la registrazione.** All'apertura dell'app e ogni volta che torna in primo piano, l'app registra tutte le scadenze arrivate fino a oggi, anche quelle arretrate se non la apri da giorni. Non crea mai doppioni. I movimenti generati sono movimenti normali: puoi modificarli uno per uno.

Modificare una regola vale per le scadenze future; i movimenti già registrati non cambiano. Eliminando una regola, le sue scadenze in attesa vengono saltate.

## Investimenti

La sezione mostra in alto il **patrimonio**:

- **liquidità** (saldo del conto corrente a oggi);
- **conto investimenti**: il valore degli strumenti che stanno nel conto investimenti;
- **strumenti esterni** (polizze e simili), conteggiati solo se attivi l'interruttore **«Includi strumenti esterni»**. La scelta resta salvata.

Sotto c'è l'elenco degli **strumenti**, ognuno con valore, versato, rendimento e rendimento %. Se uno strumento non ha ancora una valutazione, valore e rendimento non vengono mostrati.

**Nuovo strumento** («+ Nuovo strumento»):

- nome, tipo (Fondo, Certificato, Polizza, Previdenza, Altro), identificativo facoltativo (ISIN o numero di polizza);
- dove sta: **nel conto investimenti** oppure **esterno** (polizze, fondi pensione fuori dal conto);
- data di apertura e **versato prima dell'app** (quanto avevi già messo prima di usare l'app);
- valore attuale, di partenza uguale al versato.

**Aprendo uno strumento** puoi:

- **aggiornare il valore** con una valutazione datata (una nuova valutazione nella stessa data sostituisce la precedente) e vedere lo storico delle valutazioni; toccando una valutazione la elimini, dopo una conferma;
- modificare i dati, segnarlo come **chiuso** (non conta più nel patrimonio) oppure **escluderlo dal patrimonio** (resta visibile e puoi registrare versamenti e valutazioni, ma non entra in nessun totale).

Come si calcola:

- **versato** = versato prima dell'app + versamenti − prelievi registrati come Investimento verso quello strumento;
- **rendimento** = ultimo valore − versato; **rendimento %** = rendimento ÷ versato.

Se registri un versamento verso il conto investimenti **senza scegliere uno strumento**, non entra nel versato di nessuno strumento: la sezione lo segnala.

## Salvadanai

Un salvadanaio ricorda che una parte dei soldi del conto è **messa da parte per uno scopo**: un regalo, una vacanza, un acquisto da fare insieme ad altri. **I soldi non si spostano**: saldi, liquidità e statistiche restano uguali. Il salvadanaio dice solo «questi soldi sono impegnati».

Li trovi nella sezione **Investimenti**, sotto il patrimonio: in cima il totale messo da parte, poi una riga per salvadanaio con quanto hai messo da parte, l'obiettivo, una barra e quanto manca. L'interruttore **«Mostra i conclusi»** fa vedere anche quelli chiusi.

**Nuovo salvadanaio** («+ Nuovo salvadanaio»): un nome e, se vuoi, un **obiettivo** (la somma da raggiungere) e un **mese** entro cui arrivarci. Icona (di partenza il porcellino) e colore si scelgono come per le categorie.

**Quote.** Quando metti da parte dei soldi tocca **«+ Aggiungi quota»**: importo, data e **chi l'ha messa**. Il nome è libero; sotto il campo trovi «Io» e i nomi già usati, e se lo lasci vuoto vale «Io». **Tieni premuto un nome** per toglierlo dai suggerimenti: le quote già salvate non cambiano e, se lo riscrivi, torna. Tocca una quota per correggerla o eliminarla.

Se un'altra persona ti passa la sua quota (per esempio via PayPal e poi sul conto), registra l'arrivo sul conto come **entrata** normale e aggiungi la quota nel salvadanaio: sono due cose separate.

**Quanto mettere ogni mese.** Con obiettivo e mese, la pagina mostra quanto manca e la quota da mettere ogni mese per arrivarci. Il mese in corso conta finché non ha ancora una quota; se la data è passata, te lo dice.

**Concludi.** Quando compri quello per cui risparmiavi, registra l'acquisto come uscita, poi nel salvadanaio tocca **«Concludi»** e scegli quell'uscita (oppure concludi senza collegarla). Il salvadanaio passa tra i conclusi e i suoi soldi non risultano più messi da parte. **«Riapri»** lo riporta tra gli aperti.

## Impostazioni

### Aspetto (tema)

Scegli **Come il dispositivo**, **Chiaro** o **Scuro**. La scelta resta salvata.

### Categorie

«Gestisci le categorie» apre la pagina delle categorie, divisa tra **Uscite** ed **Entrate**. Le categorie sono su due livelli: **gruppo › categoria** (per esempio Cibo › Spesa).

Puoi:

- aggiungere un gruppo («+ Nuovo gruppo») o una categoria in un gruppo («+ Aggiungi categoria»);
- rinominare, spostare su o giù, archiviare, ripristinare ed eliminare;
- scegliere il **colore di un gruppo** tra quelli proposti o personalizzato (tinta e luminosità, oppure codice `#rrggbb`). Le categorie usano il colore del loro gruppo;
- scegliere l'**icona di una categoria** tra quelle disegnate nell'app. Senza icona si vede l'iniziale del nome.

Regole da sapere:

- una categoria **usata** da un movimento (anche eliminato) o da una regola ricorrente **non si può eliminare**: si archivia. Le archiviate non compaiono più nelle scelte, ma i movimenti restano. «Mostra le archiviate» le fa vedere per ripristinarle;
- un gruppo si elimina, con le sue categorie, solo se nessuna è usata;
- i nomi sono obbligatori, al massimo 40 caratteri, e non possono ripetersi nello stesso livello (maiuscole e accenti non contano: «Città» e «citta» sono lo stesso nome).

### Riconciliazione con la banca

Serve a controllare che il saldo dell'app sia uguale a quello della banca.

1. Tocca «Riconcilia con la banca».
2. Apri l'app della banca e scrivi il **saldo del conto corrente** e la **data** a cui si riferisce (non può essere futura). Se il saldo è negativo, usa il tasto «±» accanto all'importo. Puoi aggiungere una nota.
3. L'app mostra il **saldo calcolato** a fine giornata di quella data e la **discrepanza** (app − banca). Se è zero, i conti tornano.
4. «Registra la riconciliazione» la salva nello storico.

Nello storico la discrepanza si **ricalcola sempre** con i movimenti attuali: se correggi un movimento sbagliato, vedi subito se la differenza si chiude. Per eliminare una riconciliazione toccala: l'app chiede conferma.

### Backup e ripristino

Il backup è una copia completa del database. È l'unica copia dei tuoi dati: falla spesso.

- **Crea backup**: sul telefono «Crea e condividi backup» apre il menu di condivisione di Android (per esempio per salvarlo su un servizio di archiviazione o mandarlo a te stesso); sul PC scegli dove salvare il file `.db`.
- **Ripristina da backup**: scegli un file di backup. L'app lo controlla e, se è valido, chiede conferma. Poi va **chiusa** («Chiudi l'app e applica il ripristino»): alla riapertura i dati attuali vengono sostituiti da quelli del backup.

Così si portano anche i dati da un dispositivo a un altro: si crea il backup sul primo e lo si ripristina sul secondo.

Il backup contiene i dati, **non le preferenze**: tema, interruttore «includi strumenti esterni», nomi tolti dai suggerimenti dei salvadanai e data dell'ultimo backup restano sul dispositivo e su un altro vanno impostati di nuovo.

### Backup automatico

Solo sul telefono. In Impostazioni › Backup database tocca «Scegli la cartella» e indica una cartella (per esempio una nuova dentro Documenti; Android non permette di scegliere direttamente la cartella Download). L'app fa subito una prima copia e poi ne fa una **ogni 7 giorni**, quando la apri. Restano le **ultime 5**: gli altri file della cartella non vengono toccati.

- «Fai una copia adesso» non aspetta i 7 giorni; se ne fai più d'una nello stesso giorno resta l'ultima.
- «Cambia cartella» e «Disattiva» non cancellano le copie già fatte.
- Se una copia non riesce (per esempio perché hai spostato la cartella), in cima ai movimenti compare un avviso.
- Per ripristinare una copia usa «Ripristina da backup» e scegli il file.

Le copie non sono cifrate e stanno sul telefono: se lo perdi o si rompe le perdi anche loro. Per questo il promemoria qui sotto resta attivo.

### Promemoria di backup

Nella sezione del backup trovi quando hai fatto l'**ultimo backup**. Se ha più di **30 giorni** (oppure non ne hai mai fatto uno da 30 giorni), in cima ai movimenti compare un avviso con il pulsante «Backup», che porta direttamente a questa sezione. Se chiudi l'avviso ricompare dopo **7 giorni**. Non ci sono notifiche di sistema: l'avviso si vede solo aprendo l'app.

### Esporta movimenti (CSV)

Esporta tutti i movimenti attivi in un file CSV (UTF-8), leggibile da un foglio di calcolo. Sul telefono «Condividi CSV» apre il menu di condivisione; sul PC «Esporta CSV» chiede dove salvarlo.

Il file ha queste colonne: `data`, `tipo`, `conto_origine`, `conto_destinazione`, `gruppo_categoria`, `categoria`, `strumento`, `descrizione`, `importo_eur`, `nota`, `spesa_rimborsata`, `esclusa_dalle_statistiche`.

### Database, dati di esempio e prova dei calcoli

- **Database** mostra dove si trova il file, la versione dello schema, i conti e il numero di categorie.
- **Dati di esempio** riempie l'app con sei mesi di movimenti inventati, per provarla. Funziona solo finché non c'è nessun movimento.
- **Prova dei calcoli** controlla saldi e riepiloghi su un database temporaneo con dati inventati e mostra il resoconto. I tuoi dati non vengono toccati.

### Novità e versioni

Dopo un aggiornamento, alla prima apertura compare la pagina **Novità** con le cose nuove della versione. Puoi rivederla quando vuoi con «Vedi le novità», insieme alla cronologia delle versioni precedenti. Qui vedi anche la versione installata.

### Azzera tutto

«Cancella tutti i dati» elimina movimenti, categorie, regole ricorrenti, strumenti e valutazioni, riconciliazioni, rifornimenti, salvadanai con le loro quote e preferenze. Chiede **due conferme** (la prima suggerisce di fare prima un backup). Poi l'app si chiude e alla riapertura riparte come appena installata, con i conti e le categorie iniziali.

I dati cancellati non si possono recuperare, se non da un backup.

## Domande frequenti

**Perché un versamento nel fondo non compare tra le spese?**
Perché è un trasferimento: i soldi passano dal conto corrente all'investimento, non vengono spesi. Riduce la liquidità e compare in «Versato in investimenti».

**Il saldo dell'app non coincide con la banca. Cosa faccio?**
Usa la [riconciliazione](#riconciliazione-con-la-banca) a una data precisa, poi cerca nella lista dei movimenti quello mancante o sbagliato. Dopo la correzione la discrepanza nello storico si aggiorna da sola.

**Ho aperto l'app dopo una settimana: le spese ricorrenti sono state registrate?**
Sì. All'apertura l'app registra tutte le scadenze arretrate, una sola volta.

**Cosa succede se cambio telefono?**
Crea un backup sul vecchio telefono e ripristinalo sul nuovo da Impostazioni › Backup database › Ripristina da backup.
