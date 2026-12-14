#!/bin/bash
set -eo pipefail
out="$PWD/web/install"
python3 scripts/prepare_firmware.py
cd ~/musepod
source esp-idf/export.sh
cd sdk/esp32
tools/muse/board.sh build triviapod
build=build-muse-m5stack-triviapod
grep -q '^CONFIG_MUSE_BOARD_M5STACK_TRIVIAPOD=y' "$build/sdkconfig"
if grep -aqE 'mgst_[A-Za-z0-9_-]{43}' "$build/muse-gadget.bin"; then echo 'Token incluso, esportazione annullata'; exit 1; fi
cd ../web-flasher
mkdir -p "$out/vendor"
cp index.html *.js "$out/"
cp -r vendor/esp-web-tools "$out/vendor/"
cp ../LICENSE "$out/"
echo '[{"board":"muse-m5stack-triviapod","name":"M5Stack TriviaPOD (experimental)","usb":["303a:1001"]}]' > "$out/boards.json"
printf '{"commit":"%s"}\n' "$(git rev-parse HEAD)" > "$out/build.json"
python make_manifest.py "../esp32/$build" "$out/firmware/muse-m5stack-triviapod" "Muse Gadget - M5Stack TriviaPOD"
