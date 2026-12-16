# route.py <scratch> x0 z0 x1 z1 : shape-aware A* between two points, prints "x,z;..." (every 5th cell)
import sys
S=sys.argv[1]; a=tuple(map(float,sys.argv[2:6])); sys.argv=sys.argv[:2]
exec(open(S+'/paths4.py').read().split("for name,(a,b,s) in seams.items():\n    da,ra")[0])
r=astar((a[0],0,a[1]),(a[2],0,a[3]))
print(';'.join(f'{p[0]:.0f},{p[2]:.0f}' for p in r) if r else 'NONE')
