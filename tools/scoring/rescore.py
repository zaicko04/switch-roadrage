"""Usage: python rescore.py <header-substring> [--out file.txt]
Lists every done unit that transitively includes a header whose path ends with
<header-substring> and prints match.py's SUMMARY line for each (plus a fuzzy total).
Run it before and after a header change and diff the outputs."""
import re, os, sys, subprocess
os.chdir(r"E:\Simpsons Road Rage Vita")
target = sys.argv[1]
out = sys.argv[sys.argv.index("--out") + 1] if "--out" in sys.argv else None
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
lines = []
for d in done:
    s = set()
    deps("src/" + d, s)
    if any(x.endswith(target) for x in s):
        r = subprocess.run([sys.executable, "tools/match.py", d], capture_output=True, text=True)
        txt = r.stdout + r.stderr
        summ = [l for l in txt.splitlines() if l.startswith("SUMMARY")]
        err = "Error" in txt or "error" in txt.lower() and not summ
        line = summ[-1] if summ else f"SUMMARY {d} COMPILE-FAILED"
        if "Error" in txt:
            line += "  [compile errors present]"
        lines.append(line)
        print(line, flush=True)
if out:
    open(out, "w").write("\n".join(lines) + "\n")
