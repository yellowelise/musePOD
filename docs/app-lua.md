# Store e app Lua sul TriviaPOD

Sul POD fisico con firmware autonomo scorri a sinistra dal quadrante. **Store** apre il [catalogo condiviso](https://store-pod.pubblica.app/). **Le mie app** mostra solo le app installate sul tuo dispositivo. Scorri ancora a sinistra per le impostazioni.

![Anteprima del menu Applicazioni, dello Store e di una libreria di esempio](images/pod-store.png)

## Provare le app sul PC

Apri [Store e Le mie app nel simulatore](http://localhost:8765/#apps) oppure scorri verso sinistra dall'avatar. Il simulatore scarica lo stesso catalogo illustrato del POD. Quando installi un'app dal simulatore, i file rimangono in Debian nella cartella `~/.local/state/musepod/simulator/.podstore`. Le pagine aperte tramite localhost e 127.0.0.1 condividono la stessa libreria. Le installazioni sul POD fisico sono indipendenti.

Lo spazio indicato è quello del dispositivo simulato. Il simulatore dispone di 4 MiB virtuali con 512 KiB di riserva e non ospita i file personali del POD. La voce in chiamata e l'anteprima del timbro richiedono il POD fisico.

## Installare dal POD

1. Collega il POD al Wi-Fi e apri **Store**. Tocca **Tutte** per passare da una categoria all'altra. Usa le frecce per cambiare pagina.
2. Tocca un titolo per leggere descrizione, versione, dimensione e spazio libero. Premi **Installa** per scaricare lo script Lua e le risorse grafiche. Se il pacchetto è cambiato appare **Aggiorna**.
3. In **Le mie app** tocca un titolo e premi **Apri**. Il pacchetto resta disponibile dopo il riavvio anche senza Wi-Fi o PC.
4. Per liberare spazio tocca **Rimuovi** e conferma con **Si, rimuovi**. La rimozione elimina anche i salvataggi del gioco. Puoi reinstallare l'app dallo Store.

## I 30 giochi di Lua Engine 2

![Prima pagina delle novità con Orbit Dodge, Radial Pong e Radar Catch](images/engine2-store.png)

Premi la freccia a sinistra di **Tutte** per aprire il filtro **Novità**. Le frecce in basso scorrono le dieci pagine di giochi. Sulla prima schermata leggi il comando e il record, poi tocca per iniziare. **App** riporta alla libreria e **Reset** riavvia la partita.

| Giochi | Come iniziare |
|---|---|
| Orbit Dodge, Pendulum Lock, Pulse Tap, Traffic Roundabout, HeartBeat, StopWatch Duel, Meteor Hop | Scegli il momento del tocco. In Orbit Dodge il lato determina il senso di rotazione. |
| Radial Pong, Radar Catch, Eclipse, Turret 360, Ring Snake, Solar Flare, Reflex Dial, Color Slice | Trascina sul quadrante o tocca il bersaglio. In Color Slice il rosso segue il dito. |
| Gyro Maze, Vortex Collector, Drop & Catch | Inclina il POD oppure trascina sullo schermo. |
| Simon Ring, Laser Gate, Pipe Wheel, Lights Out Dial, Safe Cracker | Tocca i settori. Per la cassaforte ruota la ghiera e conferma al centro. |
| Fusion 3x3, Minesweeper Ring, Step Dungeon | Scorri per unire le tessere o esplorare. Nel campo minato tieni premuta una cella per contrassegnarla. |
| Pet Orb, Zen Garden, Pico Dice, Idle Reactor | Tocca le azioni, trascina nella sabbia, scegli i dadi da tenere o potenzia il reattore. |

Il POD salva i record in uscita e ogni 30 secondi durante il gioco. Pet Orb e Idle Reactor memorizzano anche i progressi. Il tempo avanza mentre il gioco è aperto. Ogni dispositivo ha la propria libreria e i propri record.

In **Store**, in **Le mie app** e nella scheda di ogni titolo trovi due contatori. **Occupati** somma le dimensioni dei file delle app installate, inclusi grafica, dati del pacchetto e script USB. **Liberi** mostra lo spazio disponibile per lo Store dopo aver sottratto i file già presenti e la riserva di 512 KiB. I dati si aggiornano a ogni apertura, installazione, aggiornamento o rimozione e includono tutte le categorie. Il filesystem alloca spazio in blocchi, quindi il calo dello spazio libero può superare la dimensione del download.

Il catalogo iniziale comprende i 22 giochi di Arcade adattati a Lua, Timer, Cronometro, Volume, Voce, Focus, Contatore e Ritmo. I timer e le partite restano attivi solo mentre l'app è aperta. All'uscita o allo standby la sessione si chiude.

Nello Store la freccia verso il basso indica un download, le frecce circolari un aggiornamento e la spunta un'app già installata. In **Le mie app** le copertine provengono dai pacchetti salvati sul POD. Se una vecchia app mostra ancora una lettera, selezionala nello Store e premi **Aggiorna** per ottenere la nuova grafica. Gli script USB hanno un'icona con il simbolo del codice.

## Aggiungere uno script personale via USB

1. Apri la [console locale](http://localhost:8766/diretto) in Chrome o Edge, chiudi altri monitor USB e collega il POD. Non serve una chiave OpenRouter.
2. Chiudi il menu delle app sul POD. Nella sezione **Store e app personali** puoi scaricare un esempio di segnapunti a due giocatori.
3. Scegli una delle tre posizioni, seleziona un file di testo `.lua` da 1 a 4096 byte e premi **Installa app**. Usa solo script di cui ti fidi. Conserva sul PC una copia del file precedente.
4. Attendi la conferma e riapri **Le mie app**. Lo script appare come **App USB 1**, **App USB 2** o **App USB 3** e resta privato sul POD.
5. Per liberare una posizione dalla console selezionala e premi **Rimuovi script**. Per recuperare una versione precedente reinstalla la copia conservata sul PC.

## Scrivere uno script

Lo script restituisce una funzione. Il POD la chiama con il tipo di evento e i millisecondi trascorsi dall'apertura. Riceve 3 all'avvio, 0 per un aggiornamento periodico, 1 per il pulsante sinistro, 2 per quello destro.

```lua
local n = 0
return function(event, ms)
  if event == 1 then n = 0 end
  if event == 2 then n = n + 1 end
  return "Giri", "" .. n, "Obiettivo 10", "Azzera", "+1", n * 10
end
```

I primi cinque campi sono titolo, valore, nota, pulsante sinistro e pulsante destro. Usa testo ASCII stampabile, rispettivamente fino a 31, 31, 63, 23 e 23 caratteri. Il quadrante tronca le etichette troppo larghe. L'ultimo valore è la percentuale della barra, fra 0 e 100.

Il firmware usa [Lua 5.4.9](https://www.lua.org/ftp/) con interi e numeri a 32 bit. Sono disponibili sintassi, operatori, tabelle e funzioni Lua. Le librerie standard non sono esposte. Gli script non hanno API per file, rete, credenziali, microfono o comandi di sistema. Non inserire segreti nel codice. Lo spazio per gli script non è cifrato.

Lua Engine 2 limita l'heap a 256 KiB e interrompe gli script USB dopo circa 8.000 istruzioni per chiamata. Il POD verifica il trasferimento e prova avvio, aggiornamento e pulsanti prima di sostituire il file. Un errore successivo sospende l'app. Puoi comunque tornare alla libreria.

Le app del catalogo sono in [store/apps](../store/apps). Gli esempi e la licenza sono in [scripts/lua](../scripts/lua). La prima compilazione scarica il sorgente di Lua e ne verifica SHA-256. Per i test consulta la [guida allo Store](../store/README.md).

## Tornare al firmware precedente

Chiudi le connessioni seriali, collega il POD originale ed esegui il comando desiderato dal kit USB salvato sul PC.

| Comando | Versione |
|---|---|
| Riattiva Lua.cmd | Firmware precedente con Arcade e tre app integrate |
| Attiva Store.cmd | Firmware con Store e Le mie app |
| Ripristina POD.cmd | Firmware precedente all'introduzione di Lua |

Lascia il cavo collegato fino al termine della verifica. Il programma controlla dispositivo, archivio, bootloader, tabella e slot prima di riscrivere la sola applicazione. Le versioni precedenti ignorano le app scaricate. Evita la cancellazione completa della flash.

Il kit è specifico per il POD salvato e funziona offline su Windows x64. Conserva la cartella intera, inclusi i file di verifica e l'ambiente Python. Una versione futura che cambi bootloader, tabella o slot attivo richiederà un nuovo kit.
