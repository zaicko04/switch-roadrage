"""Sums the [marks] lines of a Vita log (PORT_MARKS=1, port/include/port/mark.h) over time windows.

    python port/work/marks.py <run name> "121,129.9;133,150"

Prints the share of wall time and ms per 16.68 ms frame per section id. (ab.py next to it compares
runs: mean game ms, draws, frames over 16 ms per window: python port/work/ab.py -w121,129.9 <names>.)
"""
import re, sys
names={0:'other(frame flow,misc)',1:'render-other',2:'grid walk',3:'DrawObject scenery (game side)',4:'DrawObject trigger',5:'DrawObject actors etc',6:'shader select',7:'primbuf Display(game)',8:'slot+Resolve',9:'WsDraw/record',10:'swap(incl wait)',11:'sim flow',12:'DrawPrimBuffer cull/LoadMatrices'}
names.update({13:'BeginPrims shader select',14:'EndPrims flush (immediate)'})
rows=[]; t=None
import glob
f=glob.glob('E:/Simpsons Road Rage Vita/port/work/vita_logs/*_'+sys.argv[1]+'_log.txt')[0]
for l in open(f,errors='replace'):
    m=re.match(r'\[markname\] (\d+) (.*)',l)
    if m: names[int(m[1])]=m[2].strip()
    m=re.match(r'\[perf\].* (\d+) draws.*\(at ([\d.]+) s\)',l)
    if m: t=float(m[2]); d=int(m[1])
    m=re.match(r'\[marks\] (\d+) samples:((?: \d+:\d+)+)\s*$',l)
    if m and t: rows.append([t,d,int(m[1]),{int(a):int(b) for a,b in (x.split(':') for x in m[2].split())},g])
    m=re.match(r'\[time\] per frame \(ms\): game ([\d.]+)',l)
    if m: g=float(m[1])
def agg(lo,hi):
    sel=[r for r in rows if lo<=r[0]<=hi and len(r)==5]
    tot=sum(r[2] for r in sel); g=sum(r[4] for r in sel)/len(sel); dr=sum(r[1] for r in sel)/len(sel)
    print(f'window {lo}-{hi}: {len(sel)} s, {tot} samples, draws {dr:.0f}, game {g:.2f} ms')
    acc={}
    for r in sel:
        for k,v in r[3].items(): acc[k]=acc.get(k,0)+v
    for k in sorted(acc): print(f'   {k:2d} {names.get(k,"?"):34s} {acc[k]/tot*100:5.1f}%  {acc[k]/tot*16.68:5.2f} ms')
for w in sys.argv[2].split(';'):
    lo,hi=map(float,w.split(',')); agg(lo,hi)
