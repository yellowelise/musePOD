#!/bin/bash
set -eo pipefail
unset MUSEPOD_HOSTED
python3 scripts/prepare_firmware.py
cd ~/musepod
source esp-idf/export.sh
cd sdk/esp32
build=build-muse-m5stack-triviapod
grep -qx 'CONFIG_MUSE_AVATAR_SYNC=y' "$build/sdkconfig"
grep -qx 'CONFIG_MUSE_AVATAR_ANIMATIONS=y' "$build/sdkconfig"
grep -qx 'CONFIG_MUSE_BOARD_M5STACK_TRIVIAPOD=y' "$build/sdkconfig"
ninja -C "$build" > "$build/pod-local-build.log" 2>&1 || { tail -12 "$build/pod-local-build.log"; exit 1; }
python - "$build/muse-gadget.bin" <<'PY'
import sys, re
from pathlib import Path
app = Path(sys.argv[1]).read_bytes()
# mbedTLS includes the BEGIN/END strings themselves for the PEM parser.
if re.search(rb'mgst_[A-Za-z0-9_-]{43}|-----BEGIN [A-Z ]*PRIVATE KEY-----\s+[a-zA-Z0-9+/=\r\n]{64}', app):
    raise SystemExit('Controlla le credenziali')
if b'pod.pubblica.app' in app.replace(b'https://store-pod.pubblica.app/v1/',b'') or b':8768/api/' in app or b'localhost:' in app:
    raise SystemExit('Endpoint non locale')
PY
grep -aq 'https://openrouter.ai/api/v1/chat/completions' "$build/muse-gadget.bin"
python ../web-flasher/make_manifest.py "$build" "$HOME/.local/state/musepod/direct/build" 'Muse Gadget - M5Stack TriviaPOD'
echo "Build autonoma pronta"
