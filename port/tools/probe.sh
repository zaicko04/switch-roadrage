#!/bin/sh
# Syntax-check every decompiled unit with the port's i686 GCC. Usage: port/tools/probe.sh OUTDIR
# Writes OUTDIR/results.txt ("<exit> <file>") and one .log per unit.
set -e
cd "$(dirname "$0")/../.."
out="$1"
mkdir -p "$out"
export PATH=/c/msys64/mingw32/bin:$PATH
find src -name '*.c' -o -name '*.cpp' | sort > "$out/files.txt"
xargs -P 12 -I{} sh -c '
  f="{}"; o="'"$out"'/$(echo "$f" | tr / _).log"
  case "$f" in *.c) c="gcc";; *) c="g++ -std=gnu++98 -fpermissive";; esac
  $c -fsyntax-only -m32 -w -fmax-errors=50 -Iinclude -Iport/include -DPORT=1 \
     -include port/compat.h "$f" > "$o" 2>&1 && echo "0 $f" || echo "1 $f"
' < "$out/files.txt" | sort -k2 > "$out/results.txt"
awk '{n[$1]++} END{printf "ok=%d fail=%d\n", n[0], n[1]}' "$out/results.txt"
