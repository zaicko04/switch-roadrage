"""List the port's stubbed symbols with what the decomp says they are.

For each placeholder in build/gen/stubs.c, finds the declarations of its name in src/ and
include/ and pulls the trailing comment (the decomp notes SDK names there: `// log10f`), plus the
symbols.txt name at its address, and groups them by the GameCube library they came from.

Usage: python port/tools/stubinventory.py port/build/gen > port/build/gen/stub_inventory.txt
"""
import collections, os, re, sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
sys.path.insert(0, os.path.dirname(__file__))
import gcrefs

def main():
    gen = sys.argv[1]
    stubs = []
    for line in open(os.path.join(gen, "stubs.c")):
        m = re.search(r'__asm__\("([^"]+)"\)', line)
        if m and "port_stub_data" not in line and line.startswith("void"):
            a = re.search(r"0x([0-9A-F]{8})u", next_line(gen, m.group(1)) or "")
        if m:
            stubs.append(m.group(1))
    lines = open(os.path.join(gen, "stubs.c")).read()
    entries = []
    for sym in dict.fromkeys(stubs):
        addr = re.search(r'%s.*?0x([0-9A-F]{8})' % re.escape(sym), lines, re.S)
        addr = int(addr.group(1), 16) if addr else 0
        is_data = ("port_stub_data" in lines.split(sym)[0].rsplit("\n", 1)[-1])
        entries.append((sym, addr, is_data))
    names_at = collections.defaultdict(list)
    for n, a, _, _ in gcrefs.read_symbols():
        names_at[a].append(n)
    # Comments on declarations, by stand-in name.
    plain = {e[0].lstrip("_"): e for e in entries}
    notes = collections.defaultdict(set)
    pat = re.compile(r"\b(fn_8[0-9A-F]{7}|lbl_8[0-9A-F]{7})\b[^;]*;\s*//\s*(.+)")
    for base in ("src", "include"):
        for dp, _, files in os.walk(os.path.join(ROOT, base)):
            for f in files:
                if not f.endswith((".c", ".cpp", ".h", ".hpp")):
                    continue
                for line in open(os.path.join(dp, f), encoding="utf-8", errors="replace"):
                    m = pat.search(line)
                    if m and m.group(1) in plain:
                        notes[m.group(1)].add(m.group(2).strip()[:70])
    groups = collections.defaultdict(list)
    for sym, addr, is_data in entries:
        named = [n for n in names_at.get(addr, []) if not re.match(r"(fn|lbl)_8", n)]
        group = library(addr)
        note = "; ".join(sorted(notes.get(sym.lstrip("_"), ())))
        groups[group].append("%s%-26s %08X %-28s %s" % ("D " if is_data else "  ", sym, addr,
                                                        ",".join(named)[:28], note))
    for g in sorted(groups, key=lambda g: -len(groups[g])):
        print("== %s (%d)" % (g, len(groups[g])))
        for e in sorted(groups[g], key=lambda e: e.split()[1] if e.startswith("D") else e.split()[0]):
            print("  " + e)

def next_line(gen, sym):
    return None

def library(a):
    if a == 0:
        return "no address"
    if 0x800C9730 <= a < 0x800F8000:
        return "Nintendo SDK"
    if 0x800F8000 <= a < 0x80104900:
        return "MSL C / runtime"
    if 0x801A3F00 <= a < 0x801D03E4:
        return "FreeType / libpng / zlib"
    if a >= 0x801FC000:
        return "data"
    return "game code"

if __name__ == "__main__":
    main()
