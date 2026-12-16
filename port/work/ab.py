import re, sys, glob, statistics as st
LOGS = 'E:/Simpsons Road Rage Vita/port/work/vita_logs/'
def load(name):
    f = glob.glob(LOGS + name) or glob.glob(LOGS + '*_' + name + '_log.txt')
    rows = []; cur = None
    for l in open(f[0], errors='replace'):
        m = re.match(r'\[perf\] ([\d.]+) fps, ([\d.]+) ms busy per frame, (\d+) draws / (\d+) verts per frame \(at ([\d.]+) s\)', l)
        if m: cur = dict(fps=float(m[1]), draws=int(m[3]), verts=int(m[4]), t=float(m[5])); continue
        m = re.match(r'\[time\] per frame \(ms\): game ([\d.]+) \(max ([\d.]+), (\d+) over 16\).*display ([\d.]+) fps.*submission thread ([\d.]+)', l)
        if m and cur:
            cur.update(game=float(m[1]), mx=float(m[2]), over=int(m[3]), disp=float(m[4]), sub=float(m[5])); rows.append(cur); cur = None
    return rows
lo, hi = 127, 150
args = sys.argv[1:]
if args and args[0].startswith('-w'):
    lo, hi = map(float, args[0][2:].split(',')); args = args[1:]
for name in args:
    r = [x for x in load(name) if lo <= x['t'] <= hi and x['draws'] > 300]
    if len(r) < 3: print(name, 'too few rows', len(r)); continue
    xs = [x['draws'] for x in r]; ys = [x['game'] for x in r]
    mx, my = st.mean(xs), st.mean(ys)
    sxx = sum((x-mx)**2 for x in xs) or 1
    b = sum((x-mx)*(y-my) for x, y in zip(xs, ys)) / sxx; a = my - b*mx
    res = st.pstdev([y - (a+b*x) for x, y in zip(xs, ys)])
    print(f"{name:16s} n={len(r):2d} game {my:5.2f} draws {mx:4.0f} verts {st.mean(x['verts'] for x in r)/1000:4.0f}k over16 {sum(x['over'] for x in r):4d} sec<59.5 {sum(1 for x in r if x['disp']<59.5):2d} mindisp {min(x['disp'] for x in r):.1f} | us/draw-ratio {1000*my/mx:5.2f} fit@650 {a+b*650:5.2f} @700 {a+b*700:5.2f} slope {1000*b:4.1f}us res {res:.2f}")
