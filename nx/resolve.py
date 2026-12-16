"""Map PAL address-named functions to a unique ARM definition with matching source provenance."""
from pathlib import Path
import collections, re, subprocess,sys,os
root=Path(__file__).resolve().parents[1]
os.chdir(root)
sys.path.insert(0,'port/tools')
import linkmap as lm
lm.tool=lambda name:name
lm.P=''
out=Path('nx/out')
def nm(*args):
    return subprocess.check_output(['nm',*args],text=True).splitlines()
paths={p.replace('/','_')+'.o':Path(p) for p in (out/'files').read_text().splitlines()}
members=[]
for line in nm('-A','-g','--defined-only',str(out/'librr.a')):
    parts=line.split()
    if len(parts)==3 and parts[1]=='T':
        member=parts[0].split(':')[1]
        if member in paths: members.append((parts[2],paths[member]))
by_addr=collections.defaultdict(set)
files=collections.defaultdict(list)
for p in paths.values(): files[p.name.lower()].append(str(p))
lm._sources_by_base=files
lm.place_by_definition([(n,p.name+'.o') for n,p in members if len(files[p.name.lower()])==1],by_addr)
symbols={}
for line in Path('config/GSPP69/symbols.txt').read_text().splitlines():
    m=re.match(r'(\S+) = \.\w+:0x([\da-fA-F]+); // type:function ',line)
    if m:symbols[int(m[2],16)]=m[1]
definitions={n:p for n,p in members}
missing=[l.split()[1] for l in nm('-u',str(out/'local/services/engine.o')) if l.split()[0]=='U']
dem=lm.cxxfilt(list(definitions)+missing)
cw_addr={name:addr for addr,name in symbols.items()}
results=[]
for n in sorted(missing):
    match=re.search(r'(?:fn_|L_)([0-9A-F]{8})',n)
    addr=int(match[1],16) if match else cw_addr.get(n)
    if addr not in symbols:continue
    cw=symbols[addr]
    candidates=by_addr.get(addr,set())
    if cw.startswith('__ct__'):
        candidates={x for x in candidates if re.search(r'C1E',x)}
    if len(candidates)!=1:continue
    target=next(iter(candidates))
    path=definitions[target]
    if f'0x{addr:08X}' not in path.read_text(errors='replace'):continue
    actual=dem[target]
    method=actual.split('(')[0].split('::')[-1]
    if cw.startswith('__ct__'):
        if not cw.startswith('__ct__'+str(len(method))+method):continue
    elif cw!=f'fn_{addr:08X}' and method!=cw.split('__')[0]:continue
    if n.startswith('_Z'):
        if '(' not in dem[n] or dem[n].split('(',1)[1]!=actual.split('(',1)[1]:continue
        if 'L_' not in n and actual.split('::')[:-1]!=dem[n].split('::')[:-1]:continue
    results.append((n,target,str(path),symbols[addr]))
# radScript uses address labels for the globals initialized by typeinfosystem.
keyword_source=Path('src/radcore/typeinfosystem.cpp')
keyword_map=dict(re.findall(r'// @data 0x([A-F0-9]{8}) (g_radScriptHash\w+)',keyword_source.read_text()))
labels=set(re.findall(r'extern "C" radKey lbl_([A-F0-9]{8});',Path('src/radcore/radscript.cpp').read_text()))
if len(labels)!=8 or not labels<=keyword_map.keys():raise ValueError("unexpected radScript keyword map")
shared=set()
for addr in sorted(labels):
    label='lbl_'+addr
    if label not in missing:raise ValueError(label)
    shared.add(label)
    results.append((label,keyword_map[addr],str(keyword_source),'@data 0x'+addr))
(out/'aliases.tsv').write_text(''.join('\t'.join(r)+'\n' for r in results))
(out/'local/aliases.ldargs').write_text(''.join('--defsym='+n+'='+target+'\n' for n,target,_,_ in results))
print(len(results),'unique address mappings from',len(by_addr),'annotated functions')

# Restore explicitly typed storage. Do not emit placeholder data for unsupported layouts.
import hashlib,struct
dol=Path('orig/GSPP69/sys/main.dol').read_bytes()
if hashlib.sha1(dol).hexdigest()!='069b611284864ec68e54001e2ef1b916d756f4cb':
    raise ValueError('Unknown PAL executable')
segments=list(zip(*(struct.unpack_from('>18I',dol,i) for i in (0,72,144))))
info=lm.data_info('config/GSPP69/symbols.txt')
import layouts
special=layouts.generate(dol,segments,out)
report=[]
data=[]
need=set(missing)-shared
for line in Path('config/GSPP69/symbols.txt').read_text().splitlines():
    match=re.match(r'(lbl_[A-F0-9]{8}) = (\.\w+):0x([0-9A-Fa-f]+); // type:object size:0x([0-9A-Fa-f]+)',line)
    if not match or match[1] not in need:continue
    name,section=match[1],match[2]
    addr,size=int(match[3],16),int(match[4],16)
    if addr in special:
        report.append((name,"PAL-structured",special[addr]));continue
    init=''
    if section in ('.bss','.sbss'):
        method='NOBITS'
    else:
        unit=lm.ELEMENT_SIZE.get(addr) or {'4byte':4,'2byte':2,'float':4,'byte':1,'string':1}.get(info[addr][1])
        if not unit or size%unit:
            report.append((name,'pending-layout',size));continue
        start=next(o+addr-a for o,a,n in segments if a<=addr and addr+size<=a+n)
        raw=dol[start:start+size]
        if unit==4 and any(0x80000000<=n<0x81800000 for (n,) in struct.iter_unpack('>I',raw)):
            report.append((name,'pending-pointers',size));continue
        values=b''.join(raw[i:i+unit][::-1] for i in range(0,size,unit))
        init='={'+','.join(map(str,values))+'}'
        method=f'PAL-unit-{unit}'
    data.append(f'_Alignas({min(addr&-addr,32)}) unsigned char {name}[{size}]{init};')
    report.append((name,method,size))
(out/'local/pal_data.c').write_text('\n'.join(data)+'\n')
(out/'pal_data.tsv').write_text(''.join(f'{n}\t{k}\t{s}\n' for n,k,s in report))
print('Restored',sum(not r[1].startswith('pending') for r in report),'of',len(report),'data symbols')
subprocess.run([sys.executable,'nx/candidates.py'],check=True)
