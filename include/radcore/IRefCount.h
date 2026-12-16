#ifndef RADCORE_IREFCOUNT_H
#define RADCORE_IREFCOUNT_H

// radcore IRefCount: the reference-counted interface at the root of the radcore objects.
// vtable { AddRef (0x8), Release (0xC) } at 0x80205F64 (lbl_80205F64 in symbols.txt; units that
// emit it name it with `// @data 0x80205F64 __vt__9IRefCount`).
class IRefCount {
public:
    virtual void AddRef() = 0;  // 0x8
    virtual void Release() = 0; // 0xC
};

#endif
