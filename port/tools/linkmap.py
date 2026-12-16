"""Resolve the decomp's address-named cross-unit references for the port link.

Decompiled units often call code in other units through stand-in names that carry the original
GameCube address (fn_8004C288, Class::fn_8004C288, L_800571A4 constructors, lbl_80269D14 data),
while the real definition lives elsewhere under its proper name. The GameCube build never
links those units together, so it never had to resolve them; the port does.

This script maps original addresses to the symbols GCC emitted for them, using the
`// 0x8XXXXXXX` comment above each definition (found through the objects' DWARF line info), and
writes a linker script of aliases (stand-in name = real symbol) plus a report of what it
could not resolve.

Usage (from the repo root, after building port/build once):
    python port/tools/linkmap.py port/build port/build/gen
"""
import collections, os, re, subprocess, sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
ADDR_COMMENT = re.compile(r"//\s*(0x8[0-9A-Fa-f]{7})\b")
ADDR_IN_NAME = re.compile(r"(?:fn_|func_|lbl_|L_|Unk|unk_)(8[0-9A-Fa-f]{7})")
DATA_ANNOTATION = re.compile(r"//\s*@data\s+0x(8[0-9A-Fa-f]{7})\s+([\w:]+)")


def source_files(top):
    for dirpath, _, files in os.walk(top):
        for f in files:
            if f.endswith((".c", ".cpp", ".h")):
                yield os.path.join(dirpath, f)


TC = None  # toolchain.Toolchain of the build directory (set in main)
P = "_"    # the object-file prefix of C names: "_" on PE (PC), "" on ELF (Vita)


def tool(name):
    return TC.tool(name)


def run(args):
    return subprocess.run(args, capture_output=True, text=True, errors="replace").stdout


_lines_cache = {}


def source_lines(path):
    if path not in _lines_cache:
        try:
            _lines_cache[path] = open(path, encoding="utf-8", errors="replace").read().splitlines()
        except OSError:
            _lines_cache[path] = []
    return _lines_cache[path]


def address_for(path, line):
    """The `// 0x8...` comment on the definition line or in the comment block right above it."""
    lines = source_lines(path)
    if not 0 < line <= len(lines):
        return None
    m = ADDR_COMMENT.search(lines[line - 1])
    if m and lines[line - 1].lstrip().startswith("//"):
        return int(m.group(1), 16)
    i = line - 2
    while i >= 0 and i >= line - 12:
        s = lines[i].strip()
        if s.startswith("//"):
            m = ADDR_COMMENT.search(s)
            if m:
                return int(m.group(1), 16)
        elif not s or s.endswith(("}", ";")):
            break  # left the definition's own lines and its comment block
        i -= 1
    return None


def cxxfilt(names):
    """GCC demangling of object-file names (MinGW's c++filt expects PE's leading underscore)."""
    # Bytes, not text: text mode on Windows sends CRLF, and then nothing demangles.
    out = subprocess.run([tool("c++filt")], input="\n".join(names).encode(),
                         capture_output=True).stdout.decode(errors="replace").splitlines()
    return dict(zip(names, out)) if len(out) == len(names) else {n: n for n in names}


def norm(demangled):
    """Loose form for matching CodeWarrior and GCC demanglings of the same declaration."""
    s = re.sub(r"\b(const|volatile)\b", "", demangled)
    s = re.sub(r"\blong\b", "int", s)
    s = s.replace("(void)", "()")
    return re.sub(r"\s+", "", s)


def name_and_arity(n):
    """'Class::fn' plus the parameter count, for a fuzzier second match."""
    i = n.find("(")
    if i < 0:
        return (n, -1)
    depth, count, inner = 0, 0, n[i + 1:n.rfind(")")]
    if inner.strip() in ("", "void"):
        return (n[:i], 0)
    for ch in inner:
        depth += ch in "<("
        depth -= ch in ">)"
        count += ch == "," and depth == 0
    return (n[:i], count + 1)


def vote(counter):
    """The agreed target of a reference, or None when the readings disagree."""
    ranked = sorted(counter.items(), key=lambda kv: -kv[1])
    if len(ranked) == 1 or ranked[0][1] >= 3 * ranked[1][1]:
        return ranked[0][0]
    return None


_sources_by_base = None


