#!/bin/bash
set -euo pipefail
cd /rr/nx
export PATH="$DEVKITPRO/tools/bin:$DEVKITARM/bin:$PATH"
cp -r /refs/libnx32/prefix/* "$DEVKITPRO/libnx32/"
bash shaders.sh
flags=(-march=armv8-a+crc+crypto -mtune=cortex-a57 -mfloat-abi=softfp -mfpu=neon-fp-armv8 -mtp=soft -fPIC -ftls-model=local-exec -O2 -D__SWITCH__ -I/refs/deko3d/include -I"$DEVKITPRO/libnx32/include")
arm-none-eabi-gcc --version
arm-none-eabi-gcc "${flags[@]}" -Wall -Werror -Iout -c main.c -o out/main.o
arm-none-eabi-g++ "${flags[@]}" -specs="$DEVKITPRO/libnx32/switch32.specs" out/main.o /refs/deko3d/lib/libdeko3d.a -L"$DEVKITPRO/libnx32/lib" -Lout/pic -lnx -lm -o out/triangle.elf
arm-none-eabi-readelf -hA out/triangle.elf
elf2nso out/triangle.elf out/triangle.nso
python3 /rr/nx/pack.py
for unit in main draw params gx_output mesh frame; do
    arm-none-eabi-gcc "${flags[@]}" -Wall -Werror -DNX_CHECKER -I../port/include -Iout -c "$unit.c" -o "out/check-$unit.o"
done
arm-none-eabi-g++ "${flags[@]}" -specs="$DEVKITPRO/libnx32/switch32.specs" out/check-{main,draw,params,gx_output,mesh,frame}.o /refs/deko3d/lib/libdeko3d.a -L"$DEVKITPRO/libnx32/lib" -Lout/pic -lnx -lm -o out/checker.elf
elf2nso out/checker.elf out/checker.nso
PROBE=checker python3 pack.py
arm-none-eabi-gcc "${flags[@]}" -Wall -Werror -DNX_CHECKER -DNX_BACKEND -I../port/include -Iout -c main.c -o out/backend.o
