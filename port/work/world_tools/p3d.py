import struct, sys, collections
def chunks(d, off, end):
    while off + 12 <= end:
        cid, hs, ts = struct.unpack_from('<3I', d, off)
        if ts < 12 or off + ts > end: break
        yield cid, off, hs, ts
        off += ts
def name_at(d, off):
    n = d[off]; return d[off+1:off+1+n].split(b'\0')[0].decode('latin1')
if __name__ == '__main__':
    d = open(sys.argv[1],'rb').read()
    root = list(chunks(d, 0, len(d)))[0]
    c = collections.Counter(); sz = collections.Counter(); ex = {}
    for cid, off, hs, ts in chunks(d, root[1]+root[2], root[1]+root[3]):
        c[cid]+=1; sz[cid]+=ts
        ex.setdefault(cid, name_at(d, off+12) if hs>12 else '')
    for cid in sorted(c, key=lambda k:-sz[k]):
        print(f'{cid:08x} n={c[cid]:5d} bytes={sz[cid]:9d} e.g. {ex[cid]!r}')
