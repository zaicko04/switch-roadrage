#ifndef SCROOBY_FEPROJECTCHUNKHANDLER_H
#define SCROOBY_FEPROJECTCHUNKHANDLER_H

// Scrooby::FeProjectChunkHandler: the Pure3D chunk handler (chunk 0x18000) that builds an
// FeProject (screens, pages, layers, groups and the elements) from a front-end project file.
// TU .text 0x80105C2C-0x8010788C (scrooby/Scrooby_FeProjectChunkHandler.cpp), .rodata from
// 0x801FEE80 (the zero templates of the local name buffers), .data vtable 0x802466F0:
// { dtor, the 3 shared tSimpleChunkHandler slots, LoadObject }. Size 0x20.
// Chunk ids: 0x18001 screen, 0x18002 page, 0x18003 layer, 0x18004 group, 0x18005 movie (ignored),
// 0x18006 sprite, 0x18007 text, 0x18008 Pure3D object, 0x18009 polygon; page resources
// 0x18100 image, 0x18101 Pure3D file, 0x18102 text style, 0x18103 text bible; text strings
// 0x1800B text-bible string, 0x1800C hard-coded string.

#include "scrooby/FeEntity.h"

// TODO(header): pure3d tEntity / tChunkHandler / tSimpleChunkHandler (as in
// game/SimpsonGeometryLoader.h)
#ifndef PURE3D_TCHUNKHANDLER_SGEO_TODO
#define PURE3D_TCHUNKHANDLER_SGEO_TODO
class tEntity : public tRefCounted {
public:
    tEntity();          // 0x80146E40
    virtual ~tEntity(); // 0x80146E88
    unsigned long long m_uid; // 0x8
};

class tChunkFile;
class tEntityStore;

class tChunkHandler : public tEntity {
public:
    tChunkHandler() {}
    virtual ~tChunkHandler() {}
#ifdef PORT
    // The real slots (pure3d/tChunkHandler.h), so GCC's vtables name the real functions. Not
    // pure here: cRenderEngine.cpp news opaque handlers declared on this base.
    virtual int Load(tChunkFile* file, tEntityStore* store);
    virtual bool CheckChunkID(unsigned int id);
#else
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
#endif
};

class tSimpleChunkHandler : public tChunkHandler {
public:
    tSimpleChunkHandler(unsigned int chunkID) { m_chunkID = chunkID; }
    virtual ~tSimpleChunkHandler() {}
#ifdef PORT
    virtual int Load(tChunkFile* file, tEntityStore* store);
    virtual bool CheckChunkID(unsigned int id);
    virtual void ReleaseObject(tEntity* object);
#else
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
#endif
    virtual tEntity* LoadObject(tChunkFile* file, tEntityStore* store) = 0;

    unsigned int m_chunkID; // 0x10
    int m_unk14;            // 0x14
};
#endif
// end TODO(header)

class FeProject;
class FePage;
class FeDrawable;
class FeScreen;
class FeLayer;
class FeGroup;
class FePolygon;
class FePure3dObject;
class FeSprite;
class FeText;

namespace Scrooby {

class FeProjectChunkHandler : public tSimpleChunkHandler {
public:
    FeProjectChunkHandler();          // 0x80105C2C
    virtual ~FeProjectChunkHandler(); // 0x80107810

    FeGroup* LoadGroup(tChunkFile* file);                                // 0x80105C98
    virtual tEntity* LoadObject(tChunkFile* file, tEntityStore* store);  // 0x80105E5C
    FeLayer* LoadLayer(tChunkFile* file);                                // 0x80106188
    FeDrawable* LoadMovie(tChunkFile* file);                             // 0x801063C0 (returns 0)
    FePage* LoadPage(tChunkFile* file);                                  // 0x801063C8
    FePolygon* LoadPolygon(tChunkFile* file);                            // 0x80106A94
    FePure3dObject* LoadPure3dObject(tChunkFile* file);                  // 0x80106CA8
    FeScreen* LoadScreen(tChunkFile* file);                              // 0x80106F5C
    FeSprite* LoadSprite(tChunkFile* file);                              // 0x80107108
    FeText* LoadText(tChunkFile* file);                                  // 0x80107404

    FeProject* m_project; // 0x18 (while loading)
    FePage* m_page;       // 0x1C (while loading a page)
};

} // namespace Scrooby

#endif
