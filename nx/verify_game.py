from pathlib import Path
import os,subprocess,struct
os.chdir(Path(__file__).resolve().parent/'out')
elf='RoadRage-NX.elf'
def run(*args):
    return subprocess.check_output([*args,elf],text=True)
buf=Path(elf).read_bytes()
assert buf[:6]==b'\x7fELF\x01\x01' and struct.unpack_from('<H',buf,18)[0]==40
assert not run('nm','-u').strip()
assert 'TEXTREL' not in run('readelf','-d')
symbols={w[2]:int(w[0],16) for l in run('nm').splitlines() if len(w:=l.split())==3}
for n in ['main','_Z12RoadRageMainiPPc','dkDeviceCreate','gfx_init','gfx_draw','nx_bind_output']:
    assert symbols[n],n
rel=[l.split() for l in run('readelf','-rW').splitlines() if 'R_ARM' in l]
assert rel and all(r[2]=='R_ARM_RELATIVE' for r in rel)
# ARM Itanium ABI adds one destructor entry before the PAL 0x14 slot.
slot=symbols['_ZTV16tSequencerLoader']+0x18
assert all(int(r[0],16)!=slot for r in rel)
def word(blob,offset):
    return struct.unpack_from('<I',blob,offset)[0]
ph=word(buf,28)
segments=[struct.unpack_from('<8I',buf,ph+i*32) for i in range(struct.unpack_from('<H',buf,44)[0])]
pos=next(off+slot-v for t,off,v,p,s,m,f,a in segments if t==1 and v<=slot<=v+s-4)
assert word(buf,pos)==0
assert symbols['lbl_802A9808']==symbols['_ZN9SingletonI18FeScreenResolutionE10s_instanceE']
print('ELF32 ARM, zero undefined symbols, deko3d, PAL null slot, shared Scrooby singleton OK')
for ext,magic in [('nsp',b'PFS0'),('nso',b'NSO0')]:
    assert Path('RoadRage-NX.'+ext).read_bytes()[:4]==magic
print('PFS0 and NSO magic OK')
