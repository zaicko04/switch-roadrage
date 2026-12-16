#!/bin/bash
set -euo pipefail
cd /rr
source <(grep '^export ' nx/game.sh)
d=nx/out/local/abi
mkdir -p "$d/game" "$d/pure3d"
# PAL Passenger::vf70 forwards a 64-bit animation UID (80086650 -> 8008159C).
sed 's/virtual void vf70();/virtual void vf70(unsigned long long uid);/' include/game/Passenger.h >"$d/game/Passenger.h"
sed -e 's/void Passenger::vf70()/void Passenger::vf70(unsigned long long uid)/' -e 's/tAIMoveableObject::vf70();/tAIMoveableObject::vf70(uid);/' src/game/Passenger_2.cpp >"$d/Passenger_2.cpp"
# PAL sequencer vtable 80255278 + 14 is NULL. Only this member may stay weak.
sed 's/virtual void ReleaseObject(tEntity\* object);/virtual void ReleaseObject(tEntity* object) __attribute__((weak));/' include/pure3d/tSequencer.h >"$d/pure3d/tSequencer.h"
arm-none-eabi-g++ $cxx -I"$d" $flags -c "$d/Passenger_2.cpp" -o "$d/src_game_Passenger_2.cpp.o"
arm-none-eabi-g++ $cxx -I"$d" $flags -c src/pure3d/tSequencer.cpp -o "$d/src_pure3d_tSequencer.cpp.o"
python3 nx/trace_movie.py
for unit in movieplayer movieaudiobuffer moviereadbuffer; do
    arm-none-eabi-g++ $cxx -I"$d" $flags -c "$d/$unit.cpp" -o "$d/src_radcore_$unit.cpp.o"
done
cd nx/out/local
arm-none-eabi-ar rcs librr-pal.a abi/*.o
arm-none-eabi-ld -r --whole-archive librr-pal.a --no-whole-archive -o whole.o
arm-none-eabi-nm -u whole.o >whole_pending.txt
cp whole_pending.txt ..
