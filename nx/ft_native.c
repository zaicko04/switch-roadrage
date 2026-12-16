#include "../port/src/sdk/ft_shim.c"
_Static_assert(offsetof(GcFace,glyph)==0x1C && offsetof(GcFace,size)==0x20,"face ABI");
_Static_assert(offsetof(GcGlyphSlot,bitmap_buffer)==0x58,"glyph ABI");
_Static_assert(offsetof(GcSize,ascender)==0x18,"size ABI");
