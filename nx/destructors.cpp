// CW uses a signed deletion flag. Call the complete object destructor first.
// ARM EABI complete destructors return this. All targets use global delete.
#include <new>
#define BRIDGE(name,flagtype,symbol) \
extern "C" void *destroy_##name(void*) asm(symbol); \
extern "C" void name(void *self,flagtype flags){ \
    if(!self)return; \
    destroy_##name(self); \
    if(flags>0) ::operator delete(self); \
}
BRIDGE(fn_80075694,short,"_ZN8UnkFlagsD1Ev")
BRIDGE(fn_8008A864,short,"_ZN8PhizPoseD1Ev")
BRIDGE(fn_800A6DF8,bool,"_ZN11LocatorPoolD1Ev")
BRIDGE(fn_8011F498,short,"_ZN7Console5ClassD1Ev")
BRIDGE(fn_8011F620,short,"_ZN7Console6ObjectD1Ev")
BRIDGE(fn_8011F660,short,"_ZN7Console11ScriptValueD1Ev")
BRIDGE(fn_8011FE84,short,"_ZN7Console14ObjectScripterD1Ev")
BRIDGE(fn_80146FD0,int,"_ZN12tEntityTable11RawIteratorD1Ev")
BRIDGE(fn_801471E8,short,"_ZN12tEntityTable8IteratorD1Ev")
