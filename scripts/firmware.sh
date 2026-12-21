#!/bin/bash
set -eo pipefail
project="$PWD"
python3 scripts/prepare_firmware.py
cd ~/musepod
source esp-idf/export.sh
cd sdk/esp32
build=build-muse-m5stack-triviapod
# Existing IDF builds keep their saved sdkconfig even after defaults change.
for config in devices/sdkconfig.muse-m5stack-triviapod "$build/sdkconfig"; do
    [ -f "$config" ] || continue
    for feature in CONFIG_MUSE_AVATAR_SYNC CONFIG_MUSE_AVATAR_ANIMATIONS; do
        if ! grep -qx "$feature=y" "$config"; then
            sed -i "/^# $feature is not set$/d; /^$feature=/d" "$config"
            printf '\n%s=y\n' "$feature" >> "$config"
        fi
    done
done
tools/muse/board.sh build triviapod
grep -q '^CONFIG_MUSE_BOARD_M5STACK_TRIVIAPOD=y' "$build/sdkconfig"
grep -qx 'CONFIG_MUSE_AVATAR_SYNC=y' "$build/sdkconfig"
grep -qx 'CONFIG_MUSE_AVATAR_ANIMATIONS=y' "$build/sdkconfig"
grep -qx 'CONFIG_MUSE_AVATAR_ANIMATIONS_PACK=""' "$build/sdkconfig"
if grep -aqE 'mgst_[A-Za-z0-9_-]{43}' "$build/muse-gadget.bin"; then echo 'Token incluso, esportazione annullata'; exit 1; fi
python "$project/scripts/release.py"
