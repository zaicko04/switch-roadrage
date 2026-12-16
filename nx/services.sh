#!/bin/bash
set -euo pipefail
cd /rr
export PATH="$DEVKITARM/bin:$PATH"
cp -r /refs/libnx32/prefix/* "$DEVKITPRO/libnx32/"
out=nx/out/local/services
mkdir -p "$out"
flags=(-march=armv8-a+crc+crypto -mtune=cortex-a57 -mfloat-abi=softfp -mfpu=neon-fp-armv8 -mtp=soft -fPIC -ftls-model=local-exec -O2 -g1 -fsigned-char -fno-strict-aliasing -Iport/include -Iinclude -DPORT=1)
objects=()
failed=0
for src in port/src/sdk/{os,ar,ax,card,dvd,hvqm4,msl,pad,vi}.c port/src/sdk/{pure3d_weak,radcore_invoke}.cpp port/src/host/{world.c,rtti.cpp} nx/platform.c nx/io.c nx/movie.c nx/entry.c nx/crash.c nx/runtime.c nx/destructors.cpp nx/save_views.cpp nx/statics.cpp nx/ft_native.c nx/png_native.c nx/nx_glyphs.c "$@"; do
    obj="$out/${src##*/}.o"
    cc=(arm-none-eabi-gcc -std=gnu11)
    case "$src" in
      nx/*_native.c) cc+=(-Inx/out/local/codecs -I/refs/rrdeps/freetype-VER-2-13-3/include -I/refs/rrdeps/libpng-1.6.44 -I/refs/rrdeps/zlib-1.3.1/include -I/refs/rrdeps/zlib-1.3.1 -DPNG_ARM_NEON_OPT=0 -Wall);;
      nx/save_views.cpp) cc=(arm-none-eabi-g++ -std=gnu++17 -fno-exceptions -fpermissive -include port/compat.h);;
      *.cpp) cc=(arm-none-eabi-g++ -std=gnu++17 -fno-exceptions);;
      nx/*) cc+=(-D__SWITCH__ -I"$DEVKITPRO/libnx32/include" -Wall -Werror);;
    esac
    echo "$src"
    if "${cc[@]}" "${flags[@]}" -c "$src" -o "$obj"; then objects+=("$obj"); else failed=1; fi
done
test "$failed" = 0
arm-none-eabi-ar rcs nx/out/libservices.a "${objects[@]}"
arm-none-eabi-ld -r --wrap=fprintf nx/out/local/whole.o "${objects[@]}" -o "$out/engine.o"
arm-none-eabi-nm -u "$out/engine.o" >nx/out/engine_pending.txt
wc -l nx/out/engine_pending.txt
