#ifndef SCROOBY_FETEXTCHILDHARDCODEDSTRING_H
#define SCROOBY_FETEXTCHILDHARDCODEDSTRING_H

// FeTextChildHardCodedString: a FeText string given literally. Code in the FeText TU
// (0x80113C8C-0x80113E00), vtable 0x80249DF4. Size 0x24 + FeAllocatesMemory.

#include "scrooby/FeTextChildString.h"

class FeTextChildHardCodedString : public FeTextChildString {
public:
    FeTextChildHardCodedString(FeString string); // 0x80113C8C
    virtual ~FeTextChildHardCodedString();       // 0x80113D60

    virtual FeString GetString();                // 0x80113DDC

    FeString m_string; // 0x1C
};

#endif
