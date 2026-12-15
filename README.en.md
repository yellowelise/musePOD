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

The small icons along the edge mark the physical buttons. Press the yellow button to mute or unmute the speaker. With sound on, up to six lines of text fit below the avatar.

## Touch bezel

Start near the edge of the display and trace the circle with your finger. In the simulator, hold the left mouse button while dragging. A turquoise arc follows the gesture. Swipe horizontally across the center to switch screens.

| Avatar | History | Settings |
|:---:|:---:|:---:|
| ![Volume raised to 85%](docs/images/dial-volume.png) | ![Reading the previous message](docs/images/dial-history.png) | ![Highlighted settings row](docs/images/dial-settings.png) |
| Clockwise raises the volume, counterclockwise lowers it | Clockwise for newer messages, counterclockwise for older ones | Clockwise moves down, counterclockwise moves up |

A quarter turn adjusts the volume by 25 percentage points. At zero the speaker mutes. In lists, each 30° advances one item. Tap the highlighted option to open it. Turning the bezel alone leaves settings unchanged.

## Chat history on the dial

From the avatar, **swipe or drag to the right**. The first page shows the latest message. Tap **Prima** for older messages, **Dopo** for newer ones and the circular arrow to refresh. Scroll vertically to read a long message.

| Swipe right once | Swipe right twice | Swipe left once | Offline scenario |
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
sudo apt install -y git build-essential cmake ninja-build python3 python3-venv python3-dbus python3-gi python3-pil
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

**Muse is the default provider.** The [console](https://pod.pubblica.app/) manages devices and AI models. The simulator still runs locally. A MAC identifies a POD. Sign-in requires a password and a one-time code from the paired POD.

1. Find the virtual MAC under **Il mio Muse**. On a board running the updated firmware, read the Wi-Fi MAC under **AI / 2FA** or on the [USB setup page](https://pod.pubblica.app/#usb).
2. The superadmin registers the MAC under **Dispositivi** and gives the owner an initial password and a pairing code. Enter the code in the simulator or via USB within 15 minutes.
3. Sign in with the MAC and password. Click **2FA sul POD** in the simulator or swipe right on the board and tap **AI / 2FA**. Enter the six digits within 90 seconds. Change the initial password under **Dispositivi**.
4. Under **Chiavi**, add a private OpenRouter key if desired. The POD key takes priority, followed by the account key, then the system key if authorized by the superadmin. A rejected key does not trigger a retry with a different key.
5. Select a model under **Il mio POD** or in the simulator. The superadmin manages the catalog under **Modelli AI**. Disabling a model returns affected PODs to Muse.

Under **Modelli AI → Modifica e prova**, replace a category’s model, edit its instructions and select a supported reasoning effort. The paid test sends a category example twice, once in plain text and once as JSON. It checks the answer and schema and reports latency and cost when available. Saving a replacement moves affected PODs to the new model with a separate chat. The bottom-right badge shows the selected engine or OpenRouter for brands without a dedicated icon.

Select **Immagini → FLUX.2 Klein 4B** and send a description from the console, simulator or USB chat. Each request generates a paid image. Tap the dial preview to return to the avatar. The physical board shows a confirmation. Open **Galleria** to view, download or delete up to 30 images per POD. The admin test discards its sample image.

The physical voice button and native history reader still use Muse. The board badge refreshes on **AI / 2FA** or a USB text turn. The virtual reader shows the last 10 exchanges for the selected model. The server keeps up to 50 encrypted exchanges per POD and model, using the last four as text context. Clearing a chat in the console leaves the gallery intact. Muse conversations stay separate. See the [backend deployment guide](cloud/README.md).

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

Run `bash scripts/firmware.sh` to generate the firmware and the [local installer](http://127.0.0.1:8765/install/). With the server running, connect the board with a USB data cable, check the selected model and click **Connect & install** in Chrome or Edge.

> **Flashing replaces the existing firmware.** When updating a configured POD, leave full erase disabled to keep pairing and Wi-Fi settings. Your PC and the board have separate identities and pair independently.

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

The simulator stores pairing credentials in `~/.local/state/musepod` inside Debian. Keep this directory, tokens, private conversations and personal logs out of issue reports. The Muse reader does not create a permanent local chat archive. When using OpenRouter, messages and context pass through the backend, OpenRouter and the selected model provider.

Independent project built on Meta’s [Muse Gadget SDK](https://github.com/facebookincubator/muse-gadget-sdk/tree/6a1630e38ee1444b648beea70b02a2ef10bc9ac1) ([Apache 2.0](https://github.com/facebookincubator/muse-gadget-sdk/blob/6a1630e38ee1444b648beea70b02a2ef10bc9ac1/LICENSE)). The enclosure and controls draw on AIgor. See the [simulator’s third-party notices](https://github.com/facebookincubator/muse-gadget-sdk/blob/6a1630e38ee1444b648beea70b02a2ef10bc9ac1/esp32/simulator/THIRD_PARTY.md) and the [Nunito license](web/OFL.txt).