def place_by_definition(unplaced, by_addr):
    """Record the address of each function in `unplaced` whose out-of-line definition (found by
    its qualified name in the unit's source file) carries a `// 0x8...` comment."""
    global _sources_by_base
    if not unplaced:
        return
    if _sources_by_base is None:
        _sources_by_base = collections.defaultdict(list)
        for f in source_files(os.path.join(ROOT, "src")):
            _sources_by_base[os.path.basename(f).lower()].append(f)
    demangled = cxxfilt([n for n, _ in unplaced])
    for name, member in unplaced:
        base = re.sub(r"^\d+_", "", os.path.basename(member or ""))
        base = re.sub(r"\.(obj|o)$", "", base).lower()
        qual, arity = name_and_arity(demangled.get(name, name))
        qual = qual.strip()
        if not qual or qual == name or "<" in qual or "operator" in qual:
            continue
        pat = re.compile(r"^[\w\s\*&:]*?\b" + re.escape(qual) + r"\s*\(")
        found = set()
        for path in _sources_by_base.get(base, ()):
            for i, text in enumerate(source_lines(path)):
                t = text.strip()
                m = pat.match(text)
                if t.startswith("//") or t.endswith(";") or not m:
                    continue
                params, depth = text[m.end() - 1:], 0
                for j, ch in enumerate(params):
                    depth += ch == "("
                    depth -= ch == ")"
                    if depth == 0:
                        params = params[:j + 1]
                        break
                if depth or name_and_arity(qual + params)[1] != arity:
                    continue  # another overload (or a parameter list over several lines)
                a = address_for(path, i + 1)
                if a is not None:
                    found.add(a)
        if len(found) == 1:
            by_addr[found.pop()].add(name)


