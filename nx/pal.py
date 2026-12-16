"""Read a PAL main.dol or ISO/GCM, optionally zipped, without extracting the whole image."""
from pathlib import Path
import hashlib, re, struct, sys, subprocess, zipfile, os
root=Path(__file__).resolve().parents[1]
def read_dol(f,name):
    if name.lower().endswith('.dol'):
        return f.read(16<<20)
    if f.read(6)!=b'GSPP69':
        raise ValueError('Se requiere GameCube PAL GSPP69, ISO o GCM sin comprimir')
    f.seek(0x420)
    offset, fst=struct.unpack('>II',f.read(8))
    if not 0x2440<=offset<fst<=1459978240:
        raise ValueError('Desplazamientos inválidos')
    f.seek(offset)
    header=f.read(256)
    offsets=struct.unpack_from('>18I',header)
    sizes=struct.unpack_from('>18I',header,0x90)
    end=max(a+b for a,b in zip(offsets,sizes) if b)
    if not 256<=end<=min(fst-offset,16<<20):
        raise ValueError('Longitud DOL inválida')
    return header+f.read(end-256)
def extract(p):
    if zipfile.is_zipfile(p):
        with zipfile.ZipFile(p) as z:
            entries=[e for e in z.infolist() if e.filename.lower().endswith(('.iso','.gcm','.dol'))]
            if len(entries)!=1: raise ValueError('El ZIP debe contener una única ISO, GCM o DOL. Para RVZ utiliza Dolphin para extraer sys/main.dol.')
            with z.open(entries[0]) as f: return read_dol(f,entries[0].filename)
    with p.open('rb') as f: return read_dol(f,p.name)
def main(p):
    data=extract(p)
    expected=re.search(r'^hash: (\w+)',(root/'config/GSPP69/config.yml').read_text(),re.M)[1]
    actual=hashlib.sha1(data).hexdigest()
    if actual!=expected: raise ValueError('SHA-1 incorrecto '+actual+' esperado '+expected)
    dest=root/'orig/GSPP69/sys/main.dol'
    dest.parent.mkdir(parents=True,exist_ok=True)
    if dest.exists():
        if dest.read_bytes()!=data: raise FileExistsError(dest)
    else:
        with dest.open('xb') as f: f.write(data)
    out=root/'nx/out/local'
    out.mkdir(parents=True,exist_ok=True)
    subprocess.run([sys.executable,str(root/'port/tools/gxtables.py'),str(out/'gx_tables.c')],check=True)
if __name__=='__main__': main(Path(sys.argv[1]))
