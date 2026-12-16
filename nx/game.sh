#!/bin/bash
set -eu
cd /rr
mkdir -p nx/out/obj
export PATH="$DEVKITARM/bin:$PATH"
export flags="-march=armv8-a+crc+crypto -mtune=cortex-a57 -mfloat-abi=softfp -mfpu=neon-fp-armv8 -mtp=soft -fPIC -ftls-model=local-exec -O1 -DPORT=1 -Iinclude -Iport/include -include port/compat.h -fsigned-char -fno-strict-aliasing -fwrapv -fno-delete-null-pointer-checks"
export cxx="-std=gnu++98 -fpermissive -fno-exceptions -fno-threadsafe-statics -fkeep-inline-functions -fno-devirtualize"
find src port/src/pddi -type f \( -name '*.cpp' -o -name '*.c' \) | grep -vxFf <(sed 's|^|src/|' port/excluded_units.txt) | sort >nx/out/files
xargs -P2 -n1 bash -c '
obj=nx/out/obj/${1//\//_}.o
case "$1" in
*.cpp) compiler="arm-none-eabi-g++ $cxx";;
*) compiler=arm-none-eabi-gcc;;
esac
$compiler $flags -c "$1" -o "$obj" 2>"$obj.log" || { echo "FAIL $1"; head -8 "$obj.log"; exit 1; }
echo "OK $1"
' _ <nx/out/files
arm-none-eabi-ar rcs nx/out/librr.a nx/out/obj/*.o
