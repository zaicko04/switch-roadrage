# Decompilation workflow

Target: byte-matching C++ for `main.dol` of The Simpsons Road Rage (GameCube, PAL, `GSPP69`).
See `PLAN.md` for goals. This file is the working handbook.

## Setup (once)

1. Put your own disc image (ISO/GCM/RVZ/CISO) in `orig/GSPP69/`.
2. `python -m venv .venv && .venv/Scripts/pip install ninja`
3. `python configure.py && ninja` downloads the tools and compilers, splits the DOL into
   `build/GSPP69/obj/**.o` (the per-unit *targets*) and `build/GSPP69/asm/**.s`, links, and
   checks the SHA-1.

## Facts established so far

| Fact | Evidence |
|---|---|
| Compiler: CodeWarrior GC 1.0–1.2.5 (2.3.3 core). We use `GC/1.2.5`. | `tools/cwprobe.py`: 1.3+ cannot produce the prologue/scheduling seen |
| Optimisation `-O4,p`, `-Cpp_exceptions off`, `-RTTI on` | function matches; only 32 extabindex entries exist (library code) |
| Prologue style `mflr r0; stw r0,4(r1); stwu r1,-N(r1)` | CW 1.x |
| C++ STL is MSL's (`std::vector` with `max_size` check → `fprintf(stderr)`+`abort`) | e.g. `0x800065C4` |
| CW vtable = `{ &__RTTI__X, this_offset, fn... }`; type_info = `{ name, bases }` | `tools/rtti.py`, `docs/re/classes.txt` |
| Each TU has its own copy of every `__RTTI__X` it needs (in `.sdata`) | duplicates in `symbols.txt` have `$ADDR` suffixes for now |

## Units

`config/GSPP69/units.json` lists provisional translation units (TUs): `path`, `start`/`end`
(`.text` range), function count, `status`. They come from `tools/tusplit.py` (class
ownership + TU-private data glue + dtk auto splits) and are **provisional**: if a unit clearly
contains two source files, or a 1-function unit is really the tail of its neighbour,
note it in the unit's source header comment (`// UNIT-NOTE: ...`). The coordinator re-splits.

Areas: `game/` (Road Rage game code), `radcore/` (Radical core: radObject, radFile, radSound...),
`pure3d/` (Pure3D engine, `t*` classes), `scrooby/` (Scrooby front-end `Fe*`).
The Nintendo SDK / MSL / TRK / runtime range (`0x800C9730`–`0x80104900`) is out of scope:
it stays linked from asm and is not decompiled (the Vita port replaces that layer). Don't pick units there.
GameCube-only backend units (`game/gc*.cpp`, radcore `*Gcn*`, radSound's GameCube hardware layer) are
decompiled to correct, readable code but not byte-match polished (the port replaces them):
- A function is done when its `match.py -v` diff shows only register numbers or instruction order
  differing: no different constants, field offsets, calls, branches or comparisons (usually 95%+).
  Stop there and mark it `// NONMATCHING: GC backend, regalloc/scheduling only`.
- If logic still differs, keep going as normal; the bar is "provably the same logic", not "compiles".
- Class/struct layouts must be exact (size, field offsets, vtable order): the portable `pddi*` code
  shares them. Portable `pddi*.cpp` units are normal full-match work.

## Matching a unit

```
python tools/match.py game/CGameControllerSystem.cpp          # per-function match %
python tools/match.py game/CGameControllerSystem.cpp -v fn_80005CFC   # side-by-side diff
```

The assembly to decompile is in `build/GSPP69/asm/<unit>.s`. The tool compiles
`src/<unit>` with the unit's exact flags (from `build.ninja`) into a temp dir, so many can run
at once; it never runs ninja. A new unit file gets its build edge automatically (the tool
re-runs `configure.py` once when the unit is missing from `build.ninja`).

If a provisional unit turns out to be part of a neighbouring TU, put the whole TU's code in
one file and say so in a `// UNIT-NOTE:` at its top; the coordinator merges the ranges in
`units.json`. (Git Bash on Windows rewrites arguments starting with `//` as paths; use
Python scripts, not shell arguments, to edit comment lines.)

### Source conventions (required)

1. **Address annotation above every function definition**, on its own line, in address
   order:
   ```cpp
   // 0x80005E50
   void CGameControllerSystem::fn_80005E50(unsigned int index) { ... }
   ```
   The tool pairs annotations, in order, with the compiled non-weak functions and renames the
   target's `fn_80005E50` to your mangled name. Define functions in **the same order** as
   in the binary.
2. **Weak / compiler-generated functions** placed in the unit's range (inline methods emitted
   out of line, template instantiations such as `std::vector<T>::push_back`, MI thunks
   `subi r3,r3,N; b fn`) are not paired automatically. Produce them the way the compiler
   would (define the inline method in the class / use the template) and map them explicitly:
   ```cpp
   // @rename 0x800065C4 push_back__Q23std28vector<P8CMapper,Q23std11allocator<P8CMapper>>FRCP8CMapper
   ```
   Read the exact mangled name from `match.py` output (`[unpaired in source] ...`).
   Thunks are generated automatically by the compiler for MI classes; just map them.
   An explicit `@rename` always overrides the in-order annotation pairing.
   A function that was compiled in the TU but dead-stripped by the linker (its strings remain
   in `.data`, no code in the DOL) gets `// @stripped` instead of an address annotation.
   Data labels can be named the same way: `// @data 0x80203194 __vt__15IButtonedObject`.
   Beware: a function that *looks* global but sits after the vtable-using code may be a
   compiler-generated or inline (weak) function, e.g. an implicit destructor. CW addresses a
   TU's own `.data` as `section start + offset` once laid out, so an implicit dtor's vtable
   load (`lis/addi` of `.data`+0x13C) is the tell-tale; a user-declared dtor references the
   vtable symbol directly.
