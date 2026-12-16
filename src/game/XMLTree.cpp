// The XMLTree TU: .text 0x8011EC3C-0x8011F438, .data 0x8024B708-0x8024B738, .sdata 0x802A4D90-0x802A4DB8.
// Its users (FeTextStyle and the other scrooby TUs) call it out of line.
#pragma optimize_for_size on

// @rename 0x8011DEE0 __nw__17FeAllocatesMemoryFUli

#include "scrooby/XMLTree.h"

// TODO(header): MSL C
extern "C" unsigned long strlen(const char* s);
extern "C" int strcmp(const char* a, const char* b);
extern "C" int atoi(const char* s);
// end TODO(header)

extern "C" int lbl_802A4D48; // Scrooby heap for the XML nodes (game/AsyncFileLoader.cpp)

#pragma auto_inline off

// @rename 0x8011EC3C __ct__7XMLTreeFv
XMLTree::XMLTree() {
    m_root = 0;
    m_current = m_root;
    m_child = m_current;
}

// @rename 0x8011EC94 __ct__7XMLTreeFP7XMLNode
XMLTree::XMLTree(XMLNode* node) {
    m_root = 0;
    m_current = node;
    m_child = m_current;
}

// @rename 0x8011ECEC __dt__7XMLTreeFv
XMLTree::~XMLTree() {
    m_current = 0;
    m_child = 0;
    if (m_root) {
        delete m_root;
    }
    m_root = 0;
}

// @rename 0x8011ED80 Parse__7XMLTreeFPciPCc
bool XMLTree::Parse(char* buffer, int size, const char* root) {
    if (m_root) {
        delete m_root;
    }
    XMLParser parser;
    m_root = parser.Parse(buffer, size);
    m_unk10 = "";
    return SetRoot(root);
}

// @rename 0x8011EE20 SetRoot__7XMLTreeFPCc
bool XMLTree::SetRoot(const char* name) {
    m_current = 0;
    if (m_root) {
        rVector<XMLNode*>* children = m_root->GetChildren();
        int count = children->GetSize();
        for (int i = 0; i < count; i++) {
            if ((*children)[i]->GetName().EqualsNoCase(name)) {
                m_current = (*children)[i];
                m_child = m_current;
                return true;
            }
        }
    }
    m_current = 0;
    m_child = m_current;
    return false;
}

// @rename 0x8011EEF4 Find__7XMLTreeFPCc
bool XMLTree::Find(const char* name) {
    if (m_current == 0) {
        m_child = 0;
        return false;
    }
    rVector<XMLNode*>* children = m_current->GetChildren();
    int count = children->GetSize();
    for (int i = 0; i < count; i++) {
        if ((*children)[i]->GetName().EqualsNoCase(name)) {
            m_child = (*children)[i];
            return true;
        }
    }
    m_child = 0;
    return false;
}

// @rename 0x8011EFC0 Select__7XMLTreeFi
bool XMLTree::Select(int index) {
    if (m_current == 0) {
        m_child = 0;
        return false;
    }
    rVector<XMLNode*>* children = m_current->GetChildren();
    if (index < children->GetSize()) {
        m_child = (*children)[index];
        return true;
    }
    m_child = 0;
    return false;
}

// @rename 0x8011F040 GetName__7XMLTreeFR14FeStringBuffer
int XMLTree::GetName(FeStringBuffer& name) {
    name = m_child->GetName();
    return name.Length();
}

// @rename 0x8011F094 GetAttribute__7XMLTreeFPCcR14FeStringBuffer
int XMLTree::GetAttribute(const char* name, FeStringBuffer& value) {
    if (m_child == 0) {
        value = "";
        return 0;
    }
    rVector<XMLAttribute*>* attributes = m_child->GetAttributes();
    if (attributes == 0) {
        value = "";
        return 0;
    }
    int count = attributes->GetSize();
    for (int i = 0; i < count; i++) {
        XMLAttribute* attribute = (*attributes)[i];
        if (attribute->GetName().EqualsNoCase(name)) {
            value = attribute->GetValue();
            return value.Length();
        }
    }
    value = "";
    return 0;
}

// @rename 0x8011F1A0 GetAttribute__7XMLTreeFPCcRi
bool XMLTree::GetAttribute(const char* name, int& value) {
    FeStringBuffer text;
    if (GetAttribute(name, text) == 0) {
        value = 0;
        return false;
    }
    value = atoi(text.c_str());
    return true;
}

// @rename 0x8011F22C GetAttribute__7XMLTreeFPCcRb
bool XMLTree::GetAttribute(const char* name, bool& value) {
    FeStringBuffer text;
    if (GetAttribute(name, text) == 0) {
        return false;
    }
    text.ToUpper();
    if (strcmp(text.c_str(), "TRUE") == 0) {
        value = true;
    } else {
        value = false;
    }
    return true;
}

// @rename 0x8011F2D4 GetChildren__7XMLTreeFPCc
XMLTree* XMLTree::GetChildren(const char* name) {
    if (m_current == 0) {
        return 0;
    }
    rVector<XMLNode*>* children = m_current->GetChildren();
    int count = children->GetSize();
    for (int i = 0; i < count; i++) {
        if ((*children)[i]->GetName().EqualsNoCase(name)) {
            return new (lbl_802A4D48) XMLTree((*children)[i]);
        }
    }
    return 0;
}

// @rename 0x8011F3AC GetChild__7XMLTreeFi
XMLTree* XMLTree::GetChild(int index) {
    if (m_current == 0) {
        return 0;
    }
    rVector<XMLNode*>* children = m_current->GetChildren();
    if (index < children->GetSize()) {
        return new (lbl_802A4D48) XMLTree((*children)[index]);
    }
    return 0;
}

#pragma auto_inline reset
