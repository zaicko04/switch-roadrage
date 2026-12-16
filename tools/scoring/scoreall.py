import os, sys, subprocess
from concurrent.futures import ThreadPoolExecutor
os.chdir(r"E:\Simpsons Road Rage Vita")
done = [l.strip() for l in open("config/GSPP69/done.txt") if l.strip() and not l.startswith("#")]
def run(d):
    r = subprocess.run([sys.executable, "tools/match.py", d], capture_output=True, text=True)
    s = [l for l in (r.stdout + r.stderr).splitlines() if l.startswith("SUMMARY")]
    return s[-1] if s else f"SUMMARY {d} FAILED"
with ThreadPoolExecutor(6) as ex:
    res = list(ex.map(run, done))
open(sys.argv[1], "w").write("\n".join(res) + "\n")
