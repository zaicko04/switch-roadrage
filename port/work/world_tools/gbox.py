# gbox.py <scratch> <level> <x> <z> <r>: geometries whose bounding box comes within r of a point; shaders listed
import sys,struct,math
sys.path.insert(0,sys.argv[1]); from p3d import chunks
import os; FULL=os.environ.get("FULL")
lv=sys.argv[2]; X,Z,R=map(float,sys.argv[3:6])
d=open(f'{sys.argv[1]}/lv/{lv}.p3d','rb').read(); root=next(chunks(d,0,len(d)))
def ps(o): n=d[o]; return d[o+1:o+1+n].split(b'\0')[0].decode('latin1')
for cid,off,hs,ts in chunks(d,root[1]+root[2],root[1]+root[3]):
    if cid!=0x10000: continue
    name=ps(off+12); sh=[]; bb=None
    for c2,o2,h2,t2 in chunks(d,off+hs,off+ts):
        if c2==0x10002: sh.append(ps(o2+16))
        if c2==0x10003: bb=struct.unpack_from('<6f',d,o2+12)
    if not bb: continue
    dx=max(bb[0]-X,0,X-bb[3]); dz=max(bb[2]-Z,0,Z-bb[5])
    size=max(bb[3]-bb[0],bb[5]-bb[2])
    if math.hypot(dx,dz)<R: print(f'{name:34s} size {size:6.0f} bbox x {bb[0]:.0f}..{bb[3]:.0f} y {bb[1]:.0f}..{bb[4]:.0f} z {bb[2]:.0f}..{bb[5]:.0f}  {",".join(sh) if FULL else ",".join(sorted(set(sh)))[:90]}')
