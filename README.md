<h1 align="center">musePOD</h1>
<p align="center"><strong>Il tuo Muse su un quadrante da 466 × 466 pixel</strong></p>
<p align="center"><strong>Italiano</strong> · <a href="README.en.md">English</a></p>

![Il simulatore musePOD con quadrante circolare, avatar e controlli di prova](docs/images/overview.png)

Prova il **M5Stack TriviaPOD** nel browser, parla con Muse e rileggi gli ultimi messaggi scorrendo sul quadrante. Puoi cominciare con risposte simulate, senza scheda, account o microfono. Se hai un TriviaPOD fisico puoi anche compilare il firmware Wi-Fi e usarlo senza PC.

[Primo avvio](#primo-avvio) · [Cronologia](#cronologia-sul-quadrante) · [Abbinamento](#collega-il-tuo-muse) · [Firmware](#triviapod-fisico) · [Sviluppo](#sviluppo)

## Una conversazione sul quadrante

| A riposo | In ascolto | La risposta |
|:---:|:---:|:---:|
| ![Avatar a riposo](docs/images/home.png) | ![Avatar durante la pressione del tasto blu](docs/images/listen.png) | ![Avatar ridotto sopra il testo della risposta](docs/images/reply.png) |

In **Simulazione**, tieni premuto il pulsante blu o la barra spaziatrice. Rilascia per vedere la risposta di esempio. Puoi modificare la frase, cambiare la batteria simulata e provare cosa succede senza rete. Premi **A** per l’audio e **P** per lo standby.

Le piccole icone sul bordo indicano i tasti fisici. Il tasto giallo attiva o disattiva l’audio. Con l’audio attivo, sotto l’avatar c’è spazio per sei righe di testo.

## Ghiera touch

Appoggia il dito vicino al bordo del display e segui la circonferenza. Nel simulatore tieni premuto il tasto sinistro del mouse durante il movimento. L’arco turchese segue il gesto. Per cambiare schermata, scorri in orizzontale passando dal centro.

| Avatar | Cronologia | Impostazioni |
|:---:|:---:|:---:|
| ![Il volume sale all’85%](docs/images/dial-volume.png) | ![Lettura del messaggio precedente](docs/images/dial-history.png) | ![Voce evidenziata dalla ghiera](docs/images/dial-settings.png) |
| Orario per alzare, antiorario per abbassare | Orario per i messaggi più recenti, antiorario per quelli precedenti | Orario per scendere, antiorario per risalire |

Un quarto di giro cambia il volume di 25 punti. A zero l’audio si disattiva. Nelle liste, ogni 30° corrispondono a una voce. Tocca l’opzione evidenziata per aprirla. La rotazione da sola non modifica le impostazioni.

## Cronologia sul quadrante

Dall’avatar, trascina il dito o il mouse **da sinistra verso destra**. La prima pagina mostra il messaggio più recente. Tocca **Prima** per andare indietro, **Dopo** per andare avanti e la freccia circolare per aggiornare. Scorri verticalmente per leggere un testo lungo.

| Una volta a destra | Due volte a destra | Una volta a sinistra | Scenario senza rete |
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
sudo apt install -y git build-essential cmake ninja-build python3 python3-venv python3-dbus python3-gi python3-pil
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

1. In **Il mio Muse** leggi il MAC virtuale. Per una scheda con il firmware aggiornato, leggi il MAC Wi-Fi da **AI / 2FA** sul quadrante o dalla [pagina USB](https://pod.pubblica.app/#usb).
2. Il superadmin registra il MAC in **Dispositivi** e consegna al proprietario la password iniziale e il codice di abbinamento. Il codice vale 15 minuti. Inseriscilo nel simulatore oppure via USB per la scheda.
3. Accedi alla console con MAC e password. Premi **2FA sul POD** nel simulatore oppure scorri verso destra sulla scheda e tocca **AI / 2FA**. Inserisci le sei cifre entro 90 secondi. Cambia la password iniziale in **Dispositivi**.
4. In **Chiavi** puoi impostare una chiave OpenRouter privata. Ha precedenza la chiave del POD, poi quella dell’utente, poi quella di sistema se abilitata dal superadmin. Una chiave rifiutata non provoca un secondo addebito su un’altra chiave.
5. Seleziona un modello in **Il mio POD** oppure nel simulatore. Il superadmin gestisce il catalogo in **Modelli AI**. Disattivando un modello i POD interessati tornano a Muse.

In **Modelli AI → Modifica e prova** puoi sostituire il modello della categoria, cambiare le istruzioni e scegliere l’effort disponibile. La prova a pagamento invia un esempio di categoria due volte, in testo e in JSON. Controlla contenuto, struttura, tempo e costo comunicato da OpenRouter. Il salvataggio sposta i POD interessati sul nuovo modello con una chat separata. Il logo in basso a destra segue la selezione. Per i marchi senza icona dedicata appare OpenRouter.

Scegli **Immagini → FLUX.2 Klein 4B** e invia una descrizione dalla console, dal simulatore o dalla chat USB. Ogni richiesta genera un’immagine a pagamento. Nel simulatore tocca l’anteprima per tornare all’avatar. Sulla scheda fisica compare una conferma. In **Galleria** puoi aprire, scaricare ed eliminare fino a 30 immagini per POD. La prova amministrativa scarta l’immagine di test.

Il tasto vocale fisico e la cronologia nativa della scheda continuano a usare Muse. Il logo sulla scheda si aggiorna con **AI / 2FA** o all’invio di un messaggio USB. Il lettore virtuale mostra le ultime 10 coppie domanda e risposta del modello. Il server conserva fino a 50 coppie cifrate per POD e modello e usa al massimo le ultime quattro per il contesto testuale. Cancellare la chat dalla console lascia intatta la galleria. Le conversazioni Muse restano separate. Vedi le [istruzioni di installazione del backend](cloud/README.md).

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

Esegui `bash scripts/firmware.sh` per generare il firmware e l’[installatore locale](http://127.0.0.1:8765/install/). Con il server attivo, collega la scheda con un cavo USB dati, verifica il modello e premi **Connect & install** in Chrome o Edge.

> **La scrittura sostituisce il firmware esistente.** Se aggiorni un POD già configurato, lascia disattivata la cancellazione completa per conservare abbinamento e Wi-Fi. PC e scheda hanno identità separate e si abbinano individualmente.

Sul POD fisico scorri a destra per leggere la **chat principale** via Wi-Fi. Il lettore conserva fino a 20 messaggi in RAM e li elimina alla chiusura o allo standby. Il testo visualizzato è limitato a circa 4 KB per messaggio. Risposte molto grandi possono superare il limite di trasporto. La pagina è stata provata in LVGL con messaggi sintetici. La verifica su hardware resta da fare.

## Sviluppo

| Comando | Ambiente | Cosa verifica |
|---|---|---|
| `python3 scripts/check-avatar.py` | Debian | Ritratto sintetico e sincronizzazione |
| `python3 scripts/test-pod-history.py` | Debian, dopo entrambe le compilazioni | Gesti e cronologia del firmware |
| `node scripts/test-dial.cjs` | Windows, Muse collegato | Navigazione nelle due chat con messaggi |
| `node scripts/test-rotation.cjs` | Windows, server locale attivo | Ghiera, volume, cronologia e impostazioni con mouse e tocco simulato |
| `node scripts/screenshots.cjs` | Windows, server locale attivo | Rigenera le immagini in modalità demo |

Per gli script Node installa Chrome ed esegui `npm install --prefix .tools playwright-core`. Il simulatore usa il profilo StopWatch adattato al TriviaPOD. Il codice in `scripts/` applica le personalizzazioni alla copia Linux dell’SDK.

### Dati e crediti

Le credenziali di abbinamento del simulatore restano in `~/.local/state/musepod` dentro Debian. Evita di condividere quella cartella, token, conversazioni o log personali nelle segnalazioni. Il lettore Muse non crea un archivio locale permanente. Usando OpenRouter, i messaggi e il contesto passano per il backend, OpenRouter e il fornitore del modello selezionato.

Progetto indipendente basato sul [Muse Gadget SDK](https://github.com/facebookincubator/muse-gadget-sdk/tree/6a1630e38ee1444b648beea70b02a2ef10bc9ac1) di Meta ([Apache 2.0](https://github.com/facebookincubator/muse-gadget-sdk/blob/6a1630e38ee1444b648beea70b02a2ef10bc9ac1/LICENSE)). Scocca e comandi derivano da AIgor. Vedi anche le [licenze del simulatore](https://github.com/facebookincubator/muse-gadget-sdk/blob/6a1630e38ee1444b648beea70b02a2ef10bc9ac1/esp32/simulator/THIRD_PARTY.md) e la [licenza di Nunito](web/OFL.txt).
