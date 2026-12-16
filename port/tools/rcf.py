"""Reads the game's RCF archives ("RADCORE CEMENT LIBRARY", radcore/radcementlibrary.cpp).

Layout (GameCube, big-endian): 0x30 entry count, 0x34 names offset, 0x38 names size; the
entries from 0x40 are (hash, offset, size), sorted by hash. The names block is two u32s
(count, ?), then per name: a u32 length (little-endian, with the NUL), the name, 4 bytes.
A name's hash: h = c' + h*31 over its characters, c' = c + 32 when c < 'a' (HashFileName).

    python port/tools/rcf.py list <file.rcf> [filter]
    python port/tools/rcf.py get <file.rcf> <name> <out>
"""
import struct
import sys


def name_hash(name):
    h = 0
    for ch in name.encode('latin1'):
        c = ch - 256 if ch >= 128 else ch  # (signed char)
        if c < ord('a'):
            c += 32
        h = (c + (h << 5) - h) & 0xFFFFFFFF
    return h


def read(path):
    """{name: (offset, size)} plus the raw bytes."""
    d = open(path, 'rb').read()
    if not d.startswith(b'RADCORE CEMENT LIBRARY'):
        raise ValueError(f'{path}: not an RCF')
    count, names_off, names_size = struct.unpack_from('>3I', d, 0x30)
    entries = {}
    for i in range(count):
        h, off, size = struct.unpack_from('>3I', d, 0x40 + 12 * i)
        entries[h] = (off, size)
    files = {}
    p = names_off + 8
    end = names_off + names_size
    while p < end:
        (n,) = struct.unpack_from('<I', d, p)
        if n == 0 or n > 512:
            break
        name = d[p + 4:p + 4 + n].split(b'\0', 1)[0].decode('latin1')
        p += 4 + n + 4
        e = entries.get(name_hash(name))
        if e:
            files[name] = e
    return files, d


def main():
    what, path = sys.argv[1], sys.argv[2]
    files, d = read(path)
    if what == 'list':
        flt = sys.argv[3].lower() if len(sys.argv) > 3 else ''
        for name, (off, size) in sorted(files.items()):
            if flt in name.lower():
                print(f'{off:08x} {size:8d} {name}')
        print(f'{len(files)} named entries')
    elif what == 'get':
        name = sys.argv[3]
        off, size = next(v for k, v in files.items() if k.lower() == name.lower())
        open(sys.argv[4], 'wb').write(d[off:off + size])


if __name__ == '__main__':
    main()
