import re
# Like paths.py, but the gap between the two splines is bridged by A* over the 4-unit ground grid
# (cells with ground, height steps under 1.5 units, away from collision-volume centres).
import pickle,sys,math,heapq
S=sys.argv[1]; c=pickle.load(open(S+'/cvs.pkl','rb')); hf=pickle.load(open(S+'/hf.pkl','rb'))
B=pickle.load(open(S+'/bvol.pkl','rb'))
exec(open(S+'/paths.py').read().split('for name,(a,b,s)')[0].split("S=sys.argv[1]; c=pickle.load(open(S+'/cvs.pkl','rb'))")[1])
CAPS=["Ever_PileofDirt","EverBVEND_","EverEND_","_start_End_Ever_","_MOET_out_","_DAMT_in_","_damt_barrier_","_PPT_out_","_DTT_in_","_DTT_out_","Mount_landslide","MOE_toll_booth"]
H={}
for l,h in hf.items():
    for k,y in h.items(): H.setdefault(k,[]).append(y)
blocked=set()
SH=pickle.load(open(S+'/shapes.pkl','rb'))
def ground(k): return min(H[k]) if k in H else None
def mark(k,ylo,yhi):
    g=ground(k)
    if g is None or (yhi>=g+0.5 and ylo<=g+3.0): blocked.add(k)
