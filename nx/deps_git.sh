#!/bin/bash
# R14: fallback for nx/deps.sh when codeload.github.com refuses tarball downloads (seen in the
# build environment of R8-R14). Same tags, fetched with git; the tarballs' SHA-256 in deps.sh
# cannot be checked this way, the tag commits are printed instead (compare with refs below).
#   freetype VER-2-13-3  42608f77f20749dd6ddc9e0536788eaad70ea4b5
#   libpng   v1.6.44     f5e92d76973a7a53f517579bc95d61483bf108c0
#   zlib     v1.3.1      51b7f2abdade71cd9bb0e7a373ef2610ec6f9daf
set -euo pipefail
d="${REFS:-/tmp/refs}/rrdeps"; mkdir -p "$d"; cd "$d"
get(){ [ -d "$3" ] || git clone -q --depth 1 --branch "$2" "https://github.com/$1" "$3"; echo "$3 $(git -C "$3" rev-parse HEAD)"; }
get freetype/freetype VER-2-13-3 freetype-VER-2-13-3
get pnggroup/libpng v1.6.44 libpng-1.6.44
get madler/zlib v1.3.1 zlib-1.3.1
curl -fsSL https://github.com/encounter/decomp-toolkit/releases/download/v1.9.0/dtk-linux-x86_64 -o dtk
echo '0d181e50039918aec12fe0262f784c477fa16d95d87bfdd8708337e89855ba46  dtk' | sha256sum -c -
chmod +x dtk
