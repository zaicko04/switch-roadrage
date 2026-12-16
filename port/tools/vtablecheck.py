"""Check that the decompiled code's partial class declarations agree with GCC's vtable layout.

Many decompiled files declare a local stand-in for a class they only call into (TODO(header)):

    class pddiRenderContext {
    public:
        virtual void vf08();
        ...
        virtual void SetClearColour(pddiColour colour); // +0x20

Their slots are named after CodeWarrior vtable offsets. GCC (the PC and Vita ports, Itanium C++
ABI) lays vtables out differently:
  * a virtual destructor takes two slots (complete and deleting) instead of one;
  * with multiple inheritance CodeWarrior puts the secondary bases' vtable groups in the middle
    of the primary vtable, GCC puts them after it.
So a stand-in that is right on the GameCube can call the wrong function on GCC. The port inserts
padding slots in #ifdef PORT blocks (or hides unused ones in #ifndef PORT) so each stand-in slot
lands on the same function as in the real class.

This tool compiles every decompiled C++ file with -fdump-lang-class (syntax only), then for each
stand-in slot works out which function it calls on the GameCube (the slot name, or the function
at that offset in the original vtable from main.dol) and where that function is in GCC's layout
of the real class, and reports the slots that land elsewhere.

Usage: vtablecheck.py <cmake build dir> [--keep] [--class NAME]
  Needs the MinGW toolchain on PATH and ninja; dumps go to <build>/vtablecheck.
"""
import collections
import os
import re
import shlex
import shutil
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gcrefs  # noqa: E402

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))


# --- GCC class dumps ---------------------------------------------------------------------------
def compile_commands(build):
    out = subprocess.run(["ninja", "-C", build, "-t", "commands", "decomp", "portpddi"],
                         capture_output=True, text=True, check=True).stdout
    cmds = []
    for line in out.splitlines():
        m = re.search(r' -c "?([^"]+\.cpp)"?$', line)
        if m:
            cmds.append((m.group(1), line))
    return cmds


def dump_one(job):
    index, (src, cmd), outdir = job
    args = shlex.split(cmd.replace("\\", "/"))
    keep, skip = [], False
    for a in args:
        if skip:
            skip = False
        elif a in ("-o", "-MT", "-MF"):
            skip = True
        elif a not in ("-MD", "-g", "-c"):
            keep.append(a)
    d = os.path.join(outdir, "%04d" % index)
    os.makedirs(d, exist_ok=True)
    with open(os.path.join(d, "src.txt"), "w") as f:
        f.write(src)
    r = subprocess.run(keep + ["-fsyntax-only", "-fdump-lang-class"], cwd=d,
                       capture_output=True, text=True)
    if r.returncode:
        return "%s: %s" % (src, r.stderr.strip()[:500])
    return None


def read_dumps(outdir):
    """class -> list of (source file, [(gcc offset, slot name)]) for each primary vtable seen."""
    defs = collections.defaultdict(list)
    for d in sorted(os.listdir(outdir)):
        path = os.path.join(outdir, d)
        if not os.path.isdir(path):
            continue
        src = open(os.path.join(path, "src.txt")).read()
        for name in os.listdir(path):
            if not name.endswith(".class"):
                continue
            text = open(os.path.join(path, name), errors="replace").read()
            for m in re.finditer(r"^Vtable for (\S+)\n\S+: \d+ entries\n((?:\d+ .*\n)+)", text, re.M):
                ents = []
                for line in m.group(2).splitlines():
                    off, val = line.split(None, 1)
                    off = int(off)
                    if off < 8:
                        continue
                    if val == "0":  # destructor slot of an abstract class
                        ents.append((off, "~"))
                        continue
                    fm = re.match(r"\(int \(\*\)\(\.\.\.\)\)(.*)", val)
                    v = fm.group(1) if fm else val
                    if re.match(r"-?\d+$", v) or v.startswith("(& _ZTI"):
                        break  # start of a secondary vtable
                    ents.append((off, v))
                defs[m.group(1)].append((src, ents))
    return defs


def method(slot):
    """Bare method name of a GCC vtable entry ('~' for destructors)."""
    name = slot.rpartition("::")[2]
    return "~" if name.startswith("~") else name


def is_placeholder(name):
    return re.match(r"(vf(0x)?[0-9A-Fa-f]+|port_dtor_slot_\w+|port_vtable_pad\w*|__cxa_pure_virtual)$", name)


# --- GameCube vtables -----------------------------------------------------------------------------
def cw_class_name(vt):
    s = vt[len("__vt__"):]
    if s.startswith("Q"):
        count, s = int(s[1]), s[2:]
        parts = []
        for _ in range(count):
            n = re.match(r"\d+", s).group(0)
            s = s[len(n):]
            parts.append(s[:int(n)])
            s = s[int(n):]
        return "::".join(parts)
    n = re.match(r"\d+", s).group(0)
    return s[len(n):len(n) + int(n)]


