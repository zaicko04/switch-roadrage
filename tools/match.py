#!/usr/bin/env python3
"""Compile one unit and report per-function match against the original.

usage: python tools/match.py game/CGameControllerSystem.cpp [-v SYMBOL] [--all]

- Uses the exact compiler + flags configure.py assigned to the unit (read from build.ninja),
  but compiles into a private temp dir, so many copies can run concurrently without ninja.
- Diffs with objdiff-cli against build/GSPP69/obj/<unit>.o (the split target, produced by
  `ninja` after the unit's split exists).
- Symbol pairing: put a comment line `// 0x8XXXXXXX` directly above every function
  definition in the source, in address order. The annotations are paired, in order, with the
  compiled non-weak .text functions (CodeWarrior emits them in source order), and the
  target's `fn_8XXXXXXX` symbols are renamed to the compiled (mangled) names before diffing.
  For weak/inline/compiler-generated functions use `// @rename 0x8XXXXXXX <mangled_name>`.
- Prints each target function with its match %, then:
    SUMMARY <unit> matched=<n>/<total> fuzzy=<pct>
- `-v SYMBOL` (fn_ name or mangled name) prints an instruction-level side-by-side diff.
"""
import argparse, json, os, re, shlex, shutil, struct, subprocess, sys, tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
VERSION = "GSPP69"
OBJDIFF = os.path.join(ROOT, "build", "tools", "objdiff-cli.exe")
ANNOT_RE = re.compile(r"^\s*//\s*(?:0x)?(8[0-9A-Fa-f]{7})\s*$")
RENAME_RE = re.compile(r"^\s*//\s*@rename\s+(?:0x)?(8[0-9A-Fa-f]{7})\s+(\S+)\s*$")
STRIP_RE = re.compile(r"^\s*//\s*@stripped\s*$")
DRENAME_RE = re.compile(r"^\s*//\s*@data\s+(?:0x)?(8[0-9A-Fa-f]{7})\s+(\S+)\s*$")
NUL = 0


def reconfigure():
    """Re-run configure.py (new source files only get build edges after configuring)."""
    import time
    lock = os.path.join(ROOT, "build", ".configure.lock")
    fd = None
    for _ in range(600):
        try:
            fd = os.open(lock, os.O_CREAT | os.O_EXCL)
            break
        except FileExistsError:
            try:
                if time.time() - os.path.getmtime(lock) > 120:
                    os.remove(lock)
            except OSError:
                pass
            time.sleep(0.2)
    if fd is None:
        return
    try:
        subprocess.run([sys.executable, "configure.py"], cwd=ROOT, capture_output=True)
    finally:
        os.close(fd)
        os.remove(lock)


def ninja_edge(unit, retry=True):
    """Return (mw_version, cflags) for src/<unit> from build.ninja."""
    txt = re.sub(r"\$\n\s*", " ", open(os.path.join(ROOT, "build.ninja")).read())
    src = "src\\" + unit.replace("/", "\\")
    for block in txt.split("\nbuild "):
        head = block.split("\n", 1)[0]
        if src in head and re.search(r":\s*mwcc", head):
            vars_ = dict(re.findall(r"^\s+(\w+) = (.*)$", block, re.M))
            return vars_["mw_version"], vars_["cflags"]
    if retry:
        reconfigure()
        return ninja_edge(unit, retry=False)
    sys.exit(f"unit {unit} not found in build.ninja (is it in config/GSPP69/units.json?)")


def compile_unit(unit, out_obj):
    mw, cflags = ninja_edge(unit)
    cc = os.path.join(ROOT, "build", "compilers", mw, "mwcceppc.exe")
    args = [c.strip('"') for c in shlex.split(cflags, posix=False)]
    cmd = [cc] + args + ["-c", os.path.join("src", unit), "-o", out_obj]
    r = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True)
    if r.returncode != 0 or not os.path.exists(out_obj):
        print(r.stdout + r.stderr)
        sys.exit(1)


def cstr_at(d, o):
    return d[o:d.index(NUL, o)].decode()