3. **Names**: use a real name only when evidence supports it (strings, obvious behaviour,
   the class's role, PS2/Xbox RTTI class names in `docs/re/classes.txt`). Otherwise use the
   address: `CGameControllerSystem::fn_80005E50`. Constructors/destructors/operators are
   always written as such (they are identifiable: ctors store the vtable first, dtors take
   the `short` delete flag in r4 and store base vtables).
4. **Calling functions in other units**: if the callee already has a name (check
   `config/GSPP69/symbols.txt` / `config/GSPP69/names.txt`), include or declare it with that
   exact name/signature. Otherwise declare it as `extern "C"` with its `fn_` name, e.g.
   `extern "C" void fn_80009124(void*);`, which keeps the relocation name identical to the
   target. Never invent a mangled name for another unit's function, with one exception:
   when the callee's identity is certain (a constructor/destructor that stores an RTTI-named
   class's vtable, a vtable slot of a known class), you may declare it with its real C++
   name and add `// @rename 0xADDR <mangled>` for it in your file; the coordinator's sync then
   names it globally. `__sinit_<file>_cpp` is non-weak and needs its own `// 0xADDR`.
   Score: `code_ok` counts functions whose code is identical ignoring reference names; that
   is the bar for a finished unit until all names exist.
5. **Headers**: a class's declaration lives in `include/<area>/<Class>.h`, owned by the unit
   that implements the class (its majority class). If you need another class's layout and
   its header does not exist yet, declare only what you need in your `.cpp` inside a block
   marked `// TODO(header): <Class>` (do not create someone else's header).
   Field names: real names when evident, otherwise `m_unk<offset>` (e.g. `m_unk20`).
   Every field gets an offset comment: `unsigned int m_count; // 0x20`.
6. **Data**: string literals, float constants, vtables and RTTI come out of the compiler; you
   don't write them by hand. Global variables in other units: `extern` with the `lbl_` name
   for now (`extern "C" unsigned int lbl_802A8C40;`).
7. No game data (strings tables, art, audio) is ever copied into the repo beyond what the
   code itself needs to compile (string literals used by the code).

### Match etiquette

- Goal per function: 100% (`match.py` shows `100.0%`). The "(ignoring reloc names)"
  figure tells you the code is right but a referenced name differs. Fix by naming, not by
  hacks.
- Things that commonly matter in CW 1.x: declaration order of locals, `unsigned` vs `int`,
  `!= 0` vs truthiness, early returns vs nested ifs, `for` vs `while`, inline helper
  functions, `register` ordering, whether a temporary is named.
- If a function won't reach 100% after reasonable effort, leave the best version and put
  `// NONMATCHING: <reason>` on the line after its address annotation.
- Inline asm is only acceptable where the original obviously used it (hand-written SDK/PS code).

## Integration (coordinator)

```
python tools/sync_names.py   # push names from sources into symbols.txt / names.txt
ninja                        # re-split targets with the new names, link, SHA-1 check
python configure.py progress
```

A unit whose functions all match **and** whose data split is exact is flipped to
`"status": "Matching"` in `units.json` and gets linked from source.

## Codegen lessons (CW GC 1.2.5, collected from finished units)

- **Stack frame too big/small by 8–0x40** means one inline level or temporary too many/few.
  Each inlined call that has a local (or creates an empty temporary such as `Allocator()`) adds
  its own stack slot; CW never shares them. Add/remove trivial inline accessors to fix it.
- To stop CW auto-inlining an earlier non-inline function, call it through an inline wrapper,
  or wrap the caller in `#pragma dont_inline on` / `reset`.
- **String pooling follows source order of functions, including dead-stripped ones**: if a
  TU's `.data` starts with strings no code references, a `// @stripped` function used them.
- Unused arrays stay in the frame of a normal function but vanish inside inlined ones.
- `a -= dt*(b*k)` fuses into `fnmsubs`; a named temporary avoids it.
- A guarded range check `cmpwi hi; bge fail; cmpwi 0; bge ok` is a `switch` with grouped
  cases + `default`, not an `if`.
- A `new` expression keeps an extra copy register; calling `operator new` + ctor by hand doesn't.
- Data members declared before the virtual functions put the vptr after them: declare
  members after the virtuals.
- Loop bounds: `i < sizeof(a)/sizeof(a[0])` (unsigned) unrolls differently from `i < 32`.
  Function-scope loop counters reused across loops change register order.
- Operand order matters (`flag & m_flags` vs `m_flags & flag`).
- A local pointer to a global (`T* g = &global;`) can reproduce the original's address reloads.
- Every game TU's `__sinit` constructs the same header statics (Vector(0,1,0), an 8-byte handle
  whose ctor stores -1, two Vector(0,0,0)); copy them from `src/game/VehicleDB.cpp`.
- `Task` vtable slots 4 and 5 both take four `unsigned int` arguments.
- A `// 0xADDR` annotation must be alone on its line (a trailing comment hides it).
- Git Bash: `cat > file` without a heredoc hangs; `//` arguments get path-converted; write C
  sources from Python with `chr(92)` for backslashes, or use the Write tool.
- A secondary unit file that only `#include`s the main TU file needs its own `// @rename` lines for
  every function in its range: match.py reads annotations from the unit file only.
- CW appends overriders of non-primary-base virtuals as new slots at the end of the whole vtable, in
  declaration order.
- An inline with a local (`T* g = &x; return g;`) adds a stack slot; `return &x;` does not.
- The original evaluates a call's target before its arguments: put the target in a local first.
- No game/ TU uses fused multiply-add (no fmadds/fnmsubs anywhere in the target's game asm), so
  game/ compiles with `-fp_contract off` (configure.py). Don't add `#pragma fp_contract` to game files.
- Inline-local stack slots are sized by the local's type (a pointer local adds 4, not 8); each
  inline nesting level with a local adds its own slot. Value-returning inlines called through a
  *pointer* (`m_view->GetView()`) add a slot; calls whose result is discarded add none.
- A switch's layout follows source case order; a one-case switch gives the `beq; b` shape.
- Two TUs left in one provisional file auto-inline across the boundary and shift .data bases: split
  them before chasing the remaining diffs.
- match.py silently ignores an annotation that is not alone on its line (`}// 0x...`), and every
  later function then pairs wrong.
- CW inlines any function defined earlier in the TU (recursive ones into themselves 1-2 levels) and
  stops at 4 nested levels; wrap a callee in `#pragma dont_inline on`/`reset` to keep it out of line.
- `clrlwi. r0,r4,24; beq; li r4,1; stb` comes from `if (v) v = true; m = v;`.
- Multiply by a constant: CW emits the literal first; to get `(v, const)` put the constant in a
  local (`float scale = 127.0f; v * scale`). Split float chains into separate statements to steer
  operand order.
- Switch: a `case X: break;` still shapes the compare tree (and reproduces dead `b` instructions).
- `lwz r0; cmplwi r0; mr r3,r0` comes from a named local; `const char* fmt = "..."` gives
  `addi r0,...; mr r4,r0`.
- An inline virtual called through a static type that defines it is emitted weak in the caller's TU.
- Copying a Vector component-wise gives lfs/stfs; struct assignment gives lwz/stw.
- A stand-in for a large global must have its real size, or CW addresses it via @sda21.
- A secondary unit file's `__sinit` must be @renamed after that file (`__sinit_unk_8005E22C_cpp`).
- Loops over `std::list<T*>` in the target call an out-of-line iterator ctor (0x800396EC) for
  begin() and end(); see header_todo.md (msl/list).
- Loop-variable declaration order sets register order: function-scope `item; next;` vs
  block-scoped per-loop declarations (or `next` before `item`) swap the registers.
- `x == fn()` and `fn() == x` both give `cmplw x,r3`; for `cmplw r3,x` store the result in a
  named local first.
- `bool ok = true; if (x == 0) ok = false; return ok;` gives `li r3,1; cmplwi; bne; li r3,0`.
- An unrolled zeroing loop that keeps a dead `cmplwi 0,N; bge` comes from
  `i < sizeof(a)/sizeof(a[0])`; a literal bound drops it.
- `a[type - 1]` folds into `type*4 + base-4`; `a[(unsigned)(type - 1)]` keeps the `subi`.
- `add rX,rX,r0` read-modify-write comes from a reused temporary (`t = f; t += b; f = t;`).
- To keep a block of functions from being auto-inlined use `#pragma auto_inline off/reset`;
  `dont_inline` also forces implicit base ctors (e.g. IRefCount) out of line as weak functions.
- An inline helper with a dummy/float local adds one 8-byte frame slot; value-returning inlines
  called through a pointer each add a slot. Use these to close small frame-size gaps.
- `v *= a; v += b;` and `v = v*a + b` give different fadds operand order.
- `uid != m_x->m_uid` (parameter first) gives `xor r0,r5,r0`.
- `vf(m_state)` through a vtable: write `unsigned int current = m_state; vf(current);` so CW
  loads the vtable before the argument (seen in BurnsAi/Passenger HandleMessage).
- Mixed out-of-line and inlined `sqrtf` in one TU: define the inline MSL `sqrtf` body only after
  the functions that call it out of line.
- A frame gap of unexplained stack space is usually a Vector/Matrix local CW scalarised but still
  reserved; add the named struct local (`rmt::Vector d = a - b;`).
- Target frame 8 bytes larger than ours: usually a value-returning inline accessor the original
  called (`m_path->GetCount()` instead of `m_path->m_count`, `T* x = &g; return x;` helpers);
  each such call adds one 8-byte slot (fixed Lane::GetEnd, MissionManager). Still unexplained
  for some ctors that call an out-of-line base ctor.
- .data vtable order is the reverse of where each class's key function (first declared
  non-inline virtual) is defined; reorder virtual declarations to fix it.
- To keep a Vector temporary on the stack: `rmt::Vector tmp; rmt::Vector* pt = &tmp;` with
  pointer-taking helpers; a `const&` or named temporary gets scalarised into registers.
- Grid moves: cGridManager inlines take `rmt::Vector pos` by value and forward via
  `rmt::Vector* p = &pos;`; test `object->m_cell` directly rather than via a local.
- Argument evaluation: when an argument goes through an inline accessor (`GetPlayerIndex()`), CW
  loads it into a saved register before the call that produces the target object.
- Vector element types with a user copy ctor copy memberwise in reserve/push_back (interleaved
  lwz/stw) and add the frame slot the original has.
- `new char[strlen(s)+1]` emits a stray `clrrwi`; `int length = strlen(s) + 1; new char[length];`
  matches. `fn_800FB278` is `__cvt_fp2unsigned` (needs an `(unsigned int)` cast).
- radcore is built -O4,s (stmw/lmw) with -fp_contract off; radcore/radmath is -O4,p -fp_contract off (configure.py
  cflags_radcore / cflags_radmath). FreeType/libpng/zlib (0x801A3F00-0x801D03E4) stay asm like the SDK.
- Each `ref.Get()->` through an inline costs an 8-byte frame slot; `ref->` and `&x.m_p` cost none: toggle per call site
  to tune frame size and slot order.
- Inline members defined after their callers become weak functions at the TU end; auto-inline only happens where the
  definition precedes the call. A `__sinit` with a dtor chain needs `// @data 0x... @10`.
- `bool same = fn(...) == 0; return same;` in an inline gives `neg/cntlzw/extrwi.`; a plain `!= 0` test gives `cmpwi`.
- CW appends a derived class's new virtuals after the IRefCount group of the primary vtable, before the dtor; MI thunks
  are @renamed `@4@__dt__...`.
- Windows is case-insensitive: renaming radFoo.cpp -> radfoo.cpp must go via a temp name (deleting the old name deletes the new).

### Round 22 (polish) lessons
- Frame fillers: when the code is identical and only the frame is short, an unused local (`int unused;`, `rmt::Vector unused;`, `char unused[N];`) at the right declaration point reproduces the slot (CW keeps unused locals that are loaded from memory or are arrays). Last resort only; always comment it `// frame filler`. Prefer a plausible real temporary first.
- Frame N*8 too small in radcore code calling through ref<T>: some call sites were `x.Get()->`; choose per call site (an inlined helper carries its choice into every caller). Generate the ->/.Get()-> combinations per call; the fewest-.Get() passing variant usually equals the missing slot count.
- pure3d ref-swap setters (AddRef new / Release old / store) with a missing 8-byte slot: the assign template takes `T* const& src` (tRefAssign in scenegraph.h, p3dAssign). Hand-written body or `T* src` drops the slot.
- "Tests field via r0 then reloads it for Release" = direct call of out-of-line fn_8015A4C0 (tRefCounted::Release), not the inline Release() wrapper.
- dynamic_cast whose target uses __RTTI__7tEntity as the source type: cast the operand to (tEntity*) explicitly.
- Target calls an earlier-defined function/ctor out of line while other inlines stay inlined: wrap that definition in `#pragma auto_inline off` / `#pragma dont_inline on` ... reset. dont_inline on the caller also blocks wanted inlines.
- Packed signed-short deltas in unsigned short: `unsigned a=v0<<16, b=v1<<16; ((int)a>>16) + t*((int)(b-a)>>16)` -> slwi/subf/srawi.
- Inline operator[]/GetSize() in a loop condition or second && operand adds a frame slot; m_data[i]/m_size directly does not (Scrooby rVector).
- Value-returning inline accessors / inlines with a named result local (`T r = ...; return r;`) each cost a frame slot; rmt::Sqr costs none, `float r=f*f; return r;` costs one. Pointer-returning accessors cost 4 bytes each.
- Declare named Vector locals in order of use to reproduce slot order. Hoisting a call argument into a named local can move a stack-buffer addi to the end of argument setup.
- `rmt::Sqr(a)+rmt::Sqr(b)` loads b first; `a*a+b*b` loads a first.
- Load a compared limit into a local before the test to reproduce compare-register reuse. Reusing a variable (`over = -c`) reproduces fneg register reuse; reassigning a float param in place keeps intermediates in f1.
- fabs overwriting its own arg slot: `inline float f(float x){ *(int*)&x &= 0x7FFFFFFF; return x; }`.
- `delete p[i]` with a virtual dtor emits one null test; an explicit `if (p[i])` adds a duplicate beq.
- Several loops sharing one function-scope `int i` explain `addi rX, rI, 0` offset init and index register order.
- `0.0f < x ? x : 0.0f` -> fcmpo; bge. `0.0f >= x ? 0.0f : x` -> cror.
- `v = p->m_velocity; v.y -= k; p->SetVelocity(v.x,v.y,v.z)` keeps all three loads/stores.
- .data offset drift of +0x14/+0x2C per class = a class missing from a stand-in's RTTI base chain; compare auto_*_data.s type_info lists.
- Replacing `extern "C" fn_X(obj, ...)` calls with real member calls fixes reloc names and sometimes codegen.
- Don't run several match.py sweeps on the same source file in parallel.