def main():
    global TC, P, CW_RUNTIME
    build, out = sys.argv[1], sys.argv[2]
    lib = os.path.join(build, "libdecomp.a")
    os.makedirs(out, exist_ok=True)
    sys.path.insert(0, os.path.dirname(__file__))
    import gcrefs, toolchain
    TC = toolchain.Toolchain(build)
    P = TC.sym
    CW_RUNTIME = {k: P + v for k, v in CW_RUNTIME_NAMES.items()}

    # Defined symbols with source locations.
    by_addr = collections.defaultdict(set)
    local_by_addr = collections.defaultdict(set)
    defined, global_defined = set(), set()
    unplaced = []  # (name, object member): global functions whose line has no address comment
    member = None
    for l in run([tool("nm"), "-l", "--defined-only", lib]).splitlines():
        if l.endswith(":") and "\t" not in l and " " not in l:
            member = l[:-1]
            continue
        head, _, loc = l.partition("\t")
        parts = head.split()
        if len(parts) < 3 or parts[1] not in "TtDdBbRrWwVv":
            continue
        name = parts[2]
        if name.startswith("."):  # section symbols (.text, .data$...), not definitions
            continue
        defined.add(name)
        if parts[1] in "TDBRWV":
            global_defined.add(name)
        if loc:
            m = re.match(r"(.*):(\d+)$", loc.strip())
            if m:
                path = m.group(1).replace("/", os.sep)
                addr = address_for(path, int(m.group(2)))
                if addr is None and parts[1] == "T":
                    unplaced.append((name, member))
                if addr is not None:
                    # Only global symbols can be linked to; a static (local) definition at the
                    # address is recorded so the report can say why it was not used.
                    (by_addr if parts[1] in "TDBRWV" else local_by_addr)[addr].add(name)
    # Optimised builds: a function's first instruction may come from a callee inlined into it, so
    # its line is not the definition's. Find the definition in the unit's source by name instead.
    place_by_definition(unplaced, by_addr)

    undefined = sorted(
        {l.split()[1] for l in run([tool("nm"), "--undefined-only", lib]).splitlines()
         if len(l.split()) == 2 and l.split()[0] == "U"} - defined)

    # Symbols the rest of the link provides: the port's own SDK layer and the toolchain runtime.
    port_defined = set()
    for name in ("libportsdk.a", "libportpddi.a"):
        path = os.path.join(build, name)
        if os.path.exists(path):
            port_defined |= global_names(path)
    runtime = toolchain_names(out)
    if not TC.pe:
        runtime.add("__dso_handle")  # crtbegin.o (static destructors' registration)
    # The platform layer (port/platform.h: port_*) is linked straight into the executable.
    platform = {u for u in undefined if u.startswith(P + "port_")}
    # (and the profiling hooks of instrumented builds, port/src/vita/profiler.c)
    platform |= {u for u in undefined if u.startswith(P + "__cyg_profile_func_") or u == P + "__gnu_mcount_nc"}
    provided = port_defined | runtime | platform

    # Second way to find a definition for an address: symbols.txt's name for it, matched by
    # demangled form against the port's own global definitions.
    gdem = cxxfilt(sorted(global_defined))
    def_by_norm = collections.defaultdict(set)
    def_by_arity = collections.defaultdict(set)
    for n, d in gdem.items():
        def_by_norm[norm(d)].add(n)
        def_by_arity[name_and_arity(norm(d))].add(n)
    names_at = collections.defaultdict(list)
    for n, a, _, _ in gcrefs.read_symbols():
        names_at[a].append(n)

    # Third way: the decomp's "// @data 0x802A9AC0 g_radScriptHashCreate" annotations, which name
    # the definition of the data at an address (a global variable or a static member).
    by_plain = collections.defaultdict(set)
    for n, d in gdem.items():
        by_plain[d].add(n)
    for n in global_defined:
        if n.startswith(P) and not n.startswith(P + "_Z"):
            by_plain[n[len(P):]].add(n)
    for path in source_files(os.path.join(ROOT, "src")):
        for m in DATA_ANNOTATION.finditer(open(path, encoding="utf-8", errors="replace").read()):
            addr = int(m.group(1), 16)
            if not by_addr.get(addr):
                by_addr[addr] |= by_plain.get(m.group(2), set())

    # What each GameCube-side reference really pointed at (read from main.dol).
    refs = gcrefs.gc_references(out)
    cwdem = gcrefs.cw_demangle(list(refs), out)
    ref_by_norm = collections.defaultdict(set)
    ref_by_arity = collections.defaultdict(set)
    for n, d in cwdem.items():
        ref_by_norm[norm(d)].add(n)
        ref_by_arity[name_and_arity(norm(d))].add(n)

    udem = cxxfilt(undefined)
    # C names: drop the PE underscore; a C name that is itself a CodeWarrior mangling (the decomp
    # declares a few as extern "C" Activate__7TrafficFv) is demangled the CodeWarrior way.
    plain_c = {u: u[len(P):] for u in undefined if udem[u] == u and u.startswith(P)
               and not u.startswith(P + "_Z")}
    cw_plain = gcrefs.cw_demangle([p for p in plain_c.values() if "__" in p.strip("_")], out)
    for u, p in plain_c.items():
        udem[u] = cw_plain.get(p, p)

    def dol_target(u):
        d = norm(udem[u])
        for key, index in ((d, ref_by_norm), (name_and_arity(d), ref_by_arity)):
            cw = index.get(key)
            if cw:
                agreed = {vote(collections.Counter(refs[c])) for c in cw}
                if len(agreed) == 1 and None not in agreed:
                    return agreed.pop()
                return None
        return None

    def definitions_at(addr):
        cands = set(by_addr.get(addr, ()))
        if not cands:
            need = [n for n in names_at.get(addr, ())]
            for n, d in gcrefs.cw_demangle(need, out).items():
                nd = norm(d)
                cands |= def_by_norm.get(nd, set())
                if not cands:
                    cands |= def_by_arity.get(name_and_arity(nd), set())
        if not cands:
            # SDK / C library / CodeWarrior runtime: the port layer or the toolchain provides
            # it under its real name (OSGetTime, strcat) or a runtime equivalent (__nw__FUl).
            need = names_at.get(addr, [])
            for n, d in gcrefs.cw_demangle(need, out).items():
                for c in (CW_RUNTIME.get(n), P + n, port_by_norm.get(norm(d))):
                    if c and c in provided:
                        cands.add(c)
        return sorted(cands)

    # The port layer's C++ definitions by demangled form, to match CodeWarrior names.
    pdem = cxxfilt(sorted(n for n in port_defined if n.startswith(P + "_Z")))
    port_by_norm = {norm(d): n for n, d in pdem.items()}

    # Fourth way, for virtuals nothing on the GameCube calls directly: a stand-in base class names
    # a slot (vf14, or a guessed signature with a "// 0x14" slot comment), and the vtables the
    # port emits for derived classes point at that name. The class's GameCube vtable says which
    # function the slot really holds.
    symbols = gcrefs.read_symbols()
    func_addrs = {a for n, a, t, _ in symbols if t == "function"}
    vtables = {}
    for n, a, _, sz in symbols:
        if n.startswith("__vt__"):
            vtables[n[len("__vt__"):]] = (a, sz)
    slot_decls = declared_slots()
    dol = gcrefs.Dol(gcrefs.DOL)

    def vtable_target(u):
        d = norm(udem[u])
        head = d[:d.find("(")] if "(" in d else d
        if "::" not in head or "<" in head:
            return None
        cls, method = head.rsplit("::", 1)
        m = re.match(r"^vf([0-9A-Fa-f]{1,3})$", method)
        if m:
            offset = int(m.group(1), 16)
        else:
            offsets = slot_decls.get((cls.rsplit("::", 1)[-1], method), set())
            if len(offsets) != 1:
                return None
            offset = next(iter(offsets))
        parts = cls.split("::")
        cw = ("%d%s" % (len(parts[0]), parts[0]) if len(parts) == 1 else
              "Q%d" % len(parts) + "".join("%d%s" % (len(p), p) for p in parts))
        vt = vtables.get(cw)
        if not vt or offset < 8 or offset % 4 or (vt[1] and offset >= vt[1]):
            return None
        w = dol.word(vt[0] + offset)
        return w if w in func_addrs else None

    aliases, unresolved, review = [], [], []
    unresolved_addr = {}
    for u in undefined:
        if u in provided:
            continue
        m = ADDR_IN_NAME.search(u)
        name_addr = int(m.group(1), 16) if m else None
        addr = dol_target(u)
        how = "dol"
        if addr is None:
            addr, how = name_addr, "name"
        if addr is None:
            addr, how = vtable_target(u), "vtable"
        if addr is None:
            unresolved.append((u, "no address (not referenced from a GameCube object)"))
            continue
        if (name_addr is not None and how == "dol" and name_addr != addr
                and name_addr in names_at and addr not in names_at):
            # The vote read a NONMATCHING object whose code doesn't line up with the DOL (a lis
            # decoded from the wrong instruction); the name's own address is a real symbol.
            addr, how = name_addr, "name"
        if name_addr is not None and how == "dol" and name_addr != addr:
            review.append((u, "name says 0x%08X but the DOL reference goes to 0x%08X"
                           % (name_addr, addr)))
        cands = definitions_at(addr)
        if not cands:
            what = ",".join(names_at.get(addr, ())) or "?"
            if local_by_addr.get(addr):
                unresolved.append((u, "only a static definition at 0x%08X (%s)" % (addr, what)))
            else:
                unresolved.append((u, "no definition at 0x%08X (%s)" % (addr, what)))
            unresolved_addr[u] = addr
            continue
        # Prefer a candidate with the same constructor/destructor variant (C1/C2/D0/D1/D2).
        variant = re.search(r"([CD][0-2])E", u)
        pick = cands
        if variant:
            same = [c for c in cands if variant.group(1) + "E" in c]
            pick = same or cands
        # Prefer the function symbols.txt names at the address: an inline function the same
        # source line also emits (an implicit base-class constructor) is not it.
        if len(pick) > 1 and names_at.get(addr):
            want = {norm(d).split("(")[0] for d in gcrefs.cw_demangle(names_at[addr], out).values()}
            named = [c for c in pick if norm(gdem.get(c, c)).split("(")[0] in want]
            pick = named or pick
        # A CodeWarrior destructor takes a flag and frees the object only when it is positive;
        # callers by address pass -1 for objects on the stack or inside others. GCC's deleting
        # destructor (D0) always frees, so prefer the complete-object one (D1) when nothing
        # names the variant.
        def deleting(c):
            return "D0E" in c and "~" in gdem.get(c, "")
        if not variant and any(deleting(c) for c in pick):
            pick = [c for c in pick if not deleting(c)] or pick
        pick = sorted(pick, key=len)
        target = pick[0]
        if deleting(target) and not variant:
            review.append((u, "resolves to a deleting destructor %s; callers passing a flag <= 0 "
                              "would free the object" % target))
        if target == u:
            continue
        aliases.append((u, target, addr))
        # Parameter lists that disagree still link, but the call may pass the wrong things.
        ud, td = norm(udem[u]), norm(gdem.get(target, target))
        if "(" in ud and "(" in td and ud[ud.find("("):] != td[td.find("("):]:
            review.append((u, "declared %s, defined %s" % (udem[u], gdem.get(target, target))))

    # A linker script, not assembler: COFF can't express an alias to a symbol defined elsewhere.
    with open(os.path.join(out, "aliases.ld"), "w") as f:
        f.write("/* Generated by port/tools/linkmap.py: stand-in names -> real definitions. */\n")
        for u, target, addr in aliases:
            f.write("%s = %s; /* 0x%08X */\n" % (u, target, addr))
    with open(os.path.join(out, "unresolved.txt"), "w") as f:
        for u, why in unresolved:
            f.write("%s\t%s\t%s\n" % (u, udem.get(u, u), why))
    with open(os.path.join(out, "review.txt"), "w") as f:
        for u, why in review:
            f.write("%s\t%s\n" % (udem.get(u, u), why))
    write_stubs(os.path.join(out, "stubs.c"), unresolved, unresolved_addr, udem)
    print("linkmap: undefined %d -> aliased %d, stubbed %d, to review %d"
          % (len(undefined), len(aliases), len(unresolved), len(review)))


