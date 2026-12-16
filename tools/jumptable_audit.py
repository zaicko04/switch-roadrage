#!/usr/bin/env python3
"""Compare every switch jump table in the decomp's objects with the original's.

The objdiff score compares instructions only. A switch's jump table is data, so swapped case
numbers (the code is identical, only the table differs) score 100% and go unnoticed. This
script finds the jump tables of each function in the original (the target objects in
build/GSPP69/obj name them jumptable_<addr>; their words are read from the DOL, bounded by the
symbol size in symbols.txt) and in the decomp's objects (build/GSPP69/src), and compares them.

In a decomp object a jump table is found from the code: a data address the function loads
with @ha/@l whose words are ADDR32 relocations into the same function. Tables are paired by function name and
the order the function first references them. Entries are compared as offsets from the
function start; when the code differs (NONMATCHING), they are compared by rank (the order
of the case bodies), which still catches swapped case numbers.

Usage: python tools/jumptable_audit.py [-v] [unit-substring ...]
Run ninja first so the decomp objects are current.
"""
import json
import os
import re
import struct
import sys

from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection

R_PPC_ADDR32 = 1
R_PPC_ADDR16_LO = 4
R_PPC_ADDR16_HA = 6
R_PPC_EMB_SDA21 = 109


class Obj:
    def __init__(self, path):
        self.f = open(path, "rb")
        self.elf = ELFFile(self.f)
        self.symtab = self.elf.get_section_by_name(".symtab")
        self.syms = list(self.symtab.iter_symbols())
        self.relocs = {}  # section index -> {offset: (type, secidx, target offset)}
        self.rawrel = {}  # section index -> {offset: (type, symbol name)}
        for sec in self.elf.iter_sections():
            if not isinstance(sec, RelocationSection):
                continue
            tgt = sec["sh_info"]
            d = self.relocs.setdefault(tgt, {})
            raw = self.rawrel.setdefault(tgt, {})
            for r in sec.iter_relocations():
                s = self.syms[r["r_info_sym"]]
                raw[r["r_offset"]] = (r["r_info_type"], s.name)
                shndx = s["st_shndx"]
                if not isinstance(shndx, int):
                    continue
                d[r["r_offset"]] = (r["r_info_type"], shndx, s["st_value"] + r["r_addend"])
        # Data addresses something else starts at (a symbol or any code reference): a table
        # ends there, as CW places a function's tables back to back.
        self.starts = set()
        for s in self.syms:
            if isinstance(s["st_shndx"], int) and s["st_info"]["type"] != "STT_SECTION":
                self.starts.add((s["st_shndx"], s["st_value"]))
        for tgt, d in self.relocs.items():
            if self.elf.get_section(tgt)["sh_flags"] & 4:  # SHF_EXECINSTR
                for typ, shndx, off in d.values():
                    if typ != R_PPC_ADDR32:
                        self.starts.add((shndx, off))
        self.funcs = {}
        for s in self.syms:
            if s["st_info"]["type"] == "STT_FUNC" and isinstance(s["st_shndx"], int) and s["st_size"]:
                self.funcs.setdefault(s.name, (s["st_shndx"], s["st_value"], s["st_size"]))

    def tables(self, name):
        sec, start, size = self.funcs[name]
        rel = self.relocs.get(sec, {})
        seen = []
        for off in sorted(rel):
            if not (start <= off < start + size):
                continue
            typ, tsec, toff = rel[off]
            if typ not in (R_PPC_ADDR16_HA, R_PPC_ADDR16_LO, R_PPC_EMB_SDA21):
                continue
            if (tsec, toff) not in seen:
                seen.append((tsec, toff))
        out = []
        for tsec, toff in seen:
            drel = self.relocs.get(tsec, {})
            entries = []
            o = toff
            while o in drel and (o == toff or (tsec, o) not in self.starts):
                typ, esec, eoff = drel[o]
                if typ != R_PPC_ADDR32 or esec != sec or not (start <= eoff < start + size):
                    break
                entries.append(eoff - start)
                o += 4
            if len(entries) >= 2:
                out.append(entries)
        return out


