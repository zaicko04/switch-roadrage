"""python bounds.py set <unit> <start|-> <end|->   |  add <unit> <start> <end> [funcs]"""
import json, os, sys
os.chdir(r"E:\Simpsons Road Rage Vita"); sys.path.insert(0, "tools")
import merge_units as m
p = "config/GSPP69/units.json"; u = json.load(open(p))
a = sys.argv[1:]
if a[0] == "set":
    x = [x for x in u if x["path"] == a[1]][0]
    if a[2] != "-": x["start"] = a[2].upper().replace("0X", "")
    if a[3] != "-": x["end"] = a[3].upper().replace("0X", "")
elif a[0] == "add":
    u.append({"path": a[1], "start": a[2].upper().replace("0X",""), "end": a[3].upper().replace("0X",""), "funcs": int(a[4]) if len(a) > 4 else 0, "status": "NonMatching"})
    u.sort(key=lambda x: int(x["start"], 16))
json.dump(u, open(p, "w", newline="\n"), indent=1)
m.write_splits(u)
print("ok", a)