CLASS_HEAD = re.compile(r"^\s*(?:class|struct)\s+(\w+)\b[^;]*$")
SLOT_DECL = re.compile(r"\bvirtual\b[^;]*?[\s*&](~?\w+)\s*\([^;]*;\s*//\s*(?:\+)?0x([0-9A-Fa-f]{1,3})\b")


def declared_slots():
    """{(class, method): {GameCube vtable offsets}} from virtual declarations with a slot comment
    ("virtual void SetTransform(rmt::Matrix* m); // 0x24") in the sources."""
    out = collections.defaultdict(set)
    for top in ("src", "include"):
        for path in source_files(os.path.join(ROOT, top)):
            cls = None
            for line in open(path, encoding="utf-8", errors="replace"):
                m = CLASS_HEAD.match(line)
                if m:
                    cls = m.group(1)
                    continue
                m = SLOT_DECL.search(line)
                if m and cls:
                    out[(cls, m.group(1))].add(int(m.group(2), 16))
    return out


# CodeWarrior runtime helpers -> the GCC runtime functions that do the same job (C names, without
# the object-file prefix; main() builds CW_RUNTIME with it).
CW_RUNTIME_NAMES = {
    "__nw__FUl": "_Znwj", "__nwa__FUl": "_Znaj", "__dl__FPv": "_ZdlPv", "__dla__FPv": "_ZdaPv",
    "__div2u": "__udivdi3", "__div2i": "__divdi3", "__mod2u": "__umoddi3", "__mod2i": "__moddi3",
    "__shl2i": "__ashldi3", "__shr2i": "__ashrdi3", "__shr2u": "__lshrdi3",
}
CW_RUNTIME = {}


