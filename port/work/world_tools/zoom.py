import sys
sys.argv=[sys.argv[0],sys.argv[1]]+sys.argv[2:]
SC=float(__import__("os").environ.get("SC","1"))
S=sys.argv[1]; targets=[(n,float(x),float(z)) for n,x,z in (t.split(':') for t in sys.argv[2:])]
sys.argv=sys.argv[:2]
src=open(S+'/paths2.py').read().split("for name,(a,b,s) in seams.items():\n    da,ra")[0]
exec(src)
from PIL import Image,ImageDraw
tiles=[]
for name,cx,cz in targets:
    im=Image.new('RGB',(400,400)); px=im.load()
    for X in range(400):
        for Z in range(400):
            k=(int((cx-400*SC+X*2*SC)//4),int((cz-400*SC+Z*2*SC)//4))
            lv=[l for l in hf if k in hf[l]]
            px[X,Z]=(200,40,40) if k in blocked else ((60,90,60) if len(lv)==1 else (60,90,160)) if lv else (0,0,0)
    dr=ImageDraw.Draw(im)
    for l in c:
        for r in runs(l):
            dr.line([((p[0]-cx+400*SC)/(2*SC),(p[2]-cz+400*SC)/(2*SC)) for p in r],fill=(255,255,0),width=1)
    dr.text((3,3),name,fill=(255,255,255)); tiles.append(im)
sh=Image.new('RGB',(400*len(tiles),400))
for i,t in enumerate(tiles): sh.paste(t,(i*400,0))
sh.save(S+'/zoom.png')
