#!/usr/bin/env python3
"""Makes each class's vtable and RTTI come from the unit that defines the class.

A stand-in class (a unit's own guess at a class it uses, see linkmap.py) that has no out-of-line
virtual function gets its vtable, typeinfo and typeinfo name emitted in that unit as COMDAT
(link-once) data, under the same symbol names as the real class's. The linker keeps whichever
copy it sees first, so the real class could end up with a stand-in's typeinfo (wrong base
classes: dynamic_cast fails) or vtable (wrong slots).

This finds every _ZTV/_ZTI/_ZTS symbol defined in more than one decomp object, picks the owner
(the object defining the most of that class's functions out of line), renames the copies in the
other objects (symbol and COMDAT section) so they stay private to their unit, and writes the
archive the game is linked from. Renamed copies still work in their own unit: MinGW's
type_info compares names, which are unchanged.

Usage: comdatfix.py <build dir> <out archive>
"""
import collections, os, re, shutil, subprocess, sys


TC = None  # toolchain.Toolchain of the build directory (set in main)


def tool(name):
    return TC.tool(name)


def run(args):
    return subprocess.run(args, capture_output=True, text=True, errors="replace").stdout


def class_prefixes(cls):
    """Mangled prefixes of a class's member functions (cls is the mangled class name)."""
    if cls.startswith("N") and cls.endswith("E"):
        inner = cls[1:-1]
        return ("_ZN" + inner, "_ZNK" + inner)
    return ("_ZN" + cls, "_ZNK" + cls)


def member_class(name):
    """The mangled class of a member function symbol (`N...E` or `<len><name>`), or None."""
    m = re.match(r"^_ZNK?(.*)$", name)
    if not m:
        return None
    rest, parts = m.group(1), []
    while True:
        n = re.match(r"^(\d+)", rest)
        if not n:
            break
        length = int(n.group(1))
        start = len(n.group(1))
        parts.append(rest[:start + length])
        rest = rest[start + length:]
    if rest[:1] in ("C", "D"):   # constructor / destructor: all the parts are the class
        cls = parts
    else:
        cls = parts[:-1]
    if not cls:
        return None
    return cls[0] if len(cls) == 1 else "N" + "".join(cls) + "E"


