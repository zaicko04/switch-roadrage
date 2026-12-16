#ifndef SCROOBY_FERESOURCEENTRY_H
#define SCROOBY_FERESOURCEENTRY_H

// FeResourceEntry: an FeEntity naming one resource-manager handle (images, text bibles, text
// styles, movie clips, Pure3D files); stored in FeResourceUser's tables.
// TU .text 0x80111208-0x801112DC, .data 0x80249238-0x802492B0 (vtable 0x802492A4: { dtor }).
// Layout: FeEntity 0x0-0x1C, resource handle 0x1C; virtual base FeAllocatesMemory at 0x20.

#include "scrooby/FeEntity.h"

class FeResourceEntry : public FeEntity {
public:
    FeResourceEntry(const char* name, int resource); // 0x80111208
    virtual ~FeResourceEntry();                      // 0x80111280

    int GetResource() const { return m_resource; }

    int m_resource; // 0x1C
};

#endif
