# Store musePOD

Il [catalogo pubblico](https://store-pod.pubblica.app/) serve i POD con firmware Store. Ogni dispositivo scarica direttamente i pacchetti richiesti. Le app personali installate via USB restano locali. Per l'uso sul quadrante consulta la [guida alle app](../docs/app-lua.md).

## Preparazione e test

Dalla radice del progetto, in Debian con SDK e compilatore C configurati, esegui questi comandi.

```sh
python3 scripts/prepare_firmware.py
python3 scripts/test-lua.py
python3 store/build.py
python3 store/test.py
```

Il test compila l'interprete per il PC, controlla dimensioni e SHA-256, decodifica le risorse e invia 180 eventi a ogni app. Riproduce anche partite e sequenze di comandi mirate usando gli stessi eventi, testi e pixel che vede il giocatore. Per salvare il primo e il quindicesimo fotogramma dei giochi, imposta `POD_FRAMES` sul percorso di una cartella esistente. I file sono immagini RGB565 di 234 × 234 pixel, senza intestazione. Verifica anche sul POD i gesti e le funzioni hardware prima di pubblicare.

## Aggiungere un'app

1. Crea `store/apps/<id>.lua`. Per gli strumenti puoi partire da `scripts/lua/contatore.lua`. Per i giochi grafici il generatore seleziona le funzioni usate da `store/apps/base.lua`, incluse le loro dipendenze. In quel file dichiara ogni funzione condivisa a inizio riga con `local function` e prima delle funzioni che la chiamano. Lo script completo può occupare al massimo 4096 byte.
2. Aggiungi a `store/catalog.tsv` una riga nel formato `id|titolo|categoria|descrizione|versione`. La versione è un intero da 1 a 9999 e vale 1 se omessa. Conserva lo stesso identificativo e aumenta la versione quando aggiorni l'app. Il POD propone l'aggiornamento se il contenuto del pacchetto è cambiato.
3. Per una copertina personalizzata salva `store/art/<id>.rgb565` con 76 × 27 pixel RGB565 little-endian in ordine di riga. Per tutti i giochi grafici puoi aggiungere nello stesso file lo sfondo 234 × 234 e due fotogrammi 44 × 40. Il generatore estrae le immagini dei giochi storici tramite `assets.c` e `boards.h`, disegna quelle delle sette app Lua con `tools_art.h` e usa il simbolo del codice per le nuove app senza copertina.
4. Ricostruisci e verifica il catalogo. Il limite è di 48 voci per il catalogo originale e di 64 complessive per Engine 2. I pacchetti compressi devono restare sotto 128 KiB.

Usa lettere minuscole ASCII, cifre e trattini per l'identificativo, fino a 15 caratteri. Il prefisso `usb-` è riservato. Titolo e descrizione accettano rispettivamente 23 e 63 caratteri ASCII stampabili, escluso il separatore verticale.

| Categoria | Valore |
|---|---|
| Strumenti | 0 |
| Classici | 1 |
| Azione | 2 |
| Rompicapo | 3 |
| Avventure | 4 |

## Giochi per Lua Engine 2

![Le 30 copertine dei giochi di Lua Engine 2](../docs/images/engine2-covers.png)

Le miniature sono scene pixel art da 76 × 27 pixel. `engine2_covers.h` disegna la copertina di ciascun gioco separatamente dal fondale di gioco e dai fotogrammi animati. Lo Store usa la stessa immagine per il sito, il catalogo online e la libreria offline. Per aggiornare la copertina nella libreria premi **Aggiorna** sulla scheda del gioco nello Store.

I 30 nuovi giochi sono in `store/engine2/`. La tabella `engine2.tsv` usa lo stesso formato di `catalog.tsv`. Mantieni l'ordine delle immagini in `next.c` allineato alla tabella. Il generatore antepone `core.lua` a ogni gioco. I pacchetti restano indipendenti e il firmware scarica solo quelli scelti dal giocatore. Il catalogo per il firmware precedente contiene ancora le 29 app originali.

Lo script dello Store può occupare 32 KiB e la macchina virtuale ha un limite di 256 KiB. Gli script personali installati tramite USB mantengono il limite di 4096 byte. Il disegno usa una superficie di 234 × 234 pixel, con una zona di gioco centrata su (117, 118). Le istruzioni e il punteggio sono in alto. I pulsanti App e Reset sono in basso.

| API | Utilizzo |
|---|---|
| `play(obiettivo, guida, init)` | Restituisce la funzione di gioco. Con obiettivo zero il punteggio è libero. Imposta `lives=-1` per nascondere le vite. |
| `init()` | Restituisce una funzione con argomenti `tap, dt, x, y, angolo, raggio, evento, ax, ay, dx, dy`. Il tempo di un passo è in secondi. |
| `evento` | 4 al contatto, 5 durante il trascinamento, 9 alla pressione lunga e 10 al rilascio. Gli spostamenti partono dal contatto iniziale. |
| `sector(x,y,r,spessore,angolo,semiapertura,colore)` | Tra 1 e 180 gradi di semiapertura, con zero a ore 12 in senso orario. |
| `tri(x1,y1,x2,y2,x3,y3,colore)` | Triangolo pieno. |
| `tint(x,y,w,h,colore,opacita)` | Sovrapposizione con opacità da 1 a 32. |
| `sprite(x,y,fotogramma,scala)` | Otto riquadri 16 × 16 indicizzati da 0, scala da 1 a 4. Il colore zero è trasparente. |
| `label(x,y,testo,scala,colore)` | Testo pixel art centrato, maiuscole e numeri. |
| `sound(nota)` | Otto note da 1 a 8. Il volume segue le impostazioni del dispositivo. |
| `slot(indice[,valore])` | Sedici interi privati per gioco. La posizione 1 contiene il record. Scrittura ogni 30 secondi se necessario e in uscita. La disinstallazione cancella il salvataggio. |

Il sensore di inclinazione è attivo per Labirinto, Gyro Maze, Vortex Collector e Drop & Catch. Il controllo touch funziona anche senza sensore. Pet Orb e Idle Reactor conservano i progressi. Il tempo di simulazione scorre durante il gioco. Un'interruzione improvvisa di corrente può perdere le ultime modifiche.

## Pubblicazione

Il generatore scrive i file statici in `.tools/shop` e crea `.tools/shop.Dockerfile` per l'applicazione **musePOD Store** di Coolify. Conserva il Dockerfile precedente per il ripristino. Sostituisci il Dockerfile dell'applicazione con quello generato e avvia il deploy sulla porta interna 80. Il dominio deve servire HTTPS con un certificato valido.

Su Coolify il Dockerfile completo può superare il limite degli argomenti del comando di build. Per il passaggio a Engine 2 salva la versione precedente in `.tools/shop-pre-engine.Dockerfile` ed esegui `python3 store/delta.py`. Pubblica prima `shop-seed.Dockerfile` per rendere disponibile l'archivio pubblico delle 29 app. Verifica la sua impronta prima di pubblicare `shop-delta.Dockerfile`. Anche i successivi aggiornamenti conservano quell'archivio. Il Dockerfile completo resta utilizzabile per build indipendenti. Controlla anche `/v1/catalog2.pod` e `/v1/illustrated2.pod`.

Verifica la pagina, `/v1/catalog.json`, `/v1/catalog.pod`, `/v1/illustrated.pod` e i pacchetti `/v1/<sha256>.pod`. Il POD controlla l'impronta di ogni download prima di installarlo. Solo gli amministratori del servizio pubblicano il catalogo. Prima di ogni rilascio controlla i sorgenti e le risorse inclusi.

Il firmware con miniature carica `illustrated.pod` in una richiesta HTTPS. Dopo la firma di formato `PODCAT02` ogni voce contiene i 156 byte della scheda, la lunghezza della copertina compressa in 4 byte little-endian e i dati RLE. Il catalogo `PODCAT01` resta disponibile per i firmware precedenti e come ripiego. La libreria offline legge la copertina direttamente dal pacchetto installato. Il test confronta entrambe le copertine con i pixel decodificati dal pacchetto completo.
