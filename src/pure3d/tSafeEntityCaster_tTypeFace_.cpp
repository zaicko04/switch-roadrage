// UNIT-NOTE: this provisional unit (0x800527D0-0x80052A8C) is not a TU of its own: it is the weak
// tail of the DebugInfo TU (src/game/DebugInfo.cpp, .text 0x80050EFC-0x80052A8C), emitted after
// DebugInfo's __sinit (0x80052794):
//   0x800527D0 gcPrimStream::Next (the pddi prim stream's vertex advance: writes the buffered
//              vertex to the GX FIFO, flushes and re-begins a full batch; recursive)
//   0x80052A48 rmt::Vector::Set
//   0x80052A58 tSafeEntityCaster<tTypeFace>::Cast (its vtable sits in DebugInfo's .data,
//              0x8020C428; the font code that used it was dead-stripped)
// The DrawPassenger TU starts at 0x80052A8C (src/game/DrawTraffic.cpp). The coordinator should
// merge this range into DebugInfo; DebugInfo.cpp then replaces its extern "C" fn_800527D0 with
// the inline below. Until then this file reproduces the three weak functions on its own, with
// a stand-in caller (@stripped: it only exists to make CW emit the weak copies).

// TODO(header): Dolphin GX (write-gather pipe)
union PPCWGPipe {
    unsigned char u8;
    unsigned short u16;
    unsigned int u32;
    float f32;
};
volatile PPCWGPipe GXWGFifo : 0xCC008000;
extern "C" void fn_800E8150(int prim, int fmt, unsigned short count); // GXBegin
// end TODO(header)

// TODO(header): rmt::Vector (radmath) with the out-of-line Set used here
namespace rmt {
class Vector {
public:
    void Set(float x_, float y_, float z_);
    float x, y, z;
};
} // namespace rmt
// end TODO(header)

// TODO(header): gcPrimStream (pddi GameCube prim stream)
class gcPrimStream;
extern "C" void fn_80195C48(gcPrimStream* stream); // flush / restart the batch

class gcPrimStream {
public:
    struct Vert {
        float position[3]; // 0x0
        float normal[3];   // 0xC
        float uv[4][2];    // 0x18
        unsigned int colour; // 0x38
    };

    void Next();

    unsigned char m_pad0[0x4];
    int m_primType;          // 0x4 GX primitive
    unsigned int m_format;   // 0x8 bit 4 normals, bit 5 colours, low nibble UV sets
    int m_remaining;         // 0xC vertices left in the current GXBegin batch
    int m_total;             // 0x10
    int m_current;           // 0x14 vertex being filled (double-buffered)
    Vert m_verts[2];         // 0x18
    bool m_restart;          // 0x90
};
// end TODO(header)

// TODO(header): pure3d entity / caster stand-ins
class tEntity {
public:
    virtual ~tEntity();
};
class tTypeFace : public tEntity {};

class tSafeEntityCasterBase {
public:
    virtual void* Cast(tEntity* entity) = 0;
};

template <class T>
class tSafeEntityCaster : public tSafeEntityCasterBase {
public:
    virtual void* Cast(tEntity* entity) { return dynamic_cast<T*>(entity); }
};
// end TODO(header)

// Stand-in for the DebugInfo code that instantiates the three inlines (see UNIT-NOTE).
// @stripped
void DebugInfo_EmitWeakInlines(gcPrimStream* stream, rmt::Vector* v) {
    stream->Next();
    v->Set(0.0f, 0.0f, 0.0f);
    tSafeEntityCaster<tTypeFace> caster;
    caster.Cast(0);
}

// The inline definitions follow their callers (as in the original headers), so CW calls them
// out of line and emits the weak copies; Next does not inline into itself either.
// CW 1.2.5 inlines the recursive Next() calls one level into the weak copy
// unless inline depth is 0 at the end of the TU (where the weak copy is generated); the
// original was presumably compiled with that behaviour off for this inline. The FIFO writes
// are spelled out (z, y, x loaded first like inline-call arguments) because depth 0 also stops
// the GX helpers from inlining.
#pragma inline_depth(0)
inline void gcPrimStream::Next() {
    m_total++;
    {
        float x, y, z; // loaded z, y, x like GXPosition3f32's arguments
        z = m_verts[m_current].position[2];
        y = m_verts[m_current].position[1];
        x = m_verts[m_current].position[0];
        GXWGFifo.f32 = x;
        GXWGFifo.f32 = y;
        GXWGFifo.f32 = z;
    }
    if (m_format & 0x10) {
        float x, y, z; // loaded z, y, x like GXPosition3f32's arguments
        z = m_verts[m_current].normal[2];
        y = m_verts[m_current].normal[1];
        x = m_verts[m_current].normal[0];
        GXWGFifo.f32 = x;
        GXWGFifo.f32 = y;
        GXWGFifo.f32 = z;
    }
    if (m_format & 0x20) {
        GXWGFifo.u32 = m_verts[m_current].colour;
    }
    int uvCount = m_format & 0xF;
    for (int i = 0; i < uvCount; i++) {
        float s = m_verts[m_current].uv[i][0], t = m_verts[m_current].uv[i][1];
        GXWGFifo.f32 = s;
        GXWGFifo.f32 = t;
    }
    m_current = (m_current + 1) & 1;
    m_remaining--;
    if (m_remaining <= 0 && m_restart) {
        fn_80195C48(this);
        m_remaining = 0x30;
        fn_800E8150(m_primType, 0, m_remaining);
        if (m_primType == 0x98) {
            Next();
            Next();
        }
    }
}

inline void rmt::Vector::Set(float x_, float y_, float z_) {
    x = x_;
    y = y_;
    z = z_;
}

// @rename 0x800527D0 Next__12gcPrimStreamFv
// @rename 0x80052A48 Set__Q23rmt6VectorFfff
// @rename 0x80052A58 Cast__29tSafeEntityCaster<9tTypeFace>FP7tEntity
