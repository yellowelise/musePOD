#!/bin/bash
set -eo pipefail
root="$HOME/musepod"
mkdir -p "$root"
if [ ! -d "$root/sdk" ]; then git clone -q --no-local sdk "$root/sdk"; fi
python3 scripts/prepare.py
cmake -S "$root/sdk/esp32/simulator" -B "$root/sim" -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build "$root/sim" --target muse_simulator -j8
cp "$root/sim/muse_simulator" scripts/muse_simulator.new
mv scripts/muse_simulator.new scripts/muse_simulator
