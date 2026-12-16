#ifndef SCROOBY_FETEXTCHILDTEXTBIBLESTRING_H
#define SCROOBY_FETEXTCHILDTEXTBIBLESTRING_H

// FeTextChildTextBibleString: a FeText string looked up by key in a text bible resource
// (FeResourceTextBible) when needed. Code in the FeText TU (0x80113E00-0x80113FC8), vtable
// 0x80249DA0. Size 0x24 + FeAllocatesMemory.

#include "scrooby/FeTextChildString.h"

class FeTextChildTextBibleString : public FeTextChildString {
public:
    FeTextChildTextBibleString(int textBible, const char* key); // 0x80113E00
    virtual ~FeTextChildTextBibleString();                      // 0x80113E9C

    virtual FeString GetString();                               // 0x80113F14
    virtual int GetTextBible();                                 // 0x80113FC0

    int m_textBible; // 0x1C (resource-manager handle)
    char* m_key;     // 0x20 (copy, allocated on the Scrooby heap)
};

#endif
