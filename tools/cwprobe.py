#!/usr/bin/env python3
"""Probe which CodeWarrior version/flags reproduce a target function.

usage: python tools/cwprobe.py <source.cpp> <func_symbol> <target_addr_hex> [--flags "..."] [--versions 1.0,1.2.5,...]

Compiles <source.cpp> with each compiler version and flag set, extracts <func_symbol>
from the object's .text, and compares it with the bytes at <target_addr_hex> in the
original main.dol (build/GSPP69/obj/... is not needed; the DOL is read from orig via dtk
extraction at orig/GSPP69/sys/main.dol). Branch-and-link targets are masked.
"""
import argparse, itertools, os, struct, subprocess, sys, tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DOL = os.path.join(ROOT, "orig", "GSPP69", "sys", "main.dol")
CC = os.path.join(ROOT, "build", "compilers", "GC", "{v}", "mwcceppc.exe")
BASE = "-nodefaults -proc gekko -align powerpc -enum int -fp hardware -maxerrors 1 -nosyspath -i include"
FLAGSETS = [
    "-O4,p", "-O4,s", "-O3", "-O2", "-O1", "-O0", "-opt off",
    "-O4,p -inline off", "-O4,p -inline auto", "-O4,s -inline off",
]


def dol_bytes(addr, size):
    d = open(DOL, "rb").read()
    offs = struct.unpack_from(">18I", d, 0)
    addrs = struct.unpack_from(">18I", d, 0x48)
    sizes = struct.unpack_from(">18I", d, 0x90)
    for o, a, s in zip(offs, addrs, sizes):
        if a <= addr < a + s:
            return d[o + addr - a:o + addr - a + size]
    raise SystemExit("address not in DOL")


def elf_func(path, name):
    d = open(path, "rb").read()
    shoff, = struct.unpack_from(">I", d, 0x20)
    shentsize, shnum, shstrndx = struct.unpack_from(">HHH", d, 0x2E)
    secs = [struct.unpack_from(">IIIIIIIIII", d, shoff + i * shentsize) for i in range(shnum)]
    for s in secs:
        if s[1] == 2:  # SYMTAB
            strtab = secs[s[6]]
            for i in range(s[5] // 16):
                nm, val, sz, info, oth, shn = struct.unpack_from(">IIIBBH", d, s[4] + i * 16)
                o = strtab[4] + nm
                n = d[o:d.index(b"\0", o)].decode()
                if n == name and shn < len(secs):
                    sec = secs[shn]
                    return d[sec[4] + val:sec[4] + val + sz]
    return None


def mask(b):
    out = bytearray(b)
    for i in range(0, len(out) - 3, 4):
        w, = struct.unpack_from(">I", out, i)
        if (w >> 26) == 18:  # b/bl: mask target
            struct.pack_into(">I", out, i, w & 0xFC000003)
        op = w >> 26
        if op in (14, 15, 32, 34, 36, 38, 40, 44, 48, 50, 52, 54) and ((w >> 16) & 31) in (0, 2, 13):
            struct.pack_into(">I", out, i, w & 0xFFFF0000)  # sda/abs low halves
    return bytes(out)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("src"); ap.add_argument("sym"); ap.add_argument("addr")
    ap.add_argument("--flags", action="append")
    ap.add_argument("--versions")
    ap.add_argument("--extra", default="")
    a = ap.parse_args()
    versions = a.versions.split(",") if a.versions else sorted(os.listdir(os.path.dirname(os.path.dirname(CC.format(v="x")))))
    flagsets = a.flags or FLAGSETS
    tmp = tempfile.mkdtemp()
    best = []
    for v, fl in itertools.product(versions, flagsets):
        cc = CC.format(v=v)
        if not os.path.exists(cc):
            continue
        obj = os.path.join(tmp, "t.o")
        if os.path.exists(obj):
            os.remove(obj)
        cmd = [cc] + BASE.split() + fl.split() + a.extra.split() + ["-c", a.src, "-o", obj]
        r = subprocess.run(cmd, capture_output=True, text=True, cwd=ROOT)
        if r.returncode or not os.path.exists(obj):
            print(f"{v:8} {fl:22} compile error: {(r.stdout + r.stderr).strip().splitlines()[-1:]}")
            continue
        got = elf_func(obj, a.sym)
        if got is None:
            print(f"{v:8} {fl:22} symbol not found"); continue
        want = dol_bytes(int(a.addr, 16), len(got))
        same = sum(1 for i in range(0, len(got), 4) if mask(got[i:i + 4]) == mask(want[i:i + 4]))
        tot = len(got) // 4
        tag = "MATCH" if same == tot and mask(got) == mask(want) else ""
        print(f"{v:8} {fl:22} {same}/{tot} {tag}")
        best.append((same / max(tot, 1), v, fl))
    best.sort(reverse=True)
    print("best:", best[:5])


main()