def cw_method(sym):
    """Method name of a CodeWarrior mangled function ('~' for destructors, None for thunks)."""
    if sym is None or sym.startswith("@"):
        return None
    if sym.startswith("__dt__"):
        return "~"
    m = re.match(r"(.+?)__(?:Q\d|\d)", sym)
    return m.group(1) if m else sym


def gc_vtables():
    dol = gcrefs.Dol(gcrefs.DOL)
    names, vts = {}, {}
    for line in open(gcrefs.SYMBOLS):
        m = re.match(r"(\S+) = \.\w+:0x([0-9A-Fa-f]+);", line)
        if not m:
            continue
        addr = int(m.group(2), 16)
        names[addr] = m.group(1)
        s = re.search(r"size:0x([0-9A-Fa-f]+)", line)
        if m.group(1).startswith("__vt__") and s:
            vts[m.group(1)] = (addr, int(s.group(1), 16))
    out = {}
    for vt, (addr, size) in vts.items():
        slots = {}
        for off in range(8, size, 4):
            w = dol.word(addr + off)
            slots[off] = cw_method(names.get(w)) if w else None
        out[cw_class_name(vt)] = slots
    return out


# --- Analysis ---------------------------------------------------------------------------------------
_sources = {}


def defines_members(src, short):
    """Does the source file define member functions of the class (Foo::Bar( at a line start)?"""
    if src not in _sources:
        try:
            _sources[src] = open(src, encoding="utf-8", errors="replace").read()
        except OSError:
            _sources[src] = ""
    pattern = r"^[A-Za-z_][^\n;]*\b%s::~?\w+\s*\(" % re.escape(short)
    return re.search(pattern, _sources[src], re.M) is not None


def canonical(cls, lst):
    """The real class's layout: as seen by a file that defines the class's member functions (the
    one emitting its vtable), else the layout most files share (the real header), else the fullest
    declaration."""
    short = cls.split("::")[-1]
    layouts = collections.Counter(tuple(e[1]) for e in lst)

    def score(e):
        named = sum(1 for o, v in e[1] if not is_placeholder(method(v)))
        return (any(method(v) == "~" for o, v in e[1]), layouts[tuple(e[1])] > 2,
                layouts[tuple(e[1])], named, len(e[1]))
    own = [e for e in lst if defines_members(e[0], short)]
    return max(own or lst, key=score)


def gcc_offsets(ents):
    """method -> list of GCC offsets (overloads in order); '~' -> first destructor slot."""
    out = collections.defaultdict(list)
    for off, v in ents:
        n = method(v)
        if n == "~" and out["~"]:
            continue
        out[n].append(off)
    return out


# Stand-ins that carry another class's name (the class they really stand for, by the functions
# their callers reach).
ALIASES = {
    # include/game/CGameSettings.h: CGameSettings::m_sound comes from GlobalSound::GetInstance.
    ("LevelSound", ("AddRef", "Release")): "GlobalSound",
}


# Abstract interfaces whose GameCube vtable is all pure virtuals: the implementation's vtable
# names the functions at each offset.
IMPLEMENTATION = {
    "pddiDisplay": "gcDisplay",
    "pddiRenderContext": "gcContext",
    "pddiDevice": "gcDevice",
    "pddiTexture": "gcTexture",
    "pddiPrimBuffer": "gcPrimBuffer",
}

# Stand-in slots whose name is wrong (the original vtable says which function their offset
# reaches); the slot is checked by its position instead.
MISNAMED = {
    ("pddiDisplay", "GetWidth"), ("pddiDisplay", "GetHeight"),  # gcDisplay: 0x20 height, 0x24 width
}


# Reviewed reports that are not wrong calls: (class, source) -> why. They are listed apart and
# not counted.
ACCEPTED = {
    ("Mission", "src/game/MissionManager.cpp"):
        "game/DestructiveTripMission.h declares HandleEvent non-pure; same slot (0x28) as the "
        "real class, the tool only mis-numbers CodeWarrior's appended EventListener slot",
    ("PhBasicObj", "src/game/PhCollEl.cpp"):
        "all-pure stand-in: GCC's dump names every slot __cxa_pure_virtual, so the tool counts "
        "the port_dtor_slot as a CodeWarrior slot; by position GetPosition (GetCentre), "
        "GetTransform, GetGroup and SetCollEl land on 0x18 / 0x20 / 0x64 / 0x70 as in the real class",
    ("tTypeFaceHandler", "src/game/cRenderEngine.cpp"):
        "only constructed there (the real vtable is used); CodeWarrior's Load slot holds "
        "LoadObject, which pure3d/tTypeFace.h forwards through tFileHandler::Load under PORT",
}


