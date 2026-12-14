#!/bin/bash
# WSL's kernel looks outside the Debian filesystem when probing the Realtek.
set -euo pipefail
parameter=/sys/module/firmware_class/parameters/path
previous=$(cat "$parameter")
work=$(mktemp -d /mnt/wsl/musepod.XXXXXXXX)
restore() {
    if [[ $(cat "$parameter") == "$work" ]]; then
        # A zero-byte write is ignored. A NUL restores an empty parameter.
        printf '%s\0' "$previous" > "$parameter"
    fi
    rm -f -- "$work/rtl_bt/rtl8922au_fw.bin" "$work/rtl_bt/rtl8922au_config.bin"
    rmdir "$work/rtl_bt" "$work"
}
trap restore EXIT
trap 'exit 0' TERM INT
mkdir "$work/rtl_bt"
cp -L /lib/firmware/rtl_bt/rtl8922au_{fw,config}.bin "$work/rtl_bt/"
printf '%s' "$work" > "$parameter"
systemd-notify --ready
sleep 40
