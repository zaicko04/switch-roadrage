"""Read only known PAL vtable slots, excluding RTTI, destructor and trailing data."""
import struct,re
from pathlib import Path

def slot_addresses(want):
    data=Path('orig/GSPP69/sys/main.dol').read_bytes()
    segments=list(zip(*(struct.unpack_from('>18I',data,k) for k in (0,72,144))))
    tables={n:int(a,16) for n,a in re.findall(r'__vt__(\w+) = .data:0x(\w+);',Path('config/GSPP69/symbols.txt').read_text())}
    slots={'12tWorldObject':(0x14,0x28,0x34),'17tAIMoveableObject':(0x14,0x28,0x64,0x74,0x78),
           '9tDrawable':(0x10,0x14),'9tGeometry':(0x2c,0x30,0x3c)}
    extra={'9tDrawable':{'14GetBoundingBox':0x18,'17GetBoundingSphere':0x1c},
           '13tImageHandler':{'7SetUnk8':0x2c,'7GetUnk8':0x30,'7SetUnkC':0x34,'7GetUnkC':0x38}}
    result={}
    for cls in slots.keys()|extra.keys():
        methods={f'4vf{i:02X}':i for i in slots.get(cls,())}
        methods.update(extra.get(cls,{}))
        for method,i in methods.items():
            for n in want:
                if not n.startswith('_ZN'+cls+method+'E'):continue
                a=tables[cls]+i
                pos=next(o+a-b for o,b,l in segments if b<=a and a+4<=b+l)
                result[n]=struct.unpack_from('>I',data,pos)[0]
    return result
