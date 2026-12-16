// UNIT-NOTE: tBillboardQuad + tBillboardQuadLoader TU: .text 0x8014057C-0x80140F64, .data 0x8024DB60-.
// GC/1.2.5. It calls p3d::context (tPlatform::Get, 0x801402F0) out of line.
#include "pure3d/tPlatform.h"
#include "radmath/matrix.hpp"
#include "pddi/pddiRenderContext.h"
// ---------------------------------------------------------------------------------------------
// TU 4: tBillboardQuad (.text 0x8014057C-0x80140F64)

// TODO(header): pure3d entities, shaders, chunk loading, matrix stack, pddi primitive stream
class tEntity : public tRefCounted {
public:
    tEntity();
    virtual ~tEntity();
    unsigned long long m_uid; // 0x8
};
extern "C" void fn_80146EEC(tEntity* entity, const char* name); // tEntity::SetName
extern "C" unsigned long long fn_80146F38(const char* name);    // tName::MakeUID

class tDrawable : public tEntity {
public:
    tDrawable() {}
    virtual ~tDrawable() {}
    virtual void Display() = 0;
};

class tShader : public tEntity {
public:
    pddiShader* m_shader; // 0x10
};

// gcPrimStream with the writers taking a pddiColour (pddi/pddiPrimStream.h's take a tColour; this
// TU has no tColour). TODO(header): switch once pure3d has a shared tColour (= pddiColour).
class gcPrimStream {
public:
    struct Vert {
        float position[3];   // 0x0
        float normal[3];     // 0xC
        float uv[4][2];      // 0x18
        unsigned int colour; // 0x38, stored RGBA
    };

    void Next();
    static unsigned int ToRGBA(const pddiColour& col) {
        unsigned int c = (col.Red() << 24) | (col.Green() << 16) | (col.Blue() << 8) | col.Alpha();
        return c;
    }
    void Colour(pddiColour col) {
        m_verts[m_current].colour = ToRGBA(col);
    }
    void UV(float u, float v) {
        m_verts[m_current].uv[0][0] = u;
        m_verts[m_current].uv[0][1] = v;
    }
    void Coord(float x, float y, float z) {
        m_verts[m_current].position[0] = x;
        m_verts[m_current].position[1] = y;
        m_verts[m_current].position[2] = z;
    }

    unsigned char m_pad0[0x14];
    int m_current;   // 0x14
    Vert m_verts[4]; // 0x18
};

class tMatrixStack {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void vf0C();
    virtual void LoadIdentity(); // 0x10
    virtual void Push();         // 0x14
    virtual void Pop();          // 0x18
};
extern "C" tMatrixStack* fn_80143198(tContext* context, int i); // tContext::GetMatrixStack
extern "C" const rmt::Matrix* fn_80143374(tContext* context);   // tContext::GetWorldMatrix
class tCamera {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void vf1C();
    virtual void vf20();
    virtual const rmt::Matrix& GetWorldToCamera(); // 0x24
};
class tView {
public:
    unsigned char m_pad0[0x18];
    tCamera* m_camera; // 0x18
};
extern "C" tView* fn_8014315C(tContext* context); // tContext::GetView

// p3d::context: tPlatform::Get (0x801402F0) is called out of line from this TU
inline tContext* p3dContext() { return tPlatform::Get()->m_context; }

class tSafeEntityCasterBase {
public:
    tSafeEntityCasterBase() {}
    virtual void* Cast(tEntity* entity) = 0;
};
template <class T>
class tSafeEntityCaster : public tSafeEntityCasterBase {
public:
    virtual void* Cast(tEntity* entity) { return dynamic_cast<T*>(entity); }
};

class tEntityStore {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual tEntity* Find(tSafeEntityCasterBase* caster, unsigned long long uid); // 0xC
    template <class T>
    T* Find(const char* name) {
        return FindUID<T>(fn_80146F38(name));
    }
    template <class T>
    T* FindUID(unsigned long long uid) {
        tSafeEntityCaster<T> caster;
        return (T*)Find(&caster, uid);
    }
};

