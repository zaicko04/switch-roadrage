#ifndef SCROOBY_PAGE_H
#define SCROOBY_PAGE_H

// Scrooby::Page: public interface of a front-end page (a set of layers). Implemented by FePage.
// Layout as a standalone object: vbptr to Drawable @0x0, vptr @0x4; as a virtual base it takes 0xC
// bytes. Vtable group 0x80247A48 (emitted in the FePage TU): 16 slots, then the Drawable part.

#include "scrooby/Drawable.h"
#include "scrooby/FeEntity.h" // tUID

namespace Scrooby {

class Group;
class Layer;
class Polygon;
class Sprite;
class Text;
class Movie;
class Pure3dObject;

class Page : public virtual Drawable {
public:
    virtual Sprite* GetSprite(tUID uid) = 0;                       // +0x08
    virtual Sprite* GetSprite(const char* name) = 0;               // +0x0C
    virtual Text* GetText(tUID uid) = 0;                           // +0x10
    virtual Text* GetText(const char* name) = 0;                   // +0x14
    virtual Group* GetGroup(tUID uid) = 0;                         // +0x18
    virtual Group* GetGroup(const char* name) = 0;                 // +0x1C
    virtual Polygon* GetPolygon(tUID uid) = 0;                     // +0x20
    virtual Polygon* GetPolygon(const char* name) = 0;             // +0x24
    virtual Movie* GetMovie(tUID uid) = 0;                         // +0x28
    virtual Movie* GetMovie(const char* name) = 0;                 // +0x2C
    virtual int GetNumberOfLayers() = 0;                           // +0x30
    virtual Pure3dObject* GetPure3dObject(tUID uid) = 0;           // +0x34
    virtual Pure3dObject* GetPure3dObject(const char* name) = 0;   // +0x38
    virtual Layer* GetLayer(tUID uid) = 0;                         // +0x3C
    virtual Layer* GetLayer(const char* name) = 0;                 // +0x40
    virtual Layer* GetLayerByIndex(int index) = 0;                 // +0x44
};

} // namespace Scrooby

#endif