def check(defs, gc, only=None):
    problems = []
    for (name, slots), real_cls in ALIASES.items():
        for src, ents in list(defs.get(name, [])):
            if tuple(method(v) for o, v in ents) == slots:
                defs[name].remove((src, ents))
                defs[real_cls].append((src, ents))
    for cls, lst in sorted(defs.items()):
        if only and cls != only:
            continue
        real_src, real = canonical(cls, lst)
        realmap = dict(real)
        realoffs = gcc_offsets(real)
        cwslots = dict(gc.get(IMPLEMENTATION.get(cls), {}))
        cwslots.update({o: n for o, n in gc.get(cls, {}).items() if n})
        for src, ents in lst:
            if ents == real:
                continue
            # What the GameCube called through this slot: CodeWarrior gave the declaration one slot
            # per virtual in order (one for the destructor), so the slot's position is its CW
            # offset; the original vtable says which function is there. Port pads are skipped.
            seen = collections.Counter()
            cw_off = 8
            from_zero = any(re.match(r"vf(0x)?0+$", method(v)) for o, v in ents)
            dtor_seen = False
            for off, v in ents:
                n = method(v)
                if n == "~":
                    if dtor_seen:
                        continue  # GCC's second destructor slot
                    dtor_seen = True
                if n.startswith("port_"):
                    continue
                # Slots named after their CodeWarrior offset resync the count (slots hidden with
                # #ifndef PORT are missing here), except in declarations numbered from vf00.
                m = re.match(r"vf(?:0x)?([0-9A-Fa-f]+)$", n)
                if m and not from_zero:
                    cw_off = int(m.group(1), 16)
                here = cw_off
                cw_off += 4
                target = cwslots.get(here) if cwslots else None
                named = n if not is_placeholder(n) else None
                if not target:
                    target = named
                if not target:
                    continue
                occurrence = seen[target]
                seen[target] += 1
                candidates = realoffs.get(target)
                if not candidates:
                    continue  # the real declaration has no slot of that name (unnamed there)
                if off in candidates:
                    continue
                # A named slot is fine when its name matches the real class there (declarations
                # with real names, such as headers of multiple-inheritance classes, are not
                # numbered like CodeWarrior's vtable), unless it is a known misnomer.
                if named and named in realoffs and off in realoffs[named] and \
                        (cls, named) not in MISNAMED:
                    continue
                expect = candidates[min(occurrence, len(candidates) - 1)]
                problems.append((cls, os.path.relpath(src, ROOT).replace("\\", "/"), n, target,
                                 off, expect, method(realmap.get(off, "-"))))
    return problems


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    if not args:
        print(__doc__)
        return 2
    build = os.path.abspath(args[0])
    only = None
    if "--class" in sys.argv:
        only = sys.argv[sys.argv.index("--class") + 1]
        args = [a for a in args if a != only]
    outdir = os.path.join(build, "vtablecheck")
    shutil.rmtree(outdir, ignore_errors=True)
    os.makedirs(outdir)
    cmds = compile_commands(build)
    with ThreadPoolExecutor(os.cpu_count() or 4) as ex:
        errors = [e for e in ex.map(dump_one, [(i, c, outdir) for i, c in enumerate(cmds)]) if e]
    for e in errors:
        print("compile failed:", e)
    defs = read_dumps(outdir)
    problems = check(defs, gc_vtables(), only)
    accepted = collections.Counter((p[0], p[1]) for p in problems if (p[0], p[1]) in ACCEPTED)
    for key, n in sorted(accepted.items()):
        print("accepted: %s in %s (%d slots): %s" % (key[0], key[1], n, ACCEPTED[key]))
    problems = [p for p in problems if (p[0], p[1]) not in ACCEPTED]
    by_file = collections.defaultdict(list)
    for p in problems:
        by_file[(p[0], p[1])].append(p[2:])
    groups = collections.defaultdict(list)  # same class and same wrong slots: one declaration
    for (cls, src), ps in by_file.items():
        groups[(cls, tuple(ps))].append(src)
    for (cls, ps), srcs in sorted(groups.items()):
        more = " (+%d more)" % (len(srcs) - 3) if len(srcs) > 3 else ""
        print("%s in %s%s:" % (cls, ", ".join(sorted(srcs)[:3]), more))
        for slot, target, off, expect, there in ps:
            print("    %-24s (%s) at 0x%X, the real class has it at 0x%X (0x%X holds %s)"
                  % (slot, target, off, expect, off, there))
    print("%d stand-in slots on the wrong function, %d classes" %
          (len(problems), len(set(p[0] for p in problems))))
    if "--keep" not in sys.argv:
        shutil.rmtree(outdir, ignore_errors=True)
    return 1 if problems or errors else 0


if __name__ == "__main__":
    sys.exit(main())
