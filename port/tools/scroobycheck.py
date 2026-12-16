#!/usr/bin/env python3
"""Check the game's stand-in Scrooby interfaces against the real ones, as GCC lays them out.

Game TUs declare their own copies of the front-end library's interfaces (Scrooby::Screen, Page,
Sprite...) in TODO(header) blocks, shaped after CodeWarrior's layout. A virtual call through such a
stand-in only reaches the right function on the port if GCC gives the stand-in the same vtable
shape as the real interface (include/scrooby/*.h), which the Fe* classes implement:
  * the same owner class for every slot from the primary address point on (a stand-in may stop
    early; the slots it does declare must line up), and
  * the same vbase-offset index for every virtual base (used to reach inherited methods).

Both sides come from g++ -fdump-lang-class. The real headers are compiled from a copy with the
pure specifiers removed, so the dump names each slot's owner.

Usage: scroobycheck.py <scratch dir> [source files...]  (default: every src/game TU that mentions
Scrooby or a CGui header). Prints one line per mismatching class and stand-in, exit 1 if any."""
import os
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.normpath(os.path.join(os.path.dirname(__file__), "..", ".."))
INTERFACES = ["Drawable", "BoundedDrawable", "Owner", "Text", "Sprite", "Group", "Layer", "Page",
              "Screen", "Polygon", "Movie", "Pure3dObject"]
FLAGS = ["-DPORT=1", "-mabi=sysv", "-include", "port/compat.h", "-w", "-fsigned-char",
         "-std=gnu++98", "-fpermissive", "-fno-exceptions", "-fdump-lang-class", "-S"]


def compile_dump(src, out_dir, extra_includes=()):
    base = os.path.join(out_dir, re.sub(r"\W", "_", os.path.basename(src)))
    inc = [a for d in extra_includes for a in ("-I", d)]
    inc += ["-I", os.path.join(ROOT, "include"), "-I", os.path.join(ROOT, "port", "include")]
    cmd = ["c++"] + inc + FLAGS + ["-o", base + ".s", "-dumpbase", base + ".cpp", src]
    r = subprocess.run(cmd, capture_output=True, text=True)
    dumps = [f for f in os.listdir(out_dir) if f.startswith(os.path.basename(base) + ".cpp.")
             and f.endswith(".class")]
    if r.returncode or not dumps:
        return None
    return open(os.path.join(out_dir, dumps[0]), encoding="utf-8", errors="replace").read()


def parse(dump):
    """{class: (owners from the primary address point, {virtual base: vbaseoffset})}"""
    vtables = {}
    for m in re.finditer(r"^Vtable for (Scrooby::\w+)\n\S+: \d+ entries\n((?:\d+ +.*\n)*)", dump,
                         re.M):
        entries = [line.split(None, 1)[1] for line in m.group(2).splitlines()]
        vtables[m.group(1)] = entries
    out = {}
    for m in re.finditer(r"^Class (Scrooby::\w+)\n((?:.*\S.*\n)*)", dump, re.M):
        name, body = m.group(1), m.group(2)
        if name not in vtables:
            continue
        point = re.search(r"vptr=\(\(& \S+\) \+ (\d+)\)", body)
        if not point:
            continue
        index = int(point.group(1)) // 4
        owners = []
        for e in vtables[name][index:]:
            f = re.match(r"\(int \(\*\)\(\.\.\.\)\)(Scrooby::\w+)::", e)
            if not f:
                if "_ZTI" in e or e.strip() in ("0", "(int (*)(...))0") or re.match(r"-?\d+$", e):
                    break  # the next address point's header
                owners.append(e)  # a thunk or the like: compared as is
                continue
            owners.append(f.group(1))
        vbases = {}
        for vb in re.finditer(r"^\s*(Scrooby::\w+) \(0x\w+\) \d+[^\n]*virtual[^\n]*\n\s*vbaseoffset=(-?\d+)",
                              body, re.M):
            vbases[vb.group(1)] = int(vb.group(2))
        out[name] = (owners, vbases)
    return out


def reference(scratch):
    shadow = os.path.join(scratch, "shadow", "scrooby")
    os.makedirs(shadow, exist_ok=True)
    for h in INTERFACES:
        src = os.path.join(ROOT, "include", "scrooby", h + ".h")
        text = open(src, encoding="utf-8").read()
        text = re.sub(r"\)(\s*const)?\s*=\s*0\s*;", r")\1;", text)
        open(os.path.join(shadow, h + ".h"), "w", encoding="utf-8").write(text)
    ref = os.path.join(scratch, "scrooby_ref.cpp")
    with open(ref, "w") as f:
        for h in INTERFACES:
            f.write('#include "scrooby/%s.h"\n' % h)
    dump = compile_dump(ref, scratch, [os.path.join(scratch, "shadow")])
    if dump is None:
        sys.exit("scroobycheck: the reference TU does not compile")
    return parse(dump)


def main():
    scratch = os.path.abspath(sys.argv[1])
    os.makedirs(scratch, exist_ok=True)
    files = sys.argv[2:]
    if not files:
        game = os.path.join(ROOT, "src", "game")
        for f in sorted(os.listdir(game)):
            if f.endswith(".cpp"):
                text = open(os.path.join(game, f), encoding="utf-8", errors="replace").read()
                if "Scrooby" in text or '#include "game/CGui' in text:
                    files.append(os.path.join(game, f))
    real = reference(scratch)
    tus = os.path.join(scratch, "tus")
    os.makedirs(tus, exist_ok=True)
    with ThreadPoolExecutor(max_workers=os.cpu_count() or 4) as pool:
        dumps = list(pool.map(lambda f: (f, compile_dump(f, tus)), files))
    bad = {}
    for f, dump in dumps:
        if dump is None:
            print("scroobycheck: %s did not compile" % os.path.relpath(f, ROOT))
            continue
        for cls, (owners, vbases) in parse(dump).items():
            if cls not in real:
                continue
            rowners, rvbases = real[cls]
            problems = []
            for i, o in enumerate(owners):
                if "__cxa_pure_virtual" in o and i < len(rowners):
                    continue  # the real (pure) interface itself
                if i >= len(rowners) or rowners[i] != o:
                    problems.append("slot %d is %s's, real %s's" % (
                        i, o.replace("Scrooby::", ""),
                        rowners[i].replace("Scrooby::", "") if i < len(rowners) else "none"))
                    break
            for vb, off in vbases.items():
                if vb in rvbases and rvbases[vb] != off:
                    problems.append("vbase %s at %d, real %d" % (vb.replace("Scrooby::", ""), off,
                                                                 rvbases[vb]))
                elif vb not in rvbases:
                    problems.append("virtual base %s is not in the real class"
                                    % vb.replace("Scrooby::", ""))
            if problems:
                key = (cls, "; ".join(problems))
                bad.setdefault(key, []).append(os.path.relpath(f, ROOT))
    for (cls, why), where in sorted(bad.items()):
        print("%s: %s  [%d TUs, e.g. %s]" % (cls, why, len(where), where[0]))
    print("scroobycheck: %d TUs, %d mismatches" % (len(files), len(bad)))
    sys.exit(1 if bad else 0)


if __name__ == "__main__":
    main()
