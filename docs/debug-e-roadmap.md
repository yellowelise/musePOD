# musePOD · Debug e roadmap

Verifica locale del 20 dicembre 2026 sulla base `4db8db0`, con SDK `6a1630e3`. Ambiente Windows, Chrome con Playwright, Node 26.12.1 e Debian in WSL 2.

## Problemi riprodotti e corretti

| Prova | Prima | Comportamento verificato dopo la correzione |
|---|---|---|
| Una scheda della console mostra A, il simulatore seleziona B, la scheda cancella A | Sparivano i messaggi di B. Anche il lettore poteva mostrare B con il nome di A. | La console e i due lettori inviano l'ID del modello. Il server restituisce HTTP 409 se è cambiato. La cancellazione richiede sempre l'ID. |
| Cambio modello con una risposta ancora in corso | Il provider poteva completare la richiesta e il server scartava la risposta. | Il server rifiuta il cambio sul POD interessato e la sostituzione o disattivazione del modello occupato. La risposta viene salvata. |
| Selezione del modello immagini con una conferma ritardata di 700 ms | Un invio immediato usava il vecchio modello e svuotava il campo. | Invio sospeso durante il cambio, bozza conservata, nessun invio automatico. Se il successivo aggiornamento del catalogo fallisce, resta il modello confermato. |
| Il simulatore riceve un codice 2FA e perde la rete | Le cifre rimanevano visibili anche dopo la scadenza. | L'interfaccia cancella le cifre al primo errore e applica un timer locale anche se la richiesta successiva resta in attesa. La validità lato server resta invariata. |
| Simulazione in standby con la scheda del browser visibile | 98 fotogrammi in circa 4 secondi, 868.624 byte ciascuno, circa 20,3 MiB/s su localhost. | Zero fotogrammi nello stesso intervallo. I comandi e il risveglio riattivano il rendering. Una richiesta ogni 60 secondi mantiene la sessione, che scadrebbe dopo 90. |

Il dato sul traffico è un campione locale misurato con Resource Timing su Chrome, escluso il passaggio allo standby. Il trasferimento avviene fra browser e simulatore locale.

## Come verificare le correzioni

- **Backend** · `node --test cloud/server.test.mjs` crea un database temporaneo. Il test ritarda la risposta simulata del provider e usa insieme una sessione della console e un client dispositivo.
- **Console** · `node scripts/test-models.cjs` verifica il modello incluso nella richiesta di cancellazione su viewport mobile.
- **Simulatore** · Con server locale attivo, `node scripts/test-cloud.cjs` verifica cambio modello, errori di rete, bozza, cronologia, 2FA e anteprima. `node scripts/test.cjs` controlla anche standby e risveglio e richiede l'installatore locale già generato.
- **Collegamento Python** · In Debian, `python3 scripts/check-live.py` verifica anche che entrambi i lettori inoltrino l'ID esatto, compreso il suffisso di categoria.

La verifica estesa usa il simulatore LVGL compilato e un profilo temporaneo con messaggi, ritratto e video sintetici. Il firmware musePOD `0.2.0+1c9382b7` con 22 giochi è stato compilato per ESP32-S3 con ESP-IDF 6.0 e SDK `6a1630e3`. LVGL segnala ancora funzioni deprecate nella gestione dei flag degli oggetti.

Per distribuire le modifiche, aggiornare insieme backend e console dopo un backup del volume. Ricaricare le schede aperte e riavviare il server Python con il simulatore ricompilato. I vecchi client possono ancora leggere la cronologia attiva senza specificare il modello. Le cancellazioni prive del modello ricevono HTTP 409.

## Stato dei dieci interventi

| # | Intervento | Risultato e verifica |
|---|---|---|
| 1 | Recupero | Il backend deduplica per POD e ID. Dopo una disconnessione, **Recupera ultima risposta** e **Consumi → Recupera** interrogano lo stato. Il test copre una generazione in corso, il riavvio e la cancellazione dei contenuti. In caso di esito incerto il server evita il reinvio automatico. |
| 2 | Spesa | **Consumi** espone chiave, costi, importi mancanti e soglia mensile UTC. SQLite conserva quote e importi al riavvio. La soglia blocca le chiamate successive al raggiungimento del totale noto. Un addebito può superarla. |
| 3 | Modelli sostituiti | **Archivio** elenca le chat del POD anche per i vecchi ID. Lettura ed eliminazione operano sulla conversazione scelta e lasciano intatta la galleria. |
| 4 | Test senza account | [Workflow GitHub Actions](../.github/workflows/musepod.yml) e [profilo sintetico](../scripts/test-profile.py) per CI e sviluppo. Prove eseguite localmente. Il workflow remoto resta da eseguire. |
| 5 | Collaudo fisico | **Diagnostica** include nove prove manuali da esportare con i risultati automatici. I test simulano USB, profilo, perdita di rete, standby e ripristino. Le verifiche fisiche restano aperte per scelta dell’utente. |
| 6 | Diagnostica | Il browser verifica server locale, WSL, simulatore, disponibilità del software Bluetooth, sessione Muse, porte USB autorizzate e console. Il test controlla che il JSON escluda MAC, ID richiesta e contenuti. Se il server locale è spento, usare anche `Verifica WSL.cmd`. |
| 7 | Cronologia | **Carica precedenti** legge 10 coppie alla volta. Il test genera 53 scambi e recupera i 50 più recenti senza duplicati. Il quadrante virtuale mantiene gli ultimi 10. |
| 8 | Canale vocale | Il canale a pagamento richiede un modello audio e una scelta esplicita. Il test segue note sintetiche dal browser al formato PCM, verifica gli header Python e il WAV inviato al provider simulato. Il tasto fisico torna a Muse al riavvio. |
| 9 | Comandi locali | Dal quadrante uno swipe a sinistra apre **Giochi** e **Strumenti**. Il logo apre la scelta del modello. Timer e cronometro restano attivi finché la pagina rimane aperta. Il volume si regola anche dalla ghiera sull’avatar. |
| 10 | Versioni e ripristino | L’installatore confronta i quattro file con il manifest SHA-256. Chrome ha selezionato tre build locali e rifiutato un binario alterato. La verifica riguarda l’integrità dei file. Il ripristino richiede una build precedente disponibile e una nuova installazione USB. Il firmware di fabbrica è escluso. |

