"""What each external reference in the decompiled units really pointed at on the GameCube.

The decomp's units reference code and data in other units under whatever name the unit's author
used (fn_8004C288, VehicleWheel::Collide, lbl_80269D14, ...), and the same function is sometimes
known under different names in different units. The GameCube objects built from those units
(build/GSPP69/src/**.o) carry a relocation for every such reference, and the original main.dol
has the resolved instruction or word at the same place. Reading the DOL there gives the real
target address of every external reference, whatever it was called.

Used by linkmap.py. Results are cached in <cache_dir>/gcrefs.json (rebuilt when the GameCube
objects change).
"""
import collections, glob, json, os, re, struct, subprocess

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
GC_BUILD = os.path.join(ROOT, "build", "GSPP69")
DOL = os.path.join(ROOT, "orig", "GSPP69", "sys", "main.dol")
SPLITS = os.path.join(ROOT, "config", "GSPP69", "splits.txt")
SYMBOLS = os.path.join(ROOT, "config", "GSPP69", "symbols.txt")
DTK = os.path.join(ROOT, "build", "tools", "dtk.exe")

R_PPC_ADDR32, R_PPC_ADDR16_LO, R_PPC_ADDR16_HI, R_PPC_ADDR16_HA = 1, 4, 5, 6
R_PPC_REL24, R_PPC_REL14, R_PPC_EMB_SDA21 = 10, 11, 109


class Dol:
    def __init__(self, path):
        data = open(path, "rb").read()
        offs = struct.unpack_from(">18I", data, 0)
        addrs = struct.unpack_from(">18I", data, 0x48)
        sizes = struct.unpack_from(">18I", data, 0x90)
        self.data = data
        self.segments = [(a, s, o) for o, a, s in zip(offs, addrs, sizes) if s]

    def word(self, addr):
        for a, s, o in self.segments:
            if a <= addr < a + s:
                return struct.unpack_from(">I", self.data, o + addr - a)[0]
        return None


def sext16(v):
    return v - 0x10000 if v & 0x8000 else v


def sda_bases(dol):
    """r2/r13 as set by __init_registers (lis rN,hi ; ori/addi rN,rN,lo)."""
    syms = read_symbols()
    start = next((a for n, a, _, _ in syms if n == "__init_registers"), None)
    regs = {}
    for i in range(32):
        ins = dol.word(start + 4 * i)
        op, rd, ra, imm = ins >> 26, (ins >> 21) & 31, (ins >> 16) & 31, ins & 0xFFFF
        if op == 15 and ra == 0:          # lis
            regs[rd] = imm << 16
        elif op == 24 and rd in regs:     # ori (rS is the rd field)
            regs[ra] = regs[rd] | imm
        elif op == 14 and ra in regs:     # addi
            regs[rd] = (regs[ra] + sext16(imm)) & 0xFFFFFFFF
        if 2 in regs and 13 in regs and op == 19:
            break
    return regs.get(2), regs.get(13)


_symbols = None


def read_symbols():
    """[(name, address, type, size)] from symbols.txt."""
    global _symbols
    if _symbols is None:
        _symbols = []
        pat = re.compile(r"^(\S+) = (\.\w+):0x([0-9A-Fa-f]+); // type:(\w+)(?: size:0x([0-9A-Fa-f]+))?")
        for line in open(SYMBOLS, encoding="utf-8"):
            m = pat.match(line)
            if m:
                _symbols.append((m.group(1), int(m.group(3), 16), m.group(4),
                                 int(m.group(5) or "0", 16)))
    return _symbols


def read_splits():
    """{unit path: {section name: (start, end)}}"""
    units, cur = {}, None
    for line in open(SPLITS, encoding="utf-8"):
        if line and not line[0].isspace() and line.rstrip().endswith(":") and line.strip() != "Sections:":
            cur = units.setdefault(line.strip()[:-1], {})
            continue
        m = re.match(r"\s+(\S+)\s+start:0x([0-9A-Fa-f]+) end:0x([0-9A-Fa-f]+)", line)
        if m and cur is not None:
            cur[m.group(1)] = (int(m.group(2), 16), int(m.group(3), 16))
    return units


