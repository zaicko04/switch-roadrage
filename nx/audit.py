"""Audit a diagnostic ELF, never treat it as a launchable game."""
import re, subprocess,sys
from pathlib import Path
out=Path(__file__).resolve().parent/'out'
log=(out/'game-link.log').read_text()
missing=sorted(set(re.findall(r"undefined reference to `([^']+)'",log)))
names=subprocess.check_output(['c++filt',*missing],text=True).splitlines() if missing else []
(out/'unresolved.tsv').write_text(''.join(f'{a}\t{b}\n' for a,b in zip(missing,names)))
print('Distinct symbols explicitly reported by ld:',len(missing))
if len(sys.argv)>1:
    def read(opt):
        return subprocess.check_output(['readelf',opt,sys.argv[1]],text=True).splitlines()
    spans=[]
    for row in read('-lW'):
        fields=row.split()
        if fields and fields[0]=='LOAD' and 'W' in ''.join(fields[6:-1]):
            base=int(fields[2],16)
            spans.append((base,base+int(fields[5],16)))
    rows=[row.split() for row in read('-rW') if 'R_ARM_' in row]
    print('R_ARM_NONE (no operation):',sum(row[2]=='R_ARM_NONE' for row in rows))
    offsets=[int(row[0],16) for row in rows if row[2]!='R_ARM_NONE']
    bad=[x for x in offsets if not any(a<=x and x+4<=b for a,b in spans)]
    print('ELF relocations:',len(offsets),'outside writable segments:',len(bad))
    if bad or not offsets:sys.exit(1)
