<h1 align="center">musePOD</h1>
<p align="center"><strong>Il tuo Muse su un quadrante da 466 × 466 pixel</strong></p>
<p align="center"><strong>Italiano</strong> · <a href="README.en.md">English</a></p>

![Il simulatore musePOD con quadrante circolare, avatar e controlli di prova](docs/images/overview.png)

Prova il **M5Stack TriviaPOD** nel browser, parla con Muse e rileggi gli ultimi messaggi scorrendo sul quadrante. Puoi cominciare con risposte simulate, senza scheda, account o microfono. Se hai un TriviaPOD fisico puoi anche compilare il firmware Wi-Fi e usarlo senza PC.

[Primo avvio](#primo-avvio) · [Cronologia](#cronologia-sul-quadrante) · [Abbinamento](#collega-il-tuo-muse) · [Firmware](#triviapod-fisico) · [App Lua](docs/app-lua.md) · [Sviluppo](#sviluppo)

## Una conversazione sul quadrante

| A riposo | In ascolto | La risposta |
|:---:|:---:|:---:|
| ![Avatar a riposo](docs/images/home.png) | ![Avatar durante la pressione del tasto blu](docs/images/listen.png) | ![Avatar ridotto sopra il testo della risposta](docs/images/reply.png) |

In **Simulazione**, tieni premuto il pulsante blu o la barra spaziatrice. Rilascia per vedere la risposta di esempio. Puoi modificare la frase, cambiare la batteria simulata e provare cosa succede senza rete. Premi **A** per l’audio e **P** per lo standby.

Le icone sul bordo indicano i tasti fisici. Il tasto giallo attiva o disattiva l’audio. Quando rispondono Muse o i modelli OpenRouter, l’avatar si riduce e il testo segue il profilo del quadrante. Le risposte lunghe passano automaticamente alla pagina successiva.

Per leggere con calma, tieni il dito fermo sullo schermo mentre è visibile una risposta. La pagina resta sul display finché tieni premuto. Quando sollevi il dito, il timer riparte dal tempo rimasto. Nel simulatore tieni premuto il pulsante del mouse sul quadrante.

In **Display → Text size** scegli la dimensione delle risposte, anche con l’audio attivo. Con **Small**, la dimensione predefinita, entrano 9 righe per pagina. Con **Extra small** ne entrano 10, con **Medium** 7, con **Large** 5 e con **Extra large** 4.

## Giochi offline

Sul POD fisico con firmware autonomo scorri **verso sinistra** dal quadrante. Apri **Store** per installare via Wi-Fi i giochi e gli strumenti del [catalogo condiviso](https://store-pod.pubblica.app/). In **Le mie app** puoi aprirli offline o rimuoverli. Scorri ancora a sinistra per le impostazioni. Consulta la [guida alle app Lua](docs/app-lua.md) per aggiornamenti e script personali.

### Store nel simulatore

Apri [Store e Le mie app](http://localhost:8765/#apps) oppure scorri verso sinistra dal quadrante. Il simulatore usa lo stesso catalogo illustrato e lo stesso interprete Lua del firmware. Le app installate sul PC rimangono in `~/.local/state/musepod/simulator/.podstore` in Debian. La memoria simulata è separata dal POD fisico. La console USB è su [localhost:8766/diretto](http://localhost:8766/diretto).

### Arcade classico

Per provare i giochi integrati descritti qui sotto [apri Arcade classico](http://127.0.0.1:8765/#arcade). I comandi e la grafica delle versioni Lua possono differire.

Usa le frecce laterali per sfogliare i **22 giochi**. I quattro indicatori sotto il titolo mostrano la pagina attiva. **Menu** riapre la pagina da cui hai scelto il gioco.

| Avventure | Classici | Azione | Rompicapo |
|---|---|---|---|
| ![Sei avventure illustrate](docs/images/arcade.png) | ![Giochi classici](docs/images/arcade-classics.png) | ![Giochi di azione](docs/images/arcade-action.png) | ![Rompicapo circolari](docs/images/arcade-puzzles.png) |

### Avventure

Ogni avventura parte con tre cuori. Quando vinci, compare una stella dorata sulla copertina del gioco. Le stelle restano in memoria fino al riavvio del POD o della sessione del simulatore. A fine partita tocca lo scenario per riprovare.

| Bosco | Laguna | Cosmo |
|---|---|---|
| ![Volpe fra i pini al tramonto](docs/images/arcade-bosco.png) | ![Pesce nella barriera corallina](docs/images/arcade-laguna.png) | ![Navetta tra i pianeti](docs/images/arcade-cosmo.png) |
| **Lucciole** | **Slalom** | **Totem** |
| ![Rana sullo stagno al chiaro di luna](docs/images/arcade-lucciole.png) | ![Pinguino sulla neve](docs/images/arcade-slalom.png) | ![Torre ai piedi del vulcano](docs/images/arcade-totem.png) |

| Gioco | Come si gioca |
|---|---|
| Bosco | Tocca per far saltare la volpe. Supera 10 ceppi mentre la corsa accelera. |
| Laguna | Ogni tocco dà una spinta verso l’alto. Dosale per attraversare 7 varchi nella barriera corallina. |
| Cosmo | Tocca le meteore per sparare dalla navetta. Intercettane 12 prima che ti colpiscano. |
| Lucciole | Tocca 12 lucciole dorate prima che si esaurisca la barra di ogni turno. Evita quelle viola. |
| Slalom | Tocca a sinistra, al centro o a destra per spostare il pinguino nella corsia della stella. Supera 10 passaggi. |
| Totem | Tocca per posare il blocco che scorre. Le parti sporgenti cadono. Allinea 10 blocchi per completare la torre. |

### Azione

| Gioco | Come si gioca |
|---|---|
| Orbita | Tocca il disco quando la cometa bianca è nel settore verde. Ogni centro inverte il senso di rotazione. Servono 8 centri. |
| Scudo | Tocca o trascina sul bordo per orientare lo scudo intorno al pianeta. Intercetta 10 meteore. |
| Rimbalzo | Tocca il bordo per lanciare la palla lungo la traiettoria tratteggiata. Sposta la racchetta lungo la circonferenza per 10 parate. Dopo un errore, tocca di nuovo per servire. |
| Corsie | Tocca per partire. Ogni tocco successivo cambia orbita. Raccogli 12 stelle evitando le croci. |
| Spilli | Tocca per piantare uno spillo dal basso nella ruota che gira. Inseriscine 8 senza urtare quelli già presenti. |

### Rompicapo

| Gioco | Come si gioca |
|---|---|
| Anelli | Porta tutte le aperture a ore 12. Ogni tocco ruota di un passo anche l’anello subito più interno. Parti dall’esterno. |
| Nodi | Tocca due stelle per scambiarle. Fai correre tutti i fili lungo il perimetro, senza incroci. |
| Memoria | Studia le posizioni dei numeri. Appena tocchi 1, gli altri si nascondono. Prosegui in ordine fino a 8. |
| Solitario | Tocca una biglia e poi la stella oltre una biglia vicina per saltarla e rimuoverla. Lasciane una sola. Il pulsante centrale annulla l’ultima mossa. |
| Sonar | Cerca la stella nascosta in 8 tentativi. Ogni tocco disegna una circonferenza che passa per la stella. Prova gli incroci delle ultime due tracce. |

### Classici

| Tris | Eco | Labirinto |
|---|---|---|
| ![Tris contro il POD](docs/images/arcade-tris.png) | ![Eco con quattro spicchi colorati](docs/images/arcade-eco.png) | ![Labirinto con stella gialla](docs/images/arcade-maze.png) |
| **Coppie** | **Luci** | **Riflessi** |
| ![Carte illustrate](docs/images/arcade-pairs.png) | ![Lampadine da spegnere](docs/images/arcade-lights.png) | ![Bersaglio con fulmine](docs/images/arcade-reflex.png) |

| Gioco | Come si gioca |
|---|---|
| Tris | Tu giochi con X, il POD con O. Allinea tre simboli prima del POD. |
| Eco | Tocca gli spicchi nell’ordine in cui si illuminano. Stella, cuore, luna e fulmine aiutano a riconoscerli. Al centro vedi il livello, fino a 24. |
| Labirinto | Porta la pallina alla stella gialla. Inclina il POD oppure tocca il labirinto nella direzione desiderata rispetto alla pallina. Nel simulatore trascina il disco blu o usa le frecce della tastiera. Al rilascio il pad torna al centro. |
| Coppie | Scopri due carte alla volta e trova le sei coppie di icone. |
| Luci | Spegni tutte le lampadine. Ogni tocco cambia anche le vicine in orizzontale e verticale. |
| Riflessi | Aspetta il segnale verde **Ora!** e tocca il centro. Il POD misura i millisecondi. |

**Reset** ricomincia la partita. **Menu** torna alla selezione. In **Strumenti** trovi timer a passi di 10 secondi, cronometro, volume e scelta del canale vocale. Timer e cronometro funzionano a pagina aperta. Lo standby chiude il gioco o lo strumento. Per il collaudo apri **Diagnostica** o consulta il [resoconto delle verifiche](docs/debug-e-roadmap.md).

## Ghiera touch

Appoggia il dito vicino al bordo del display e segui la circonferenza. Nel simulatore tieni premuto il tasto sinistro del mouse durante il movimento. L’arco turchese segue il gesto. Per cambiare schermata, scorri in orizzontale passando dal centro.

| Avatar | Cronologia | Impostazioni |
|:---:|:---:|:---:|
| ![Il volume sale all’85%](docs/images/dial-volume.png) | ![Lettura del messaggio precedente](docs/images/dial-history.png) | ![Voce evidenziata dalla ghiera](docs/images/dial-settings.png) |
| Orario per alzare, antiorario per abbassare | Orario per i messaggi più recenti, antiorario per quelli precedenti | Orario per scendere, antiorario per risalire |

Un quarto di giro cambia il volume di 25 punti. A zero l’audio si disattiva. Nelle liste, ogni 30° corrispondono a una voce. Tocca l’opzione evidenziata per aprirla. La rotazione da sola non modifica le impostazioni.

## Cronologia sul quadrante

Dall’avatar, trascina il dito o il mouse **da sinistra verso destra**. La prima pagina mostra il messaggio più recente. Tocca **Prima** per andare indietro, **Dopo** per andare avanti e la freccia circolare per aggiornare. Scorri verticalmente per leggere un testo lungo.

| Una volta a destra | Due volte a destra | Due volte a sinistra | Scenario senza rete |
|:---:|:---:|:---:|:---:|
| ![Cronologia con messaggio di esempio](docs/images/history.png) | ![Stato del dispositivo simulato](docs/images/status.png) | ![Impostazioni del display e del suono](docs/images/settings.png) | ![Avviso Wi-Fi non disponibile](docs/images/offline.png) |
| Chat | Status | Settings | Senza rete |

In **Il mio Muse** scegli **POD** per la conversazione del simulatore o **Principale** per quella dell’app. Il quadrante mostra fino a 20 messaggi. Per cercare nel testo o caricare messaggi precedenti, apri **Cronologia** nel pannello laterale. Le schermate di questa guida usano solo dati dimostrativi.

## Primo avvio

Il percorso provato usa **Windows, Python 3.13, Git, WSL 2 con Debian 13 e Chrome o Edge**. Il primo avvio richiede Internet per scaricare le dipendenze. L’interfaccia web è in italiano.

**1.** In PowerShell, clona il progetto insieme al Muse Gadget SDK ed entra in Debian.

```powershell
git clone --recurse-submodules https://github.com/yellowelise/musePOD.git
cd musePOD
wsl -d Debian
```

**2.** Nella shell Debian, dalla cartella del progetto, prepara le dipendenze e compila il simulatore.

```bash
sudo apt update
sudo apt install -y git build-essential cmake ninja-build python3 python3-venv python3-dbus python3-gi python3-pil libssl-dev curl
python3 -m venv ~/musepod/chat
~/musepod/chat/bin/python -m pip install -r scripts/linux-requirements.txt
bash scripts/simulator.sh
exit
```

**3.** In Windows, fai doppio clic su **Avvia musePOD.cmd**. Lascia aperta la finestra del server e scegli [Simulazione](http://127.0.0.1:8765/#demo). Per gli avvii successivi basta il file `.cmd`.

> Se la cartella `sdk` è vuota, esegui `git submodule update --init --recursive` da PowerShell. La compilazione lavora su una copia separata in `~/musepod/sdk` dentro Debian.

## Collega il tuo Muse

Per abbinare il PC, prepara il supporto Bluetooth di Windows dalla radice del progetto in PowerShell.

```powershell
python -m venv .tools\ble
.\.tools\ble\Scripts\python.exe -m pip install -r scripts\windows-requirements.txt
```

1. Attiva il Bluetooth su PC e telefono. Nell’app Muse abilita i dispositivi della community dalle impostazioni per sviluppatori.
2. Apri [Il mio Muse](http://127.0.0.1:8765/#muse), inserisci il [token SDK personale](https://gadgets.muse.ai/settings/sdk-tokens) nel campo locale e premi **Avvia abbinamento**.
3. Quando compare **BLE WINDOWS**, apri **Devices → Add Device** nell’app entro tre minuti. Windows può mostrare il nome del PC al posto di MuseGadget.
4. Attendi **Muse connesso**. Scrivi un messaggio oppure tieni premuto il tasto blu per registrare una nota vocale. Al rilascio, o dopo 30 secondi, l’audio viene inviato a Muse.

In **Aspetto e animazioni** scegli il tema e regola l’avatar dal 50% al 100%. Il valore iniziale è 75%. **Sincronizza** aggiorna nome, colore, ritratto e animazioni disponibili. Finché Muse è connesso, il simulatore mantiene il tuo avatar e le animazioni anche quando scegli un modello OpenRouter. Il ritratto resta sul simulatore e non viene inviato al modello. Il monitoraggio dell’attività del telefono è facoltativo e parte disattivato.

## Console multiutente e OpenRouter

**Muse è il provider iniziale.** La [console](https://pod.pubblica.app/) gestisce i dispositivi e i modelli AI. Il simulatore continua a girare sul PC. Il MAC identifica un POD. Per accedere all’account servono anche password e codice monouso del POD associato.

### POD autonomo con OpenRouter

**Conferme con Muse.** Se hai già chiesto un’azione con una nota o un messaggio, apri la conversazione nell’app Muse sul telefono. Verifica l’azione, i destinatari e il contenuto, poi accetta o rifiuta. Il POD mostra un avviso mentre Muse segnala la richiesta. La decisione resta nell’app anche se cambi modalità. Un nuovo messaggio con “sì” potrebbe restare in coda.

Per una nuova richiesta, se il tuo account supporta le chiamate, tocca il logo in basso a destra e scegli **Muse Live**. Tieni premuto il **blu** mentre parli, poi rilascialo e ascolta. Se Muse chiede conferma, tieni premuto di nuovo il blu e rispondi a voce nella stessa chiamata. Aspetta l’esito. Il **giallo** chiude la chiamata e da solo non rifiuta una richiesta. Scegli **Muse** per tornare alle note vocali. La funzione Live è sperimentale e riguarda il microfono del POD fisico. Il simulatore e la chat USB usano il percorso con conferma nell’app.

**Timbro di Muse Live.** Sul POD fisico scorri a sinistra dall’avatar, installa **Voce** dallo **Store** e apri **Le mie app → Voce → Apri**. Le frecce scorrono tra **Originale**, **Calda**, **Profonda**, **Chiara** e **Acuta**. Premi **Ascolta** per sentire un esempio offline con il filtro scelto. È una registrazione di prova dell’SDK, quindi la voce in chiamata può essere diversa. **Salva** applica la scelta alle chiamate successive e la conserva al riavvio. Con **Indietro** esci senza salvare le modifiche. Per disattivare il filtro salva **Originale**.

Il POD modifica localmente l’altezza della voce ricevuta. La voce generata da Muse resta la stessa. Il filtro non cambia il microfono, la voce del simulatore o le note vocali e non richiede una chiave OpenRouter.

Il firmware fisico predefinito chiama OpenRouter via HTTPS dal POD. Per configurarlo usa **Avvia musePOD.cmd** con il profilo locale e apri [OpenRouter diretto](http://localhost:8766/diretto) in Chrome o Edge. Collega il POD via USB, inserisci una chiave dedicata con limite di spesa e premi **Verifica e salva sul POD**. La chiave viene verificata via Wi-Fi e salvata in memoria non cifrata sulla scheda. Puoi sostituirla o rimuoverla dalla stessa pagina. La console e il simulatore hanno credenziali separate.

Puoi spegnere il PC. Tocca il logo, scegli il modello e tieni premuto il tasto blu. Il POD ricorda la selezione. Gemini riceve l’audio direttamente. Per gli altri modelli il POD usa prima Whisper su OpenRouter e paga separatamente trascrizione e generazione. Le immagini vengono mostrate sul display, con un limite di 768 KiB per la risposta codificata. Le richieste autonome sono indipendenti e non passano per la cronologia, il budget o la galleria della console. Il catalogo è incluso nel firmware. Per controllare la connessione scorri a destra e tocca **AI diretta**.

**Cronologia sul POD.** Dall’avatar scorri verso destra. In alto trovi il nome del modello che ha risposto. **Prima** e **Dopo** scorrono fino a 20 messaggi pubblici di Muse e gli scambi OpenRouter salvati sulla scheda. Puoi rileggere questi ultimi anche senza rete. Quando la voce va direttamente a Gemini, la domanda appare come “Nota vocale”. Il POD non archivia l’audio.

**Immagini FLUX.** Tocca il messaggio verde di FLUX per riaprire l’immagine. Un tocco la chiude e dopo 60 secondi l’anteprima si chiude da sola. Per conservare il JPEG originale collega il POD via USB, apri [OpenRouter diretto](http://localhost:8766/diretto) e premi **Scarica immagine aperta** mentre l’immagine è visibile sul POD sbloccato. Il browser riceve il file via cavo. Le immagini mostrate dal vecchio firmware autonomo non sono recuperabili dalla scheda.

Lo spazio locale è condiviso con l’avatar. Il POD conserva in memoria non cifrata fino a 10 scambi testuali e 4 con immagine, con un massimo di 4.095 byte per messaggio e 576 KiB per JPEG. Quando una categoria è piena il nuovo scambio sostituisce il più vecchio della stessa categoria. Se manca spazio per il salvataggio, l’immagine resta solo in anteprima. Cambiare chiave mantiene la cronologia.

### Simulatore e firmware opzionale con server

Le istruzioni di associazione e 2FA qui sotto riguardano il simulatore e la variante compilata con `MUSEPOD_HOSTED=1`. Per la [console locale](http://localhost:8766/) del simulatore, i dati iniziali sono in `%LOCALAPPDATA%\musePOD\localhost\accesso.txt`. Vedi la [guida tecnica](cloud/README.md).

1. In **Il mio Muse** leggi il MAC virtuale. Per una scheda con il firmware aggiornato, leggi il MAC Wi-Fi da **AI / 2FA** sul quadrante o dalla [pagina USB](https://pod.pubblica.app/#usb).
2. Se hai già un account, in **Dispositivi → Registra POD** inserisci il MAC e scegli **Fisico** per la scheda. Se compare il campo **Spazio**, seleziona **Il mio account**. Per creare un nuovo account chiedi al superadmin la registrazione e la password iniziale. Il codice di abbinamento vale 15 minuti. Inseriscilo nel simulatore oppure via USB per la scheda.
3. Accedi alla console con MAC e password. Premi **2FA sul POD** nel simulatore oppure scorri verso destra sulla scheda e tocca **AI / 2FA**. Inserisci le sei cifre entro 90 secondi. Cambia la password iniziale in **Dispositivi**.
4. In **Chiavi** puoi impostare una chiave OpenRouter privata. Ha precedenza la chiave del POD, poi quella dell’utente, poi quella di sistema se abilitata dal superadmin. Una chiave rifiutata non provoca un secondo addebito su un’altra chiave.
5. Sul quadrante tocca il **logo in basso a destra**. La spunta indica il modello attivo. Usa le frecce per sfogliare i modelli abilitati dalla console e tocca un nome per selezionarlo. Le chiavi restano sul server. Puoi cambiare modello anche in **Il mio POD** o dal simulatore. Il superadmin gestisce il catalogo in **Modelli AI**. Disattivando un modello i POD interessati tornano a Muse.

In **Modelli AI → Modifica e prova** puoi sostituire il modello della categoria, cambiare le istruzioni e scegliere l’effort disponibile. La prova a pagamento invia un esempio di categoria due volte, in testo e in JSON. Controlla contenuto, struttura, tempo e costo comunicato da OpenRouter. Il salvataggio sposta i POD interessati sul nuovo modello con una chat separata. Il logo in basso a destra segue la selezione. Per i marchi senza icona dedicata appare OpenRouter.

Scegli **Immagini → FLUX.2 Klein 4B** e invia una descrizione dalla console, dal simulatore o dalla chat USB. Ogni richiesta genera un’immagine a pagamento. Nel simulatore tocca l’anteprima per tornare all’avatar. Sulla scheda fisica compare una conferma. In **Galleria** puoi aprire, scaricare ed eliminare fino a 30 immagini per POD. La prova amministrativa scarta l’immagine di test.

**Voce.** Al riavvio il tasto blu fisico usa Muse. Per inviare note a pagamento scegli un modello con ingresso audio, aggiorna **AI / 2FA** e seleziona **Le mie app → Voce → Apri → Attiva note a pagamento**. Verifica il nome, torna all’avatar e tieni premuto il tasto. Nel simulatore attiva la casella vocale del modello in **Il mio Muse**. La cronologia nativa della scheda resta su Muse.

**Consumi e recupero.** In **Consumi** trovi chiave attiva, costi e soglia mensile in USD. La soglia blocca gli invii successivi quando i costi comunicati la raggiungono. Un’ultima richiesta può superarla e alcuni costi possono mancare. Se la rete cade, usa **Recupera ultima risposta** nel simulatore o **Recupera** nella console prima di inviare di nuovo. Un esito incerto richiede una verifica anche in Galleria.

**Archivio.** Il quadrante virtuale mostra gli ultimi 20 messaggi. In **Cronologia → POD** puoi cercare le conversazioni del simulatore per testo o modello. In **Archivio → Storico unico** la console riunisce i modelli OpenRouter, inclusi quelli sostituiti. Conserva fino a 50 scambi per POD e modello e usa al massimo gli ultimi quattro dello stesso modello per il contesto. Puoi eliminare la chat di un singolo modello. Le immagini restano in Galleria. Vedi le [istruzioni del backend](cloud/README.md).

<details>
<summary>Android non trova il PC</summary>

Alcuni adattatori Windows pubblicano un annuncio Bluetooth incompleto. Se hai già un TriviaPOD abbinato e online, puoi scegliere **Usa TriviaPOD via USB** per chattare tramite la scheda.

La prova BlueZ è specifica per un singolo Realtek `0bda:d922`. Gli script richiedono usbipd-win, il pacchetto firmato `.tools/usbipd-win_5.3.0_x64.msi`, BlueZ, systemd, usbutils e il firmware RTL8922AU in Debian. **Verifica WSL.cmd** esegue i controlli preliminari. **Prova Bluetooth Linux.cmd** trasferisce temporaneamente l’adattatore a Debian dopo la conferma. Durante la prova gli accessori Bluetooth si scollegano. Usa tastiera e mouse indipendenti dal Bluetooth e lascia aperta la finestra fino al ripristino.

</details>

## TriviaPOD fisico

Il firmware sperimentale è destinato al **M5Stack TriviaPOD con ESP32-S3**. Il simulatore esegue l’interfaccia C con LVGL e SDL. La simulazione non verifica il comportamento di radio, batteria e sensori sulla scheda.

Dopo aver compilato il simulatore, prepara **ESP-IDF v6.0.3** in `~/musepod/esp-idf`. Da Debian, nella radice di musePOD, esegui questi comandi se devi ancora installare ESP-IDF.

```bash
git clone --recursive --branch v6.0.3 https://github.com/espressif/esp-idf.git ~/musepod/esp-idf
~/musepod/esp-idf/install.sh esp32s3
```

Esegui `bash scripts/firmware.sh` per generare il firmware e l’[installatore locale](http://127.0.0.1:8765/install/). La compilazione lascia la scheda invariata. In Chrome o Edge controlla le versioni musePOD e SDK. L’installatore verifica i quattro file con SHA-256 prima di abilitare **Connect & install**. **Ripristina precedente** è disponibile solo se esiste una build locale precedente. Il ripristino riguarda le build musePOD e non include il firmware di fabbrica.

> **La scrittura sostituisce il firmware esistente.** Se aggiorni un POD già configurato, lascia disattivata la cancellazione completa per conservare abbinamento e Wi-Fi. PC e scheda hanno identità separate e si abbinano individualmente.

**Avatar personale sul POD.** Dopo l’abbinamento, apri **Settings → Avatar** sul quadrante. Tocca **Source** per passare da **Built-in** a **My Muse**. Con il POD connesso e lo schermo acceso, tocca **Refresh now** e attendi **Up to date**. Il POD preferisce la variante scura e sfuma i bordi del ritratto in un cerchio. Salva il ritratto per usarlo anche offline e controlla gli aggiornamenti ogni 15 minuti quando è attivo e online.

Se compare **Up to date (not saved)**, il ritratto è in memoria solo fino al riavvio. Dopo la prima installazione la partizione `files` potrebbe contenere ancora dati di fabbrica. Il firmware inizializza solo partizioni vuote. Prima di intervenire verifica il backup e la tabella delle partizioni del dispositivo.

**Animazioni via USB.** Il PC converte le clip disponibili per riposo, lavoro e risveglio. Il POD le conserva e le riproduce senza PC. Dopo un cambio di avatar o di identità ripeti la sincronizzazione delle clip. Con il POD collegato a Muse e la porta USB libera, esegui da PowerShell sostituendo `COM3` con la porta del tuo POD.

```powershell
python -m venv .tools\pod-backup
.\.tools\pod-backup\Scripts\python.exe -m pip install pyserial imageio-ffmpeg
.\.tools\pod-backup\Scripts\python.exe scripts\sync-pod-motion.py --port COM3
```

Il trasferimento usa la sessione già abbinata e richiede una clip di riposo. I file personali rimangono separati dal firmware. La riproduzione si ferma durante lo scorrimento e quando l’audio ha la precedenza.

Sul POD fisico scorri a destra per leggere la **chat principale** via Wi-Fi. Il lettore conserva fino a 20 messaggi in RAM e li elimina alla chiusura o allo standby. Il testo visualizzato è limitato a circa 4 KB per messaggio. Risposte molto grandi possono superare il limite di trasporto. La pagina è stata provata in LVGL con messaggi sintetici. La verifica su hardware resta da fare.

## Sviluppo

| Comando | Ambiente | Cosa verifica |
|---|---|---|
| `python3 scripts/check-avatar.py` | Debian | Ritratto sintetico e sincronizzazione |
| `python3 scripts/test-pod-history.py` | Debian, dopo entrambe le compilazioni | Gesti e cronologia del firmware |
| `python3 scripts/test-approval.py` | Debian | Eventi di conferma simulati e selezione del canale vocale |
| `node scripts/test-dial.cjs` | Windows, Muse collegato | Navigazione nelle due chat con messaggi |
| `node scripts/test-rotation.cjs` | Windows, server locale attivo | Ghiera, volume, cronologia e impostazioni con mouse e tocco simulato |
| `node scripts/screenshots.cjs` | Windows, server locale attivo | Rigenera le immagini in modalità demo |

Per gli script Node installa Chrome ed esegui `npm install --prefix .tools playwright-core`. Il simulatore usa il profilo StopWatch adattato al TriviaPOD. Il codice in `scripts/` applica le personalizzazioni alla copia Linux dell’SDK.

### Dati e crediti

Le credenziali di abbinamento del simulatore restano in `~/.local/state/musepod` dentro Debian. Evita di condividere quella cartella, token, conversazioni o log personali nelle segnalazioni. Il lettore Muse non crea un archivio locale permanente. Il POD autonomo invia le richieste a OpenRouter e salva gli scambi sulla scheda. Nel simulatore le richieste OpenRouter passano anche per il backend della console.

Progetto indipendente basato sul [Muse Gadget SDK](https://github.com/facebookincubator/muse-gadget-sdk/tree/6a1630e38ee1444b648beea70b02a2ef10bc9ac1) di Meta ([Apache 2.0](https://github.com/facebookincubator/muse-gadget-sdk/blob/6a1630e38ee1444b648beea70b02a2ef10bc9ac1/LICENSE)). Scocca e comandi derivano da AIgor. Vedi anche le [licenze del simulatore](https://github.com/facebookincubator/muse-gadget-sdk/blob/6a1630e38ee1444b648beea70b02a2ef10bc9ac1/esp32/simulator/THIRD_PARTY.md) e la [licenza di Nunito](web/OFL.txt).
