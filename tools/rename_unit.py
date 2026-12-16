"""Rename a unit (after merging a TU into a file under the wrong name): python tools/rename_unit.py old/path.cpp new/path.cpp (new must not exist). Moves the source too."""
import json, os, sys
os.chdir(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, "tools")
import merge_units as m
old, new = sys.argv[1], sys.argv[2]
assert not os.path.exists("src/" + new), new
p = "config/GSPP69/units.json"
u = json.load(open(p))
for x in u:
    if x["path"] == old:
        x["path"] = new
json.dump(u, open(p, "w", newline="\n"), indent=1)
sp = "config/GSPP69/splits.txt"
s = open(sp).read().replace(old + ":\n", new + ":\n")
open(sp, "w", newline="\n").write(s)
m.write_splits(u)
os.rename("src/" + old, "src/" + new)
stem_o = os.path.splitext(os.path.basename(old))[0]
stem_n = os.path.splitext(os.path.basename(new))[0]
f = "src/" + new
t = open(f, encoding="utf-8").read().replace(f"__sinit_{stem_o}_cpp", f"__sinit_{stem_n}_cpp")
open(f, "w", encoding="utf-8", newline="").write(t)
print("renamed", old, "->", new)
