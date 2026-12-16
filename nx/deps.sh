#!/bin/bash
set -euo pipefail
mkdir -p "${REFS:-/tmp/refs}/rrdeps"
cd "${REFS:-/tmp/refs}/rrdeps"
fetch(){
    local version=${1##*/} repo=${1%/*}
    curl -fsSL --retry 2 "https://codeload.github.com/$repo/tar.gz/refs/tags/$version" -o "$version.tgz"
    echo "$2  $version.tgz"|sha256sum -c -
    tar xzf "$version.tgz"
}
fetch freetype/freetype/VER-2-13-3 bc5c898e4756d373e0d991bab053036c5eb2aa7c0d5c67e8662ddc6da40c4103
fetch pnggroup/libpng/v1.6.44 0ef5b633d0c65f780c4fced27ff832998e71478c13b45dfb6e94f23a82f64f7c
fetch madler/zlib/v1.3.1 17e88863f3600672ab49182f217281b6fc4d3c762bde361935e436a95214d05c
curl -fsSL --retry 2 https://github.com/encounter/decomp-toolkit/releases/download/v1.9.0/dtk-linux-x86_64 -o dtk
echo '0d181e50039918aec12fe0262f784c477fa16d95d87bfdd8708337e89855ba46  dtk'|sha256sum -c -
chmod +x dtk
