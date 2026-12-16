#ifndef GAME_SKIDMARK_H
#define GAME_SKIDMARK_H

// Implemented in the TireSFX TU (src/game/TireSFX.cpp).

// TODO(header): IRenderable (vtable 0x80205A94; weak dtor 0x800174E4 lives in GameLoopInfo)
#ifndef GAME_IRENDERABLE_DECLARED
#define GAME_IRENDERABLE_DECLARED
class IRenderable {
public:
    virtual ~IRenderable() {}
    virtual void Display() = 0;
};
#endif
// end TODO(header)

// TODO(header): rmt::Vector (radmath)
#include "radmath/radmath.hpp"
// end TODO(header)

// TODO(header): tColour / pddiVector2 (Pure3D / pddi)
#ifndef P3D_TCOLOUR_TODO
#define P3D_TCOLOUR_TODO
class tColour {
public:
    int Alpha() const { return c >> 24; }
    int Red() const { return (c >> 16) & 0xFF; }
    int Green() const { return (c >> 8) & 0xFF; }
    int Blue() const { return c & 0xFF; }
    void SetAlpha(int a) { c = (c & 0x00FFFFFF) | ((unsigned int)(a & 0xFF) << 24); }
    void Set(unsigned int v) { c = v; }
    unsigned int c;
};
struct pddiVector2 {
    float u, v;
};
#endif
class tShader;
// end TODO(header)

// Tyre skid marks: one ring buffer of quads per wheel track, drawn as triangles with the
// "jeff_*_skid" shaders (three per player: pavement, grass, dirt).
// vtable 0x8020DA68, size 0x44
class SkidMark : public IRenderable {
public:
    // One quad edge of a skid track. size 0x24
    struct Point {
        rmt::Vector m_left;  // 0x0
        rmt::Vector m_right; // 0xC
        tColour m_colour;    // 0x18 (alpha fades out over time)
        int m_surface;       // 0x1C shader index
        int m_segment;       // 0x20 continuous segments share an id
    };

    // size 0x3A4
    struct Track {
        Point m_points[25];   // 0x0
        int m_head;           // 0x384
        int m_tail;           // 0x388
        rmt::Vector m_lastPos; // 0x38C
        bool m_active;        // 0x398
        int m_segment;        // 0x39C
        int m_lastSegment;    // 0x3A0
    };

    SkidMark();
    virtual ~SkidMark();
    void Load();
    void Unload();
    void Update(int elapsed);
    void AddPoint(int track, int index, const rmt::Vector& last, const rmt::Vector& pos, float width,
                  float speed, int surface);
    void Stop(int track);
    void Add(const rmt::Vector& pos, unsigned int track, int surface, float width, float speed);
    virtual void Display();

    int Next(int i) { return (i + 1 + m_maxPoints) % m_maxPoints; }
    int Prev(int i) { return (i - 1 + m_maxPoints) % m_maxPoints; }

    Track* m_tracks;      // 0x4
    bool m_unk8;          // 0x8
    bool m_unk9;          // 0x9
    bool m_unkA;          // 0xA
    bool m_unkB;          // 0xB
    int m_time;           // 0xC
    int m_numTracks;      // 0x10
    int m_numShaders;     // 0x14
    int m_unk18;          // 0x18
    int m_maxPoints;      // 0x1C
    tShader** m_shaders;  // 0x20
    pddiVector2 m_uv[4];  // 0x24
};

#endif
