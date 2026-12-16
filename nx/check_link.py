from pathlib import Path
import subprocess,struct,re,os,collections
os.chdir(Path(__file__).resolve().parent/'out')
def run(*cmd):
    return subprocess.check_output(cmd,text=True).splitlines()
base=Path('local/services')
symbols={p[-1]:int(p[0],16) for line in run('nm','-g','--defined-only',base/'linked.o') if len(p:=line.split())==3}
aliases=Path('aliases.tsv').read_text().splitlines()
for line in aliases:
    alias,name,_,_=line.split('\t')
    assert symbols[alias]==symbols[name],alias
print('Verified ELF address equality:',len(aliases))
sizes={p[-1]:int(p[1],16) for line in run('nm','-S','-g','--defined-only',base/'linked.o') if len(p:=line.split())==4}
records=Path('pal_data.tsv').read_text().splitlines()
for line in records:
    name,kind,n=line.split()
    assert not kind.startswith('pending') and sizes[name]==int(n),line
print('Verified PAL object sizes:',len(records))
obj=base/'layouts.o'
line=next(l for l in run('readelf','-SW',obj) if '.data ' in l and 'PROGBITS' in l)
off,size=[int(x,16) for x in line.split()[5:7]]
data=obj.read_bytes()[off:off+size]
dol=Path('../../orig/GSPP69/sys/main.dol').read_bytes()
segments=list(zip(*(struct.unpack_from('>18I',dol,i) for i in (0,72,144))))
def read(addr,size):
    start=next(o+addr-a for o,a,n in segments if a<=addr and addr+size<=a+n)
    return dol[start:start+size]
def string_at(buf,k):
    return buf[k:buf.index(0,k)]
rel={}
for row in run('readelf','-rW',obj):
    if 'R_ARM_ABS32' not in row:continue
    x,_,_,val,name=row.split()
    pos=int(x,16)
    rel[pos]=int(val,16)+struct.unpack_from('<I',data,pos)[0]
offsets={p[-1]:int(p[0],16) for line in run('nm','-g','--defined-only',obj) if len(p:=line.split())==3}
seen=0
for name in ('lbl_801FD420','lbl_8023A800'):
    begin=offsets[name]
    for pos,dst in rel.items():
        if begin<=pos<begin+sizes[name]:
            ptr=int.from_bytes(read(int(name[4:],16)+pos-begin,4),'big')
            assert string_at(data,dst)==string_at(read(ptr,4096),0),hex(pos)
            seen+=1
assert seen==1575
for addr in range(0x802a3c28,0x802a3c38,4):
    dst=int.from_bytes(read(addr,4),'big')
    assert rel[offsets[f'lbl_{addr:08X}']]==offsets[f'lbl_{dst:08X}']
print('Verified PAL string references:',seen,'and 4 resource pointers')
missing=[l.split() for l in run('nm','-u',base/'linked.o')]
assert not any(n.startswith(('port_','gfx_','lbl_')) for _,n in missing)
print('Remaining by nm type:',dict(collections.Counter(t for t,n in missing)))
