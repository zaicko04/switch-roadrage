// The FeEntity TU: .text 0x80108AB0-0x80108C48, .data 0x80246900-0x80246970.
#include "scrooby/FeEntity.h"

extern "C" unsigned int strlen(const char* s);
extern "C" char* strcpy(char* dst, const char* src);

// 0x80108AB0
FeEntity::FeEntity() {
    m_uid = 0;
    m_name = 0;
}

// 0x80108B10
FeEntity::~FeEntity() {
    delete[] m_name;
    m_name = 0;
}

// 0x80108B7C
void FeEntity::SetName(const char* name) {
    m_uid = MakeUID(name);
    delete[] m_name;
    m_name = 0;
    m_name = (char*)fn_8011DE6C(lbl_802A4D4C, strlen(name) + 1);
    strcpy(m_name, name);
}

// 0x80108BF0
tUID FeEntity::MakeUID(const char* name) {
    tUID uid = 0;
    while (*name != 0) {
        uid = uid * 65599;
        uid ^= *name;
        name++;
    }
    return uid;
}
