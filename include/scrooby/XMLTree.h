#ifndef SCROOBY_XMLTREE_H
#define SCROOBY_XMLTREE_H

// XMLParser and XMLTree, see scrooby/XMLNode.h (same TU, src/game/XMLNode.cpp).
// XMLTree replaces the TODO(header) stand-ins XmlNode / XmlDocument of scrooby/FeProjectLoader.cpp.

#include "scrooby/XMLNode.h"

// Builds an XMLNode tree from a text buffer. vtable 0x8024B68C { dtor }, 0x54 bytes.
class XMLParser {
public:
    XMLParser();            // 0x8011E4A8
    virtual ~XMLParser();   // 0x8011E55C

    XMLNode* Parse(char* buffer, int size);         // 0x8011E5C4 (returns a "Root" node)
    XMLNode* ParseNode(char** cursor);              // 0x8011E6A0
    FeStringBuffer GetTag(char** cursor);           // 0x8011E80C (text between '<' and '>')
    XMLNode* CreateNode(FeStringBuffer& tag);       // 0x8011E920

    FeStringBuffer m_unk4; // 0x4
    XMLNode m_unk14;       // 0x14
};

// A cursor over an XML tree: an element (m_current) and one of its children (m_child).
// Find/Select pick the child, GetAttribute reads it. vtable 0x8024B728 { dtor }, 0x24 bytes,
// allocated on the Scrooby heap lbl_802A4D48.
class XMLTree : public FeAllocatesMemory {
public:
    XMLTree();                  // 0x8011EC3C
    XMLTree(XMLNode* node);     // 0x8011EC94 (does not own the node)
    virtual ~XMLTree();         // 0x8011ECEC

    bool Parse(char* buffer, int size, const char* root);           // 0x8011ED80
    bool SetRoot(const char* name);                                 // 0x8011EE20
    bool Find(const char* name);                                    // 0x8011EEF4
    bool Select(int index);                                         // 0x8011EFC0
    int GetName(FeStringBuffer& name);                              // 0x8011F040 (length)
    int GetAttribute(const char* name, FeStringBuffer& value);      // 0x8011F094 (length; 0: missing)
    bool GetAttribute(const char* name, int& value);                // 0x8011F1A0
    bool GetAttribute(const char* name, bool& value);               // 0x8011F22C ("TRUE")
    XMLTree* GetChildren(const char* name);                         // 0x8011F2D4 (new tree)
    XMLTree* GetChild(int index);                                   // 0x8011F3AC (new tree)

    XMLNode* m_root;        // 0x4 (owned; 0 for a sub-tree)
    XMLNode* m_current;     // 0x8
    XMLNode* m_child;       // 0xC
    FeStringBuffer m_unk10; // 0x10
    int m_unk20;            // 0x20
};

#endif
