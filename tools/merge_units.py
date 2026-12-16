#!/usr/bin/env python3
"""Merge provisional units into one real translation unit.

usage: python tools/merge_units.py game/Main.cpp game/Main_2.cpp [pure3d/Other.cpp ...]

- The main unit's .text range is extended to cover all listed units (they must be adjacent).
- Each other unit's source (if any) is folded into the main source: its `// 0xADDR`,
  `// @rename`, `// @data` and `// @stripped` lines are appended to the main file (the
  `#include` of the main file and UNIT-NOTE comments are dropped). `__sinit_<other>_cpp` names
  become `__sinit_<main>_cpp`.
- The other units are removed from units.json / splits.txt / done.txt and their files deleted.
Run `python configure.py` afterwards (ninja does it automatically).
"""
import json, os, re, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CFG = os.path.join(ROOT, "config", "GSPP69")
KEEP = re.compile(r"^\s*//\s*(?:0x8[0-9A-Fa-f]{7}\s*$|@rename\s|@data\s|@stripped\s*$)")


def stem(p):
    return os.path.splitext(os.path.basename(p))[0]


def write_splits(units, moved=None):
    """Rewrite the unit sections of splits.txt from units.json, keeping each unit's non-.text
    section lines (.ctors, .data, ...). `moved` maps a removed unit to the unit that absorbs
    its extra section lines."""
    NL = chr(10)
    p = os.path.join(CFG, "splits.txt")
    blocks = open(p).read().split(NL + NL)
    head = blocks[0]
    extra = {}
    for b in blocks[1:]:
        lines = [l for l in b.split(NL) if l.strip()]
        if not lines:
            continue
        name = lines[0].rstrip(":")
        extra[name] = [l for l in lines[1:] if not l.strip().startswith(".text")]
    for src, dst in (moved or {}).items():
        extra.setdefault(dst, []).extend(extra.pop(src, []))

    def key(l):
        m = re.search(r"start:0x([0-9A-Fa-f]+)", l)
        return (l.split()[0], int(m.group(1), 16) if m else 0)

    body = [head]
    for u in units:
        ex = sorted(extra.get(u["path"], []), key=key)
        text = chr(9) + f".text       start:0x{u['start']} end:0x{u['end']}"
        body.append(NL.join([u["path"] + ":", text] + ex))
    open(p, "w", newline=NL).write((NL + NL).join(body) + NL)


def main(main_unit, others):
    units = json.load(open(os.path.join(CFG, "units.json")))
    by = {u["path"]: u for u in units}
    for p in [main_unit] + others:
        if p not in by:
            sys.exit(f"unknown unit {p}")
    group = sorted([by[p] for p in [main_unit] + others], key=lambda u: int(u["start"], 16))
    for a, b in zip(group, group[1:]):
        if a["end"] != b["start"]:
            sys.exit(f"units not adjacent: {a['path']} ends {a['end']}, {b['path']} starts {b['start']}")
    m = by[main_unit]
    m["start"], m["end"] = group[0]["start"], group[-1]["end"]
    m["funcs"] = sum(u["funcs"] for u in group)
    for o in others:  # never delete real code: only include-wrappers/annotation files may be merged away
        osrc = os.path.join(ROOT, "src", o)
        if os.path.exists(osrc):
            body = [l for l in open(osrc, encoding="utf-8").read().splitlines()
                    if l.strip() and not l.strip().startswith(("//", "#include"))]
            if body:
                sys.exit(f"{o} contains code ({body[0].strip()[:60]!r}); merge into it instead and rename the unit")
    msrc = os.path.join(ROOT, "src", main_unit)
    text = open(msrc, encoding="utf-8").read().rstrip("\n") + "\n" if os.path.exists(msrc) else ""
    extra = []
    for o in others:
        osrc = os.path.join(ROOT, "src", o)
        if os.path.exists(osrc):
            lines = [l for l in open(osrc, encoding="utf-8").read().splitlines() if KEEP.match(l)]
            lines = [l.replace(f"__sinit_{stem(o)}_cpp", f"__sinit_{stem(main_unit)}_cpp") for l in lines]
            if lines:
                extra.append(f"// (merged from {o})")
                extra += lines
            os.remove(osrc)
    if extra and text:
        text += "\n" + "\n".join(extra) + "\n"
        open(msrc, "w", encoding="utf-8", newline="\n").write(text)
    units = [u for u in units if u["path"] not in others]
    json.dump(units, open(os.path.join(CFG, "units.json"), "w", newline="\n"), indent=1)
    write_splits(units, {o: main_unit for o in others})
    dp = os.path.join(CFG, "done.txt")
    if os.path.exists(dp):
        keep = [l for l in open(dp).read().splitlines() if l.strip() not in others]
        open(dp, "w", newline="\n").write("\n".join(keep) + "\n")
    print(f"{main_unit}: {m['start']}-{m['end']} ({m['funcs']} funcs), merged {len(others)} units")


if __name__ == "__main__":
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    main(sys.argv[1], sys.argv[2:])