class tFileStream {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void vf1C();
    virtual unsigned char GetUChar();                              // 0x20
    virtual void vf24();
    virtual long GetLong();                                        // 0x28
    virtual void vf2C();
    virtual void GetData(void* buf, unsigned int count, int size); // 0x30
};

class tChunkFile {
public:
    unsigned char GetUChar() { return m_stream->GetUChar(); }
    long GetLong() { return m_stream->GetLong(); }
    float GetFloat() {
        long value = GetLong();
        return *(float*)&value;
    }
    void GetData(void* buf, unsigned int count, int size) { m_stream->GetData(buf, count, size); }
    char* GetPString(char* buf) {
        unsigned char len = GetUChar();
        GetData(buf, len, 1);
        buf[len] = 0;
        return buf;
    }

    unsigned char m_pad0[0x204];
    tFileStream* m_stream; // 0x204
};

class tChunkHandler : public tEntity {
public:
    tChunkHandler() {}
    virtual ~tChunkHandler() {}
    virtual int Load(tChunkFile* file, tEntityStore* store) = 0;
    virtual bool CheckChunkID(unsigned int id) = 0;
};

class tSimpleChunkHandler : public tChunkHandler {
public:
    tSimpleChunkHandler(unsigned int chunkID) { m_chunkID = chunkID; }
    virtual ~tSimpleChunkHandler() {}
    virtual int Load(tChunkFile* file, tEntityStore* store);
    virtual bool CheckChunkID(unsigned int id);
    virtual unsigned int GetChunkID();
    virtual tEntity* LoadObject(tChunkFile* file, tEntityStore* store) = 0;

    unsigned int m_chunkID; // 0x10
    int m_unk14;            // 0x14
};
// end TODO(header)

// A camera-facing textured quad. vtable __vt__14tBillboardQuad, size 0x28
class tBillboardQuad : public tDrawable {
public:
    tBillboardQuad() : m_shader(0), m_colour(0xFFFFFFFF) {
        m_halfWidth = 1.0f;
        m_halfHeight = 1.0f;
        m_zBuffer = false;
        m_zWrite = false;
        m_fog = true;
    }
    virtual ~tBillboardQuad(); // 0x8014057C
    virtual void Display();    // 0x8014060C
    void SetShader(tShader* shader) {
        if (shader != 0) {
            shader->AddRef();
        }
        if (m_shader != 0) {
            fn_8015A4C0(m_shader);
        }
        m_shader = shader;
    }

    tShader* m_shader;   // 0x10
    pddiColour m_colour; // 0x14
    float m_halfWidth;   // 0x18
    float m_halfHeight;  // 0x1C
    bool m_zBuffer;      // 0x20 z-buffer test while drawing
    bool m_zWrite;       // 0x21 z write while drawing
    bool m_fog;          // 0x22 fog while drawing (ANDed with the current state)
};

// Loads chunk 0x17000. vtable __vt__20tBillboardQuadLoader
class tBillboardQuadLoader : public tSimpleChunkHandler {
public:
    tBillboardQuadLoader();                                             // 0x80140BC8
    virtual tEntity* LoadObject(tChunkFile* file, tEntityStore* store); // 0x80140C28
    virtual ~tBillboardQuadLoader();                                    // 0x80140EE0
};

// 0x8014057C
tBillboardQuad::~tBillboardQuad() {
    if (m_shader != 0) {
        fn_8015A4C0(m_shader);
        m_shader = 0;
    }
}

