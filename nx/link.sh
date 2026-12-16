#!/bin/bash
set -euo pipefail
cd /rr/nx/out
export PATH="$DEVKITARM/bin:$PATH"
d=local/services
arm-none-eabi-gcc -march=armv8-a+crc+crypto -mfloat-abi=softfp -mfpu=neon-fp-armv8 -mtp=soft -fPIC -c local/pal_data.c -o "$d/pal_data.o"
arm-none-eabi-gcc -march=armv8-a+crc+crypto -mfloat-abi=softfp -mfpu=neon-fp-armv8 -c local/layouts.S -o "$d/layouts.o"
arm-none-eabi-ld -r "$d/engine.o" "$d/pal_data.o" "$d/layouts.o" @local/aliases.ldargs -o "$d/mapped.o"
arm-none-eabi-nm -u "$d/mapped.o" >mapped_pending.txt
arm-none-eabi-ld -r "$d/mapped.o" -L/refs/libnx32/prefix/lib -Lpic -L"$DEVKITARM/arm-none-eabi/lib" -L"$(dirname "$(arm-none-eabi-gcc -print-libgcc-file-name)")" --start-group /refs/deko3d/lib/libdeko3d.a -Llocal/codecs -lfreetype -lpng -lz -lnx -lstdc++ -lm -lc -lsysbase -lgcc --end-group -o "$d/linked.o"
arm-none-eabi-nm -u "$d/linked.o" >linked_pending.txt
wc -l whole_pending.txt engine_pending.txt mapped_pending.txt linked_pending.txt
