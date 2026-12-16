#!/bin/sh
# seam.sh <name> <x> <y> <z> <deg>  -> runs the PC build at that start, holds accelerate, shots in $S/seam_<name>
S=${S:?set S to a scratch directory (paths.txt, outputs)}
mkdir -p $S/seam_$1
cd "/e/Simpsons Road Rage Vita/port/build-rel"
PATH=/usr/bin:/bin PORT_WORLD=1 PORT_WORLD_START="$2,$3,$4,$5" PORT_SAVE=$S/save_$1 PORT_SHOTS=$S/seam_$1 \
  PORT_INPUT="86:start,100:a,108:a,114:a,120:a" timeout ${6:-160} ./roadrage.exe > $S/out_$1.txt 2> $S/err_$1.txt
echo "$1 exit $?"
