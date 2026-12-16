import re,sys
def load(f):
    d={}
    for l in open(f):
        m=re.match(r"SUMMARY (\S+) matched=(\d+)/(\d+) code_ok=(\d+)/\d+ fuzzy=([\d.]+)%",l)
        if m: d[m[1]]=(int(m[2]),int(m[4]),float(m[5]),int(m[3]))
        elif l.startswith("SUMMARY"): d[l.split()[1]]=None
    return d
a,b=load(sys.argv[1]),load(sys.argv[2])
tm=[0,0];tc=[0,0]
for k in sorted(set(a)|set(b)):
    x,y=a.get(k),b.get(k)
    if x!=y:
        tag="REGRESS" if (x and (not y or y[0]<x[0] or y[1]<x[1] or y[2]<x[2]-0.05)) else "up"
        print(tag,k,x,y)
for d,t in ((a,0),(b,1)):
    for v in d.values():
        if v: tm[t]+=v[0]; tc[t]+=v[1]
print("matched",tm,"code_ok",tc)
