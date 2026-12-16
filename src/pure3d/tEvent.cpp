// UNIT-NOTE: the tEvent TU: .text 0x8016C950-0x8016CBAC (tEvent, tBaseEvent, tGenericEvent),
// .data 0x80253100-0x802531B8. No .sdata2.
#include "pure3d/tEvent.h"


// 0x8016C950
tUID tEvent::GetUID() {
    return 0;
}

// 0x8016C95C
tUID tEvent::GetSubUID() {
    return 0;
}

// 0x8016C968
int tEvent::GetValue() {
    return 0;
}

// 0x8016C970
void tEvent::SetValue(int value) {}

// 0x8016C974
tEvent::~tEvent() {}

// 0x8016C9D8
tUID tBaseEvent::GetUID() {
    return m_uid;
}

// 0x8016C9E8
void tBaseEvent::SetName(const char* name) {
    m_uid = tName::MakeUID(name);
}

// 0x8016CA20
tUID tBaseEvent::GetSubUID() {
    return m_subUID;
}

// 0x8016CA30
void tBaseEvent::SetSubName(const char* name) {
    m_subUID = tName::MakeUID(name);
}

// 0x8016CA68
int tBaseEvent::GetValue() {
    return m_value;
}

// 0x8016CA70
void tBaseEvent::SetValue(int value) {
    m_value = value;
}

// 0x8016CA78
tBaseEvent::~tBaseEvent() {}

// 0x8016CAEC
tGenericEvent::~tGenericEvent() {
    if (m_owned) {
        delete[] (char*)m_data;
    }
}

// 0x8016CB88
unsigned int tGenericEvent::GetType() {
    return m_type;
}

// 0x8016CB90
void tGenericEvent::SetType(int type) {
    m_type = type;
}

// 0x8016CB98
void* tGenericEvent::GetData() {
    return m_data;
}

// 0x8016CBA0
void tGenericEvent::SetData(void* data, bool owned) {
    m_data = data;
    m_owned = owned;
}
