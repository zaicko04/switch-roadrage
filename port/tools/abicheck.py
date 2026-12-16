#!/usr/bin/env python3
"""Flags link aliases whose two signatures pass their arguments differently on x86.

port/tools/linkmap.py joins a stand-in declaration (a TU's own guess at a function it calls) to the
real definition at the same GameCube address. On the GameCube the two only had to agree on which
registers held what: integers and pointers in r3.., floats in f1.., so `f(int, float)` and
`f(float, int)` were the same call. On x86 every argument goes on the stack in declaration order,
so such pairs pass garbage. This compares the argument slots of both sides of every alias in
port/build/gen/aliases.ld (for extern "C" fn_ stand-ins, from their declaration in the sources)
and lists the pairs that differ.

Usage: python port/tools/abicheck.py [build dir]   (default port/build)
"""
import json
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))


def cxxfilt(names):
    tool = "c++filt"
    for cand in (r"C:\msys64\mingw32\bin\c++filt.exe", "/c/msys64/mingw32/bin/c++filt"):
        if os.path.exists(cand):
            tool = cand
            break
    # the i686 toolchain's c++filt strips the leading underscore of the symbol names it is given
    out = subprocess.run([tool], input="\n".join("_" + n for n in names), capture_output=True,
                         text=True).stdout
    return out.splitlines()


def split_params(sig):
    """The parameter list of a demangled signature, as type strings (None if not a function)."""
    # the outermost (...) at the end, skipping a trailing const
    s = sig.strip()
    if s.endswith(" const"):
        s = s[:-6]
    if not s.endswith(")"):
        return None
    depth = 0
    for i in range(len(s) - 1, -1, -1):
        c = s[i]
        if c == ")":
            depth += 1
        elif c == "(":
            depth -= 1
            if depth == 0:
                inner = s[i + 1:-1]
                break
    else:
        return None
    params, depth, cur = [], 0, ""
    for c in inner:
        if c in "<(":
            depth += 1
        elif c in ">)":
            depth -= 1
        if c == "," and depth == 0:
            params.append(cur.strip())
            cur = ""
        else:
            cur += c
    if cur.strip() and cur.strip() != "void":
        params.append(cur.strip())
    return params


def slot(t):
    """How x86 passes one argument: I (4-byte integer/pointer), F (float), D (double),
    L (8-byte integer), or S:<type> (a class by value)."""
    t = re.sub(r"\b(const|volatile|struct|class|enum)\b", "", t).strip()
    words = t.split()
    keywords = {"int", "long", "short", "char", "float", "double", "bool", "unsigned", "signed"}
    if (len(words) > 1 and not t.endswith(("*", "&", "]")) and words[-1] not in keywords
            and re.match(r"^[A-Za-z_]\w*$", words[-1])):
        t = " ".join(words[:-1])  # drop the parameter name
    t = re.sub(r"\s+[A-Za-z_]\w*(\[\d*\])$", r"\1", t)
    if "*" in t or "&" in t or "(" in t or "[" in t:
        return "I"
    t = " ".join(t.split())
    if t in ("float", "f32"):
        return "F"
    if t in ("double", "f64", "long double"):
        return "D"
    if t in ("long long", "unsigned long long", "s64", "u64", "tUID", "OSTime", "__int64"):
        return "L"
    if t in ("int", "unsigned int", "unsigned", "long", "unsigned long", "short",
             "unsigned short", "char", "signed char", "unsigned char", "bool", "wchar_t",
             "s32", "u32", "s16", "u16", "s8", "u8", "BOOL", "size_t", "radKey32",
             "unsigned short int", "short int", "long int", "unsigned long int",
             "radMemoryAllocator", "tColour", "pddiColour", "GXColor"):
        return "I"  # (the last ones: enums, and 4-byte classes passed in one slot)
    return "S:" + t


# Namespaces (not classes) among the decomp's qualified free functions.
NAMESPACES = {"rmt", "Scrooby", "Pure2D", "std", "radmath", "p3d"}
# Static members (no `this`).
STATIC = re.compile(r"::(GetInstance|MakeUID|Allocate)\(")