def main():
    global TC
    build, out = sys.argv[1], sys.argv[2]
    sys.path.insert(0, os.path.dirname(__file__))
    import toolchain
    TC = toolchain.Toolchain(build)
    P = TC.sym
    # COMDAT section of a link-once definition: .text$name on PE, .text.name on ELF
    inline_section = ".text$" if TC.pe else ".text."
    lib = os.path.join(build, "libdecomp.a")
    objdir = os.path.join(build, "CMakeFiles", "decomp.dir")
    members = run([tool("ar"), "t", lib]).split()
    paths = {}
    for dirpath, _, files in os.walk(objdir):
        for f in files:
            if f.endswith((".obj", ".o")):
                paths.setdefault(f, []).append(os.path.join(dirpath, f))
    objs = []
    for m in members:
        cands = paths.get(m, [])
        if len(cands) != 1:
            sys.exit("comdatfix: cannot find the object for archive member %s (%d candidates)"
                     % (m, len(cands)))
        objs.append(cands[0])

    defs = collections.defaultdict(list)          # class -> [(obj, symbol)]
    inline_defs = collections.defaultdict(list)   # link-once function -> [obj]
    text_syms = {}                                # obj -> [symbol] defined in plain .text
    for o in objs:
        own = []
        for l in run([tool("nm"), "--format=sysv", "--defined-only", o]).splitlines():
            f = [x.strip() for x in l.split("|")]
            if len(f) < 7:
                continue
            name, section = f[0], f[6]
            if P and name.startswith(P):
                name = name[len(P):]
            m = re.match(r"^_ZT[VIS]((?:N.*E)|(?:\d+\w+))$", name)
            if m and f[2] in ("R", "D", "V"):  # V: ELF weak (link-once) object
                defs[m.group(1)].append((o, name))
            elif section == ".text" and f[2] == "T":
                own.append(name)
            elif section == inline_section + name and f[2] in ("T", "W"):
                inline_defs[name].append(o)
        text_syms[o] = own

    renames = collections.defaultdict(list)       # obj -> [(old, new)]
    fixed = unowned = 0
    for cls, entries in sorted(defs.items()):
        objs_with = sorted({o for o, _ in entries})
        if len(objs_with) < 2:
            continue
        prefixes = class_prefixes(cls)
        score = {o: sum(1 for s in text_syms[o] if s.startswith(prefixes)) for o in objs_with}
        best = max(score.values())
        owners = [o for o in objs_with if score[o] == best]
        if best == 0 or len(owners) != 1:
            unowned += 1
            if os.environ.get("COMDATFIX_VERBOSE"):
                print("  no owner: %s in %s" % (cls, ", ".join(
                    os.path.basename(o).replace(".cpp.obj", "") for o in objs_with)))
            continue
        owner = owners[0]
        tag = 0
        for o in objs_with:
            if o == owner:
                continue
            tag += 1
            for oo, sym in entries:
                if oo == o:
                    renames[o].append((sym, "%s$port%d" % (sym, tag)))
        fixed += 1

    # Inline functions (link-once, in their own .text$<name> sections): stand-ins define their own
    # versions of the same inline function (accessors over different guessed layouts), and the
    # linker would keep one for every unit. Each unit keeps its own copy; the copy in the
    # function's class's owner (or the first unit, for a free function) keeps the name, for
    # the alias script.
    counts = collections.defaultdict(collections.Counter)  # class -> {obj: out-of-line members}
    for o in objs:
        for t in text_syms[o]:
            c = member_class(t)
            if c:
                counts[c][o] += 1
    def class_owner(cls):
        top = counts[cls].most_common(2)
        if not top or (len(top) == 2 and top[0][1] == top[1][1]):
            return None
        return top[0][0]
    inline_renamed = 0
    for name, where in sorted(inline_defs.items()):
        if len(where) < 2:
            continue
        owner = None
        cls = member_class(name)
        if cls:
            owner = class_owner(cls)
        if owner not in where:
            owner = where[0]
        tag = 0
        for o in where:
            if o == owner:
                continue
            tag += 1
            renames[o].append((name, "%s$port%d" % (name, tag)))
            inline_renamed += 1

    # ELF: an optimising GCC emits a class's constructor/destructor variants (C1/C2 or D0/D1/D2,
    # aliases of one body) in a single COMDAT group whose signature is the C5/D5 symbol. Renaming
    # only some of them leaves the unit's group under the shared signature: the linker keeps the
    # first unit's group and drops the owner's, and the owner's vtable slots resolve to 0. So
    # rename the whole family, group signature included, wherever one member is renamed.
    if not TC.pe:
        family = re.compile(r"^(_ZN.*?)([CD])([0-2])(E.*)$")
        for o, pairs in renames.items():
            have = {old for old, _ in pairs}
            defined = None
            for old, new in list(pairs):
                m = family.match(old)
                if not m:
                    continue
                if defined is None:
                    defined = {l.split()[-1] for l in run([tool("nm"), o]).splitlines()
                               if len(l.split()) >= 2 and l.split()[-2] not in ("U", "w", "v")}
                tag = new[len(old):]
                kinds = "125" if m.group(2) == "C" else "0125"
                for k in kinds:
                    sib = m.group(1) + m.group(2) + k + m.group(4)
                    if sib not in have and sib in defined:
                        pairs.append((sib, sib + tag))
                        have.add(sib)

    outdir = os.path.join(os.path.dirname(out), "comdatfix")
    os.makedirs(outdir, exist_ok=True)
    final = []
    for i, o in enumerate(objs):
        if o not in renames:
            final.append(o)
            continue
        dst = os.path.join(outdir, "%03d_%s" % (i, os.path.basename(o)))
        args = [tool("objcopy")]
        for old, new in renames[o]:
            args += ["--redefine-sym", "%s%s=%s%s" % (P, old, P, new)]
            # PE: the COMDAT section and its section symbol (the COMDAT key). ELF: the group's
            # signature is the symbol itself, renamed above.
            for prefix in (".rdata$", ".data$", ".text$") if TC.pe else ():
                args += ["--rename-section", "%s%s=%s%s" % (prefix, old, prefix, new),
                         "--redefine-sym", "%s%s=%s%s" % (prefix, old, prefix, new)]
        rsp = dst + ".rsp"
        with open(rsp, "w") as f:
            f.write("\n".join('"%s"' % x for x in args[1:]))
        r = subprocess.run([args[0], "@" + rsp, o, dst], capture_output=True, text=True)
        if r.returncode:
            sys.exit("comdatfix: objcopy failed on %s: %s" % (o, r.stderr))
        final.append(dst)

    tmp = out + ".tmp"
    if os.path.exists(tmp):
        os.remove(tmp)
    # (a response file: the command line would be too long for Windows)
    rsp = out + ".rsp"
    with open(rsp, "w") as f:
        f.write("\n".join('"%s"' % p.replace("\\", "/") for p in final))
    r = subprocess.run([tool("ar"), "qcs", tmp, "@" + rsp], capture_output=True, text=True)
    if r.returncode:
        sys.exit("comdatfix: ar failed: " + r.stderr)
    shutil.move(tmp, out)
    print("comdatfix: %d classes with copies in several units -> %d given to their owner, "
          "%d with no clear owner; %d objects rewritten"
          % (fixed + unowned, fixed, unowned, len(renames)))
    print("comdatfix: %d unit copies of shared inline functions made private" % inline_renamed)


if __name__ == "__main__":
    main()
