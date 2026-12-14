#!/bin/bash
set -eo pipefail
echo 'Attendo il controller Realtek in Debian...'
until compgen -G '/sys/class/bluetooth/hci[0-9]*' >/dev/null; do sleep .5; done
lsusb -d 0bda:d922
systemctl start bluetooth
echo 'Attendo la registrazione su BlueZ...'
until controllers=$(bluetoothctl list) && grep -q '^Controller ' <<<"$controllers"; do sleep .5; done
test "$(grep -c '^Controller ' <<<"$controllers")" = 1
until bluetoothctl power on && bluetoothctl show | grep -i 'peripheral'; do sleep 1; done
