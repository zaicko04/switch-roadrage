"""Minimal XDVDFS (Xbox ISO) lister/extractor.
usage: python xiso.py <iso> list
       python xiso.py <iso> extract <outdir> [name-regex]
"""
import os, re, struct, sys

SECTOR = 2048
MAGIC = b"MICROSOFT*XBOX*MEDIA"


def find_base(f):
    for base in (0, 0x18300000, 0x30600000, 0x0FD90000):
        f.seek(base + 32 * SECTOR)
        if f.read(20) == MAGIC:
            return base
    raise SystemExit("XDVDFS header not found")


def walk(f, base, sector, size, prefix=""):
    f.seek(base + sector * SECTOR)
    data = f.read(size)
    stack, seen, out = [0], set(), []
    while stack:
        off = stack.pop()
        if off in seen or off + 14 > len(data):
            continue
        seen.add(off)
        left, right, start, length, attr, nlen = struct.unpack_from("<HHIIBB", data, off)
        if left == 0xFFFF:
            continue
        name = data[off + 14: off + 14 + nlen].decode("latin-1")
        if left:
            stack.append(left * 4)
        if right:
            stack.append(right * 4)
        path = prefix + name
        if attr & 0x10:
            if length:
                out += walk(f, base, start, length, path + "/")
        else:
            out.append((path, start, length))
    return out


def main():
    iso, cmd = sys.argv[1], sys.argv[2]
    with open(iso, "rb") as f:
        base = find_base(f)
        f.seek(base + 32 * SECTOR + 20)
        root, rsize = struct.unpack("<II", f.read(8))
        files = sorted(walk(f, base, root, rsize))
        if cmd == "list":
            for p, s, l in files:
                print(f"{l:>12}  {p}")
            print(len(files), "files")
            return
        outdir = sys.argv[3]
        rx = re.compile(sys.argv[4], re.I) if len(sys.argv) > 4 else None
        for p, s, l in files:
            if rx and not rx.search(p):
                continue
            dst = os.path.join(outdir, *p.split("/"))
            os.makedirs(os.path.dirname(dst), exist_ok=True)
            f.seek(base + s * SECTOR)
            with open(dst, "wb") as o:
                rem = l
                while rem:
                    chunk = f.read(min(rem, 1 << 22))
                    o.write(chunk)
                    rem -= len(chunk)
            print("extracted", p)


main()
