import pathlib,subprocess,struct,zipfile,tempfile,os
import pal
P=pathlib.Path
os.chdir(P(__file__).resolve().parent)
with tempfile.TemporaryDirectory() as d:
    iso=bytearray(0x3000)
    iso[:6]=b'GSPP69'
    struct.pack_into('>II',iso,0x420,0x2500,0x2900)
    struct.pack_into('>I',iso,0x2500,256)
    struct.pack_into('>I',iso,0x2590,16)
    z=P(d)/'test.zip'
    with zipfile.ZipFile(z,'w',zipfile.ZIP_DEFLATED) as f:f.writestr('disc.iso',iso)
    assert pal.extract(z)==iso[0x2500:0x2610]
    try: pal.main(z)
    except ValueError as e: assert 'SHA-1' in str(e)
    else: raise AssertionError('hash')
    print('OK ISO sintética en ZIP y rechazo SHA-1')
os.chdir('out')
for target in ('triangle.elf','checker.elf'):
    elf=P(target).read_bytes()
    assert elf[:6]==b'\x7fELF\x01\x01' and struct.unpack_from('<H',elf,18)[0]==40
    def run(*cmd): return subprocess.check_output(cmd,text=True)
    ph=struct.unpack_from('<I',elf,28)[0]
    rw=[struct.unpack_from('<8I',elf,ph+i*32) for i in range(struct.unpack_from('<H',elf,44)[0])]
    rw=[(v,v+m) for t,off,v,p,s,m,flags,a in rw if t==1 and flags==6]
    rel=[s.split() for s in run('readelf','-r',target).splitlines() if 'R_ARM' in s]
    assert rel and all(r[2]=='R_ARM_RELATIVE' and any(a<=int(r[0],16)<=b-4 for a,b in rw) for r in rel)
    assert 'TEXTREL' not in run('readelf','-d',target)
    print('OK ELF32 ARM, relocaciones en RW',len(rel))
symbols=run('nm','checker.elf').splitlines()
for name in ['gfx_draw','gfx_texture_upload_rows','nx_bind_output','pddi_fs','pddi_vs']:
    assert any(l.endswith(' '+name) for l in symbols),name
for target in ('triangle','checker'):
    assert P(target+'.nsp').read_bytes()[:4]==b'PFS0'
    assert P(target+'.nso').read_bytes()[:4]==b'NSO0'
    print('OK',target)
members=run('ar','t','librr.a').splitlines()
assert sorted(members)==sorted(s.replace('/','_')+'.o' for s in P('files').read_text().splitlines())
print('OK librr.a',len(members))
