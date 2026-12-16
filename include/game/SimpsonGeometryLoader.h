#ifndef GAME_SIMPSONGEOMETRYLOADER_H
#define GAME_SIMPSONGEOMETRYLOADER_H

// TODO(header): pure3d tRefCounted (ctor 0x8015A45C, dtor 0x8015A474, Release 0x8015A4C0)
#ifndef PURE3D_TREFCOUNTED_TODO
#define PURE3D_TREFCOUNTED_TODO
class tRefCounted {
public:
    tRefCounted();
    virtual ~tRefCounted();
    void AddRef() { m_refCount++; }
    int m_refCount; // 0x4
};
extern "C" void fn_8015A4C0(tRefCounted* obj); // tRefCounted::Release
#endif
// end TODO(header)

// TODO(header): pure3d tEntity / tChunkHandler / tSimpleChunkHandler / chunk file
#ifndef PURE3D_TCHUNKHANDLER_SGEO_TODO
#define PURE3D_TCHUNKHANDLER_SGEO_TODO
class tEntity : public tRefCounted {
public:
    tEntity();          // 0x80146E40
    virtual ~tEntity(); // 0x80146E88
    unsigned long long m_uid; // 0x8
};
extern "C" void fn_80146EEC(tEntity* entity, const char* name); // tEntity::SetName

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

class SimpsonGeometry;

// Loader for the game's geometry chunks (0x10000): a tGeometry whose name ends in "_shadow"
// gets a shadow (CPrimGroupShadow) per primitive group. vtable 0x8020D560, size 0x20
class SimpsonGeometryLoader : public tSimpleChunkHandler {
public:
    SimpsonGeometryLoader();
    virtual ~SimpsonGeometryLoader();
    virtual tEntity* LoadObject(tChunkFile* file, tEntityStore* store);
    virtual SimpsonGeometry* CreateGeometry(int numPrimGroups, bool shadow);

    bool m_unk18;  // 0x18
    int m_unk1C;   // 0x1C
};

#endif
