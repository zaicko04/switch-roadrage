"""Rebuild mixed PAL records with native ARM relocations, keeping game bytes local."""
from pathlib import Path
import re,struct
def generate(dol,segs,out):
    def read(a,n):
        pos=next(o+a-base for o,base,length in segs if base<=a and a+n<=base+length)
        return dol[pos:pos+n]
    def word(a):return int.from_bytes(read(a,4),'big')
    def emit(b):
        for i in range(0,len(b),32):
            asm.append('.byte '+','.join(map(str,b[i:i+32])))
    def start(a,n):
        name=f'lbl_{a:08X}'
        asm.extend(['.balign 4','.global '+name,'.type '+name+',%object',f'.size {name},{n}',name+':'])
        restored[a]=n
    asm=['.data']
    restored={}
    strings={}
    def ref(ptr):
        if not ptr:
            asm.append('.word 0')
        elif 0x8023a800<=ptr<0x80241760:
            asm.append(f'.word lbl_8023A800+{ptr-0x8023a800}')
        elif 0x802a0000<=ptr<0x802b0000:
            strings[ptr]=f'.Lstr{ptr:x}'
            asm.append('.word '+strings[ptr])
        else:raise ValueError(hex(ptr))
    # TextBibleRodata, flags then 5 x 149 menu and 5 x 28 destination pointers.
    a=0x801fd420
    start(a,3576)
    for i in range(8):asm.append(f'.word {word(a+4*i)}')
    for i in range(885):ref(word(a+32+4*i))
    emit(read(a+3572,4))
    a=0x8023a800
    start(a,0x6f60)
    fields=re.findall(r'const char\* m_names\w+\[(\d+)\]; // 0x(\w+)',Path('src/game/TextBible.cpp').read_text())
    if len(fields)!=25:raise ValueError('TextBibleData layout changed')
    cursor=0
    for n,off in fields:
        off=int(off,16)
        if off<cursor or off%4:raise ValueError('table offset')
        emit(read(a+cursor,off-cursor))
        for i in range(int(n)):ref(word(a+off+4*i))
        cursor=off+4*int(n)
    if cursor!=0x6f60:raise ValueError(cursor)
    for addr,label in strings.items():
        asm.append(label+':')
        raw=read(addr,256)
        emit(raw[:raw.index(0)+1])
    # GCNErrorScreen uses four pointers to packed, byte-oriented resources.
    sizes={0x80217f20:0x3ff8,0x8021bf18:0x4060,0x8021ff78:0x3859,0x80223f88:0x2390}
    for addr,n in sizes.items():
        start(addr,n)
        emit(read(addr,n))
    for addr in range(0x802a3c28,0x802a3c38,4):
        target=word(addr)
        if target not in sizes:raise ValueError(hex(target))
        start(addr,4)
        asm.append(f'.word lbl_{target:08X}')
    # SDK GXRenderModeObj. Preserve all byte fields and padding.
    a=0x80244818
    start(a,60)
    mode=bytearray(read(a,60))
    for off,n in [(0,4),(20,4)]+[(j,2) for j in range(4,18,2)]:
        mode[off:off+n]=mode[off:off+n][::-1]
    emit(mode)
    (out/'local/layouts.S').write_text('\n'.join(asm)+'\n')
    return restored
