#ifndef PDDI_PDDIPRIMSTREAM_H
#define PDDI_PDDIPRIMSTREAM_H

// Immediate-mode vertex streams handed out by pddiRenderContext::BeginPrims.
//   pddiPrimStream: the abstract pddi interface (virtual writers).
//   gcPrimStream:   the GameCube implementation. pure3d calls its writers inline: they fill the
//                   current vertex of a two-entry buffer, Next() (weak 0x800527D0, in the DebugInfo
//                   TU) sends it to the GX FIFO.
// Colours are stored RGBA (pddi/pure3d colours are ARGB). The inline writers only touch tColour's
// packed word `c`, but tColour must be a complete type before this header is included
// (pure3d has no shared tColour header yet).
#include "pddi/pddiTypes.h"
#include "radmath/vector.hpp"

class gcContext;

class pddiPrimStream {
public:
    virtual void Coord(float x, float y, float z);                                         // 0x08
    virtual void Normal(float x, float y, float z);                                        // 0x0C
    virtual void Colour(tColour c);                                                        // 0x10
    virtual void UV(float u, float v, int channel);                                        // 0x14
    virtual void vf18();
    virtual void vf1C();
    void End() {}
    virtual void vf20();
    virtual void Vertex(const rmt::Vector& v, tColour c);                                  // 0x24
    virtual void Vertex(const rmt::Vector& v, const rmt::Vector& n);                       // 0x28
    virtual void Vertex(const rmt::Vector& v, const pddiVector2& uv);                      // 0x2C
    virtual void Vertex(const rmt::Vector& v, tColour c, const pddiVector2& uv);           // 0x30
    virtual void Vertex(const rmt::Vector& v, const rmt::Vector& n, const pddiVector2& uv); // 0x34
};

class gcPrimStream {
public:
    struct Vert {
        rmt::Vector position; // 0x0
        rmt::Vector normal;   // 0xC
        pddiVector2 uv[4];    // 0x18
        unsigned int colour;  // 0x38 stored RGBA
    };

    void Next(); // 0x800527D0
    void End() { Next(); }
    // Out of line in the gcContext TU (src/game/gcContext.cpp); called by gcContext's
    // BeginPrims / EndPrims. count 0 = open-ended (batches of 0x30, restarted by Next).
    void Begin(gcContext* context, int primType, unsigned int format, int count); // 0x80195AB4
    void Flush(); // 0x80195C48 pads the current batch with the last vertex

    void Coord(float x, float y, float z) {
        m_verts[m_current].position.x = x;
        m_verts[m_current].position.y = y;
        m_verts[m_current].position.z = z;
    }
    void Coord(const rmt::Vector& v) {
        m_verts[m_current].position.x = v.x;
        m_verts[m_current].position.y = v.y;
        m_verts[m_current].position.z = v.z;
    }
    void Normal(float x, float y, float z) {
        m_verts[m_current].normal.x = x;
        m_verts[m_current].normal.y = y;
        m_verts[m_current].normal.z = z;
    }
    void Colour(tColour c) {
        unsigned int rgba = (c.Red() << 24) | (c.Green() << 16) | (c.Blue() << 8) | c.Alpha();
        m_verts[m_current].colour = rgba;
    }
    void UV(float u, float v, int channel = 0) {
        m_verts[m_current].uv[channel].u = u;
        m_verts[m_current].uv[channel].v = v;
    }
    void Vertex(const rmt::Vector& p, tColour c) {
        m_verts[m_current].position = p;
        m_verts[m_current].colour = (c.Red() << 24) | (c.Green() << 16) | (c.Blue() << 8) | c.Alpha();
        Next();
    }
    void Vertex(const rmt::Vector& p, const rmt::Vector& n) {
        m_verts[m_current].position = p;
        m_verts[m_current].normal = n;
        Next();
    }
    void Vertex(const rmt::Vector& p, const pddiVector2& uv) {
        m_verts[m_current].position = p;
        m_verts[m_current].uv[0] = uv;
        Next();
    }
    void Vertex(const rmt::Vector& p, tColour c, const pddiVector2& uv) {
        m_verts[m_current].position = p;
        m_verts[m_current].colour = (c.Red() << 24) | (c.Green() << 16) | (c.Blue() << 8) | c.Alpha();
        m_verts[m_current].uv[0] = uv;
        Next();
    }
    void Vertex(const rmt::Vector& p, const rmt::Vector& n, const pddiVector2& uv) {
        m_verts[m_current].position = p;
        m_verts[m_current].normal = n;
        m_verts[m_current].uv[0] = uv;
        Next();
    }

    gcContext* m_context;      // 0x0
    int m_primType;            // 0x4 GX primitive
    unsigned int m_format;     // 0x8 bit 4 normals, bit 5 colours, low nibble = UV sets
    int m_remaining;           // 0xC vertices left in the current GXBegin batch
    int m_total;               // 0x10
    int m_current;             // 0x14 vertex being filled
    Vert m_verts[2];           // 0x18
    bool m_restart;            // 0x90
};

#endif