def global_names(lib):
    names = set()
    for l in run([tool("nm"), "--defined-only", lib]).splitlines():
        parts = l.split()
        if len(parts) == 3 and parts[1] in "TDBRWVIi":
            names.add(parts[2])
    return names


def toolchain_names(out):
    """Global symbols of the runtime libraries the port links by default (cached)."""
    cache = os.path.join(out, "toolchain_symbols.txt")
    gxx = TC.cxx
    version = run([gxx, "-dumpfullversion"]).strip()
    if os.path.exists(cache):
        lines = open(cache).read().splitlines()
        if lines and lines[0] == version:
            return set(lines[1:])
    names = set()
    libs = (("libmsvcrt.a", "libmingwex.a", "libgcc.a", "libstdc++.a", "libmingw32.a",
             "libmoldname.a", "libkernel32.a") if TC.pe else
            ("libc.a", "libm.a", "libgcc.a", "libstdc++.a", "libpthread.a",
             "libSceLibKernel_stub.a", "libSceKernelThreadMgr_stub.a"))
    for lib in libs:
        path = run([gxx, "-print-file-name=" + lib]).strip()
        if os.path.exists(path):
            names |= global_names(path)
    with open(cache, "w") as f:
        f.write("\n".join([version] + sorted(names)))
    return names


