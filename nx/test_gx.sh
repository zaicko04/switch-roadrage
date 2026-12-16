#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
gcc -std=c11 -Wall -Werror -ffunction-sections -Wl,--gc-sections -I"${REFS:-/tmp/refs}/deko3d/include" -I../port/include test_output.c gx_output.c out/local/gx_tables.c -o out/local/test_output
out/local/test_output
python3 - <<'PY'
import struct,pathlib,hashlib
P=pathlib.Path
dol=P('../orig/GSPP69/sys/main.dol').read_bytes()
assert hashlib.sha1(dol).hexdigest()=='069b611284864ec68e54001e2ef1b916d756f4cb'
data=P('out/local/data.bin').read_bytes()
segs=list(zip(*(struct.unpack_from('>18I',dol,i) for i in [0,72,144])))
syms={r[3]:(int(r[0],16),int(r[1],16)) for line in P('out/local/symbols.txt').read_text().splitlines() if len(r:=line.split())==4 and r[2]=='D'}
count=0
for name in P('out/local/tables.txt').read_text().splitlines():
    pos,size=syms[name]
    addr=int(name[4:],16)
    start=next(o+addr-a for o,a,n in segs if a<=addr and addr+size<=a+n)
    w=2 if name=='lbl_8025860C' else 4
    assert data[pos:pos+size]==b''.join(dol[i:i+w][::-1] for i in range(start,start+size,w)), name
    count+=size//w
print('OK PAL -> ARM32, values checked:',count)
PY
gcc -std=c11 -Wall -Werror -I"${REFS:-/tmp/refs}/deko3d/include" -I../port/include test_params.c params.c -o out/local/test_params
out/local/test_params
