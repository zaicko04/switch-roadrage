set -eu
cd "$(dirname "$0")"
gcc -Wall -Werror -std=c11 -I../port/include -fsanitize=address,undefined -no-pie -ffunction-sections -Wl,--gc-sections mesh.c frame.c test_mesh.c -o /tmp/rr-mesh-test
/tmp/rr-mesh-test
gcc -Wall -Werror -std=c11 -I../port/include -fsanitize=address,undefined -no-pie frame.c test_frame.c -o /tmp/rr-frame-test
/tmp/rr-frame-test
