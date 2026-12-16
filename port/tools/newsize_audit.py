#!/usr/bin/env python3
"""Compares every heap allocation in the port with the GameCube's allocation size.

Decompiled units declare local stand-ins for classes from other units, with only the members
they use. When such a unit does `new SomeClass`, the port allocates sizeof(stand-in), and the
real constructor (or later code) writes past the end of the block. On the GameCube the size is
the `li r3, N` before `bl __nw__FUl` (or another operator new); in the port it is the constant
stored to (%esp) before `call __Znwj` / `__Znaj` (or a class's own operator new).

GameCube side: build/GSPP69/asm (every function's address, its operator new calls, the size
and the constructor called on the result). Port side: a port build's libdecomp.a, disassembled;
each function's GameCube address comes from the `// 0x8...` comment of its definition, as in
linkmap.py. Use a Debug (-O0) build so that nothing is inlined into another function.

Allocations are paired per function: same constructor class and size, then same size, then same
class, then code order. An allocation whose function has no GameCube counterpart is compared
with the GameCube allocations followed by the same class's constructor. Arrays (new T[n]) are
compared by element size where both sides show it.

Every unit's view of every class is also read (-fdump-lang-class, into <build>/newsize_dumps;
--reuse keeps the last dumps): an allocation smaller than another unit's view of the same class
is listed under STAND-IN, whatever the GameCube did.

Usage: python port/tools/newsize_audit.py [port build dir] [--all] [--reuse]
       (default port/build; --all also lists the matching and unpaired allocations)
Output: STAND-IN, SMALLER (port block smaller than the GameCube's: a heap overrun, unless every
        port unit agrees on the smaller size, e.g. CodeWarrior's 8-byte-aligned sizeof or its
        virtual-base pointers in Scrooby), larger (harmless), unknown/unpaired.

Known benign SMALLER results (2026-12): tCamera, Lane/CrashLane, RectTriggerVolume,
UniformNonRationalBSpline, tEntityTable (CodeWarrior rounds their sizeof up to 8; nothing uses
the last word), the Scrooby Fe* classes (virtual inheritance: CodeWarrior stores vbase pointers
in the object, GCC in the vtable), new tColour[] (CodeWarrior's array header).
"""
import collections, os, re, subprocess, sys

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
ASM = os.path.join(ROOT, "build", "GSPP69", "asm")
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import linkmap, toolchain  # noqa: E402


# Array allocations are recorded as ELEM + sizeof(element) (when the code shows it).
ELEM = 0x10000000


def fmt_size(s):
    if s is None:
        return "?"
    return "[0x%X]" % (s - ELEM) if s >= ELEM else "0x%X" % s


# --- GameCube ----------------------------------------------------------------------------------
GC_FN = re.compile(r"^# \.text:0x[0-9A-Fa-f]+ \| 0x(8[0-9A-Fa-f]{7}) \| size: 0x([0-9A-Fa-f]+)")
GC_FN_NAME = re.compile(r'^\.fn "?([^",]+)"?,')
GC_INS = re.compile(r"^/\* ([0-9A-F]{8}) [0-9A-F]{8}\s+[0-9A-F ]{11}\s+\*/\s*(\S+)\s*(.*)$")
GC_NEW = re.compile(r"^(__nwa?__|fn_801D1564$)")


def gc_size_reg(op):
    """The size register of an allocator: operator new(size, ...) takes it in r3, radcore's
    radMemoryAlloc(allocator, size) (fn_801D1564, inlined from radObject::operator new) in r4."""
    return "r4" if op == "fn_801D1564" else "r3"


def cw_class(sym):
    """'Foo::Bar' for a CodeWarrior constructor symbol __ct__<class>F..., else None."""
    m = re.match(r"^__ct__(.*)$", sym)
    if not m:
        return None
    s = m.group(1)
    def one(s):
        n = re.match(r"^(\d+)", s)
        if not n:
            return None, s
        k = int(n.group(1))
        start = len(n.group(1))
        return s[start:start + k], s[start + k:]
    if s.startswith("Q"):
        cnt = int(s[1])
        s = s[2:]
        parts = []
        for _ in range(cnt):
            p, s = one(s)
            if p is None:
                return None
            parts.append(p)
        return "::".join(parts)
    p, _ = one(s)
    return p


