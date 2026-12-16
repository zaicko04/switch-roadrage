#ifndef PURE3D_SCENEGRAPHLOADER_H
#define PURE3D_SCENEGRAPHLOADER_H

// pure3d scenegraph chunk loaders (namespace Scenegraph), round 19. Same TU as the scenegraph
// node classes (see pure3d/scenegraph.h): .text 0x801922A0-0x801933C0 of it.
//   Loader16 (old 16-bit chunk IDs): chunk 0x9100, vtable 0x8025812C, ctor 0x801922A0,
//            LoadObject 0x80192300, dtor 0x8019333C (weak)
//   Loader:   chunk 0x120100, vtable 0x802580D4, ctor 0x80192324, LoadObject 0x80192384,
//            dtor 0x801932B8 (weak)
// Both are 0x20 bytes (cRenderEngine/CNisManager allocate them with new(0x20)) and forward
// LoadObject to the reader object at 0x18, which reads both ID sets:
//   scenegraph 0x9100/0x120100 > root 0x9101/0x120101 > node chunks
//   0x9102/0x120102 Branch, 0x9103/0x120103 Transform, 0x9104 Drawable (opaque),
//   0x120107 Drawable (with a translucent flag), 0x9105/0x120108 Camera,
//   0x9106/0x120109 LightGroup, 0x9107/0x120105 Attachment, 0x9109/0x120104 Visibility.
#include "pure3d/tChunkHandler.h"

class tChunkFile;
class tEntityStore;

namespace Scenegraph {

class Node;
class Scenegraph;

// The scenegraph chunk reader both loaders own (it keeps no state). Real name unknown.
// size 0x8 (makes the loaders 0x20 bytes)
class LoaderImpl {
public:
    Scenegraph* LoadScenegraph(tChunkFile* file, tEntityStore* store); // 0x801923A8
    Node* LoadNode(tChunkFile* file, tEntityStore* store);              // 0x80192614 (recursive)

    unsigned int m_unk0[2]; // 0x0 (never referenced)
};

// vtable 0x8025812C. size 0x20
class Loader16 : public tSimpleChunkHandler {
public:
    Loader16();                                                         // 0x801922A0
    virtual ~Loader16() {}                                              // 0x8019333C (weak)
    virtual tEntity* LoadObject(tChunkFile* file, tEntityStore* store); // 0x80192300

    LoaderImpl m_impl; // 0x18
};

// vtable 0x802580D4. size 0x20
class Loader : public tSimpleChunkHandler {
public:
    Loader();                                                           // 0x80192324
    virtual ~Loader() {}                                                // 0x801932B8 (weak)
    virtual tEntity* LoadObject(tChunkFile* file, tEntityStore* store); // 0x80192384

    LoaderImpl m_impl; // 0x18
};

} // namespace Scenegraph

#endif
