// The Scrooby XML parser TU: .text 0x8011DF58-0x8011EC3C, .data 0x8024B680-0x8024B710 (RTTI
// names and the vtables of XMLParser, XMLNode and the two rVectors), .sdata 0x802A4D50-0x802A4D90
// ("", "Root" and RTTI). XMLTree (0x8011EC3C-0x8011F438) is a TU of its own (game/XMLTree.cpp;
// it re-pools "" at 0x802A4D90).
// Built optimised for size like the scrooby/ TUs.
#pragma optimize_for_size on

// @rename 0x8011DEE0 __nw__17FeAllocatesMemoryFUli

#include "scrooby/XMLTree.h"

// TODO(header): MSL C
extern "C" unsigned long strlen(const char* s);
extern "C" int strcmp(const char* a, const char* b);
extern "C" int atoi(const char* s);
// end TODO(header)

extern "C" int lbl_802A4D48; // Scrooby heap for the XML nodes (game/AsyncFileLoader.cpp)

// Weak functions:
// @rename 0x8011DF9C GetSize__24rVector<P12XMLAttribute>Fv
// @rename 0x8011DFA4 Insert__24rVector<P12XMLAttribute>FRCP12XMLAttributei
// @rename 0x8011E094 __vc__24rVector<P12XMLAttribute>Fi
// @rename 0x8011E0A4 GetSize__18rVector<P7XMLNode>Fv
// @rename 0x8011E0AC Insert__18rVector<P7XMLNode>FRCP7XMLNodei
// @rename 0x8011E19C __vc__18rVector<P7XMLNode>Fi
// NONMATCHING: 96% (in game/AsyncFileLoader.cpp): `li r5,10` is scheduled after the vtable addi in the inlined rVector constructors; no member order or init style tried reproduces it.
// @rename 0x8011E1AC __ct__7XMLNodeFv
// @rename 0x8011E240 __dt__18rVector<P7XMLNode>Fv
// @rename 0x8011E2A8 __dt__24rVector<P12XMLAttribute>Fv
// @rename 0x8011E8E0 __ct__12XMLAttributeFv

// The XMLTree TU (game/XMLTree.cpp) calls these out of line.
#pragma auto_inline off

// @rename 0x8011DF58 GetName__12XMLAttributeFv
FeStringBuffer XMLAttribute::GetName() {
    return m_name;
}

// @rename 0x8011DF78 GetValue__12XMLAttributeFv
FeStringBuffer XMLAttribute::GetValue() {
    return m_value;
}

template <class T>
int rVector<T>::GetSize() {
    return m_size;
}

template <class T>
T rVector<T>::operator[](int index) {
    return m_data[index];
}

#ifdef PORT
// The XMLTree TU calls these out of line; an optimising GCC inlines the copies the stand-in below
// instantiates and emits none, so instantiate them explicitly.
template int rVector<XMLAttribute*>::GetSize();
template XMLAttribute* rVector<XMLAttribute*>::operator[](int);
template int rVector<XMLNode*>::GetSize();
template XMLNode* rVector<XMLNode*>::operator[](int);
#endif

// The XMLTree TU (game/XMLTree.cpp) calls these out of line; their copies are instantiated here
// by a function the linker dead-stripped (stand-in below; the original is unknown).
// @stripped
void XMLNode_UseVectors(rVector<XMLAttribute*>& attributes, rVector<XMLNode*>& children) {
    attributes[attributes.GetSize()];
    children[children.GetSize()];
}

// ~XMLNode reads the vectors through inline accessors.
template <class T>
inline int InlineSize(rVector<T>& v) {
    return v.m_size;
}
template <class T>
inline T& InlineAt(rVector<T>& v, int i) {
    return v.m_data[i];
}

#pragma auto_inline reset

// NONMATCHING: 95%: the target tests `this` twice (addic.) for each inlined rVector member destructor and has a 0x40 frame (0x38 here).
// @rename 0x8011E310 __dt__7XMLNodeFv
XMLNode::~XMLNode() {
    int i;
    int count = InlineSize(m_attributes);
    for (i = 0; i < count; i++) {
        XMLAttribute* attribute = InlineAt(m_attributes, i);
        if (attribute) {
            delete attribute;
        }
    }
    count = InlineSize(m_children);
    for (i = 0; i < count; i++) {
        if (InlineAt(m_children, i)) {
            delete InlineAt(m_children, i);
        }
    }
}

#pragma auto_inline off

// @rename 0x8011E474 GetName__7XMLNodeFv
FeStringBuffer XMLNode::GetName() {
    return m_name;
}

// @rename 0x8011E498 GetAttributes__7XMLNodeFv
rVector<XMLAttribute*>* XMLNode::GetAttributes() {
    return &m_attributes;
}

