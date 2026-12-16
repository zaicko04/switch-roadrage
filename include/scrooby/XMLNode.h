#ifndef SCROOBY_XMLNODE_H
#define SCROOBY_XMLNODE_H

// Scrooby's XML reader: XMLAttribute (name="value"), XMLNode (an element with attributes and
// children), XMLParser (builds the node tree from a text buffer) and XMLTree (scrooby/XMLTree.h,
// the cursor the loaders use).
// TU .text 0x8011DF58-0x8011F438 (provisional units game/AsyncFileLoader.cpp tail,
// rVector_XMLNode___, rVector_XMLAttribute___, XMLNode, Console_tFunction head; code in
// src/game/XMLNode.cpp), .data 0x8024B680-0x8024B738, .sdata 0x802A4D50-0x802A4DB8.

#include "scrooby/FeAllocatesMemory.h"
#include "scrooby/FeStringBuffer.h"
// The XML TU's rVector shape (see scrooby/rVector.h).
#define SCROOBY_RVECTOR_XML_FORM
#include "scrooby/rVector.h"

// 0x20 bytes, allocated on the Scrooby heap lbl_802A4D48.
class XMLAttribute : public FeAllocatesMemory {
public:
    XMLAttribute() {} // 0x8011E8E0 (weak)

    FeStringBuffer GetName();  // 0x8011DF58
    FeStringBuffer GetValue(); // 0x8011DF78

    FeStringBuffer m_name;  // 0x0
    FeStringBuffer m_value; // 0x10
};

// vtable 0x8024B6B8 { dtor }, 0x40 bytes, allocated on the Scrooby heap lbl_802A4D48.
class XMLNode : public FeAllocatesMemory {
public:
    enum Type {
        TYPE_ELEMENT,     // <name ...> (children follow)
        TYPE_UNKNOWN,     // never created
        TYPE_EMPTY,       // <name ... />
        TYPE_DECLARATION  // <? ... ?> or <! ... >
    };

    XMLNode() {                                       // 0x8011E1AC (weak)
        m_type = TYPE_ELEMENT;
        m_name = "";
    }
    virtual ~XMLNode();                               // 0x8011E310

    FeStringBuffer GetName();                // 0x8011E474
    rVector<XMLAttribute*>* GetAttributes(); // 0x8011E498
    rVector<XMLNode*>* GetChildren();        // 0x8011E4A0

    int m_type;                          // 0x4 (Type)
    FeStringBuffer m_name;               // 0x8
    rVector<XMLAttribute*> m_attributes; // 0x18
    rVector<XMLNode*> m_children;        // 0x2C
};

#endif
