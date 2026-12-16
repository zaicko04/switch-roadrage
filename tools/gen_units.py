#!/usr/bin/env python3
"""Turn docs/re/units.txt into splits.txt entries and config/GSPP69/units.json.

Each provisional unit becomes a text-only split named after its majority class.
units.json is read by configure.py to register the objects (NonMatching until
fully matched). Re-running is idempotent: existing units (by start address) keep
their names and status; only new ranges are added.

SDK/runtime range (0x800C9730..0x80104900) and .init are left to dtk's auto
splits for now; they will be replaced with known SDK sources separately.
"""
import json, os, re, collections

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
UNITS_TXT = os.path.join(ROOT, "docs", "re", "units.txt")
SPLITS = os.path.join(ROOT, "config", "GSPP69", "splits.txt")
UNITS_JSON = os.path.join(ROOT, "config", "GSPP69", "units.json")
SDK_LO, SDK_HI = 0x800C9730, 0x80104900


def area(cls):
    if cls.startswith(("rad", "IRad", "IRef", "radLinked")):
        return "radcore"
    if re.match(r"^t[A-Z]", cls) or cls.startswith(("P3D", "Pure3D")):
        return "pure3d"
    if cls.startswith(("Fe", "Scrooby")):
        return "scrooby"
    return "game"


def main():
    existing = {}
    if os.path.exists(UNITS_JSON):
        for u in json.load(open(UNITS_JSON)):
            existing[u["start"]] = u
    used = collections.Counter(os.path.splitext(os.path.basename(u["path"]))[0] for u in existing.values())
    units = []
    for line in open(UNITS_TXT):
        if line.startswith("#"):
            continue
        s, e, n, cls = line.split(maxsplit=3)
        cls = cls.strip()
        s_i, e_i = int(s, 16), int(e, 16)
        if s_i < SDK_LO < e_i:  # clip units that run into the SDK
            e_i = SDK_LO
            e = f"{e_i:08X}"
        if s_i < 0x800058E0 or (SDK_LO <= s_i < SDK_HI):
            continue
        if s in existing:
            units.append(existing[s]); continue
        base = cls.replace("::", "_") if cls != "-" else f"unk_{s}"
        base = re.sub(r"[^A-Za-z0-9_]", "_", base)
        used[base] += 1
        name = base if used[base] == 1 else f"{base}_{used[base]}"
        units.append({"path": f"{area(cls)}/{name}.cpp", "start": s, "end": e,
                      "funcs": int(n), "status": "NonMatching"})
    json.dump(units, open(UNITS_JSON, "w", newline="\n"), indent=1)

    # rewrite splits.txt: keep header (Sections block) and replace unit entries
    txt = open(SPLITS).read()
    head = txt.split("\n\n")[0]
    body = [head]
    for u in units:
        body.append(f"{u['path']}:\n\t.text       start:0x{u['start']} end:0x{u['end']}")
    open(SPLITS, "w", newline="\n").write("\n\n".join(body) + "\n")
    print(f"{len(units)} units written")


main()
