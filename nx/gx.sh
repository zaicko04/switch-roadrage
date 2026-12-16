#!/bin/bash
set -euo pipefail
cd /rr/nx/out/local
export PATH="$DEVKITARM/bin:$PATH"
arm-none-eabi-gcc -march=armv8-a+crc+crypto -mtune=cortex-a57 -mfloat-abi=softfp -mfpu=neon-fp-armv8 -mtp=soft -fPIC -ftls-model=local-exec -O2 -Wall -Werror -c gx_tables.c -o gx_tables.o
arm-none-eabi-nm -A -u ../librr.a >refs.txt
grep -o 'lbl_[A-F0-9]\{8\}' gx_tables.c >tables.txt
grep -Fwf tables.txt refs.txt >uses.txt
cut -d: -f2 uses.txt | sort -u >consumers.txt
arm-none-eabi-ar x ../librr.a $(cat consumers.txt)
arm-none-eabi-ld -r $(cat consumers.txt) gx_tables.o -o gx_partial.o
arm-none-eabi-nm -u gx_partial.o >pending.txt
arm-none-eabi-nm -S --defined-only gx_partial.o >symbols.txt
if grep -Fwf tables.txt pending.txt; then exit 1; fi
test "$(grep -Fwc -f tables.txt symbols.txt)" = 9
cp ../librr.a librr-pal.a
arm-none-eabi-ar rcs librr-pal.a gx_tables.o
wc -l consumers.txt uses.txt tables.txt pending.txt
arm-none-eabi-objcopy -O binary -j .data gx_partial.o data.bin
arm-none-eabi-gcc -march=armv8-a+crc+crypto -mtune=cortex-a57 -mfloat-abi=softfp -mfpu=neon-fp-armv8 -mtp=soft -fPIC -ftls-model=local-exec -O2 -Wall -Werror -I/refs/deko3d/include -I/rr/port/include -c ../../gx_output.c -o gx_output.o
arm-none-eabi-ld -r gx_output.o /refs/deko3d/lib/libdeko3d.a -o state_dk.o
arm-none-eabi-nm -u state_dk.o >dk_pending.txt
if grep ' U dkCmdBuf' dk_pending.txt; then exit 1; fi
arm-none-eabi-ar rcs librr-pal.a gx_output.o
arm-none-eabi-ar x ../librr.a port_src_pddi_gx_state.cpp.o
arm-none-eabi-ld -r port_src_pddi_gx_state.cpp.o gx_partial.o ../check-{draw,params,gx_output,mesh,frame}.o /refs/deko3d/lib/libdeko3d.a -o draw_partial.o
arm-none-eabi-nm -u draw_partial.o >draw_pending.txt
if grep -E ' U (gfx_draw$|gfx_texture_|dkCmdBuf|nx_output|nx_params)' draw_pending.txt; then exit 1; fi
arm-none-eabi-ar rcs librr-pal.a ../check-{draw,params,mesh,frame}.o
if grep " U gfx_" draw_pending.txt; then exit 1; fi
echo "OK: no unresolved gfx_ in draw_partial.o"
arm-none-eabi-ar rcs librr-pal.a ../backend.o
arm-none-eabi-nm -u librr-pal.a | awk '$1=="U" && $2~/^gfx_/{print $2}' | sort -u >required.txt
arm-none-eabi-nm -g --defined-only librr-pal.a | awk '$2=="T" && $3~/^gfx_/{print $3}' | sort -u >provided.txt
comm -23 required.txt provided.txt >missing.txt
cat missing.txt
test ! -s missing.txt
wc -l required.txt provided.txt
arm-none-eabi-ar x ../librr.a port_src_pddi_gcDisplay.cpp.o port_src_pddi_gcTexture.cpp.o
arm-none-eabi-ld -r draw_partial.o port_src_pddi_gcDisplay.cpp.o port_src_pddi_gcTexture.cpp.o ../backend.o /refs/deko3d/lib/libdeko3d.a -o pddi.o
arm-none-eabi-nm -u pddi.o >pddi_pending.txt
if grep ' U gfx_' pddi_pending.txt; then exit 1; fi
echo "OK: no unresolved gfx_ across four PDDI objects"
arm-none-eabi-ld -r --whole-archive librr-pal.a --no-whole-archive -o whole.o
arm-none-eabi-nm -u whole.o >whole_pending.txt
if grep ' U gfx_' whole_pending.txt; then exit 1; fi
wc -l whole_pending.txt
