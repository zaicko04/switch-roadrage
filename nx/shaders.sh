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
# R19: specialised TEV programs (tev_variants.py, from tev_keys.txt), as tev_fs_<n> and a table.
python3 tev_variants.py
n=$(sed -n 's/^#define NX_TEV_VARIANTS //p' out/tev_variants.h)
for ((i=0;i<n;i++)); do compile frag "out/gen/tev_$i.frag" "tev_fs_$i"; done
{
    echo "#define NX_TEV_PROGRAMS {$(for ((i=0;i<n;i++)); do printf '{tev_fs_%d,sizeof tev_fs_%d},' $i $i; done)}"
} >>out/shaders.h