def write_stubs(path, unresolved, unresolved_addr, udem):
    """Placeholder definitions for everything still unresolved, so the port links.

    Functions report their name and original address and stop (port_stub_hit). Data gets storage
    of its original size, holding the original contents where initial_bytes can carry them over
    and zeroed otherwise. Defining the real thing in port/src makes the stub disappear at the
    next build."""
    sizes = {}
    kinds = {}
    import gcrefs
    for n, a, t, sz in gcrefs.read_symbols():
        sizes.setdefault(a, sz)
        kinds.setdefault(a, t)
    info = data_info(gcrefs.SYMBOLS)
    dol = gcrefs.Dol(gcrefs.DOL)
    with open(path, "w") as f:
        f.write("/* Generated by port/tools/linkmap.py: placeholders for code and data the port\n"
                " * does not provide yet. See unresolved.txt for why each one is here. */\n"
                "void port_stub_hit(const char* name, unsigned int address);\n\n")
        # Data first, so that words pointing into another stub can be written as pointers to it.
        data, code = [], []
        for i, (u, why) in enumerate(unresolved):
            addr = unresolved_addr.get(u, 0)
            d = udem.get(u, u)
            is_data = (kinds.get(addr) == "object" or "lbl_" in u
                       or d.startswith(("vtable for", "typeinfo for")) or u[len(P):] in DATA_NAMES)
            if addr and kinds.get(addr) == "function":
                is_data = False
            label = d.replace("\\", "\\\\").replace('"', '\\"').replace("*/", "* /")
            (data if is_data else code).append((i, u, addr, label))
        # Names for one GameCube variable (a static member and its lbl_ alias, say) share one
        # definition: the first defines it, the rest are assembler aliases of it.
        first_at = {}
        shared = []
        for entry in data:
            addr = entry[2]
            if addr and addr in first_at:
                shared.append((entry, first_at[addr]))
            elif addr:
                first_at[addr] = entry[1]
        aliased = {id(e) for e, _ in shared}
        data = [e for e in data if id(e) not in aliased]
        for (i, u, addr, label), owner in shared:
            f.write('__asm__(".globl %s\\n\\t.set %s, %s"); /* %s 0x%08X (same variable) */\n'
                    % (u, u, owner, label, addr))

        # Initialised GameCube data no code names but stub tables point into (see EXTRA_DATA).
        for k, addr in enumerate(sorted(EXTRA_DATA)):
            data.append((100000 + k, P + "port_gc_data_%08X" % addr, addr,
                         "data at 0x%08X" % addr))

        ranges = []  # (start, end, C name) of the data stubs with an address
        for i, u, addr, label in data:
            if addr:
                ranges.append((addr, addr + SIZE_OVERRIDE.get(addr, sizes.get(addr, 0)),
                               "port_stub_data_%d" % i))

        def target(value):
            for start, end, cname in ranges:
                if start <= value < end:
                    return "(char*)%s + %d" % (cname, value - start)
            return None

        pointers = []
        for i, u, addr, label in data:
            size = SIZE_OVERRIDE.get(addr, sizes.get(addr, 0))
            init, note = initial_bytes(dol, info.get(addr), addr, size)
            words = pointer_words(dol, info.get(addr), addr, size, target,
                                  addr in BYTE_WORDS) if (
                note.startswith(" (holds GameCube addresses") or addr in BYTE_WORDS) else None
            if words:
                pointers.append((i, u, addr, label, words))
                f.write('extern void* port_stub_data_%d[%d] __asm__("%s");\n'
                        % (i, len(words), u))
                continue
            f.write('unsigned char port_stub_data_%d[%d] __asm__("%s") '
                    '__attribute__((aligned(16)))%s; /* %s 0x%08X%s */\n'
                    % (i, max(size, 16), u, init, label, addr, note))
        for i, u, addr, label, words in pointers:
            f.write('void* port_stub_data_%d[%d] __attribute__((aligned(16))) = {%s};'
                    ' /* %s 0x%08X (original contents, pointers into other stubs) */\n'
                    % (i, len(words), ", ".join(words), label, addr))
        for i, u, addr, label in code:
            f.write('void port_stub_%d(void) __asm__("%s");\n'
                    'void port_stub_%d(void) { port_stub_hit("%s", 0x%08Xu); }\n'
                    % (i, u, i, label, addr))


def pointer_words(dol, info, addr, size, target, keep_bytes=False):
    """Initializers for a word table whose GameCube addresses all point into other stubs (the
    error screen's image name pointers into its embedded data), or None.

    The other words are numbers, swapped to host order, or with keep_bytes (strings and pointer
    tables mixed, see BYTE_WORDS) kept in the GameCube's byte order."""
    if not info or info[0] not in INITIALISED or not size or size % 4 or addr % 4:
        return None
    words = []
    for a in range(addr, addr + size, 4):
        w = dol.word(a)
        if 0x80000000 <= w < 0x81800000:
            t = target(w)
            if t is None:
                return None
            words.append(t)
        else:
            if keep_bytes:
                w = int.from_bytes(w.to_bytes(4, "big"), "little")
            words.append("(void*)0x%08Xu" % w)
    return words


