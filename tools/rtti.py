#!/usr/bin/env python3
"""Recover CodeWarrior RTTI records, base lists and vtables from main.dol.

CodeWarrior (GC 1.x) layout:
  type_info  = { const char* name; const BaseEntry* bases; }        (8 bytes, usually .sdata)
  BaseEntry  = { const type_info* base; s32 offset; } ... terminated by a 0 word
  vtable     = { const type_info* rtti; s32 this_offset; void (*fn[])(); }

usage:
  python tools/rtti.py report  > docs/classes.txt
  python tools/rtti.py apply   (renames lbl_ symbols in config/GSPP69/symbols.txt)
"""
import re, struct, sys, os, collections

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DOL = os.path.join(ROOT, "orig", "GSPP69", "sys", "main.dol")
SYMS = os.path.join(ROOT, "config", "GSPP69", "symbols.txt")

d = open(DOL, "rb").read()
offs = struct.unpack_from(">18I", d, 0)
addrs = struct.unpack_from(">18I", d, 0x48)
sizes = struct.unpack_from(">18I", d, 0x90)
segs = [(a, o, s, i < 7) for i, (o, a, s) in enumerate(zip(offs, addrs, sizes)) if s]
TEXT = [(a, a + s) for a, o, s, t in segs if t]
DATA = [(a, o, s) for a, o, s, t in segs if not t]


def is_code(v):
    return any(lo <= v < hi for lo, hi in TEXT) and v % 4 == 0


def rd32(addr):
    for a, o, s, _ in segs:
        if a <= addr <= a + s - 4:
            return struct.unpack_from(">I", d, o + addr - a)[0]
    return None


def cstr(addr):
    for a, o, s, _ in segs:
        if a <= addr < a + s:
            p = o + addr - a
            e = d.find(b"\0", p, p + 256)
            if e < 0:
                return None
            try:
                return d[p:e].decode("ascii")
            except UnicodeDecodeError:
                return None
    return None


NAME_RE = re.compile(r"^[A-Za-z_][A-Za-z0-9_:<>, *&]*$")

# 1. type_info candidates: any aligned 8-byte record in data whose word0 -> class-like string
rtti = {}
for a, o, s in DATA:
    for off in range(0, s - 7, 4):
        w0, w1 = struct.unpack_from(">II", d, o + off)
        name = cstr(w0) if w0 >= 0x80000000 else None
        if not name or not NAME_RE.match(name) or len(name) < 2:
            continue
        # string must start right after a NUL / alignment (avoid substrings)
        prev = cstr(w0 - 1)
        if prev is not None and prev != "" and w0 % 4 != 0:
            continue
        rtti[a + off] = [name, w1]


def bases_of(ptr):
    out = []
    if not ptr:
        return out
    p = ptr
    while len(out) < 16:
        b = rd32(p)
        if not b:
            break
        if b not in rtti:
            return None
        out.append((b, rd32(p + 4)))
        p += 8
    return out


for k in list(rtti):
    bl = bases_of(rtti[k][1])
    if bl is None:
        del rtti[k]
    else:
        rtti[k].append(bl)

# 1b. drop records nothing points at (data pointers or code references in the asm)
def _code_refs():
    refs = set()
    asm = os.path.join(ROOT, "build", "GSPP69", "asm")
    if os.path.isdir(asm):
        for f in os.listdir(asm):
            for m in re.finditer(r"lbl_([0-9A-F]{8})", open(os.path.join(asm, f)).read()):
                refs.add(int(m.group(1), 16))
    return refs


_data_words = set()
for a, o, s in DATA:
    _data_words.update(struct.unpack_from(f">{s // 4}I", d, o))
_crefs = _code_refs()
for k in list(rtti):
    if k not in _data_words and k not in _crefs:
        del rtti[k]

# 2. vtables: word0 in rtti, word1 small (this offset, <= 0), then code pointers
vtables = {}
for a, o, s in DATA:
    for off in range(0, s - 11, 4):
        w0, w1, w2 = struct.unpack_from(">III", d, o + off)
        if w0 not in rtti:
            continue
        sw1 = w1 - (1 << 32) if w1 & 0x80000000 else w1
        if not (-0x10000 < sw1 <= 0):
            continue
        if not (is_code(w2) or w2 == 0):
            continue
        fns, p = [], a + off + 8
        while True:
            v = rd32(p)
            if v is None or p in rtti:
                break
            if is_code(v):
                fns.append(v)
            elif v == 0:
                nxt = rd32(p + 4)
                if nxt is not None and (is_code(nxt) or nxt == 0) and (p + 4) not in rtti and rd32(p + 4) not in rtti:
                    fns.append(0)
                else:
                    break
            else:
                break
            p += 4
        while fns and fns[-1] == 0:
            fns.pop()
        if fns:
            vtables[a + off] = (w0, -sw1, fns)


def mangle(name):
    name = name.strip()
    if "<" in name or " " in name or "*" in name or "&" in name:
        return None
    parts = name.split("::")
    if len(parts) == 1:
        return f"{len(name)}{name}"
    return "Q2" + "".join(f"{len(p)}{p}" for p in parts) if len(parts) == 2 else None


def report():
    byname = collections.defaultdict(list)
    for k, (n, bp, bl) in rtti.items():
        byname[n].append(k)
    print(f"# {len(byname)} classes, {len(rtti)} type_info copies, {len(vtables)} vtables\n")
    fn_owner = collections.defaultdict(set)
    for va, (ti, toff, fns) in vtables.items():
        for f in fns:
            if f:
                fn_owner[f].add(rtti[ti][0])
    for n in sorted(byname):
        copies = byname[n]
        bl = rtti[copies[0]][2]
        bases = ", ".join(f"{rtti[b][0]}@{o:#x}" for b, o in bl)
        print(f"class {n}" + (f" : {bases}" if bases else ""))
        print(f"  type_info copies: {' '.join(hex(c) for c in copies)}")
        for va, (ti, toff, fns) in sorted(vtables.items()):
            if rtti[ti][0] == n:
                print(f"  vtable {va:#x} (this-offset {toff:#x}), {len(fns)} slots:")
                for i, f in enumerate(fns):
                    own = fn_owner.get(f, set())
                    print(f"    [{i:2}] {f:#010x}" + (f"   (shared: {', '.join(sorted(own))})" if len(own) > 1 else ""))
        print()


def apply():
    names = {}
    for k, (n, bp, bl) in rtti.items():
        m = mangle(n)
        if m:
            names[k] = f"__RTTI__{m}"
    for va, (ti, toff, fns) in vtables.items():
        m = mangle(rtti[ti][0])
        if m and toff == 0:
            names[va] = f"__vt__{m}"
    lines = open(SYMS).read().splitlines()
    out, n_ren = [], 0
    for l in lines:
        mm = re.match(r"(lbl_[0-9A-F]{8}) = (\.\w+):0x([0-9A-F]+);(.*)", l)
        if mm:
            addr = int(mm.group(3), 16)
            if addr in names:
                rest = mm.group(4)
                if "scope:global" in rest:
                    rest = rest.replace("scope:global", "scope:local")
                l = f"{names[addr]} = {mm.group(2)}:0x{mm.group(3)};{rest}"
                n_ren += 1
        out.append(l)
    open(SYMS, "w", newline="\n").write("\n".join(out) + "\n")
    print(f"renamed {n_ren} symbols ({len(names)} candidates)")


if __name__ == "__main__":
    {"report": report, "apply": apply}[sys.argv[1]]()
