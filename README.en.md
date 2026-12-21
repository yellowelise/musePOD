<h1 align="center">musePOD</h1>
<p align="center"><strong>Your Muse on a 466 × 466 round display</strong></p>
<p align="center"><a href="README.md">Italiano</a> · <strong>English</strong></p>

![The musePOD simulator with the round display, pixel avatar and demo controls](docs/images/overview.png)

Try the **M5Stack TriviaPOD** in your browser, talk to Muse and swipe through recent messages on the dial. Start with simulated replies without a board, an account or microphone access. If you have a physical TriviaPOD, you can also build the Wi-Fi firmware and use it with your PC turned off.

[Quick start](#quick-start) · [Chat history](#chat-history-on-the-dial) · [Pairing](#connect-your-muse) · [Firmware](#physical-triviapod) · [Development](#development)

## A conversation on the dial

| Idle | Listening | Reply |
|:---:|:---:|:---:|
| ![Resting avatar](docs/images/home.png) | ![Avatar listening while the blue button is held](docs/images/listen.png) | ![Smaller avatar above the reply text](docs/images/reply.png) |

In **Simulazione** (demo mode), hold the blue button or the space bar. Release it to see the sample reply. Try changing the text, adjusting the simulated battery level or switching to the offline scenario. Press **A** to toggle sound and **P** for standby.

The icons along the edge mark the physical buttons. Press the yellow button to mute or unmute the speaker. When Muse or an OpenRouter model replies, the avatar shrinks and the text follows the curve of the display. Longer replies advance automatically to the next page.

To pause a reply, hold your finger still on the screen. The current page stays visible until you lift your finger, then the timer resumes with the time it had left. In the simulator, click and hold the watch face.

Choose the reply font size in **Display → Text size**. This setting applies whether the speaker is on or muted. The default **Small** fits 9 lines per page. **Extra small** fits 10, **Medium** fits 7, **Large** fits 5, and **Extra large** fits 4.

## Offline games

On the physical POD with standalone firmware, **swipe left** from the watch face. Open **Store** to install games and tools from the [shared catalog](https://store-pod.pubblica.app/) over Wi-Fi. Open **Le mie app** to run installed apps offline or remove them. Swipe left again for settings. See the [Italian Lua guide](docs/app-lua.md) for updates and personal scripts.

### Store in the simulator

Open [Store and installed apps](http://localhost:8765/#apps) or swipe left on the watch face. The simulator uses the same illustrated catalog and Lua runtime as the firmware. Its library persists in `~/.local/state/musepod/simulator/.podstore` in Debian and is separate from the physical POD. The [USB console](http://localhost:8766/diretto) manages the device.

### Classic Arcade

[Open classic Arcade](http://127.0.0.1:8765/#arcade) to try the built-in games described below. Controls and artwork may differ in the Lua versions.

Use the side arrows to browse **22 games**. The four dots under the title show your current page. **Menu** returns to the same page.

| Adventures | Classics | Action | Puzzles |
|---|---|---|---|
| ![Illustrated adventures](docs/images/arcade.png) | ![Classics](docs/images/arcade-classics.png) | ![Action games](docs/images/arcade-action.png) | ![Circular puzzles](docs/images/arcade-puzzles.png) |

### Avventure

Start each adventure with three hearts. Win to earn a gold star on its cover. Stars last until the POD or simulator session restarts. Tap the scene after a round to replay.

| Bosco | Laguna | Cosmo |
|---|---|---|
| ![Fox at sunset](docs/images/arcade-bosco.png) | ![Fish and coral](docs/images/arcade-laguna.png) | ![Shuttle in space](docs/images/arcade-cosmo.png) |
| **Lucciole** | **Slalom** | **Totem** |
| ![Frog in a moonlit pond](docs/images/arcade-lucciole.png) | ![Penguin on skis](docs/images/arcade-slalom.png) | ![Tower by the volcano](docs/images/arcade-totem.png) |

- In **Bosco**, tap to help the fox jump ten stumps as the pace increases.
- In **Laguna**, tap to swim upward and guide the fish through seven gaps in the reef.
- In **Cosmo**, tap incoming meteors to destroy twelve before they reach the shuttle.
- In **Lucciole**, catch twelve golden fireflies before each timer runs out. Avoid purple ones.
- In **Slalom**, tap left, center or right to steer the penguin through ten star gates.
- In **Totem**, tap to stack ten sliding blocks. Overhanging portions fall away.

### Azione

- **Orbita**. Tap the dial when the white comet enters the green zone. Score eight hits as the direction reverses.
- **Scudo**. Tap or drag along the rim to shield the planet from ten meteors.
- **Rimbalzo**. Tap the rim to serve along the dotted path. Move your paddle around the dial for ten saves. Serve again after a miss.
- **Corsie**. Tap to start, then tap to change lanes. Collect twelve stars while avoiding crosses.
- **Spilli**. Tap to place eight pins from below into a spinning wheel, avoiding existing pins.

### Rompicapo

- **Anelli**. Align all gaps at twelve. Each tap also turns the next ring inward. Start with the outer ring.
- **Nodi**. Tap two stars to swap them. Untangle the lines so they follow the perimeter.
- **Memoria**. Memorize the numbers. Touching 1 hides the rest. Continue in order up to 8.
- **Solitario**. Select a marble and tap a highlighted star to jump and remove an adjacent marble. Leave only one. Tap the center to undo.
- **Sonar**. Find the hidden star within eight taps. Each tap draws a circle passing through the star. Try the intersections of the last two circles.

### Classics

| Tic-tac-toe | Eco | Maze |
|---|---|---|
| ![Tic-tac-toe against the POD](docs/images/arcade-tris.png) | ![Four colored slices](docs/images/arcade-eco.png) | ![Maze with a yellow star](docs/images/arcade-maze.png) |
| **Pairs** | **Lights** | **Reflexes** |
| ![Illustrated cards](docs/images/arcade-pairs.png) | ![Light bulbs](docs/images/arcade-lights.png) | ![Lightning target](docs/images/arcade-reflex.png) |

- In **Tris**, play X against the POD. In **Eco**, tap the four slices in the order they flash. The star, heart, moon and lightning bolt distinguish the slices. The center shows the round, up to 24.
- In **Labirinto**, tilt the POD or tap in the desired direction relative to the ball to reach the yellow star. In the simulator, drag the blue stick or use the arrow keys. Release to return to the center.
- In **Coppie**, match six pairs of icons. In **Luci**, switch off every light by toggling a bulb and its horizontal and vertical neighbors.
- In **Riflessi**, wait for the green **Ora!** signal and tap the center to measure your reaction time.

Press **Reset** to restart or **Menu** to leave. **Strumenti** includes a timer with 10-second increments, stopwatch, volume and voice settings. Keep the timer or stopwatch page open while using it. Standby closes the game or tool. **Diagnostica** includes a hardware checklist and a downloadable report.

## Touch bezel

Start near the edge of the display and trace the circle with your finger. In the simulator, hold the left mouse button while dragging. A turquoise arc follows the gesture. Swipe horizontally across the center to switch screens.

| Avatar | History | Settings |
|:---:|:---:|:---:|
| ![Volume raised to 85%](docs/images/dial-volume.png) | ![Reading the previous message](docs/images/dial-history.png) | ![Highlighted settings row](docs/images/dial-settings.png) |
| Clockwise raises the volume, counterclockwise lowers it | Clockwise for newer messages, counterclockwise for older ones | Clockwise moves down, counterclockwise moves up |

A quarter turn adjusts the volume by 25 percentage points. At zero the speaker mutes. In lists, each 30° advances one item. Tap the highlighted option to open it. Turning the bezel alone leaves settings unchanged.

## Chat history on the dial

From the avatar, **swipe or drag to the right**. The first page shows the latest message. Tap **Prima** for older messages, **Dopo** for newer ones and the circular arrow to refresh. Scroll vertically to read a long message.

| Swipe right once | Swipe right twice | Swipe left twice | Offline scenario |
|:---:|:---:|:---:|:---:|
| ![Chat reader with a sample message](docs/images/history.png) | ![Simulated device status](docs/images/status.png) | ![Sound and display settings](docs/images/settings.png) | ![Wi-Fi unavailable warning](docs/images/offline.png) |
| Chat | Status | Settings | Senza rete |

In **Il mio Muse** (My Muse), choose **POD** for the simulator’s conversation or **Principale** for the main chat in the phone app. The dial shows up to 20 messages. Open **Cronologia** in the sidebar to search loaded text or fetch older messages. All screenshots in this guide use demo data.

## Quick start

The tested setup uses **Windows, Python 3.13, Git, WSL 2 with Debian 13, and Chrome or Edge**. The first build needs an internet connection to download dependencies. The web interface is in Italian.

**1.** In PowerShell, clone the project with the Muse Gadget SDK and enter Debian.

```powershell
git clone --recurse-submodules https://github.com/yellowelise/musePOD.git
cd musePOD
wsl -d Debian
```

**2.** In the Debian shell, run these commands from the project directory to install dependencies and build the simulator.

```bash
sudo apt update
sudo apt install -y git build-essential cmake ninja-build python3 python3-venv python3-dbus python3-gi python3-pil libssl-dev curl
python3 -m venv ~/musepod/chat
~/musepod/chat/bin/python -m pip install -r scripts/linux-requirements.txt
bash scripts/simulator.sh
exit
```

**3.** In Windows, double-click **Avvia musePOD.cmd**. Keep the server window open and select [Simulazione](http://127.0.0.1:8765/#demo). On subsequent launches you only need the `.cmd` file.

> If `sdk` is empty, run `git submodule update --init --recursive` in PowerShell. The build uses a separate SDK checkout in `~/musepod/sdk` inside Debian.

## Connect your Muse

To pair your PC, install the Windows Bluetooth dependencies in PowerShell from the project root.

```powershell
python -m venv .tools\ble
.\.tools\ble\Scripts\python.exe -m pip install -r scripts\windows-requirements.txt
```

1. Turn on Bluetooth on both the PC and the phone. Enable community devices in the developer settings of the Muse app.
2. Open [Il mio Muse](http://127.0.0.1:8765/#muse), enter your [personal SDK token](https://gadgets.muse.ai/settings/sdk-tokens) in the local form and click **Avvia abbinamento**.
3. When **BLE WINDOWS** appears, open **Devices → Add Device** in the app within three minutes. Windows may advertise the PC name instead of MuseGadget.
4. Wait for **Muse connesso**. Type a message or hold the blue button to record a voice note. Releasing the button or reaching the 30-second limit sends the audio to Muse.

In **Aspetto e animazioni**, choose a theme and adjust the avatar from 50% to 100%. The default is 75%. **Sincronizza** refreshes the name, color, portrait and available animations. While Muse is connected, the simulator keeps your avatar and animations when you switch to an OpenRouter model. The portrait stays in the simulator and is never sent to the model. Following activity from the phone is optional and starts off.

## Multi-user console and OpenRouter

**Muse approvals.** For an action requested by voice note or text, open the conversation in the Muse phone app, check the action, recipients and content, then approve or deny it. A new “yes” message can sit in the queue. Switching modes does not move an existing approval into a call.

For a new request on accounts with calling enabled, tap the logo on the physical POD and choose **Muse Live**. Hold **blue** to talk, release to listen and hold blue again to answer a spoken approval prompt during the same call. Wait for the outcome. **Yellow** ends the call and does not itself decline the request. Select **Muse** to return to voice notes. Live calling is experimental. The simulator and USB chat still require the phone app for approvals.

**Muse Live playback.** Swipe left from the avatar on the physical POD, install **Voce** from **Store** and select **Le mie app → Voce → Apri**. Use the arrows to choose **Originale**, **Calda**, **Profonda**, **Chiara** or **Acuta**. **Ascolta** previews the effect offline using the SDK sample recording. The actual call may sound different. Tap **Salva** to use the setting on future calls, including after a restart. Choose **Originale** and save to bypass processing. The filter shifts the pitch of incoming speech on the board. It leaves the Muse speaker identity, microphone, voice notes and simulator unchanged.

### Standalone TriviaPOD

The default hardware firmware connects directly to OpenRouter over HTTPS. With a local profile, run **Avvia musePOD.cmd**, open [OpenRouter diretto](http://localhost:8766/diretto) in Chrome or Edge and connect the board over USB. Use a dedicated API key with a spending limit. The board verifies the key over Wi-Fi and stores it in unencrypted flash. The same page lets you replace or remove it.

You can switch off the PC. Tap the logo to choose a model, then hold the blue button to speak. The choice persists after reboot. Gemini accepts audio directly. Other models use Whisper on OpenRouter first, so transcription and generation are billed separately. Image responses up to 768 KiB encoded are displayed on the board. The onboard catalog ships with the firmware. Direct requests are independent and bypass console history, budgets and gallery.

Swipe right from the avatar for up to 20 public Muse messages alongside locally saved OpenRouter exchanges. Each message identifies the model. The board keeps up to 10 text exchanges and 4 image exchanges in unencrypted flash, subject to available space. The oldest exchange of the same kind is replaced when full. Each message holds up to 4,095 bytes. Direct Gemini audio appears as “Nota vocale”. Audio is discarded. Changing the key preserves the archive.

Tap the green FLUX reply to reopen a saved JPEG (up to 576 KiB). Tap again to close the preview or wait 60 seconds. To keep the original file, connect over USB at [OpenRouter diretto](http://localhost:8766/diretto) and press **Scarica immagine aperta** while the unlocked POD displays the picture. Preview-only images and those shown by previous standalone firmware cannot be retrieved from the board.

### Simulator and optional hosted firmware

**Muse is the default provider.** The following instructions cover the simulator and the optional `MUSEPOD_HOSTED=1` build. The [console](https://pod.pubblica.app/) manages devices and AI models. A MAC identifies a POD. Sign-in requires a password and a one-time code from the paired POD.

1. Find the virtual MAC under **Il mio Muse**. On a board running the updated firmware, read the Wi-Fi MAC under **AI / 2FA** or on the [USB setup page](https://pod.pubblica.app/#usb).
2. If you have an account, enter the MAC under **Dispositivi → Registra POD** and choose **Fisico** for a physical board. If you see **Spazio**, select **Il mio account**. For a new account, ask the superadmin to register it and provide an initial password. Enter the pairing code in the simulator or via USB within 15 minutes.
3. Sign in with the MAC and password. Click **2FA sul POD** in the simulator or swipe right on the board and tap **AI / 2FA**. Enter the six digits within 90 seconds. Change the initial password under **Dispositivi**.
4. Under **Chiavi**, add a private OpenRouter key if desired. The POD key takes priority, followed by the account key, then the system key if authorized by the superadmin. A rejected key does not trigger a retry with a different key.
5. Tap the **bottom-right logo** on the dial. A check mark identifies the current model. Use the arrows to browse enabled models and tap a name to select it. Keys stay on the server. You can also select a model under **Il mio POD** or in the simulator. The superadmin manages the catalog under **Modelli AI**. Disabling a model returns affected PODs to Muse.

Under **Modelli AI → Modifica e prova**, replace a category’s model, edit its instructions and select a supported reasoning effort. The paid test sends a category example twice, once in plain text and once as JSON. It checks the answer and schema and reports latency and cost when available. Saving a replacement moves affected PODs to the new model with a separate chat. The bottom-right badge shows the selected engine or OpenRouter for brands without a dedicated icon.

Select **Immagini → FLUX.2 Klein 4B** and send a description from the console, simulator or USB chat. Each request generates a paid image. Tap the dial preview to return to the avatar. The physical board shows a confirmation. Open **Galleria** to view, download or delete up to 30 images per POD. The admin test discards its sample image.

The physical voice button defaults to Muse at boot. To opt into paid voice notes, select an audio input model, refresh **AI / 2FA**, then select **Le mie app → Voce → Apri → Attiva note a pagamento**. Check the destination and return to the avatar before holding the blue button. In the simulator enable the voice checkbox under **Il mio Muse**. The native board history reader still uses Muse.

Open **Consumi** to review monthly costs, set a threshold and recover recent requests. The threshold blocks further requests once reported costs reach it. The last call may exceed it and costs can be missing. After a disconnect, use **Recupera ultima risposta** in the simulator or **Recupera** in the console before resending.

The virtual dial shows the last 20 messages. Search the simulator’s Muse and OpenRouter chat by text or model under **Cronologia → POD**. In the console, **Archivio → Storico unico** combines all OpenRouter models. The backend retains up to 50 encrypted exchanges per POD and model. The last four for that model provide text context. You can delete chats individually, including retired models. The gallery stays intact. See the [backend deployment guide](cloud/README.md).

<details>
<summary>Android cannot find the PC</summary>

Some Windows adapters send an incomplete Bluetooth advertisement. If you already have a paired TriviaPOD online, choose **Usa TriviaPOD via USB** to chat through the board.

The optional BlueZ trial targets a single Realtek `0bda:d922` adapter. The scripts need usbipd-win, the signed `.tools/usbipd-win_5.3.0_x64.msi` installer, BlueZ, systemd, usbutils and RTL8922AU firmware in Debian. **Verifica WSL.cmd** runs preliminary checks. After confirmation, **Prova Bluetooth Linux.cmd** temporarily transfers the adapter to Debian. Bluetooth accessories disconnect during the trial. Use a keyboard and mouse that work without Bluetooth, and keep the window open until the adapter returns to Windows.

</details>

## Physical TriviaPOD

The experimental firmware targets the **M5Stack TriviaPOD with ESP32-S3**. The desktop simulator runs the C interface with LVGL and SDL. Radio, battery and sensor behavior still need testing on the board.

After building the simulator, set up **ESP-IDF v6.0.3** in `~/musepod/esp-idf`. If you still need to install ESP-IDF, run these commands in Debian from the project root.

```bash
git clone --recursive --branch v6.0.3 https://github.com/espressif/esp-idf.git ~/musepod/esp-idf
~/musepod/esp-idf/install.sh esp32s3
```

Run `bash scripts/firmware.sh` to generate the firmware and the [local installer](http://127.0.0.1:8765/install/). Building leaves the device untouched. Check the musePOD and SDK versions in Chrome or Edge. The installer checks all four SHA-256 digests before enabling **Connect & install**. **Ripristina precedente** selects a previous local build when available. Factory firmware is outside this rollback mechanism.

> **Flashing replaces the existing firmware.** When updating a configured POD, leave full erase disabled to keep pairing and Wi-Fi settings. Your PC and the board have separate identities and pair independently.

**Personal avatar on the POD.** After pairing, open **Settings → Avatar** on the device. Tap **Source** to switch from **Built-in** to **My Muse**. With the POD online and the screen awake, tap **Refresh now** and wait for **Up to date**. The POD prefers dark artwork and fades the portrait into a circle. It saves the portrait for offline use and checks for updates every 15 minutes while awake and online.

If you see **Up to date (not saved)**, the portrait stays in memory only until reboot. After the first installation, the `files` partition may still contain factory data. The firmware only initializes blank partitions. Verify the backup and the device’s partition table before making any changes.

**Animations over USB.** The PC converts available idle, working and waking clips. The POD stores and plays them without a PC. Sync the clips again after an avatar or identity change. With the POD online and the USB port free, run these commands in PowerShell, replacing `COM3` with your POD’s port.

```powershell
python -m venv .tools\pod-backup
.\.tools\pod-backup\Scripts\python.exe -m pip install pyserial imageio-ffmpeg
.\.tools\pod-backup\Scripts\python.exe scripts\sync-pod-motion.py --port COM3
```

The transfer uses the existing paired session and requires an idle clip. Personal assets stay separate from the firmware. Playback pauses during swipes and when audio takes priority.

On the physical POD, swipe right to read your **main chat** over Wi-Fi. The reader keeps up to 20 messages in RAM and clears them on exit or standby. Displayed text is limited to about 4 KB per message. Very large responses may exceed the device transport limit. The reader has passed LVGL tests with synthetic messages. Hardware verification is still pending.

## Development

| Command | Environment | Coverage |
|---|---|---|
| `python3 scripts/check-avatar.py` | Debian | Synthetic portrait and synchronization |
| `python3 scripts/test-pod-history.py` | Debian, after both builds | Firmware gestures and chat history |
| `node scripts/test-dial.cjs` | Windows, paired Muse | Navigation with messages in both chats |
| `node scripts/test-rotation.cjs` | Windows, local server running | Bezel, volume, history and settings with mouse and simulated touch |
| `node scripts/screenshots.cjs` | Windows, local server running | Regenerate the demo screenshots |

For the Node scripts, install Chrome and run `npm install --prefix .tools playwright-core`. The simulator uses the StopWatch profile adapted to the TriviaPOD. The scripts in `scripts/` apply the changes to the Linux SDK checkout.

### Data and credits

The simulator stores pairing credentials in `~/.local/state/musepod` inside Debian. Keep this directory, tokens, private conversations and personal logs out of issue reports. The Muse reader does not create a permanent local chat archive. Standalone requests go directly to OpenRouter and are saved on the board. The simulator also sends OpenRouter requests through the console backend.

Independent project built on Meta’s [Muse Gadget SDK](https://github.com/facebookincubator/muse-gadget-sdk/tree/6a1630e38ee1444b648beea70b02a2ef10bc9ac1) ([Apache 2.0](https://github.com/facebookincubator/muse-gadget-sdk/blob/6a1630e38ee1444b648beea70b02a2ef10bc9ac1/LICENSE)). The enclosure and controls draw on AIgor. See the [simulator’s third-party notices](https://github.com/facebookincubator/muse-gadget-sdk/blob/6a1630e38ee1444b648beea70b02a2ef10bc9ac1/esp32/simulator/THIRD_PARTY.md) and the [Nunito license](web/OFL.txt).
