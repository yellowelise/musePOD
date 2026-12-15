# musePOD Console

The hosted service runs the console and device API only. The local simulator, Muse SDK and ESP32 toolchain stay outside the container.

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
- Shared-key usage is opt-in per POD. The in-memory limits are 12 requests per minute per device, 60 per minute across the shared pool and 100 shared requests per device in a 24-hour window. Restarting resets these counters. Set a hard credit limit in OpenRouter for cost control.
- The API serves the local simulator and the ESP32 client. Use an authenticated device for `device`, `choose`, `history` and `chat`. The console uses a separate session cookie. See [server.test.mjs](server.test.mjs) for synthetic examples.
- Run `node --test cloud/server.test.mjs` for isolated tests. Browser tests use `node scripts/test-pair.cjs` and `node scripts/test-cloud.cjs` with the local server running. They stub the external services and never spend credits.