def _scan_objects():
    from elftools.elf.elffile import ELFFile
    from elftools.elf.relocation import RelocationSection

    dol = Dol(DOL)
    r2, r13 = sda_bases(dol)
    splits = read_splits()
    split_by_stem = {os.path.splitext(u)[0].replace("\\", "/"): u for u in splits}
    sym_addr_in = collections.defaultdict(list)  # name -> [(address, size)]
    for n, a, _, sz in read_symbols():
        sym_addr_in[n].append((a, sz))

    refs = collections.defaultdict(collections.Counter)  # name -> Counter(target address)
    bad = collections.Counter()
    src_root = os.path.join(GC_BUILD, "src")
    for path in glob.glob(os.path.join(src_root, "**", "*.o"), recursive=True):
        stem = os.path.splitext(os.path.relpath(path, src_root))[0].replace("\\", "/")
        unit = split_by_stem.get(stem)
        if unit is None:
            continue
        usplit = splits[unit]
        with open(path, "rb") as fh:
            elf = ELFFile(fh)
            sections = list(elf.iter_sections())
            symtab = elf.get_section_by_name(".symtab")
            syms = list(symtab.iter_symbols())
            name_count = collections.Counter(s.name for s in sections)

            def section_base(idx):
                sec = sections[idx]
                rng = usplit.get(sec.name)
                if rng and name_count[sec.name] == 1 and rng[1] - rng[0] == sec["sh_size"]:
                    return rng[0]
                return None

            # Code is anchored per function (symbols.txt address and size): CodeWarrior does not
            # keep the original function order, so section offsets can't be trusted.
            funcs_by_sec = collections.defaultdict(list)
            for s in syms:
                if s["st_info"]["type"] == "STT_FUNC" and isinstance(s["st_shndx"], int):
                    rng = usplit.get(sections[s["st_shndx"]].name)
                    cands = [(a, sz) for a, sz in sym_addr_in.get(s.name, ())
                             if rng and rng[0] <= a < rng[1]]
                    if len(cands) == 1:
                        funcs_by_sec[s["st_shndx"]].append(
                            (s["st_value"], s["st_size"], cands[0][0], cands[0][1]))

            for rs in sections:
                if not isinstance(rs, RelocationSection):
                    continue
                tidx = rs["sh_info"]
                relocs = sorted(rs.iter_relocations(), key=lambda r: r["r_offset"])
                if sections[tidx]["sh_flags"] & 4:  # SHF_EXECINSTR
                    for fo, fs, fa, fsz in funcs_by_sec.get(tidx, ()):
                        frel = [r for r in relocs if fo <= r["r_offset"] < fo + fs]
                        if fs == fsz:
                            places = [(r, fa + r["r_offset"] - fo) for r in frel]
                        else:
                            # Different length (a NONMATCHING function): pair the branches by
                            # order, and only if both sides have the same number of them.
                            rel24 = [r for r in frel if r["r_info_type"] == R_PPC_REL24]
                            bls = [fa + 4 * i for i in range(fsz // 4)
                                   if (dol.word(fa + 4 * i) or 0) >> 26 == 18
                                   and dol.word(fa + 4 * i) & 1]
                            if len(rel24) != len(bls):
                                bad["unpaired function"] += 1
                                continue
                            places = list(zip(rel24, bls))
                        _decode(places, syms, dol, r2, r13, refs, bad)
                    covered = sum(fs for _, fs, _, _ in funcs_by_sec.get(tidx, ()))
                    if covered < sections[tidx]["sh_size"]:
                        bad["code outside known functions"] += 1
                else:
                    base = section_base(tidx)
                    if base is not None:
                        _decode([(r, base + r["r_offset"]) for r in relocs], syms, dol, r2,
                                 r13, refs, bad)
                        continue
                    # Section size differs from the original: anchor each data object that
                    # symbols.txt places (vtables, tables) and only if its size matches.
                    places = []
                    rng = usplit.get(sections[tidx].name)
                    for s in syms:
                        if s["st_shndx"] != tidx or s["st_info"]["type"] != "STT_OBJECT":
                            continue
                        cands = [(a, sz) for a, sz in sym_addr_in.get(s.name, ())
                                 if rng and rng[0] <= a < rng[1] and sz == s["st_size"]]
                        if len(cands) != 1:
                            continue
                        lo, hi = s["st_value"], s["st_value"] + s["st_size"]
                        places += [(r, cands[0][0] + r["r_offset"] - lo) for r in relocs
                                   if lo <= r["r_offset"] < hi]
                    if not places:
                        bad["unanchored data section"] += 1
                    _decode(places, syms, dol, r2, r13, refs, bad)
    return refs, bad


def _decode(places, syms, dol, r2, r13, refs, bad):
    """Read the original DOL at each relocated place; record undefined symbol -> target."""
    pending_hi = {}
    for r, p in places:
        sym = syms[r["r_info_sym"]]
        typ, addend = r["r_info_type"], r["r_addend"]
        if typ in (R_PPC_ADDR16_HA, R_PPC_ADDR16_HI, R_PPC_ADDR16_LO, R_PPC_EMB_SDA21):
            ins = dol.word(p & ~3)
        else:
            ins = dol.word(p)
        if ins is None:
            bad["outside dol"] += 1
            continue
        if typ in (R_PPC_ADDR16_HA, R_PPC_ADDR16_HI):
            pending_hi[(sym.name, r["r_info_sym"], addend)] = (typ, ins & 0xFFFF)
            continue
        if sym["st_shndx"] != "SHN_UNDEF" or not sym.name:
            continue
        target = None
        if typ == R_PPC_REL24:
            if ins >> 26 != 18:
                bad["not a branch"] += 1
                continue
            li = ins & 0x03FFFFFC
            li = li - 0x04000000 if li & 0x02000000 else li
            target = (li if ins & 2 else p + li) & 0xFFFFFFFF
        elif typ == R_PPC_REL14:
            bd = sext16(ins & 0xFFFC)
            target = (bd if ins & 2 else p + bd) & 0xFFFFFFFF
        elif typ == R_PPC_ADDR32:
            target = ins
        elif typ == R_PPC_ADDR16_LO:
            hi = pending_hi.get((sym.name, r["r_info_sym"], addend))
            if hi is None:
                bad["lo without hi"] += 1
                continue
            kind, h = hi
            lo = ins & 0xFFFF
            target = ((h << 16) + (sext16(lo) if kind == R_PPC_ADDR16_HA else lo)) & 0xFFFFFFFF
        elif typ == R_PPC_EMB_SDA21:
            basereg = {0: 0, 2: r2, 13: r13}.get((ins >> 16) & 31)
            if basereg is None:
                bad["sda21 register"] += 1
                continue
            target = (basereg + sext16(ins & 0xFFFF)) & 0xFFFFFFFF
        else:
            bad["reloc type %d" % typ] += 1
            continue
        refs[sym.name][(target - addend) & 0xFFFFFFFF] += 1


def _signature():
    objs = glob.glob(os.path.join(GC_BUILD, "src", "**", "*.o"), recursive=True)
    return [len(objs), max((os.path.getmtime(o) for o in objs), default=0), os.path.getmtime(SPLITS)]


def gc_references(cache_dir):
    """{GameCube symbol name: {target address: count}} for references to other units."""
    cache = os.path.join(cache_dir, "gcrefs.json")
    sig = _signature()
    if os.path.exists(cache):
        c = json.load(open(cache))
        if c.get("sig") == sig:
            return {k: {int(a): n for a, n in v.items()} for k, v in c["refs"].items()}
    refs, bad = _scan_objects()
    if bad:
        print("gcrefs: skipped relocations: %s" % dict(bad))
    json.dump({"sig": sig, "refs": {k: dict(v) for k, v in refs.items()}}, open(cache, "w"))
    return {k: dict(v) for k, v in refs.items()}


def cw_demangle(names, cache_dir):
    """CodeWarrior demangling through dtk, cached (one process per new name)."""
    cache = os.path.join(cache_dir, "cwdemangle.json")
    known = json.load(open(cache)) if os.path.exists(cache) else {}
    todo = [n for n in set(names) if n not in known]
    for n in todo:
        if "__" not in n.strip("_"):
            known[n] = n
            continue
        r = subprocess.run([DTK, "demangle", n], capture_output=True, text=True, errors="replace")
        known[n] = r.stdout.strip() if r.returncode == 0 and r.stdout.strip() else n
    if todo:
        json.dump(known, open(cache, "w"), indent=0)
    return {n: known[n] for n in names}
