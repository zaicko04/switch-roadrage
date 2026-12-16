// The FeParent TU: .text 0x8010B50C-0x8010C164.


// @rename 0x8011DEE0 __nw__17FeAllocatesMemoryFUli

#include "scrooby/FeParent.h"
#include "scrooby/FeOwner.h"
#include "scrooby/FeSprite.h"
#include "scrooby/FeMovie.h"
#include "scrooby/FeGroup.h"
#include "scrooby/FeLayer.h"
#include "scrooby/FePolygon.h"
#include "scrooby/FeText.h"
#include "scrooby/FePure3dObject.h"

// 0x8010B50C
FeParent::FeParent() {
    m_children = new (lbl_802A4D4C) tLinearTable;
    m_children->AddRef();
}

// 0x8010B580
FeParent::~FeParent() {
    fn_8015A4C0(m_children);
}

// 0x8010B5D8
void FeParent::AddChild(FeEntity* child) {
    m_children->Add(child);
}

// 0x8010B5FC
void FeParent::ReplaceChild(FeEntity* old, FeEntity* replacement) {
    m_children->Replace(old, replacement);
}

// 0x8010B620
void FeParent::fn_8010B620() {
    m_children->RemoveAll();
}

// 0x8010B644
FeEntity* FeParent::GetChild(const char* name) {
    return m_children->Find(FeEntity::MakeUID(name));
}

// 0x8010B684
FeEntity* FeParent::GetChild(tUID uid) {
    return m_children->Find(uid);
}

// 0x8010B6A8
FeEntity* FeParent::GetChild(int index) {
    int count = GetChildCount();
    if (index >= GetChildCount()) {
        index = GetChildCount() - 1;
    }
    tLinearTableIterator it(m_children);
    FeEntity* child = it.First();
    for (int i = 0; child != 0 && i < index; i++) {
        child = it.Next();
    }
    return child;
}

// 0x8010B744
int FeParent::GetChildCount() {
    return m_children->GetCount(); // the nested inline accessor gives the GetXxx(tUID) frames
}

// Depth-first search of the subtree for an element of the given type and uid.
#define FEPARENT_FIND(Type, FeType, Getter)                                     \
    int count = GetChildCount();                                                \
    for (int i = 0; i < count; i++) {                                           \
        FeEntity* child = GetChild(i);                                          \
        FeType* found = dynamic_cast<FeType*>(child);                           \
        if (found != 0 && uid == child->GetUID()) {                             \
            return found;                                                       \
        }                                                                       \
        FeParent* parent = dynamic_cast<FeParent*>(child);                      \
        if (parent != 0) {                                                      \
            Type* result = parent->Getter(uid);                                 \
            if (result != 0) {                                                  \
                return result;                                                  \
            }                                                                   \
        }                                                                       \
    }                                                                           \
    return 0;

// 0x8010B750
Scrooby::Group* FeParent::GetGroup(const char* name) {
    return GetGroup(FeEntity::MakeUID(name));
}

// 0x8010B790
Scrooby::Group* FeParent::GetGroup(tUID uid) {
    FEPARENT_FIND(Scrooby::Group, FeGroup, GetGroup)
}

// 0x8010B8C4
Scrooby::Layer* FeParent::GetLayer(const char* name) {
    return GetLayer(FeEntity::MakeUID(name));
}

// 0x8010B904
Scrooby::Layer* FeParent::GetLayer(tUID uid) {
    FEPARENT_FIND(Scrooby::Layer, Scrooby::Layer, GetLayer)
}

// 0x8010BA2C
Scrooby::Polygon* FeParent::GetPolygon(const char* name) {
    return GetPolygon(FeEntity::MakeUID(name));
}

// 0x8010BA6C
Scrooby::Polygon* FeParent::GetPolygon(tUID uid) {
    FEPARENT_FIND(Scrooby::Polygon, Scrooby::Polygon, GetPolygon)
}

// 0x8010BB94
Scrooby::Sprite* FeParent::GetSprite(const char* name) {
    return GetSprite(FeEntity::MakeUID(name));
}

// 0x8010BBD4
Scrooby::Sprite* FeParent::GetSprite(tUID uid) {
    FEPARENT_FIND(Scrooby::Sprite, FeSprite, GetSprite)
}

// 0x8010BD08
Scrooby::Text* FeParent::GetText(const char* name) {
    return GetText(FeEntity::MakeUID(name));
}

// 0x8010BD48
Scrooby::Text* FeParent::GetText(tUID uid) {
    FEPARENT_FIND(Scrooby::Text, FeText, GetText)
}

// 0x8010BE7C
Scrooby::Movie* FeParent::GetMovie(const char* name) {
    return GetMovie(FeEntity::MakeUID(name));
}

// 0x8010BEBC
Scrooby::Movie* FeParent::GetMovie(tUID uid) {
    FEPARENT_FIND(Scrooby::Movie, FeMovie, GetMovie)
}

// 0x8010BFF0
Scrooby::Pure3dObject* FeParent::GetPure3dObject(const char* name) {
    return GetPure3dObject(FeEntity::MakeUID(name));
}

// 0x8010C030
Scrooby::Pure3dObject* FeParent::GetPure3dObject(tUID uid) {
    FEPARENT_FIND(Scrooby::Pure3dObject, FePure3dObject, GetPure3dObject)
}

#undef FEPARENT_FIND
