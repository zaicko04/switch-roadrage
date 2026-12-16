"""Symbolises the [prof] lines of a Vita log (port/src/vita/profiler.c) against an ELF.

    python port/tools/profsym.py <log.txt> [port/build-vita-prof/roadrage.elf]
"""
import pathlib
import re
import subprocess
import sys

ADDR2LINE = 'E:/vitasdk/bin/arm-vita-eabi-addr2line.exe'
log = pathlib.Path(sys.argv[1])
elf = sys.argv[2] if len(sys.argv) > 2 else str(pathlib.Path(__file__).resolve().parents[1] / 'build-vita-prof' / 'roadrage.elf')
rows = []
total = None
anchor = None
for line in log.read_text(errors='replace').splitlines():
    m = re.search(r'anchor vita_crash_init (?:0x)?([0-9a-fA-F]+)', line)
    if m:
        anchor = int(m.group(1), 16) & ~1
    m = re.match(r'\[prof\] (self|incl) (?:0x)?([0-9a-fA-F]+) (\d+) (\d+)', line)
    if m:
        rows.append((m.group(1), int(m.group(2), 16) & ~1, int(m.group(3)), int(m.group(4))))
    m = re.match(r'\[prof\] (\d+) samples', line)
    if m:
        total = int(m.group(1))
# The module is relocated at load: move runtime addresses to ELF ones by the crash anchor.
delta = 0
if anchor is not None:
    nm = subprocess.run([ADDR2LINE.replace('addr2line', 'nm'), elf], capture_output=True, text=True).stdout
    for l in nm.splitlines():
        if l.endswith(' vita_crash_init'):
            delta = anchor - (int(l.split()[0], 16) & ~1)
rows = [(k, a - delta, s, i) for k, a, s, i in rows]
addrs = sorted({r[1] for r in rows})
out = subprocess.run([ADDR2LINE, '-f', '-C', '-e', elf] + [hex(a) for a in addrs], capture_output=True, text=True).stdout.splitlines()
names = {a: out[2 * i] for i, a in enumerate(addrs)}
print(f'samples {total}, relocation delta {delta:#x}')
for kind in ('self', 'incl'):
    print(f'--- by {kind}')
    for k, a, s, i in rows:
        if k == kind:
            print(f'{100.0 * s / total:6.2f}% self {100.0 * i / total:6.2f}% incl  {names[a][:140]}')