// 0x8014060C
// NONMATCHING: stack layout only (the target frame is 0x88 bytes larger: more inline-local slots
// below the vertex colour copies); instructions and registers identical under GC/1.2.5
void tBillboardQuad::Display() {
    float halfWidth = m_halfWidth;
    float halfHeight = m_halfHeight;
    rmt::Vector pos = fn_80143374(p3dContext())->Row(3);
    rmt::Matrix view = fn_8014315C(p3dContext())->m_camera->GetWorldToCamera();
    rmt::Vector v;
    v.x = view.m[0][0] * pos.x + view.m[1][0] * pos.y + view.m[2][0] * pos.z + view.m[3][0];
    v.y = view.m[0][1] * pos.x + view.m[1][1] * pos.y + view.m[2][1] * pos.z + view.m[3][1];
    v.z = view.m[0][2] * pos.x + view.m[1][2] * pos.y + view.m[2][2] * pos.z + view.m[3][2];
    float vx = v.x;
    float vy = v.y;
    float vz = v.z;

    bool fog = p3dContext()->m_renderContext->IsFogEnabled();
    p3dContext()->m_renderContext->EnableFog(m_fog & fog);
    bool zWrite = p3dContext()->m_renderContext->GetZWrite();
    p3dContext()->m_renderContext->SetZWrite(m_zWrite);
    bool zBuffer = p3dContext()->m_renderContext->IsZBufferEnabled();
    p3dContext()->m_renderContext->EnableZBuffer(m_zBuffer);

    fn_80143198(p3dContext(), 0)->Push();
    fn_80143198(p3dContext(), 0)->LoadIdentity();

    pddiShader* shader = m_shader->m_shader;
    gcPrimStream* stream = p3dContext()->m_renderContext->BeginPrims(shader, 1, 0x21, 4);
    stream->Colour(m_colour);
    stream->UV(0.0f, 1.0f);
    stream->Coord(vx - halfWidth, vy + halfHeight, vz);
    stream->Next();
    stream->Colour(m_colour);
    stream->UV(1.0f, 1.0f);
    stream->Coord(vx + halfWidth, vy + halfHeight, vz);
    stream->Next();
    stream->Colour(m_colour);
    stream->UV(0.0f, 0.0f);
    stream->Coord(vx - halfWidth, vy - halfHeight, vz);
    stream->Next();
    stream->Colour(m_colour);
    stream->UV(1.0f, 0.0f);
    stream->Coord(vx + halfWidth, vy - halfHeight, vz);
    stream->Next();
    p3dContext()->m_renderContext->EndPrims(stream);

    fn_80143198(p3dContext(), 0)->Pop();
    p3dContext()->m_renderContext->EnableZBuffer(zBuffer);
    p3dContext()->m_renderContext->SetZWrite(zWrite);
    p3dContext()->m_renderContext->EnableFog(fog);
}

// 0x80140BC8
tBillboardQuadLoader::tBillboardQuadLoader() : tSimpleChunkHandler(0x17000) {}

// 0x80140C28
// NONMATCHING: stack layout only (target frame 0x18 bytes larger; the entity casters sit above
// the GetFloat temporaries); instructions and registers identical under GC/1.2.5
tEntity* tBillboardQuadLoader::LoadObject(tChunkFile* file, tEntityStore* store) {
    char name[256];
    file->GetPString(name);
    file->GetLong(); // version
    tBillboardQuad* quad = new tBillboardQuad;
    fn_80146EEC(quad, name);
    file->GetPString(name);
    tShader* shader = store->Find<tShader>(name);
    if (shader == 0) {
        shader = store->Find<tShader>("p3d_default");
    }
    quad->SetShader(shader);
    quad->m_colour = pddiColour(file->GetLong());
    quad->m_halfWidth = 0.5f * file->GetFloat();
    quad->m_halfHeight = 0.5f * file->GetFloat();
    quad->m_zBuffer = file->GetLong() != 0;
    quad->m_zWrite = file->GetLong() != 0;
    quad->m_fog = file->GetLong() != 0;
    return quad;
}

// 0x80140EE0
tBillboardQuadLoader::~tBillboardQuadLoader() {}
