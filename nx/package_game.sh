#!/bin/bash
set -euo pipefail
cd /rr
export PATH="$DEVKITARM/bin:$PATH"
export PROBE=RoadRage-NX
export PROGRAM_ID=${PROGRAM_ID:-0x0100F12345678000}
rm -f nx/out/RoadRage-NX.{elf,nso,nsp}
bash nx/game_link.sh
cd nx/out
test -z "$(arm-none-eabi-nm -u local/RoadRage-NX.elf)"
cp local/RoadRage-NX.elf .
elf2nso RoadRage-NX.elf RoadRage-NX.nso
python3 ../pack.py
