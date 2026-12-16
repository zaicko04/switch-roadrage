"""Find symbols that more than one decomp unit defines where the PE linker will reject it.

A COMDAT definition (inline function, template, implicit member) may appear in any number of
objects, but on PE it cannot be combined with an ordinary (non-COMDAT) definition of the same
symbol, and two ordinary definitions always clash. The linker reports only the first clash per
symbol; this lists all of them at once.

Usage: python port/tools/dupcheck.py port/build/libdecomp.a
"""
import collections, re, subprocess, sys

def main():
    lib = sys.argv[1]
    dump = subprocess.run(["objdump", "-t", lib], capture_output=True).stdout.decode(errors="replace")
    comdat = collections.defaultdict(set)   # object -> names defined in COMDAT sections
    defs = collections.defaultdict(list)    # name -> objects with a global definition
    obj = None
    sym = re.compile(r"\[\s*\d+\]\(sec\s+(-?\d+)\)\(fl [^)]*\)\(ty\s+\w+\)\(scl\s+(\d+)\) \(nx \d\) 0x[0-9a-f]+ (\S+)")
    for line in dump.splitlines():
        m = re.match(r"^(\S+\.obj):\s+file format", line)
        if m:
            obj = m.group(1)
            continue
        m = sym.match(line)
        if not m:
            continue
        sec, scl, name = int(m.group(1)), m.group(2), m.group(3)
        if scl == "3" and "$" in name and name.startswith("."):
            comdat[obj].add("_" + name.split("$", 1)[1])
        elif scl == "2" and sec > 0:
            defs[name].append(obj)
    for name, objs in sorted(defs.items()):
        if len(objs) < 2:
            continue
        plain = [o for o in objs if name not in comdat[o]]
        if plain:
            others = [o for o in objs if o not in plain[:1]]
            print("%s\n    ordinary: %s\n    also in:  %s" % (name, ", ".join(plain), ", ".join(others)))

if __name__ == "__main__":
    main()
