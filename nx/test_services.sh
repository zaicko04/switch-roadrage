#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
flags=(-std=gnu11 -Iport/include -Iinclude -DPORT -fsanitize=address,undefined -no-pie -ffunction-sections -fdata-sections -Wl,--gc-sections)
gcc "${flags[@]}" nx/test_runtime.c -o "$tmp/runtime"
"$tmp/runtime" 2>"$tmp/stderr"
grep -Fx "MSL 42" "$tmp/stderr"
g++ -std=c++17 "${flags[@]:1}" nx/test_destroy.cpp -o "$tmp/destroy"
"$tmp/destroy"
echo "Host runtime and destructor tests passed"
gcc "${flags[@]}" nx/test_media.c nx/frame.c -o "$tmp/media"
"$tmp/media"
# On the x86-64 host, use the 32-bit widths of the Dolphin SDK.
sed 's/signed long s32/signed int s32/;s/unsigned long u32/unsigned int u32/' include/sdk/types.h >"$tmp/widths.h"
gcc "${flags[@]}" -include "$tmp/widths.h" nx/test_card.c port/src/sdk/dvd.c -o "$tmp/card"
cd "$tmp"
./card
./card reload