def read_elf(path):
    d = bytearray(open(path, "rb").read())
    shoff, = struct.unpack_from(">I", d, 0x20)
    shentsize, shnum, shstrndx = struct.unpack_from(">HHH", d, 0x2E)
    secs = [list(struct.unpack_from(">IIIIIIIIII", d, shoff + i * shentsize)) for i in range(shnum)]
    shstr = secs[shstrndx]
    names = [cstr_at(d, shstr[4] + s[0]) for s in secs]
    return d, shoff, shentsize, secs, names


def elf_functions(path):
    """[(section_name, offset, name, bind)] for function symbols, sorted by section/offset."""
    d, shoff, shentsize, secs, names = read_elf(path)
    out = []
    for s in secs:
        if s[1] != 2:  # SHT_SYMTAB
            continue
        strtab = secs[s[6]]
        for i in range(s[5] // 16):
            st_name, val, sz, info, oth, shn = struct.unpack_from(">IIIBBH", d, s[4] + i * 16)
            if info & 0xF != 2 or shn == 0 or shn >= len(secs):
                continue
            out.append((names[shn], val, cstr_at(d, strtab[4] + st_name), info >> 4))
    return sorted(out, key=lambda x: (x[0], x[1]))


def rename_elf_symbols(path, out_path, mapping):
    """Copy an ELF, renaming symbols per {old: new}; the new strtab is appended at the end."""
    if not mapping:
        shutil.copy(path, out_path)
        return
    d, shoff, shentsize, secs, names = read_elf(path)
    for s in secs:
        if s[1] != 2:
            continue
        sti = s[6]
        strtab = secs[sti]
        newtab = bytearray(d[strtab[4]:strtab[4] + strtab[5]])
        for i in range(s[5] // 16):
            ent = s[4] + i * 16
            st_name, = struct.unpack_from(">I", d, ent)
            old = cstr_at(d, strtab[4] + st_name)
            if old in mapping:
                struct.pack_into(">I", d, ent, len(newtab))
                newtab += mapping[old].encode() + bytes(1)
        new_off = len(d)
        d += newtab
        struct.pack_into(">II", d, shoff + sti * shentsize + 16, new_off, len(newtab))
    open(out_path, "wb").write(d)


def source_mapping(unit, base_obj, quiet=False):
    """{fn_ADDR: compiled_name} from `// 0xADDR` annotations paired in order."""
    src = open(os.path.join(ROOT, "src", unit), encoding="utf-8", errors="replace").read().splitlines()
    addrs, explicit = [], {}
    for line in src:
        m = RENAME_RE.match(line)
        if m:
            explicit[f"fn_{m.group(1).upper()}"] = m.group(2)
            continue
        m = DRENAME_RE.match(line)
        if m:
            explicit[f"lbl_{m.group(1).upper()}"] = m.group(2)
            continue
        if STRIP_RE.match(line):  # function compiled here but dead-stripped from the DOL
            addrs.append(None)
            continue
        m = ANNOT_RE.match(line)
        if m:
            addrs.append(m.group(1).upper())
    funcs = [f for f in elf_functions(base_obj) if f[0] == ".text" and f[3] != 2]  # skip weak
    if len(addrs) != len(funcs) and not quiet:
        print(f"  WARNING: {len(addrs)} address annotations but {len(funcs)} non-weak compiled "
              f"functions; pairing in order up to the shorter list")
    mapping = {}
    for a, f in zip(addrs, funcs):
        if a:
            mapping[f"fn_{a}"] = f[2]
    mapping.update(explicit)  # explicit @rename always wins
    return mapping


def current_names():
    """{ADDR: current symbol name} from config/GSPP69/symbols.txt (what the split targets use)."""
    out = {}
    for line in open(os.path.join(ROOT, "config", VERSION, "symbols.txt")):
        m = re.match(r"(\S+) = \.\w+:0x([0-9A-F]{8});", line)
        if m:
            out.setdefault(m.group(2), m.group(1))
    return out


def by_address(mapping):
    """Translate {fn_ADDR|lbl_ADDR: new} into {name the target currently uses: new}, so a
    symbol that an earlier sync already named (maybe with an outdated signature) is still
    re-paired."""
    cur = current_names()
    out = {}
    for k, v in mapping.items():
        out[k] = v
        m = re.match(r"(?:fn|lbl)_([0-9A-F]{8})$", k)
        if m and m.group(1) in cur:
            out[cur[m.group(1)]] = v
    return out


def global_names():
    """{fn_ADDR: name} from config/GSPP69/names.txt (maintained by tools/sync_names.py)."""
    p = os.path.join(ROOT, "config", VERSION, "names.txt")
    out = {}
    if os.path.exists(p):
        for line in open(p):
            parts = line.split()
            if len(parts) == 2 and not line.startswith("#"):
                out[f"fn_{parts[0].upper().replace('0X', '')}"] = parts[1]
    return out


def diff(target, base, symbol=None, loose=False):
    cmd = [OBJDIFF, "diff", "-1", target, "-2", base, "-o", "-", "--format", "json"]
    if loose:
        cmd += ["-c", "functionRelocDiffs=none"]
    if symbol:
        cmd.append(symbol)
    r = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True)
    if r.returncode != 0:
        sys.exit(r.stderr)
    return json.loads(r.stdout)


def fmt_ins(ins):
    if not ins or "instruction" not in ins:
        return ""
    i = ins["instruction"]
    return i.get("formatted") or (i.get("mnemonic", "") + " " + ", ".join(str(a) for a in i.get("args", [])))


def run(unit, verbose_symbol=None, show_all=False, quiet=False):
    unit = unit.replace("\\", "/")
    if unit.startswith("src/"):
        unit = unit[4:]
    target = os.path.join(ROOT, "build", VERSION, "obj", os.path.splitext(unit)[0] + ".o")
    if not os.path.exists(target):
        sys.exit(f"missing target {target}: run ninja once after adding the split")
    tmp = tempfile.mkdtemp(prefix="match_")
    try:
        base = os.path.join(tmp, "base.o")
        compile_unit(unit, base)
        mapping = global_names()
        mapping.update(source_mapping(unit, base, quiet))
        renamed = os.path.join(tmp, "target.o")
        rename_elf_symbols(target, renamed, by_address(mapping))
        if verbose_symbol in mapping:
            verbose_symbol = mapping[verbose_symbol]
        j = diff(renamed, base, verbose_symbol)
        jl = diff(renamed, base, None, loose=True)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    loose_pct = {s["name"]: s.get("match_percent") for s in jl["left"].get("symbols", [])
                 if s.get("kind") == "SYMBOL_FUNCTION" and "target_symbol" in s}
    total = matched = code_ok = 0
    fuzzy_sum = size_sum = 0.0
    rows = []
    for s in j["left"].get("symbols", []):
        if s.get("kind") != "SYMBOL_FUNCTION":
            continue
        size = int(s.get("size", 0))
        pct = s.get("match_percent")
        has = "target_symbol" in s
        total += 1
        size_sum += size
        if has and pct is not None:
            fuzzy_sum += pct * size
            if pct == 100.0:
                matched += 1
            if pct == 100.0 or loose_pct.get(s["name"]) == 100.0:
                code_ok += 1
        if (has or show_all) and not quiet:
            shown = ("%.2f%%" % pct) if has and pct is not None else "missing"
            lp = loose_pct.get(s["name"])
            if has and lp is not None and pct is not None and lp > pct:
                shown += f"  (ignoring reloc names: {lp:.2f}%)"
            print(f"  {s['name']:52} size={size:5}  {shown}")
        rows.append((s["name"], size, pct if has else None))
        if verbose_symbol and s["name"] == verbose_symbol and has:
            other = j["right"]["symbols"][s["target_symbol"]]
            for x, y in zip(s.get("instructions", []), other.get("instructions", [])):
                mark = "!" if x.get("diff_kind") or y.get("diff_kind") else " "
                print(f"   {mark} {fmt_ins(x):46} | {fmt_ins(y)}")
    if not quiet:
        for s in j["right"].get("symbols", []):
            if s.get("kind") == "SYMBOL_FUNCTION" and "target_symbol" not in s and int(s.get("size", 0)):
                print(f"  [unpaired in source] {s['name']}")
    fz = fuzzy_sum / size_sum if size_sum else 0.0
    print(f"SUMMARY {unit} matched={matched}/{total} code_ok={code_ok}/{total} fuzzy={fz:.1f}%")
    return rows, mapping


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("unit")
    ap.add_argument("-v", "--verbose-symbol")
    ap.add_argument("--all", action="store_true", help="also list functions with no source yet")
    a = ap.parse_args()
    run(a.unit, a.verbose_symbol, a.all)