// @rename 0x8011E4A0 GetChildren__7XMLNodeFv
rVector<XMLNode*>* XMLNode::GetChildren() {
    return &m_children;
}

// NONMATCHING: 97%: the same rVector constructor scheduling as XMLNode::XMLNode.
// @rename 0x8011E4A8 __ct__9XMLParserFv
XMLParser::XMLParser() {}

// @rename 0x8011E55C __dt__9XMLParserFv
XMLParser::~XMLParser() {}

// @rename 0x8011E5C4 Parse__9XMLParserFPci
XMLNode* XMLParser::Parse(char* buffer, int size) {
    m_unk4 = "";
    XMLNode* root = new (lbl_802A4D48) XMLNode;
    root->m_name = "Root";
    root->m_type = XMLNode::TYPE_ELEMENT;
    XMLNode* node = ParseNode(&buffer);
    while (node) {
        if (node->m_type == XMLNode::TYPE_ELEMENT || node->m_type == XMLNode::TYPE_EMPTY) {
            XMLNode* child = node;
            root->m_children.Insert(child, root->m_children.m_size);
        } else {
            delete node;
        }
        node = ParseNode(&buffer);
    }
    return root;
}

#pragma auto_inline reset

// Adds a parsed element as the last child / attribute (inlined: the pointer argument is the
// lowest stack slot).
inline void AddChild(XMLNode* node, XMLNode* child) {
    node->m_children.Insert(child, node->m_children.m_size);
}
inline void AddAttribute(XMLNode* node, XMLAttribute* attribute) {
    node->m_attributes.Insert(attribute, node->m_attributes.m_size);
}

// @rename 0x8011E6A0 ParseNode__9XMLParserFPPc
XMLNode* XMLParser::ParseNode(char** cursor) {
    FeStringBuffer tag = GetTag(cursor);
    if (strlen(tag.c_str()) != 0) {
        XMLNode* node = CreateNode(tag);
        if (node) {
            if (node->m_type == XMLNode::TYPE_ELEMENT) {
                XMLNode* child = ParseNode(cursor);
                while (child) {
                    if (child->m_type == XMLNode::TYPE_ELEMENT || child->m_type == XMLNode::TYPE_EMPTY) {
                        AddChild(node, child);
                    } else {
                        delete child;
                    }
                    child = ParseNode(cursor);
                }
                return node;
            }
            if (node->m_type == XMLNode::TYPE_EMPTY) {
                return node;
            }
            if (node->m_type == XMLNode::TYPE_UNKNOWN) {
                return node;
            }
            if (node->m_type == XMLNode::TYPE_DECLARATION) {
                return node;
            }
        }
    }
    return 0;
}

// @rename 0x8011E80C GetTag__9XMLParserFPPc
FeStringBuffer XMLParser::GetTag(char** cursor) {
    FeStringBuffer tag;
    tag.Reserve(0x80);
    char c = **cursor;
    while (c != '<' && c != 0) {
        (*cursor)++;
        c = **cursor;
    }
    (*cursor)++;
    c = **cursor;
    while (c != '>' && c != 0) {
        tag += c;
        (*cursor)++;
        c = **cursor;
    }
    return tag;
}

// @rename 0x8011E920 CreateNode__9XMLParserFR14FeStringBuffer
XMLNode* XMLParser::CreateNode(FeStringBuffer& tag) {
    XMLNode* node = new (lbl_802A4D48) XMLNode;
    node->m_type = XMLNode::TYPE_ELEMENT;
    node->m_name = tag.Token(' ');
    if (node->m_name.Contains('/')) {
        // a closing tag
        delete node;
        return 0;
    }
    if (node->m_name.Contains('?') || node->m_name.Contains('!')) {
        node->m_type = XMLNode::TYPE_DECLARATION;
        return node;
    }
    bool more = true;
    while (more) {
        FeStringBuffer text = tag.Token(' ');
        if (text != "") {
            XMLAttribute* attribute = new (lbl_802A4D48) XMLAttribute;
            attribute->m_name = text.Token('=');
            if (text.Contains('"')) {
                text.Token('"');
                if (!text.Contains('"')) {
                    // the value contains spaces: take the rest of it from the tag
                    text += ' ';
                    text += tag.Token('"');
                    text += '"';
                    if (tag.Contains(' ')) {
                        tag.Token(' ');
                    } else if (tag.Contains('/')) {
                        text += tag.Token('/');
                        text += '/';
                    }
                }
                attribute->m_value = text.Token('"');
            } else {
                attribute->m_value = text.Token('"');
            }
            AddAttribute(node, attribute);
            if (text.Contains('/')) {
                node->m_type = XMLNode::TYPE_EMPTY;
            }
        } else {
            more = false;
        }
    }
    return node;
}
