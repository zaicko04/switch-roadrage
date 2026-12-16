#!/bin/bash
set -euo pipefail
base=$(cd "$(dirname "$0")" && pwd)
mkdir -p "${REFS:-/tmp/refs}"
cd "${REFS:-/tmp/refs}"
while read -r hash url; do
    dir=${url##*/}
    case "$dir" in libnx32|deko3d) ;; *) continue;; esac
    if ! test -d "$dir"; then
        git init -q "$dir"
        git -C "$dir" fetch --depth=1 "$url" "$hash"
        git -C "$dir" checkout --detach "$hash"
    fi
    test "$(git -C "$dir" rev-parse HEAD)" = "$hash"
done <"$base/refs.lock"
name=newlib-4.6.0.20260123
curl -fsSL "https://sourceware.org/pub/newlib/$name.tar.gz" -o new.tgz
echo '6ff27e3bf022666f43f7802255be680eeff722ac181b1725d21e2e8318604ee3  new.tgz' | sha256sum -c
tar xzf new.tgz
curl -fsSL "https://raw.githubusercontent.com/devkitPro/buildscripts/86d3506510de0f86d7561936dc0d18d71969cf6c/patches/$name-5.patch" | patch -d "$name" -p1
