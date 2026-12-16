set -eo pipefail
sed -e '/^cp /d' -e "s@/refs/deko3d/lib/@$DEVKITPRO/libnx32/lib/@" nx/build.sh | bash
