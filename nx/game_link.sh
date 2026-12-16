#!/bin/bash
set -euo pipefail
cd /rr/nx/out
export PATH="$DEVKITARM/bin:$PATH"
cp -r /refs/libnx32/prefix/* "$DEVKITPRO/libnx32/"
arm-none-eabi-g++ -march=armv8-a+crc+crypto -mfloat-abi=softfp -mfpu=neon-fp-armv8 -mtp=soft -fPIC -ftls-model=local-exec -specs="$DEVKITPRO/libnx32/switch32.specs" local/services/mapped.o -L/refs/libnx32/prefix/lib -Lpic -Wl,--no-demangle,--start-group /refs/deko3d/lib/libdeko3d.a -Llocal/codecs -lfreetype -lpng -lz -lnx -lstdc++ -lm -lc -lsysbase -lgcc -Wl,--end-group -o local/RoadRage-NX.elf
