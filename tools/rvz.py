"""Minimal RVZ (GameCube, zstd) reader: list FST, extract files.
usage: python rvz.py <rvz> list
       python rvz.py <rvz> extract <outdir> [name-regex]
       python rvz.py <rvz> sys <outdir>     (boot.bin, bi2.bin, apploader, main.dol, fst.bin)
Junk (RVZ-packed padding) regions are filled with zeros; real file data is exact.
"""
import os, re, struct, sys
import zstandard

f = open(sys.argv[1], "rb")
h1 = f.read(0x48)
assert h1[:4] == b"RVZ\x01", "not RVZ"
h2size = struct.unpack_from(">I", h1, 0x0C)[0]
iso_size = struct.unpack_from(">Q", h1, 0x24)[0]
h2 = f.read(h2size)
disc_type, ctype, clevel, chunk = struct.unpack_from(">IIiI", h2, 0)
assert disc_type == 1 and ctype == 5, (disc_type, ctype)
disc_header = h2[0x10:0x90]
n_raw, = struct.unpack_from(">I", h2, 0xB4)
raw_off, = struct.unpack_from(">Q", h2, 0xB8)
raw_size, = struct.unpack_from(">I", h2, 0xC0)
n_grp, = struct.unpack_from(">I", h2, 0xC4)
grp_off, = struct.unpack_from(">Q", h2, 0xC8)
grp_size, = struct.unpack_from(">I", h2, 0xD0)

dz = zstandard.ZstdDecompressor()


def zdec(buf, out_size):
    return dz.decompressobj().decompress(buf)[:out_size] if out_size else dz.decompressobj().decompress(buf)


f.seek(raw_off)
raw_tbl = zdec(f.read(raw_size), 0)
raws = [struct.unpack_from(">QQII", raw_tbl, i * 24) for i in range(n_raw)]
f.seek(grp_off)
grp_tbl = zdec(f.read(grp_size), 0)
groups = [struct.unpack_from(">III", grp_tbl, i * 12) for i in range(n_grp)]

_cache = {}


def read_group(gi, length):
    if gi in _cache:
        return _cache[gi]
    goff, gsize, packed = groups[gi]
    compressed = bool(gsize & 0x80000000)
    gsize &= 0x7FFFFFFF
    if gsize == 0:
        data = bytes(length)
    else:
        f.seek(goff << 2)
        data = f.read(gsize)
        if compressed:
            data = zdec(data, 0)
        if packed:
            out, p = bytearray(), 0
            while len(out) < length and p < len(data):
                sz, = struct.unpack_from(">I", data, p)
                p += 4
                if sz & 0x80000000:
                    out += bytes(sz & 0x7FFFFFFF)
                    p += 68  # junk seed
                else:
                    out += data[p:p + sz]
                    p += sz
            data = bytes(out)
    data = data[:length].ljust(length, b"\0")
    _cache.clear()
    _cache[gi] = data
    return data


def read(off, size):
    out = bytearray()
    while size > 0:
        if off < 0x80:
            n = min(size, 0x80 - off)
            out += disc_header[off:off + n]
            off += n; size -= n
            continue
        for d_off, d_size, g_idx, g_n in raws:
            start = d_off - (d_off % 0x8000)
            end = d_off + d_size
            if start <= off < end:
                rel = off - start
                gi = g_idx + rel // chunk
                gstart = rel - rel % chunk
                glen = min(chunk, end - start - gstart)
                g = read_group(gi, glen)
                n = min(size, glen - rel % chunk)
                out += g[rel % chunk: rel % chunk + n]
                off += n; size -= n
                break
        else:
            raise ValueError(f"offset {off:x} not covered")
    return bytes(out)


hdr = read(0, 0x440)
dol_off, fst_off, fst_size = struct.unpack_from(">III", hdr, 0x420)
fst = read(fst_off, fst_size)
n_ent = struct.unpack_from(">I", fst, 8)[0]
strtab = n_ent * 12


def fst_files():
    res, dirs = [], [(n_ent, "")]
    for i in range(1, n_ent):
        while dirs and i >= dirs[-1][0]:
            dirs.pop()
        w0, a, b = struct.unpack_from(">III", fst, i * 12)
        no = strtab + (w0 & 0xFFFFFF)
        name = fst[no:fst.index(b"\0", no)].decode("latin-1")
        path = (dirs[-1][1] if dirs else "") + name
        if w0 >> 24:
            dirs.append((b, path + "/"))
        else:
            res.append((path, a, b))
    return res


cmd = sys.argv[2]
if cmd == "list":
    print("game id", disc_header[:6], "chunk", hex(chunk), "iso size", iso_size)
    for p, o, s in fst_files():
        print(f"{s:>12}  {p}")
elif cmd == "sys":
    od = sys.argv[3]; os.makedirs(od, exist_ok=True)
    # DOL size from header
    dh = read(dol_off, 0x100)
    offs = struct.unpack_from(">18I", dh, 0); sizes = struct.unpack_from(">18I", dh, 0x90)
    dol_size = max(o + s for o, s in zip(offs, sizes))
    for name, o, s in [("boot.bin", 0, 0x440), ("bi2.bin", 0x440, 0x2000),
                       ("main.dol", dol_off, dol_size), ("fst.bin", fst_off, fst_size)]:
        open(os.path.join(od, name), "wb").write(read(o, s)); print("wrote", name, s)
else:
    od = sys.argv[3]
    rx = re.compile(sys.argv[4], re.I) if len(sys.argv) > 4 else None
    for p, o, s in fst_files():
        if rx and not rx.search(p):
            continue
        dst = os.path.join(od, *p.split("/"))
        os.makedirs(os.path.dirname(dst) or od, exist_ok=True)
        with open(dst, "wb") as w:
            pos = 0
            while pos < s:
                n = min(s - pos, 1 << 20)
                w.write(read(o + pos, n)); pos += n
        print("extracted", p, s)
