#ifndef SCROOBY_FEPARENT_H
#define SCROOBY_FEPARENT_H

// FeParent: owns a table of child FeEntity objects and finds elements in the subtree by name.
// TU src/scrooby/FeParent.cpp: .text 0x8010B50C-0x8010C164. Vtable __vt__8FeParent 0x80247F54: { dtor }.
// Layout as a standalone object: vbptr to FeAllocatesMemory 0x0, vptr 0x4, children 0x8 (size
// 0xC). As a virtual base (FeOwner) it takes 0x10 bytes (CW displacement word at 0xC).

#include "scrooby/tLinearTable.h"

namespace Scrooby {
class Group;
class Layer;
class Polygon;
class Sprite;
class Text;
class Movie;
class Pure3dObject;
}

class FeParent : public virtual FeAllocatesMemory {
public:
    FeParent();          // 0x8010B50C
    virtual ~FeParent(); // 0x8010B580

    void AddChild(FeEntity* child);    // 0x8010B5D8
    void ReplaceChild(FeEntity* old, FeEntity* replacement); // 0x8010B5FC
    void fn_8010B620();                                      // 0x8010B620 (removes all children)
    FeEntity* GetChild(const char* name); // 0x8010B644
    FeEntity* GetChild(tUID uid);         // 0x8010B684
    FeEntity* GetChild(int index);        // 0x8010B6A8
    int GetChildCount();                  // 0x8010B744

    Scrooby::Group* GetGroup(const char* name);               // 0x8010B750
    Scrooby::Group* GetGroup(tUID uid);                       // 0x8010B790
    Scrooby::Layer* GetLayer(const char* name);               // 0x8010B8C4
    Scrooby::Layer* GetLayer(tUID uid);                       // 0x8010B904
    Scrooby::Polygon* GetPolygon(const char* name);           // 0x8010BA2C
    Scrooby::Polygon* GetPolygon(tUID uid);                   // 0x8010BA6C
    Scrooby::Sprite* GetSprite(const char* name);             // 0x8010BB94
    Scrooby::Sprite* GetSprite(tUID uid);                     // 0x8010BBD4
    Scrooby::Text* GetText(const char* name);                 // 0x8010BD08
    Scrooby::Text* GetText(tUID uid);                         // 0x8010BD48
    Scrooby::Movie* GetMovie(const char* name);               // 0x8010BE7C
    Scrooby::Movie* GetMovie(tUID uid);                       // 0x8010BEBC
    Scrooby::Pure3dObject* GetPure3dObject(const char* name); // 0x8010BFF0
    Scrooby::Pure3dObject* GetPure3dObject(tUID uid);         // 0x8010C030

    // vbptr 0x0
    tLinearTable* m_children; // 0x8
};

#endif
