#!/bin/bash
set -euo pipefail
mkdir -p out/cache
compiler=$(command -v uam)
: >out/shaders.h
compile(){
    local stage=$1 src=$2 name=$3
    key=$( { echo "$stage v1"; sha256sum "$compiler" "$src"; } | sha256sum | cut -d' ' -f1)
    file=out/cache/$key.dksh
    if ! (cd out/cache && sha256sum -c "$key.sha" >/dev/null 2>&1); then
        echo "compile $src $key"
        "$compiler" -s "$stage" -o "$file.tmp" "$src"
        test "$(head -c4 "$file.tmp")" = DKSH
        mv "$file.tmp" "$file"
        (cd out/cache && sha256sum "$key.dksh" >"$key.sha")
    else
        echo "hit $src $key"
    fi
    echo "static const unsigned char $name[] = {" >>out/shaders.h
    od -An -v -tu1 "$file" | awk '{for(i=1;i<=NF;i++)printf "%s,",$i;print ""}' >>out/shaders.h
    echo '};' >>out/shaders.h
}
compile vert triangle_vsh.glsl vs
compile frag color_fsh.glsl fs
compile vert pddi.vert pddi_vs
compile frag pddi.frag pddi_fs
compile frag pddi_flat.frag pddi_flat_fs
compile frag pddi_tex.frag pddi_tex_fs
