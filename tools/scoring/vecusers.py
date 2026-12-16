import re, os, sys
os.chdir(r"E:\Simpsons Road Rage Vita")
target = sys.argv[1] if len(sys.argv) > 1 else "msl/vector"
inc = re.compile(r'#include\s+"([^"]+)"')


def deps(path, seen):
    if path in seen or not os.path.exists(path):
        return
    seen.add(path)
    for m in inc.findall(open(path, encoding="utf-8", errors="ignore").read()):
        for base in ("include/", os.path.dirname(path) + "/", ""):
            p = os.path.normpath(base + m).replace(os.sep, "/")
            if os.path.exists(p):
                deps(p, seen)
                break


done = [l.strip() for l in open("config/GSPP69/done.txt") if l.strip() and not l.startswith("#")]
for d in done:
    s = set()
    deps("src/" + d, s)
    if any(x.endswith(target) for x in s):
        print(d)
