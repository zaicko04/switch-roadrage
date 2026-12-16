import os, sys, subprocess
from concurrent.futures import ThreadPoolExecutor
os.chdir(r"E:\Simpsons Road Rage Vita")
units = [l.strip() for l in open(sys.argv[1]) if l.strip()]
def run(d):
    r = subprocess.run([sys.executable, "tools/match.py", d], capture_output=True, text=True)
    s = [l for l in (r.stdout + r.stderr).splitlines() if l.startswith("SUMMARY")]
    return s[-1] if s else f"SUMMARY {d} FAILED"
with ThreadPoolExecutor(6) as ex:
    res = list(ex.map(run, units))
open(sys.argv[2], "w").write("\n".join(res) + "\n")
import re
m=c=t=0
for l in res:
    a=re.search(r"matched=(\d+)/(\d+) code_ok=(\d+)",l)
    if a: m+=int(a[1]); t+=int(a[2]); c+=int(a[3])
print("total matched",m,"code_ok",c,"of",t)
