from pathlib import Path
import subprocess,os,re,collections,sys
root=Path(__file__).resolve().parents[1]
os.chdir(root)
sys.path.insert(0,'port/tools')
import linkmap as lm,gcrefs
lm.tool=lambda name:name
lm.P=''
gcrefs.DTK=str(Path(os.getenv('REFS','/tmp/refs'))/'rrdeps/dtk')
out=Path('nx/out')
local=out/'local'
def nm(*args):
    return subprocess.check_output(['nm',*args],text=True).splitlines()
def key(name):
    return re.sub(r'\s+','',re.sub(r'\bconst\s+((?:unsigned\s+)?[\w:]+)',r'\1 const',name)).replace('(void)','()')
syms={a:n for n,a,t,s in gcrefs.read_symbols() if t=='function'}
defined={s[2] for l in nm('-g','--defined-only',local/'services/engine.o') if len(s:=l.split())==3 and s[1] in 'TW'}
target=lm.cxxfilt(sorted(defined))
lookup=collections.defaultdict(set)
for name in defined:lookup[key(target[name])].add(name)
already={l.split()[0] for l in (out/'aliases.tsv').read_text().splitlines()}
want=[l.split()[1] for l in (out/'engine_pending.txt').read_text().splitlines() if l.split()[0]=='U']
refs={n:int(m[1],16) for n in want if n not in already and (m:=re.search(r'(?:fn_|L_)([0-9A-F]{8})',n))}
views={n:int(a,16) for n,a in (line.split() for line in Path("nx/views.tsv").read_text().splitlines())}
from slots import slot_addresses
views.update(slot_addresses(want))
refs.update({n:a for n,a in views.items() if n in want and n not in already})
cw=gcrefs.cw_demangle([syms[a] for a in refs.values() if a in syms],str(local))
rows=[]
for n,a in refs.items():
    name=syms.get(a,'?')
    d=cw.get(name,name)
    if a in (0x8005927C,0x800592D8) and n in views:d=d.replace("cGroundCache","tIntersectCache")
    opts=lookup[key(d)]
    inline={0x8000E47C:"_ZN13tImageHandler11SetFullPathEb",0x8000E484:"_ZN13tImageHandler11SetLoadTypeEi",0x8000E48C:"_ZN13tImageHandler11GetLoadTypeEv"}
    if a==0x8011DEE0 and n in views:opts={"_ZN17FeAllocatesMemorynwEji"} & defined
    if a in inline and n in views:opts={inline[a]} & defined
    if n not in views and not n.startswith("fn_") and not re.fullmatch(r"_ZN10L_[0-9A-F]{8}C1Ev",n):continue
    if "::~" in d or name.startswith("__dt__"):
        if n not in views or not n.endswith("D1Ev"):continue
        opts={x for x in opts if x.endswith("D1Ev")}
    if name.startswith("__ct__"):opts={x for x in opts if ("C2E" if "C2E" in n else "C1E") in x}
    if len(opts)!=1:continue
    rows.append((n,next(iter(opts)),f"config/GSPP69/symbols.txt@{a:08X}",name))
for cls in ("14iPhDynObjParam","16iPhBasicObjParam"):
    n="_ZThn8_N"+cls+"4vf0CEv"
    t="_ZThn8_N"+cls+"11UpdateUnitsEv"
    if n in want and n not in already and t in defined and any(r[1]=="_ZN"+cls+"11UpdateUnitsEv" for r in rows):
        rows.append((n,t,"ARM this adjustment -8",cls))
with (out/"aliases.tsv").open("a") as report,(local/"aliases.ldargs").open("a") as args:
    for n,t,path,name in rows:
        print(n,t,path,name,sep="\t",file=report)
        print(f"--defsym={n}={t}",file=args)
print(len(rows),"additional PAL signature matches")
# The Scrooby singleton must reference the very same BSS word as FeDrawable.
singleton='_ZN9SingletonI18FeScreenResolutionE10s_instanceE'
if singleton in want and singleton not in already:
    assert 'lbl_802A9808\tNOBITS\t8' in (out/'pal_data.tsv').read_text()
    with (out/'aliases.tsv').open('a') as report,(local/'aliases.ldargs').open('a') as args:
        print(singleton,'lbl_802A9808','include/scrooby/FeScreenResolution.h','s_instance',sep='\t',file=report)
        print('--defsym='+singleton+'=lbl_802A9808',file=args)