def member_of(sig):
    """The class a demangled member signature belongs to, or None for a free function."""
    head = sig[:sig.find("(")] if "(" in sig else sig
    if "::" not in head:
        return None
    return head.rsplit("::", 1)[0]


def c_declarations(names):
    """{fn_name: [param types]} from the extern "C" declarations in the sources."""
    want = set(names)
    found = {}
    # a declaration: at the start of a line, a return type, the name, the parameters, `;`
    pat = re.compile(r"^[ \t]*(?:extern[ \t]+\"C\"[ \t]+)?(?:static[ \t]+)?(?!return\b)"
                     r"[A-Za-z_][\w:<>]*(?:[ \t]+[A-Za-z_][\w:<>]*)*[ \t*&]+"
                     r"(fn_[0-9A-F]{8})\s*\(([^()]*(?:\([^()]*\)[^()]*)*)\)\s*;", re.M)
    for top in ("src", "include"):
        for dirpath, _, files in os.walk(os.path.join(ROOT, top)):
            for f in files:
                if not f.endswith((".c", ".cpp", ".h", ".hpp", ".inc")):
                    continue
                text = open(os.path.join(dirpath, f), encoding="utf-8", errors="replace").read()
                for m in pat.finditer(text):
                    if m.group(1) in want and m.group(1) not in found:
                        found[m.group(1)] = (split_params("x(" + m.group(2) + ")") or [],
                                             os.path.relpath(os.path.join(dirpath, f), ROOT))
    return found


def main():
    build = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, "port", "build")
    gen = os.path.join(build, "gen")
    cw = json.load(open(os.path.join(gen, "cwdemangle.json")))
    pairs = []
    for line in open(os.path.join(gen, "aliases.ld")):
        m = re.match(r"^(\S+) = (\S+); /\* (0x[0-9A-F]+) \*/", line)
        if m:
            pairs.append((m.group(1), m.group(2), m.group(3)))

    def strip(n):
        return n[1:] if n.startswith("_") else n

    gcc = [strip(b) for _, b, _ in pairs] + [strip(a) for a, _, _ in pairs]
    dem = dict(zip(gcc, cxxfilt(gcc)))
    cnames = [strip(a) for a, _, _ in pairs if re.match(r"^_?fn_[0-9A-F]{8}$", a)]
    cdecl = c_declarations(cnames)

    issues = []
    for a, b, addr in pairs:
        sa, sb = strip(a), strip(b)
        real = dem.get(sb, sb)
        rp = split_params(real)
        if rp is None:
            continue
        rslots = [slot(p) for p in rp]
        if re.match(r"^fn_[0-9A-F]{8}$", sa):
            if sa not in cdecl:
                continue
            sp, where = cdecl[sa]
            sslots = [slot(p) for p in sp]
            # an extern "C" stand-in for a member passes `this` first
            # (always: a stand-in that leaves `this` out is a mismatch too, and one that passes
            # `this` but drops an argument has the same count as the definition)
            owner = member_of(real)
            if (owner and owner not in NAMESPACES and not STATIC.search(real) and sslots
                    and sslots[0] == "I"):
                sslots = sslots[1:]
            label = "%s (extern \"C\" in %s)" % (sa, where)
            stand = "(" + ", ".join(sp) + ")"
        else:
            stand_sig = cw.get(sa) or dem.get(sa, sa)
            sp = split_params(stand_sig)
            if sp is None:
                continue
            sslots = [slot(p) for p in sp]
            label = stand_sig
            stand = ""
        def norm(sl):
            return ["S" if x.startswith("S:") else x for x in sl]
        # The caller cleans the stack (cdecl), so extra trailing arguments are harmless; slots
        # that differ, or arguments the definition reads but the caller never passes, are not.
        n = min(len(sslots), len(rslots))
        if norm(sslots[:n]) != norm(rslots[:n]) or len(sslots) < len(rslots):
            issues.append((addr, label + stand, real, sslots, rslots))

    for addr, s, r, ss, rs in sorted(issues):
        print("%s\n  stand-in: %s\n  real:     %s\n  slots %s vs %s" % (addr, s, r, ss, rs))
    print("%d of %d aliases pass their arguments differently" % (len(issues), len(pairs)))


if __name__ == "__main__":
    main()
