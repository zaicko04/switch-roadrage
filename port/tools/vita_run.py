"""Unattended runs of the port on the Vita (after the Journey Vita port's tools/vita_run.py).

Needs vitacompanion on the Vita (FTP on 1337, commands on 1338) and SMRR00001 installed once from
port/build-vita/roadrage.vpk with VitaShell (vitacompanion's FTP cannot install apps; `stage`
copies the VPK to ux0:data/roadrage/roadrage.vpk for that).

The crash handler (port/src/vita/crash.c, kubridge) ends the process on a fault and leaves
crash.txt, so a crash needs no one to close a dialog. A run ends when the log shows "[exit]",
on a crash, when the log stops growing for --idle seconds (a hang: the app is quit), or after
--time seconds. The app also stops itself after run_seconds (written here as --time), so even a
lost connection leaves nothing running.

The Vita is shared with other ports: every command that touches it takes E:/vita_lock.txt first
(append-only; taken only when its last line starts with RELEASED, never while TAKEN by USER).

    python port/tools/vita_run.py stage   [--no-data] [--no-vpk]     # VPK + the disc's files to the card
    python port/tools/vita_run.py run     [--eboot] [--time 90] [--idle 150] [--name boot]
                                          [--env PORT_INPUT=5:start,9:a ...]
Logs go to port/work/vita_logs/<n>_<name>_log.txt (and _crash.txt, symbolised with addr2line).
"""
import argparse
import datetime
import ftplib
import pathlib
import re
import socket
import subprocess
import sys
import tempfile
import time

TITLE = 'SMRR00001'
GAME = 'ux0:/data/roadrage'
PORT = pathlib.Path(__file__).resolve().parents[1]
ROOT = PORT.parent
BUILD = PORT / 'build-vita'
LOGS = PORT / 'work' / 'vita_logs'
DISC = ROOT / 'orig' / 'GSPP69' / 'files'
LOCK = pathlib.Path('E:/vita_lock.txt')
ADDR2LINE = pathlib.Path('E:/vitasdk/bin/arm-vita-eabi-addr2line.exe')
WHO = 'Road Rage'


# --- The shared-Vita lock ----------------------------------------------------------------------
def now_iso():
    return datetime.datetime.now().astimezone().isoformat(timespec='seconds')


def last_line():
    lines = [l for l in LOCK.read_text(encoding='utf-8', errors='replace').splitlines() if l.strip()]
    return lines[-1] if lines else 'RELEASED'


def take_lock(what, minutes):
    line = last_line()
    if not line.startswith('RELEASED'):
        sys.exit(f'the Vita is in use: {line}')
    mine = f'TAKEN by {WHO} {now_iso()} -- {what} (~{minutes} min)'
    with open(LOCK, 'a', encoding='utf-8') as f:
        f.write(mine + '\n')
    time.sleep(3)
    lines = [l for l in LOCK.read_text(encoding='utf-8', errors='replace').splitlines() if l.strip()]
    i = max((k for k, l in enumerate(lines) if l.startswith('RELEASED')), default=-1)
    first = next((l for l in lines[i + 1:] if l.startswith('TAKEN')), None)
    if first != mine:
        with open(LOCK, 'a', encoding='utf-8') as f:
            f.write(f'WITHDRAWN by {WHO} {now_iso()} -- someone else took it first\n')
        sys.exit(f'lost the lock race to: {first}')


def release_lock():
    with open(LOCK, 'a', encoding='utf-8') as f:
        f.write(f'RELEASED by {WHO} {now_iso()} -- free to take\n')


# --- vitacompanion -----------------------------------------------------------------------------
def cmd(ip, line):
    """A vitacompanion command; its reply, or '' if it gave none."""
    with socket.create_connection((ip, 1338), timeout=10) as s:
        s.sendall(line.encode() + b'\n')
        try:
            return s.recv(200).decode(errors='replace').strip()
        except OSError:
            return ''


def ftp(ip, path, *args, timeout=60):
    return subprocess.run(['curl', '-s', '--max-time', str(timeout), *args, f'ftp://{ip}:1337/{path}'],
                          capture_output=True)


def fetch(ip, path):
    r = ftp(ip, path)
    return r.stdout if r.returncode == 0 else None


def upload(ip, local, remote, timeout=600):
    r = ftp(ip, remote, '-T', str(local), '--ftp-create-dirs', timeout=timeout)
    if r.returncode:
        raise RuntimeError(f'upload of {local} failed ({r.returncode}) {r.stderr.decode(errors="replace")}')


def upload_text(ip, text, remote):
    with tempfile.NamedTemporaryFile('w', delete=False, suffix='.txt', newline='\n') as f:
        f.write(text)
    upload(ip, f.name, remote)
    pathlib.Path(f.name).unlink()


