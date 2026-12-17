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
# R19: specialised TEV programs (tev_variants.py)
python3 tev_variants.py
gcc -std=c11 -Wall -Werror -I"${REFS:-/tmp/refs}/deko3d/include" -I../port/include -Iout test_tev.c params.c -o out/local/test_tev
out/local/test_tev
python3 - <<'PY'
# each variant's literals are the shape bytes of its table row, and the rest is pddi.frag
import pathlib,re
P=pathlib.Path
base=P('pddi.frag').read_text()
head=base.partition('void main(){')[0].rstrip()
tail=base[base.index('    int f=int(q[28].x);'):]
for f in sorted(P('out/gen').glob('tev_*.frag')):
    t=f.read_text()
    assert t.startswith(head) and t.endswith(tail), f
    shape=bytes.fromhex(re.search(r'\(shape \d+: ([0-9a-f]+)\)',t).group(1))
    stages=re.findall(r'arg\((\d+),(\d+),p,t,r\),b=arg\((\d+),(\d+),p,t,r\);\n\s+vec4 c=arg\((\d+),(\d+),p,t,r\),d=arg\((\d+),(\d+),p,t,r\);\n\s+p=clamp\(vec4\(op\((\d+)\.,(\d+)\.,a,b,c,d\)\.rgb,op\((\d+)\.,(\d+)\.,a,b,c,d\)\.a\)',t)
    assert len(stages)==shape[0], f
    for i,m in enumerate(stages):
        st=shape[1+15*i:16+15*i]; m=list(map(int,m))
        assert m[0::2][:4]==list(st[3:7]) and m[1::2][:4]==list(st[9:13]), f
        assert m[8:]==[st[7],st[8],st[13],st[14]], f
print('OK variant sources match their shapes and pddi.frag')
PY