class Dol:
    def __init__(self, path):
        d = open(path, "rb").read()
        self.d = d
        self.segs = list(zip(struct.unpack(">18I", d[0:72]), struct.unpack(">18I", d[72:144]),
                             struct.unpack(">18I", d[144:216])))

    def word(self, addr):
        for off, base, size in self.segs:
            if base <= addr < base + size:
                return struct.unpack(">I", self.d[off + addr - base:off + addr - base + 4])[0]
        raise KeyError(hex(addr))


def load_symbols(path):
    out = {}
    pat = re.compile(r"^(\S+) = \.\w+:0x([0-9A-Fa-f]+);")
    size = re.compile(r" size:0x([0-9A-Fa-f]+)")
    for line in open(path, encoding="utf-8"):
        m = pat.match(line)
        if m:
            z = size.search(line)
            out[m.group(1)] = (int(m.group(2), 16), int(z.group(1), 16) if z else 0)
    return out


def target_tables(obj, name, syms, dol, jt_starts):
    """The original's jump tables of function `name`, as offsets from its start."""
    sec, start, size = obj.funcs[name]
    if name not in syms:
        return None
    faddr, fsize = syms[name]
    out = []
    seen = []
    for off in sorted(obj.rawrel.get(sec, {})):
        if not (start <= off < start + size):
            continue
        typ, sname = obj.rawrel[sec][off]
        if typ == R_PPC_ADDR16_HA and sname.startswith("jumptable_") and sname not in seen:
            seen.append(sname)
    for sname in seen:
        # symbols.txt sizes are not reliable (dtk sometimes starts a label inside a table):
        # read words while they point into the function, up to the next jump table.
        taddr = syms[sname][0]
        nxt = next((a for a in jt_starts if a > taddr), taddr + 0x1000)
        entries = []
        a = taddr
        while a < nxt:
            e = dol.word(a) - faddr
            if not 0 <= e < fsize:
                break
            entries.append(e)
            a += 4
        if len(entries) >= 2:
            out.append((entries, max(2, syms[sname][1] // 4)))
    return out


def ranks(entries):
    order = sorted(set(entries))
    return [order.index(e) for e in entries]


def main():
    args = sys.argv[1:]
    verbose = "-v" in args
    args = [a for a in args if a != "-v"]
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    units = json.load(open(os.path.join(root, "objdiff.json")))["units"]
    syms = load_symbols(os.path.join(root, "config", "GSPP69", "symbols.txt"))
    dol = Dol(os.path.join(root, "orig", "GSPP69", "sys", "main.dol"))
    jt_starts = sorted(a for n, (a, _) in syms.items() if n.startswith("jumptable_"))
    n_tables = n_bad = n_unpaired = 0
    for u in units:
        if "base_path" not in u or (args and not any(a in u["name"] for a in args)):
            continue
        tp = os.path.join(root, u["target_path"])
        bp = os.path.join(root, u["base_path"])
        if not (os.path.exists(tp) and os.path.exists(bp)):
            print("MISSING  %s" % u["name"])
            continue
        t, b = Obj(tp), Obj(bp)
        src = u.get("metadata", {}).get("source_path", u["name"])
        for name in sorted(t.funcs):
            tt = target_tables(t, name, syms, dol, jt_starts)
            if not tt:
                continue
            if name not in b.funcs:
                n_unpaired += len(tt)
                if verbose:
                    print("UNPAIRED %s %s (%d tables)" % (src, name, len(tt)))
                continue
            bt = b.tables(name)
            for i, (te, minlen) in enumerate(tt):
                n_tables += 1
                # A table is fine if the decomp function has one with the same case -> body
                # order (offsets shift in NONMATCHING functions; table order can differ).
                # The original's table may have been read past its end into an unnamed next
                # table, so a decomp table may match a prefix no shorter than the symbol size.
                if any(minlen <= len(be) <= len(te) and ranks(be) == ranks(te[:len(be)])
                       for be in bt):
                    continue
                n_bad += 1
                same = [be for be in bt if len(be) == len(te)]
                be = same[0] if same else (bt[i] if i < len(bt) else None)
                print("BAD      %s %s table %d (%d cases)" % (src, name, i, len(te)))
                print("         target (case -> body rank): %s" % ranks(te))
                print("         decomp (case -> body rank): %s" % (ranks(be) if be else None))
    print("%d tables compared, %d differ, %d in functions without a decomp symbol"
          % (n_tables, n_bad, n_unpaired))
    return 1 if n_bad else 0


if __name__ == "__main__":
    sys.exit(main())
