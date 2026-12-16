#!/usr/bin/env python3
"""Infer translation-unit (TU) boundaries in .text from TU-local data references.

CodeWarrior emits float/double constants (.sdata2), string literals and per-TU RTTI
copies as data private to the TU that uses them. So every such data item glues together
all functions that reference it: no TU boundary can fall between the first and last
referencing function. The finest partition consistent with all these intervals (and with
the monotonic ordering of each private-data section) is a lower bound on the true TU split.

usage: python tools/tusplit.py [--min-gap N] > docs/re/tu_candidates.txt
Reads build/GSPP69/asm/*.s and config/GSPP69/symbols.txt.
"""
import os, re, sys, bisect, collections

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ASM = os.path.join(ROOT, "build", "GSPP69", "asm")
SYMS = os.path.join(ROOT, "config", "GSPP69", "symbols.txt")

sym_re = re.compile(r"^(\S+) = (\.\w+):0x([0-9A-F]+); // type:(\w+)(.*)$")
symbols = {}
funcs = []
for line in open(SYMS):
    m = sym_re.match(line.strip())
    if not m:
        continue
    name, sec, addr, typ, rest = m.groups()
    addr = int(addr, 16)
    symbols[name] = (sec, addr, typ, rest)
    if typ == "function" and sec in (".text", ".init"):
        sz = re.search(r"size:0x([0-9A-F]+)", rest)
        funcs.append((addr, name, int(sz.group(1), 16) if sz else 4))
funcs.sort()
faddrs = [f[0] for f in funcs]


def private(name):
    """Is this data symbol TU-private (compiler-generated / literal / RTTI copy)?"""
    s = symbols.get(name)
    if not s:
        return False
    sec, addr, typ, rest = s
    if sec == ".sdata2":
        return True
    if "data:string" in rest and sec in (".data", ".rodata", ".sdata"):
        return True
    if name.startswith("__RTTI__"):
        return True
    return False


# map: data symbol -> set of function indices referencing it
refs = collections.defaultdict(set)
# vtables referencing RTTI copies: treat vtable's referencing functions as referencing the RTTI too
cur = None
for fn in sorted(os.listdir(ASM)):
    for line in open(os.path.join(ASM, fn)):
        if line.startswith(".fn "):
            cur = line.split()[1].rstrip(",")
            continue
        if line.startswith(".endfn"):
            cur = None
            continue
        if cur is None or "/*" not in line:
            continue
        for m in re.finditer(r"\b(lbl_[0-9A-F]{8}|__RTTI__[\w$]+|__vt__[\w$]+)", line.split("*/", 1)[1]):
            if private(m.group(1)):
                refs[m.group(1)].add(cur)

idx = {name: i for i, (a, name, s) in enumerate(funcs)}
# glue intervals
cover = [0] * (len(funcs) + 1)
for d, users in refs.items():
    ids = sorted(idx[u] for u in users if u in idx)
    if len(ids) > 1:
        cover[ids[0] + 1] += 1
        cover[ids[-1] + 1] -= 1
# prefix sum: boundary allowed before function i if running sum == 0
bounds, run = [0], 0
for i in range(1, len(funcs)):
    run += cover[i]
    if run == 0:
        bounds.append(i)
bounds.append(len(funcs))

# Merge pieces that contain no private data at all into the previous piece
# (they carry no evidence of being separate).
has_data = set()
for d, users in refs.items():
    for u in users:
        if u in idx:
            has_data.add(idx[u])
pieces = []
for a, b in zip(bounds, bounds[1:]):
    pieces.append([a, b])

print(f"# {len(funcs)} functions -> {len(pieces)} finest-partition pieces")
print("# start      end        funcs  first_fn")
for a, b in pieces:
    s = funcs[a][0]
    e = funcs[b - 1][0] + funcs[b - 1][2]
    print(f"{s:08X}   {e:08X}   {b - a:5}  {funcs[a][1]}")


# ---------------------------------------------------------------------------
# Pass 2: class ownership.  Label each function with the class whose vtable it is
# (uniquely) a slot of, or whose vtable it stores (ctor/dtor).  Unlabelled functions
# inherit the label of neighbours when both sides agree.  A unit boundary is placed
# where the label changes, at the first point not covered by a glue interval, and at
# every dtk auto-split boundary.
def class_units():
    vt_class = {}
    for name in symbols:
        m = re.match(r"__vt__(\d+)(\w+?)(\$[0-9A-F]+)?$", name)
        if m:
            vt_class[name] = m.group(2)[: int(m.group(1))]
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import rtti as R  # noqa: E402  (re-uses the vtable scan)
    slot_owner = collections.defaultdict(set)
    for va, (ti, toff, fns) in R.vtables.items():
        for f in fns:
            if f:
                slot_owner[f].add(R.rtti[ti][0])
    label = [None] * len(funcs)
    stores = collections.defaultdict(set)
    cur = None
    for fn in sorted(os.listdir(ASM)):
        for line in open(os.path.join(ASM, fn)):
            if line.startswith(".fn "):
                cur = line.split()[1].rstrip(",")
            elif line.startswith(".endfn"):
                cur = None
            elif cur and "__vt__" in line:
                for m in re.finditer(r"(__vt__[\w$]+)@ha", line):
                    if m.group(1) in vt_class:
                        stores[cur].add(vt_class[m.group(1)])
    for i, (a, name, s) in enumerate(funcs):
        own = slot_owner.get(a, set())
        if len(own) == 1:
            label[i] = next(iter(own))
        elif len(stores.get(name, ())) >= 1:
            # ctor/dtor store own vtable first; base-class vtables later. take most specific:
            # the class with the longest base chain among those stored
            cands = stores[name]
            label[i] = max(cands, key=lambda c: (len([k for k, v in R.rtti.items() if v[0] == c and v[2]]), c))
    # fill gaps where both neighbours agree
    i = 0
    while i < len(funcs):
        if label[i] is None:
            j = i
            while j < len(funcs) and label[j] is None:
                j += 1
            left = label[i - 1] if i else None
            right = label[j] if j < len(funcs) else None
            if left and left == right:
                for k in range(i, j):
                    label[k] = left
            i = j
        else:
            i += 1
    # dtk auto-split starts
    auto = set()
    for fn in os.listdir(ASM):
        m = re.match(r"auto_(?:\d+_|fn_)([0-9A-F]{8})_text\.s", fn)
        if m:
            auto.add(int(m.group(1), 16))
    run, covered = 0, [False] * len(funcs)
    for i in range(1, len(funcs)):
        run += cover[i]
        covered[i] = run != 0
    units, start = [], 0
    for i in range(1, len(funcs)):
        brk = funcs[i][0] in auto and not covered[i]
        if not brk and not covered[i] and label[i] and label[i - 1] and label[i] != label[i - 1]:
            brk = True
        if brk:
            units.append((start, i))
            start = i
    units.append((start, len(funcs)))
    return units, label


if "--units" in sys.argv:
    units, label = class_units()
    sys.stdout = open(os.path.join(ROOT, "docs", "re", "units.txt"), "w")
    print(f"# {len(units)} provisional units (class-ownership + glue + dtk auto splits)")
    print("# start      end        funcs  majority_class")
    for a, b in units:
        c = collections.Counter(l for l in label[a:b] if l)
        cls = c.most_common(1)[0][0] if c else "-"
        e = funcs[b - 1][0] + funcs[b - 1][2]
        print(f"{funcs[a][0]:08X}   {e:08X}   {b - a:5}  {cls}")
