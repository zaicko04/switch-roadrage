#include "scrooby/FeResourceEntry.h"

// 0x80111208
FeResourceEntry::FeResourceEntry(const char* name, int resource) {
    m_resource = resource;
    m_uid = MakeUID(name);
}

// 0x80111280
FeResourceEntry::~FeResourceEntry() {}