def delete(ip, remote):
    folder, _ = remote.rsplit('/', 1)
    # DELE wants the absolute path (a bare name fails silently)
    ftp(ip, folder + '/', '-Q', f'DELE /{remote.lstrip("/")}')


def ftp_session(ip):
    f = ftplib.FTP()
    f.connect(ip, 1337, timeout=120)
    f.login()
    return f


def ftp_mkdirs(f, remote, made):
    path = ''
    for part in remote.strip('/').split('/'):
        path = f'{path}/{part}'
        if path in made:
            continue
        try:
            f.mkd(path)
        except ftplib.all_errors:
            pass
        made.add(path)


def put_tree(ip, local, remote):
    """Uploads a folder (recursive); files whose size already matches are skipped."""
    local = pathlib.Path(local)
    files = sorted(p for p in local.rglob('*') if p.is_file())
    total = sum(p.stat().st_size for p in files)
    f = ftp_session(ip)
    made, n, skipped, done, t0 = set(), 0, 0, 0, time.time()
    for p in files:
        rel = p.relative_to(local).as_posix()
        dst = '/' + f'{remote}/{rel}'.lstrip('/')
        ftp_mkdirs(f, dst.rsplit('/', 1)[0], made)
        size = p.stat().st_size
        try:
            if f.size(dst) == size:
                skipped += 1
                done += size
                continue
        except ftplib.all_errors:
            pass
        with open(p, 'rb') as fh:
            f.storbinary(f'STOR {dst}', fh, blocksize=1 << 16)
        n += 1
        done += size
        el = time.time() - t0
        print(f'  {done / total * 100:5.1f}%  {done >> 20} / {total >> 20} MB  '
              f'{done / max(el, 1) / 1e6:.1f} MB/s  {rel}', flush=True)
    f.quit()
    print(f'put {local} -> {remote}: {n} uploaded, {skipped} unchanged')


def next_number():
    n = [int(p.name.split('_')[0]) for p in LOGS.glob('[0-9]*_*') if p.name.split('_')[0].isdigit()]
    return max(n, default=0) + 1


def symbolise(crash):
    """Adds ELF addresses and source lines to a crash record (see crash.c)."""
    text = crash.decode(errors='replace')
    m = re.search(r'anchor vita_crash_init=([0-9a-f]{8})', text)
    elf = BUILD / 'roadrage.elf'
    if not m or not elf.exists() or not ADDR2LINE.exists():
        return text
    nm = subprocess.run([str(ADDR2LINE).replace('addr2line', 'nm'), str(elf)], capture_output=True, text=True)
    sym = re.search(r'^([0-9a-f]{8}) T vita_crash_init$', nm.stdout, re.M)
    if not sym:
        return text
    delta = int(m.group(1), 16) - (int(sym.group(1), 16) & ~1)
    words = []
    for key in ('pc', 'lr'):
        r = re.search(rf'\b{key}=([0-9a-f]{{8}})', text)
        if r:
            words.append((key, int(r.group(1), 16)))
    lo = int(sym.group(1), 16)
    # A watchdog record (crash.c) lists several threads, each under a "== thread" line.
    body = text if text.startswith('hang') else text.split('\n', 5)[-1]
    for line in body.splitlines():
        if line.startswith('== thread'):
            words.append((line, None))
            continue
        for w in re.findall(r' ([0-9a-f]{8})', line):
            v = int(w, 16) - delta
            if 0x81000000 <= v < 0x82000000 or lo - 0x800000 <= v < lo + 0x800000:
                words.append(('stack', int(w, 16)))
    out = [text, f'-- symbolised (delta {delta:#x}) --']
    seen = set()
    for key, v in words:
        if v is None:
            out.append(key)
            seen = set()
            continue
        a = (v - delta) & ~1
        if (key, a) in seen:
            continue
        seen.add((key, a))
        r = subprocess.run([str(ADDR2LINE), '-f', '-C', '-i', '-e', str(elf), hex(a)], capture_output=True, text=True)
        lines = r.stdout.strip().splitlines()
        if lines and lines[0] != '??':
            out.append(f'{key:5} {a:08x}  ' + ' <- '.join(
                f'{lines[i]} ({lines[i + 1].rsplit("/", 1)[-1]})' for i in range(0, len(lines) - 1, 2)))
    return '\n'.join(out) + '\n'


# --- Commands ----------------------------------------------------------------------------------
def stage(a):
    if not a.no_vpk:
        vpk = BUILD / 'roadrage.vpk'
        upload(a.ip, vpk, f'{GAME}/roadrage.vpk', timeout=600)
        print(f'{vpk} -> {GAME}/roadrage.vpk (install it once with VitaShell)')
    if not a.no_data:
        put_tree(a.ip, DISC, f'{GAME}/data')


