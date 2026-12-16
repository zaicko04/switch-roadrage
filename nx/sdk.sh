#!/bin/bash
set -eu
cd /refs/libnx32
bash build_libnx32.sh
cp -r prefix/* "$DEVKITPRO/libnx32/"
cd /refs/deko3d
make -j3 -f Makefile.32 lib/libdeko3d.a
cd /rr
bash nx/pic.sh
bash nx/build.sh