# Unresolved names without an address that are data, not code.
DATA_NAMES = {"__OSBusClock", "__files"}  # C names, without the object-file prefix

INITIALISED = (".data", ".rodata", ".sdata", ".sdata2")

# Data whose real extent is larger than its symbols.txt symbol: the code indexes past it.
SIZE_OVERRIDE = {
    # GCNErrorScreen's embedded assets (licence/error PNGs, a TrueType font, their names), all
    # addressed as offsets from the TU's first data label, up to its RTTI at 0x8023A530.
    0x80217F20: 0x8023A530 - 0x80217F20,
    # TextBible's .data: its localised strings with the name tables of ids 100-511 among them,
    # addressed as offsets from the first string (struct TextBibleData).
    0x8023A800: 0x80241760 - 0x8023A800,
    0x802A3D00: 0x802A3FB8 - 0x802A3D00,
}

# Initialised data that no code names, so it gets no stub of its own, but that a stub's pointers
# point into: TextBible's short strings in .sdata (the GameCube linker moved them there).
EXTRA_DATA = {0x802A3D00}

# Data mixing strings and pointer tables: each word is a pointer into a stub, or bytes in order.
BYTE_WORDS = {0x8023A800, 0x802A3D00}

# Element sizes of untyped data tables, checked against their declarations.
ELEMENT_SIZE = {
    0x80217F20: 1,  # GCNErrorScreen's embedded assets (bytes)
    0x801FD420: 4,  # TextBible's .rodata: flag words, then string pointer tables
    0x801FCFA0: 4,  # float[]: per-character seat height offsets (game)
    0x8024A348: 2,  # unsigned short[]: Pure2D::Core's font character table
    0x801FE4F8: 1,  # MSL __ctype_map
    0x801FE5F8: 1,  # MSL __lower_map
    0x801FE6F8: 1,  # MSL __upper_map
    0x8025BAC0: 1,  # pddiFontPoint[]: signed char x, y
    0x8025C4F0: 2,  # pddiFontGlyph[]: short offset, count
}


def data_info(symbols_path):
    """{address: (section, data kind or None)} from symbols.txt."""
    out = {}
    pat = re.compile(r"^\S+ = (\.\w+):0x([0-9A-Fa-f]+);(.*)$")
    for line in open(symbols_path, encoding="utf-8"):
        m = pat.match(line)
        if m:
            kind = re.search(r"\bdata:(\w+)", m.group(3))
            out.setdefault(int(m.group(2), 16), (m.group(1), kind and kind.group(1)))
    return out


def initial_bytes(dol, info, addr, size):
    """(C initializer, comment note) carrying a data stub's original contents over from main.dol.

    .bss stays zeroed. The byte order is swapped per element, so the element size has to be
    known: from the symbols.txt data kind, from ELEMENT_SIZE for tables checked by hand, or 4 for
    a lone word. Anything else (structs mixing sizes) stays zeroed and says so, and so does data
    holding a GameCube address: both need a real definition in port/src."""
    if not info or info[0] not in INITIALISED or not size:
        return "", ""
    raw = bytearray()
    for a in range(addr & ~3, addr + size, 4):
        w = dol.word(a)
        if w is None:
            return "", " (not in main.dol, zeroed)"
        raw += w.to_bytes(4, "big")
    raw = bytes(raw[addr & 3:(addr & 3) + size])
    kind = info[1]
    elem = ELEMENT_SIZE.get(addr) or {"string": 1, "byte": 1, "2byte": 2, "4byte": 4,
                                      "float": 4}.get(kind) or (4 if size == 4 else None)
    if elem is None or size % elem:
        return "", " (untyped, zeroed: define it in port/src)"
    if elem == 4 and any(0x80000000 <= int.from_bytes(raw[k:k + 4], "big") < 0x81800000
                         for k in range(0, size, 4)):
        return "", " (holds GameCube addresses, zeroed: define it in port/src)"
    out = b"".join(raw[k:k + elem][::-1] for k in range(0, size, elem))
    if not any(out):
        return "", ""
    return " = {%s}" % ",".join(str(b) for b in out), " (original contents)"


if __name__ == "__main__":
    main()
