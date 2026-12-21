# musePOD Console

The hosted service runs the console and device API only. The local simulator, Muse SDK and ESP32 toolchain stay outside the container.

## Local Windows console

Install Node.js 24+ on Windows and use the Debian WSL environment prepared for the simulator and TriviaPOD firmware. Run `python scripts/local_setup.py` once from PowerShell, then start **Avvia musePOD.cmd**. The browser console listens on Windows loopback only. The simulator uses a local helper over stdin and stdout from WSL. Keep the private Windows profile in `%LOCALAPPDATA%\musePOD\localhost` and back it up while the server is stopped. For the simulator, sign in at http://localhost:8766/ with the credentials in `accesso.txt` and the code from **2FA sul POD** at http://127.0.0.1:8765/#muse. Change the password.

## Autonomous board

The default firmware uses verified HTTPS from the board to OpenRouter. Build it with `scripts/firmware.sh`. With an existing configured IDF build you can also run `wsl -d Debian -- bash scripts/local-firmware.sh` for an incremental build in `~/.local/state/musepod/direct/build`. Open http://localhost:8766/diretto in Chrome or Edge and connect the powered board via USB. No console sign-in is required. The configuration page uses Web Serial with browser network connections disabled. It asks the board to validate a dedicated key before saving it in unencrypted NVS. Use a spending limit on that key. Removing the key clears the selection and voice preference too. To revoke access to a lost board revoke the key in OpenRouter.

After setup only the POD and Wi-Fi with Internet are required. The physical selector uses the firmware catalog. Direct turns do not use server-side history, gallery or budgets. Audio for a text-only or image model uses a separate Whisper transcription request first. The server-based board is an optional build with `MUSEPOD_HOSTED=1`. Its pairing protocol and the hosted deployment below are independent from the direct configuration.

## Deploy

1. On a trusted workstation with Node.js 24 or later, generate one bootstrap configuration in a new private directory outside the repository. Replace the sample origin with your own HTTPS origin, without a trailing slash.

   ```sh
   node cloud/bootstrap.mjs "$HOME/.musepod-bootstrap" https://pod.example.org
   ```
2. In Coolify, deploy the root `docker-compose.yaml`. Set the runtime-only variable `POD_CONFIG` to the contents of `config.secret`. Route the HTTPS domain to service `backend`, port 3000. Use a single replica. Check `GET /health`.
3. Place `device.secret` on the administrator's Debian workstation as `~/.local/state/musepod/cloud.json` with permissions 0600. Keep that device credential separate from the password. Use `accesso.txt` for the first sign-in and replace the initial password. A virtual POD on the same host as the login browser offers less separation than a separate physical device.
4. For a different deployment origin, update the URLs in `scripts/cloud_client.py`, `scripts/pod_cloud.c` and `web/index.html` before provisioning new devices or compiling firmware. Do not mix credentials from different installations.

Back up the persistent volume `pod-data` and the original `POD_CONFIG` separately. Use a consistent SQLite backup or stop the service before copying the volume, including any WAL files. A new master key cannot decrypt existing data. The bootstrap password and token hashes seed an empty database only. Restarting the process invalidates sessions and pending codes.

## Operations

- The MAC is an identifier. A random 256-bit bearer credential proves device possession. An enrollment code can be redeemed once within 15 minutes. A password starts a 90-second verification challenge with at most five attempts. A successful verification creates an eight-hour secure browser session.
- OpenRouter keys and message text are encrypted at rest with AES-256-GCM. The server decrypts them for requests. The browser never receives an existing key. Device credentials cannot access administrative routes.
- Shared-key usage is opt-in per POD. SQLite retains generation quotas across restarts. Limits are 12 requests per minute per POD, 60 per minute across the shared pool and 100 pooled requests per POD in a 24-hour window. Sample probes consume quota too.
- **Consumi** reports UTC monthly spending by POD, model and key source, including paid probes. The threshold is in USD and zero disables it. It blocks subsequent requests once reported costs reach it. A final request may exceed the threshold. Unpriced responses are counted separately and interrupted calls may have no reported cost. Use provider-side limits for a hard cap.
- The API serves the local simulator and the ESP32 client. Use an authenticated device for `device`, `choose`, `history`, `image`, `chat`, `voice` and `recover`. The console uses a separate session cookie. See [server.test.mjs](server.test.mjs) for synthetic examples.
- Generate one unique `requestId` per paid turn (16–80 ASCII letters, digits, underscores or hyphens). Supply it in JSON or `X-Pod-Request`. Reusing an ID on the same POD returns its saved state. Query `recover` with that ID after a disconnect. **Consumi** lists the 20 most recent jobs. A restart marks unfinished jobs as `unknown`. Check the gallery and provider before starting a new request. Results link to the original turn and image, so deleting them also removes access through recovery. Job metadata and charge records remain in SQLite.
- For compatible models, `voice` accepts up to 30 seconds of raw 16 kHz mono signed 16-bit little-endian PCM with `application/octet-stream`, `X-Pod-Mac`, `X-Pod-Model`, `X-Pod-Request` and the usual authentication headers. It wraps samples in WAV and sends [audio input](https://openrouter.ai/docs/guides/overview/multimodal/audio) to the selected model. The database keeps a voice-note label and the text response. Raw audio goes to the provider and is not saved in SQLite.
- `history` and the console's `archive` return 10 exchanges per page. Pass the returned `before` cursor until null. The server retains up to 50 pairs per POD and model. The console can list retired models with `archives` and delete a selected chat with `erase`. The gallery has separate retention.
- For read-only history across models, send `{"all":true}` to `history` and include `before` on subsequent pages. Each message includes its model ID. Results are scoped to the authenticated POD. The standalone board keeps its own OpenRouter archive offline.
- Send the selected model ID as `model` for single-model `history`, `chat` and the console's `clear` operation. Legacy history readers may omit it. A mismatched model, or a missing ID on deletion, returns HTTP 409. Refresh the selection before trying again. During a response the server also rejects switching that POD, replacing or disabling the model, and clearing its chat. Update the console and backend together and reload open tabs.
- On the first upgrade the SQLite migration adds the image category once. Image data and prompts are encrypted on the existing volume. Each POD can keep 30 raster images up to 6 MiB each. A full gallery rejects new requests before billing. Allow space for base64 expansion, SQLite and backups. Generation is limited to three requests per minute per device.
- The superadmin can run paid sample probes with the current POD’s active key. Text probes check one expected answer and repeat the task with [structured output](https://openrouter.ai/docs/guides/features/structured-outputs) or a JSON prompt. This is a sample check, not a quality guarantee. [Reasoning effort](https://openrouter.ai/docs/guides/best-practices/reasoning-tokens) follows the catalog. Image probes validate the [image response](https://openrouter.ai/docs/guides/overview/multimodal/image-generation) and discard it.
- Run `node --test cloud/*.test.mjs` from the repository root for isolated tests. With the synthetic local server running, use `node scripts/test-pair.cjs`, `node scripts/test-cloud.cjs`, `node scripts/test-recovery.cjs` and `node scripts/test-models.cjs`. They stub the external services and never spend credits.