for l,v in SH.items():
    for nm,kind,p,vs in v:
        if any(cp in nm for cp in CAPS) or not vs: continue
        cx,cy,cz=vs[0]
        if kind==0xc003: r=p[0]; ylo,yhi=cy-r,cy+r; pts=lambda: ((x,z) for x in range(int((cx-r-2)//4),int((cx+r+2)//4)+1) for z in range(int((cz-r-2)//4),int((cz+r+2)//4)+1) if math.hypot(x*4+2-cx,z*4+2-cz)<r+2)
        elif kind==0xc004:
            r,hh=p[0],p[1]; ax=vs[1] if len(vs)>1 else (0,1,0)
            if abs(ax[1])<0.7: continue  # lying cylinders: skip (logs etc.)
            ylo,yhi=cy-hh-r,cy+hh+r
            pts=lambda: ((x,z) for x in range(int((cx-r-2)//4),int((cx+r+2)//4)+1) for z in range(int((cz-r-2)//4),int((cz+r+2)//4)+1) if math.hypot(x*4+2-cx,z*4+2-cz)<r+2)
        elif kind==0xc005 and len(vs)>=4:
            hx,hy,hz=p[:3]; a1,a2,a3=vs[1],vs[2],vs[3]
            ext=abs(a1[1])*hx+abs(a2[1])*hy+abs(a3[1])*hz; ylo,yhi=cy-ext,cy+ext
            R=math.sqrt(hx*hx+hy*hy+hz*hz)+2
            def pts(cx=cx,cz=cz,R=R,hx=hx,hy=hy,hz=hz,a1=a1,a2=a2,a3=a3):
                for x in range(int((cx-R)//4),int((cx+R)//4)+1):
                    for z in range(int((cz-R)//4),int((cz+R)//4)+1):
                        dx=x*4+2-cx; dz=z*4+2-cz
                        # distance along each axis using the horizontal part (box assumed upright-ish)
                        if all(abs(dx*a[0]+dz*a[2])<=h+2.5 or abs(a[1])>0.7 for a,h in ((a1,hx),(a2,hy),(a3,hz))): yield (x,z)
        else: continue
        if yhi-ylo>400: continue
        for k in pts(): mark(k,ylo,yhi)
print('blocked cells',len(blocked),file=sys.stderr)
def ok(k): return k in H and k not in blocked
def step(k1,k2):
    return min(abs(a-b) for a in H[k1] for b in H[k2])
def astar(p,q):
    s=(int(p[0]//4),int(p[2]//4)); t=(int(q[0]//4),int(q[2]//4))
    best={s:0}; prev={}; pq=[(0,s)]
    while pq:
        f,k=heapq.heappop(pq)
        if k==t: break
        if f-math.dist(k,t)>best[k]+1e-6: continue
        for dx in(-1,0,1):
            for dz in(-1,0,1):
                n=(k[0]+dx,k[1]+dz)
                if n==k or not (ok(n) or n==t): continue
                if n in H and step(k,n)>2.5: continue
                g=best[k]+math.hypot(dx,dz)
                if g<best.get(n,1e18) and g<3000:
                    best[n]=g; prev[n]=k; heapq.heappush(pq,(g+math.dist(n,t),n))
    if t not in prev: return None
    out=[];k=t
    while k!=s: out.append(k); k=prev[k]
    out=out[::-1][::5]
    return [(k[0]*4+2,0,k[1]*4+2) for k in out]
for name,(a,b,s) in seams.items():
    da,ra,ia=nearest(a,s); db,rb,ib=nearest(b,s)
    back=max((walk(ra,ia,st,250) for st in(-1,1)),key=lambda p:math.dist((p[-1][0],p[-1][2]),s))[::-1]
    fwd=max((walk(rb,ib,st,400) for st in(-1,1)),key=lambda p:math.dist((p[-1][0],p[-1][2]),s))
    mid=astar(back[-1],fwd[0])
    if mid is None: print('#',name,'no route',file=sys.stderr); mid=[]
    path=back+mid+fwd
    st=path[0]; nx=path[min(3,len(path)-1)]
    h=math.degrees(math.atan2(nx[0]-st[0],nx[2]-st[2]))
    print(name,f'{st[0]:.0f}',f'{st[1]+2:.1f}',f'{st[2]:.0f}',f'{h:.0f}',';'.join(f'{p[0]:.0f},{p[2]:.0f}' for p in path[1:]))
if len(sys.argv)>2:
    import collections
    bad=collections.Counter()
    for l in c:
        for n,pt in c[l]:
            k=(int(pt[0]//4),int(pt[2]//4))
            if k in blocked: bad[l]+=1
    print({l:(bad[l],len(c[l])) for l in c},file=sys.stderr)
    # which shapes block spline cells most
    who=collections.Counter()
    spl={(int(pt[0]//4),int(pt[2]//4)) for l in c for n,pt in c[l]}
    for l,v in SH.items():
        for nm,kind,p,vs in v:
            if not vs: continue
            cx,cy,cz=vs[0]
            if any(math.hypot(k[0]*4+2-cx,k[1]*4+2-cz)<6 for k in [(int(cx//4),int(cz//4))]) and (int(cx//4),int(cz//4)) in spl: who[(l,re.sub(r'\d+','#',nm) if False else nm[:30],hex(kind))]+=1
    for k,v in who.most_common(15): print(v,k,file=sys.stderr)
if len(sys.argv)>2:
    from PIL import Image,ImageDraw
    tiles=[]
    for name,(a,b,s) in seams.items():
        im=Image.new('RGB',(300,300)); px=im.load()
        for X in range(300):
            for Z in range(300):
                k=(int((s[0]-600+X*4)//4),int((s[1]-600+Z*4)//4))
                px[X,Z]=(200,40,40) if k in blocked else (60,90,60) if k in H else (0,0,0)
        da,ra,ia=nearest(a,s); db,rb,ib=nearest(b,s)
        dr=ImageDraw.Draw(im)
        for r,col in ((ra,(255,255,0)),(rb,(0,255,255))):
            dr.line([((p[0]-s[0]+600)/4,(p[2]-s[1]+600)/4) for p in r],fill=col,width=1)
        dr.text((3,3),name,fill=(255,255,255)); tiles.append(im)
    sh=Image.new('RGB',(900,600))
    for i,t in enumerate(tiles): sh.paste(t,((i%3)*300,(i//3)*300))
    sh.save(S+'/blocked.png')