def strip_templates(name):
    out, depth = "", 0
    for ch in name or "":
        if ch == "<":
            depth += 1
        elif ch == ">":
            depth -= 1
        elif depth == 0:
            out += ch
    return out.replace(" ", "")


def gc_allocations():
    """[(function address, function name, call address, size or None, ctor class or None, op)]"""
    allocs = []
    for dirpath, _, files in os.walk(ASM):
        for f in files:
            if not f.endswith(".s"):
                continue
            fn_addr = fn_name = None
            ins = []  # (addr, mnemonic, operands) of the current function

            def flush():
                for i, (a, mn, ops) in enumerate(ins):
                    if mn != "bl" or not GC_NEW.match(ops):
                        continue
                    size = None
                    reg = gc_size_reg(ops)
                    for b, mn2, ops2 in reversed(ins[max(0, i - 48):i]):
                        if re.match(r"^" + reg + r"\b", ops2) and mn2 not in ("stw", "stb", "sth", "cmpwi", "cmplwi", "cmpw", "cmplw", "stfs"):
                            m = re.match(r"^" + reg + r", (0x[0-9a-fA-F]+|\d+)$", ops2)
                            if mn2 == "li" and m:
                                size = int(m.group(1), 0)
                            break
                        if mn2 == "bl" or mn2 == "blrl" or mn2 == "bctrl":
                            break
                    if size is None and ops.startswith("__nwa"):
                        # new T[n]: n * sizeof(T) (+ the array header); record sizeof(T)
                        for b, mn2, ops2 in reversed(ins[max(0, i - 12):i]):
                            m = re.match(r"^r\d+, r\d+, (0x[0-9a-fA-F]+|\d+)$", ops2)
                            if mn2 == "mulli" and m:
                                size = ELEM + int(m.group(1), 0)
                                break
                            if mn2 == "slwi" and m:
                                size = ELEM + (1 << int(m.group(1), 0))
                                break
                            m = re.match(r"^r\d+, r\d+, (\d+), 0, (\d+)$", ops2)
                            if mn2 == "rlwinm" and m and int(m.group(1)) + int(m.group(2)) == 31:
                                size = ELEM + (1 << int(m.group(1)))
                                break
                            if mn2 in ("bl", "blrl", "bctrl"):
                                break
                    ctor = None
                    for b, mn2, ops2 in ins[i + 1:i + 40]:
                        if mn2 == "bl":
                            if GC_NEW.match(ops2):
                                break
                            c = cw_class(ops2.strip('"'))
                            if c:
                                ctor = c
                                break
                    allocs.append((fn_addr, fn_name, a, size, ctor, ops.strip('"')))

            for line in open(os.path.join(dirpath, f), encoding="utf-8", errors="replace"):
                m = GC_FN.match(line)
                if m:
                    flush()
                    fn_addr, fn_name, ins = int(m.group(1), 16), None, []
                    continue
                m = GC_FN_NAME.match(line)
                if m and fn_addr is not None:
                    fn_name = m.group(1)
                    continue
                m = GC_INS.match(line)
                if m and fn_addr is not None:
                    ins.append((int(m.group(1), 16), m.group(2), m.group(3).strip()))
            flush()
    return allocs


# --- Port --------------------------------------------------------------------------------------
def port_new_symbol(name):
    """True for a (possibly class-specific) operator new / new[] symbol."""
    n = name.lstrip("_")
    return n in ("Znwj", "Znaj") or bool(re.match(r"^ZN.*(nw|na)Ej", n))