def run(a):
    try:
        print('quit:', cmd(a.ip, f'quit {TITLE}') or '(no reply)')
    except OSError as e:
        raise RuntimeError(f'the Vita does not answer at {a.ip}:1338 ({e})')
    time.sleep(2)
    if a.eboot:
        upload(a.ip, a.eboot, f'ux0:/app/{TITLE}/eboot.bin')
        print('eboot uploaded')
    if a.env:
        upload_text(a.ip, '\n'.join(a.env) + '\n', f'{GAME}/env.txt')
    else:
        delete(a.ip, f'{GAME}/env.txt')
    upload_text(a.ip, str(a.time), f'{GAME}/run_seconds')
    # the last run's records: a run must never be judged by them
    for n in ('log.txt', 'crash.txt', 'stderr.txt'):
        delete(a.ip, f'{GAME}/{n}')
    cmd(a.ip, 'screen on')
    print('launch:', cmd(a.ip, f'launch {TITLE}') or '(no reply)')
    t0 = time.time()
    time.sleep(6)

    log, last_size, last_growth, why, crash = b'', -1, time.time(), None, b''
    while True:
        got = fetch(a.ip, f'{GAME}/log.txt')
        if got is not None:
            log = got
        crash = fetch(a.ip, f'{GAME}/crash.txt') or b''
        t = time.time()
        if len(log) != last_size:
            last_size, last_growth = len(log), t
        print(f'  {t - t0:5.0f}s  log {len(log)} bytes', flush=True)
        if crash.strip():
            why = 'crashed (crash.txt)'
        elif b'[exit]' in log:
            why = 'the app exited'
        elif t - last_growth > a.idle:
            why = f'hang: no log growth for {a.idle} s'
        elif t - t0 > a.time + 30:
            why = f'time limit ({a.time} s)'
        if why:
            break
        time.sleep(a.poll)

    if why.startswith(('hang', 'time')):
        print('quit:', cmd(a.ip, f'quit {TITLE}') or '(no reply)')
        time.sleep(3)
        log = fetch(a.ip, f'{GAME}/log.txt') or log
    stderr = fetch(a.ip, f'{GAME}/stderr.txt') or b''
    # a LiveArea launch by the user runs normally
    delete(a.ip, f'{GAME}/run_seconds')
    delete(a.ip, f'{GAME}/env.txt')
    LOGS.mkdir(parents=True, exist_ok=True)
    base = LOGS / f'{next_number()}_{a.name}'
    pathlib.Path(f'{base}_log.txt').write_bytes(log)
    if stderr.strip():
        pathlib.Path(f'{base}_stderr.txt').write_bytes(stderr)
    if crash.strip():
        pathlib.Path(f'{base}_crash.txt').write_text(symbolise(crash), encoding='utf-8')
    print(f'\n== {why}; saved {base}_log.txt' + (' and _crash.txt' if crash.strip() else ''))
    print('\n'.join(log.decode(errors='replace').splitlines()[-40:]))
    if crash.strip():
        print('-- crash.txt --')
        print(pathlib.Path(f'{base}_crash.txt').read_text(encoding='utf-8'))
    return 1 if crash.strip() or why.startswith('hang') else 0


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('what', choices=['stage', 'run'])
    ap.add_argument('--ip', default='192.168.4.28')
    ap.add_argument('--no-data', action='store_true', help='stage: only the VPK')
    ap.add_argument('--no-vpk', action='store_true', help='stage: only the disc files')
    ap.add_argument('--eboot', nargs='?', const=str(BUILD / 'eboot.bin'),
                    help='run: upload this eboot.bin first (default path when given bare)')
    ap.add_argument('--time', type=int, default=90, help='run: seconds before the run is stopped')
    ap.add_argument('--idle', type=int, default=150, help='run: seconds without log growth that count as a hang (the app'"'"'s own watchdog reports a stalled frame loop after 25 s; the log is quiet during movies)')
    ap.add_argument('--poll', type=int, default=5)
    ap.add_argument('--name', default='run')
    ap.add_argument('--env', action='append', default=[], metavar='NAME=VALUE',
                    help='run: development switch for the app (ux0:data/roadrage/env.txt)')
    a = ap.parse_args()
    minutes = 25 if a.what == 'stage' and not a.no_data else max(3, a.time // 60 + 2)
    take_lock(f'{a.what} {a.name if a.what == "run" else ""}'.strip(), minutes)
    try:
        return stage(a) if a.what == 'stage' else run(a)
    finally:
        release_lock()


if __name__ == '__main__':
    sys.exit(main() or 0)
