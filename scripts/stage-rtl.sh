#!/bin/bash
set -euo pipefail
out="$PWD/.tools"
work=$(mktemp -d)
cd "$work"
echo 'deb [signed-by=/usr/share/keyrings/debian-archive-keyring.pgp] https://deb.debian.org/debian trixie non-free-firmware' > firmware.list
opts=(-o Dir::Etc::sourcelist="$work/firmware.list" -o Dir::Etc::sourceparts=- -o Dir::State::lists="$work/lists" -o APT::Sandbox::User="$(id -un)")
mkdir -p lists/partial
apt-get "${opts[@]}" update
apt-get "${opts[@]}" download firmware-realtek
dpkg-deb -x firmware-realtek*.deb unpacked
test -d unpacked/usr/lib/firmware/rtl_bt
cp firmware-realtek*.deb "$out/firmware-realtek.deb"
sha256sum "$out/firmware-realtek.deb"
ls unpacked/usr/lib/firmware/rtl_bt | wc -l