def port_allocations(build):
    TC = toolchain.Toolchain(build)
    linkmap.TC = TC
    lib = os.path.join(build, "libdecomp.a")
    # function symbol -> GameCube address
    addr_of = {}
    unplaced = []
    by_addr = collections.defaultdict(set)
    member = None
    for l in linkmap.run([TC.tool("nm"), "-l", "--defined-only", lib]).splitlines():
        if l.endswith(":") and "\t" not in l and " " not in l:
            member = l[:-1]
            continue
        head, _, loc = l.partition("\t")
        parts = head.split()
        if len(parts) < 3 or parts[1] not in "TtWw":
            continue
        m = re.match(r"(.*):(\d+)$", loc.strip()) if loc else None
        a = linkmap.address_for(m.group(1).replace("/", os.sep), int(m.group(2))) if m else None
        if a is None:
            unplaced.append((parts[2], member))
        else:
            by_addr[a].add(parts[2])
    linkmap.place_by_definition(unplaced, by_addr)
    for a, names in by_addr.items():
        for n in names:
            addr_of.setdefault(n, a)

    out = subprocess.run([TC.tool("objdump"), "-d", "-r", "-l", "--no-show-raw-insn", lib],
                         capture_output=True, text=True, errors="replace").stdout
    allocs = []  # (symbol, unit, size, ctor symbol, source loc, op)
    unit = sym = None
    loc = None
    body = []

    def flush():
        for i, (kind, val, l) in enumerate(body):
            if kind != "call" or not port_new_symbol(val):
                continue
            size = None
            for k2, v2, _ in reversed(body[max(0, i - 8):i]):
                if k2 == "ins":
                    m = re.match(r"^movl\s+\$0x([0-9a-f]+),\(%esp\)$", v2)
                    if m:
                        size = int(m.group(1), 16)
                        break
                    m = re.match(r"^push\s+\$0x([0-9a-f]+)$", v2)
                    if m:
                        size = int(m.group(1), 16)
                        break
                    if re.search(r",\(%esp\)$", v2):
                        break
                elif k2 == "call":
                    break
            if size is None and val.lstrip("_").startswith("Zna"):
                # new T[n]: GCC checks n against PTRDIFF_MAX / sizeof(T) (minus the cookie)
                for k2, v2, _ in reversed(body[max(0, i - 16):i]):
                    if k2 == "call":
                        break
                    m = re.match(r"^cmp \$0x([0-9a-f]+),", v2)
                    if m:
                        limit = int(m.group(1), 16)
                        for e in range(max(1, 0x7FFFFFFF // (limit + 1)), 0x7FFFFFFF // limit + 2):
                            if any((0x7FFFFFFF - c) // e == limit for c in (0, 4, 8)):
                                size = ELEM + e
                                break
                        break
            ctor = None
            for k2, v2, _ in body[i + 1:i + 30]:
                if k2 == "call":
                    if port_new_symbol(v2):
                        break
                    if re.match(r"^__ZN.*C[12]E", v2):
                        ctor = v2
                        break
            allocs.append((sym, unit, size, ctor, l, val))

    pending_call = False
    for line in out.splitlines():
        m2 = re.match(r"^(\S+\.obj):\s+file format", line)
        if m2:
            flush(); body = []
            unit = m2.group(1)
            continue
        m = re.match(r"^[0-9a-f]{8} <(.*)>:$", line)
        if m:
            flush(); body = []
            sym = m.group(1)
            continue
        m = re.match(r"^(\S.*):(\d+)( \(discriminator \d+\))?$", line)
        if m and not line.startswith(" "):
            loc = "%s:%s" % (m.group(1), m.group(2))
            continue
        m = re.match(r"^\s+[0-9a-f]+:\s+(?:DISP32|dir32|IMAGE_REL_I386_REL32)\s+(\S+)$", line)
        if m:
            if pending_call and body:
                body[-1] = ("call", m.group(1), body[-1][2])
            pending_call = False
            continue
        m = re.match(r"^\s+[0-9a-f]+:\s+(.*)$", line)
        if m:
            ins = re.sub(r"\s+", " ", m.group(1).strip())
            ins = re.sub(r"^(\S+) ", r"\1 ", ins)
            if ins.startswith("call "):
                body.append(("call", ins[5:], loc))
                pending_call = True
            else:
                body.append(("ins", re.sub(r"\s+", "", ins.split(" ", 1)[0]) + " " +
                             (ins.split(" ", 1)[1] if " " in ins else ""), loc))
                pending_call = False
            continue
    flush()
    return allocs, addr_of


def class_sizes(build, reuse):
    """class name -> {unit source: sizeof} for every class each unit sees (-fdump-lang-class).
    Every unit's view of a class: the real header's or a stand-in's."""
    import shutil, vtablecheck
    from concurrent.futures import ThreadPoolExecutor
    outdir = os.path.join(build, "newsize_dumps")
    if not (reuse and os.path.isdir(outdir)):
        shutil.rmtree(outdir, ignore_errors=True)
        os.makedirs(outdir)
        cmds = vtablecheck.compile_commands(build)
        with ThreadPoolExecutor(os.cpu_count() or 4) as ex:
            for e in ex.map(vtablecheck.dump_one, [(i, c, outdir) for i, c in enumerate(cmds)]):
                if e:
                    print("compile failed:", e)
    sizes = collections.defaultdict(dict)
    for d in os.listdir(outdir):
        path = os.path.join(outdir, d)
        if not os.path.isdir(path):
            continue
        src = open(os.path.join(path, "src.txt")).read()
        for name in os.listdir(path):
            if not name.endswith(".class"):
                continue
            text = open(os.path.join(path, name), errors="replace").read()
            for m in re.finditer(r"^Class (.+)\n\s+size=(\d+) align=(\d+)", text, re.M):
                sizes[m.group(1).strip()][src] = int(m.group(2))
    return sizes


NEW_EXPR = re.compile(r"\bnew\s*(?:\(\s*[^()]*\)\s*)?((?:\w+\s*::\s*)*\w+(?:\s*<[^;()]*?>)?)")


def source_class(loc):
    """The class named by the `new` expression on a source line."""
    if not loc or ":" not in loc:
        return None
    path, line = loc.rsplit(":", 1)
    lines = linkmap.source_lines(path.replace("/", os.sep))
    i = int(line) - 1
    if not 0 <= i < len(lines):
        return None
    m = NEW_EXPR.search(lines[i])
    if not m:
        return None
    return re.sub(r"\s+", "", m.group(1))


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    build = os.path.abspath(args[0] if args else os.path.join(ROOT, "port", "build"))
    show_all = "--all" in sys.argv
    TC = toolchain.Toolchain(build)
    linkmap.TC = TC
    views = class_sizes(build, "--reuse" in sys.argv)
    views_by_last = collections.defaultdict(dict)
    for c, per in views.items():
        last = strip_templates(c).split("::")[-1]
        for src, sz in per.items():
            views_by_last[last][src] = max(sz, views_by_last[last].get(src, 0))

    gc = gc_allocations()
    gc_by_fn = collections.defaultdict(list)
    gc_by_class = collections.defaultdict(set)
    gc_fn_name = {}
    for fa, fname, a, size, ctor, op in gc:
        gc_by_fn[fa].append((a, size, ctor, op))
        gc_fn_name[fa] = fname
        if ctor and size is not None:
            gc_by_class[strip_templates(ctor)].add(size)
    for v in gc_by_fn.values():
        v.sort(key=lambda g: g[0])

    port, addr_of = port_allocations(build)
    names = sorted({p[0] for p in port} | {p[3] for p in port if p[3]})
    dem = linkmap.cxxfilt([n if n.startswith("_") else n for n in names])

    def port_class(ctor_sym):
        if not ctor_sym:
            return None
        d = dem.get(ctor_sym, ctor_sym)
        d = d.split("(")[0]
        parts = d.split("::")
        return strip_templates("::".join(parts[:-1])) if len(parts) > 1 else None

    port_by_fn = collections.defaultdict(list)
    loose = []
    for sym, unit, size, ctor, loc, op in port:
        a = addr_of.get(sym)
        rec = (sym, unit, size, port_class(ctor) or source_class(loc), loc, op)
        if a is not None and a in gc_by_fn:
            port_by_fn[a].append(rec)
        else:
            loose.append((a,) + rec)

    def cls_eq(a, b):
        if not a or not b:
            return False
        return a == b or a.split("::")[-1] == b.split("::")[-1]

    results = []  # (kind, port rec, gc size(s), fn addr, gc class)
    for fa, prs in sorted(port_by_fn.items()):
        left = list(gc_by_fn[fa])
        pairs = []
        rest = list(prs)
        # Pair the same class and size first, then the same size (switches and branches are
        # laid out in a different order; an inlined derived constructor calls the base's on the
        # GameCube), then the same class ...
        for match in (lambda p, g: cls_eq(p[3], g[2]) and g[1] == p[2],
                      lambda p, g: g[1] == p[2],
                      lambda p, g: cls_eq(p[3], g[2])):
            rest2 = []
            for p in rest:
                j = next((k for k, g in enumerate(left) if match(p, g)), None)
                if j is not None:
                    pairs.append((p, left.pop(j)))
                else:
                    rest2.append(p)
            rest = rest2
        # ... then code order, when the counts agree
        if len(rest) == len(left):
            pairs += list(zip(rest, left))
        else:
            # unequal counts (inlining differences): report the rest
            for p in rest:
                if p[3] and gc_by_class.get(p[3]):
                    results.append(("byclass", p, sorted(gc_by_class[p[3]]), fa, p[3]))
                else:
                    results.append(("unpaired", p, [g[1] for g in left], fa, None))
        for p, g in pairs:
            results.append(("pair", p, [g[1]], fa, g[2]))
    for rec in loose:
        a, p = rec[0], rec[1:]
        if p[3] and gc_by_class.get(p[3]):
            results.append(("byclass", p, sorted(gc_by_class[p[3]]), a, p[3]))
        else:
            results.append(("nogc", p, [], a, None))

    def widest(cls):
        """(largest sizeof any unit sees for the class, that unit)"""
        if not cls:
            return None, None
        per = views_by_last.get(strip_templates(cls).split("::")[-1], {})
        if not per:
            return None, None
        src = max(per, key=lambda k: per[k])
        return per[src], src

    # A unit allocating fewer bytes than another unit's view of the same class: whatever the
    # GameCube did, code compiled with the larger view (often the constructor) overruns the block.
    standin = []
    for kind, p, gsizes, fa, gcls in results:
        w, src = widest(p[3] or gcls)
        if p[2] is not None and w is not None and p[2] < w:
            standin.append((kind, p, gsizes, fa, gcls, w, src))

    smaller, larger, same, unknown = [], [], [], []
    for kind, p, gsizes, fa, gcls in results:
        psize = p[2]
        known = [s for s in gsizes if s is not None]
        if psize is None or not known:
            unknown.append((kind, p, gsizes, fa, gcls))
        elif psize < min(known):
            smaller.append((kind, p, gsizes, fa, gcls))
        elif psize > max(known) and kind != "unpaired":
            larger.append((kind, p, gsizes, fa, gcls))
        elif kind == "unpaired" and psize not in known:
            unknown.append((kind, p, gsizes, fa, gcls))
        else:
            same.append((kind, p, gsizes, fa, gcls))

    def show(tag, lst):
        for kind, p, gsizes, fa, gcls in lst:
            w, wsrc = widest(p[3] or gcls)
            sym, unit, psize, pcls, loc, op = p
            gs = "/".join(fmt_size(s) for s in gsizes) or "-"
            where = "?"
            if loc and ":" in loc:
                path, line = loc.rsplit(":", 1)
                try:
                    path = os.path.relpath(path, ROOT)
                except ValueError:
                    pass
                where = path.replace("\\", "/") + ":" + line
            fn = "0x%08X" % fa if fa else "?"
            view = "" if w is None or w == psize else " (widest port view 0x%X in %s)" % (
                w, os.path.basename(wsrc))
            print("%-9s port %-6s gc %-12s %-8s %-30s fn %s %s  [%s]%s" % (
                tag, fmt_size(psize), gs, kind,
                (pcls or gcls or "-")[:30], fn, dem.get(sym, sym)[:60], where, view))

    print("GameCube allocations: %d, port allocations: %d" % (len(gc), len(port)))
    print("paired %d (same size %d), port SMALLER %d, port larger %d, unpaired/unknown %d\n" % (
        sum(1 for r in results if r[0] == "pair"), len(same), len(smaller), len(larger), len(unknown)))
    print("== STAND-IN: allocates less than another unit's view of the class (%d)" % len(standin))
    show("STANDIN", [r[:5] for r in standin])
    print("\n== SMALLER than the GameCube (heap overruns, or a class every port unit sees smaller)")
    show("SMALLER", smaller)
    print("\n== larger (harmless)")
    show("larger", larger)
    if show_all:
        print("\n== same")
        show("same", same)
        print("\n== unknown / unpaired")
        show("unknown", unknown)
    else:
        print("\n== unknown / unpaired: %d (--all lists them)" % len(unknown))
    return 1 if smaller or standin else 0


if __name__ == "__main__":
    sys.exit(main())