## Giochi e prove locali

Il [menu illustrato](images/arcade.png) si apre anche dal [collegamento Arcade](http://127.0.0.1:8765/#arcade) con il server locale attivo. Il test di Eco legge dal display quale spicchio si illumina, tocca il centro e un angolo esterno, poi ripete il segnale e controlla che il turno successivo inizi con lo stesso simbolo. Il test C verifica le quattro direzioni e le zone inattive. In Chrome con tocco simulato a 390 × 844 pixel sono stati provati apertura e ritorno al menu per tutti i giochi.

Il [manuale dei 22 giochi](../README.md#giochi-offline) mostra le schermate del simulatore. La logica C è condivisa da firmware e simulatore. Il test compilato con AddressSanitizer e UndefinedBehaviorSanitizer completa 1.024 labirinti, controlla muri e soglia dell’inclinazione e verifica Tris, Coppie e Luci. Il test in Chrome apre tutti i giochi con le richieste a Muse bloccate, risolve il labirinto leggendo il display, controlla le false partenze in Riflessi e prova gli strumenti. Nel Labirinto verifica lo spostamento della pallina con il pad trascinato dal mouse, le frecce della tastiera e il tocco sul pad mobile. Controlla anche che la pallina si fermi al rilascio.

Per ciascuno dei cinque giochi d’azione, il test C esegue 64 partite vinte e 64 perse. Per i cinque rompicapo ripete le prove con 1.024 semi. Controlla anche salti attraverso la posizione delle ore 12, annullamento delle mosse e solubilità del Solitario. Il test `test-round.cjs` usa il tocco simulato per attraversare le quattro pagine, controllare la ghiera e verificare la risposta dei dieci giochi circolari.

Il test in Chrome controlla le 22 copertine delle quattro pagine confrontando i pixel delle illustrazioni sopra i titoli. Le sei avventure aggiungono 384 vittorie e 384 sconfitte simulate con controlli sulla grafica. `test-adventure.cjs` apre ogni scenario, verifica il movimento e completa Lucciole individuando i bersagli dorati sul display. Dopo la vittoria controlla la stella nel menu. Il firmware alloca in PSRAM due superfici RGB565 da 234 × 234 pixel, per un totale di 219.024 byte, e le libera all’uscita da Arcade. Prestazioni e memoria residua vanno misurate sul dispositivo.

Dalla radice del progetto, con le dipendenze descritte nel README e nel workflow, eseguire in Debian i seguenti comandi. Per la prova della cronologia nativa serve anche cJSON 1.7.x dalla compilazione firmware oppure tramite `CJSON_SOURCE_DIR`.

```sh
bash scripts/simulator.sh
python3 scripts/prepare_firmware.py
python3 scripts/test-pod-history.py
python3 scripts/check-live.py
python3 scripts/check-bluez.py
python3 scripts/check-avatar.py
python3 scripts/test-release.py
gcc -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined scripts/test-games.c -lm -o /tmp/musepod-games-test
/tmp/musepod-games-test
python3 scripts/test-profile.py
```

L’ultimo comando tiene occupata la porta locale 8765 fino a Ctrl+C. In una seconda finestra PowerShell, con Chrome e Playwright Core disponibili, eseguire le prove seguenti. Le ultime due richiedono l’installatore locale generato da `bash scripts/firmware.sh`. La prova di ripristino richiede almeno due versioni diverse già presenti.

```powershell
node --test cloud/*.test.mjs
if ($LASTEXITCODE) { throw 'Backend' }
foreach ($name in 'test-adventure','test-arcade','test-round','test-recovery','test-cloud','test-provider-avatar','test-models','test-pair','test-history','test-motion','test-dial','test-rotation','test-usb','live-test','test','test-install') {
    node "scripts/$name.cjs"
    if ($LASTEXITCODE) { throw $name }
}
```

Le prove non hanno aperto porte seriali, scritto sulla scheda, usato crediti o aggiornato il servizio remoto. Restano da verificare sul dispositivo l’orientamento dell’IMU, il microfono, la radio, l’alimentazione e il ripristino USB. Per la voce su un modello reale occorre anche collaudare il provider scelto.
