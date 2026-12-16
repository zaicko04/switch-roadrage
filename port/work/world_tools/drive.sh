#!/bin/sh
# drive.sh <name>: runs the seam with the autopilot path from paths.txt
S=${S:?set S to a scratch directory (paths.txt, outputs)}
set -- $(grep "^$1 " $S/paths.txt)
rm -rf $S/seam_$1
PORT_WORLD_PATH="$6" "$(dirname "$0")/seam.sh" $1 $2 $3 $4 $5 ${T:-175}
