#!/usr/bin/env python3
"""Finds vtable pointers stored at the wrong place inside a vtable.

A unit that constructs a class through a stand-in declaration (a guess at the real class) points
the object's vptrs into the real class's vtable (_ZTV...) at offsets computed from the guess.
If the guess has a different number of virtuals in the primary vtable, the secondary vtables
(the second base's vptr) land a few slots off and every virtual call through that base calls a
neighbouring function. comdatfix.py cannot see this: such a unit emits no vtable of its own.

This reads the linked executable: every address in code that points into a vtable symbol must
be the start of one of its vtable groups (just after a typeinfo pointer). It lists the others
with the function that uses them.

Usage: python port/tools/vptrcheck.py [roadrage.exe]
"""
import bisect, os, re, struct, subprocess, sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
TOOLS = r"C:\msys64\mingw32\bin"


def tool(name):
    p = os.path.join(TOOLS, name + ".exe")
    return p if os.path.exists(p) else name


def main():
    exe = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, "port", "build", "roadrage.exe")
    syms = []  # (addr, name)
    for l in subprocess.run([tool("nm"), exe], capture_output=True, text=True).stdout.splitlines():
        p = l.split(" ", 2)
        if len(p) == 3 and p[0]:
            syms.append((int(p[0], 16), p[1], p[2]))
    syms.sort()
    typeinfos = {a for a, t, n in syms if n.startswith("__ZTI") and t in "RrDd"}
    vtables = [(a, n) for a, t, n in syms if n.startswith("__ZTV") and t in "RrDd"]
    starts = sorted({a for a, _, _ in syms})

    # Section data, to read the vtables.
    data = {}
    out = subprocess.run([tool("objdump"), "-h", exe], capture_output=True, text=True).stdout
    sections = []
    for l in out.splitlines():
        f = l.split()
        if len(f) >= 7 and f[0].isdigit():
            sections.append((f[1], int(f[3], 16), int(f[2], 16), int(f[5], 16)))
    raw = open(exe, "rb").read()

    def word(addr):
        for name, vma, size, off in sections:
            if vma <= addr < vma + size - 3:
                return struct.unpack_from("<I", raw, off + addr - vma)[0]
        return None

    # Vtable extents (up to the next symbol) and their group starts.
    vt_info = []
    for a, n in vtables:
        i = bisect.bisect_right(starts, a)
        end = starts[i] if i < len(starts) else a + 4
        groups = set()
        for p in range(a, end, 4):
            if word(p) in typeinfos:
                groups.add(p + 4)
        vt_info.append((a, end, n, groups))
    vt_info.sort()
    vt_starts = [v[0] for v in vt_info]

    func_names = [(a, n) for a, t, n in syms if t in "Tt" and not n.startswith(".")]
    func_starts = [a for a, _ in func_names]

    def func_of(addr):
        i = bisect.bisect_right(func_starts, addr) - 1
        return func_names[i][1] if i >= 0 else "?"

    dis = subprocess.Popen([tool("objdump"), "-d", "--no-show-raw-insn", exe],
                           stdout=subprocess.PIPE, text=True, errors="replace")
    imm = re.compile(r"\$0x([0-9a-f]+)|\b0x([0-9a-f]{6,8})\b")
    bad = {}
    for l in dis.stdout:
        if not l.startswith("  "):
            continue
        m = re.match(r"\s+([0-9a-f]+):\s+(.*)", l)
        if not m:
            continue
        for g in imm.finditer(m.group(2)):
            v = int(g.group(1) or g.group(2), 16)
            i = bisect.bisect_right(vt_starts, v) - 1
            if i < 0:
                continue
            a, end, n, groups = vt_info[i]
            # (unaligned values are not pointers: inline string copies)
            if a <= v < end and v % 4 == 0 and v not in groups and v != a:
                key = (n, v - a)
                bad.setdefault(key, set()).add(func_of(int(m.group(1), 16)))
    dem = {}
    names = sorted({n for n, _ in bad} | {f for fs in bad.values() for f in fs})
    if names:
        r = subprocess.run([tool("c++filt")], input="\n".join(names), capture_output=True, text=True)
        dem = dict(zip(names, r.stdout.splitlines()))
    for (n, off), funcs in sorted(bad.items()):
        a, end, _, groups = next(v for v in vt_info if v[2] == n)
        print("%s +0x%X (groups at %s)" % (dem.get(n, n), off,
                                           ", ".join("+0x%X" % (g - a) for g in sorted(groups))))
        for f in sorted(funcs):
            print("    used in " + dem.get(f, f))
    print("%d bad vtable pointers" % len(bad))


if __name__ == "__main__":
    main()
