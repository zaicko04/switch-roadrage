#!/bin/bash
set -euo pipefail
export PATH="$DEVKITARM/bin:$PATH"
base=/refs/rrdeps
export ft=$base/freetype-VER-2-13-3 png=$base/libpng-1.6.44 z=$base/zlib-1.3.1
mkdir -p /rr/nx/out/local/codecs
cd /rr/nx/out/local/codecs
cp "$png/scripts/pnglibconf.h.prebuilt" pnglibconf.h
export flags="-march=armv8-a+crc+crypto -mtune=cortex-a57 -mfloat-abi=softfp -mfpu=neon-fp-armv8 -mtp=soft -fPIC -ftls-model=local-exec -O2 -ffunction-sections -fdata-sections -fno-strict-aliasing -I. -I$ft/include -I$png -I$z"
build(){
    local name=$1 opts=$2
    shift 2
    printf '%s\n' "$@" | xargs -n1 -P2 bash -ec 'echo "$2"; arm-none-eabi-gcc $flags $1 -c "$2" -o "${2##*/}.o"' _ "$opts"
    local objects=()
    for f in "$@";do objects+=("${f##*/}.o");done
    arm-none-eabi-ar rcs "lib$name.a" "${objects[@]}"
}
mapfile -t sources < <(awk -v prefix="$ft/" '/^  src\/.*\.c$/{print prefix $1}' "$ft/CMakeLists.txt")
build freetype -DFT2_BUILD_LIBRARY "${sources[@]}" "$ft"/src/base/{ftsystem,ftdebug}.c
build z '-DHAVE_UNISTD_H' "$z"/{adler32,compress,crc32,deflate,infback,inffast,inflate,inftrees,trees,uncompr,zutil}.c
build png '-DPNG_ARM_NEON_OPT=0' "$png"/png{,error,get,mem,pread,read,rio,rtran,rutil,set,trans,wio,write,wtran,wutil}.c
