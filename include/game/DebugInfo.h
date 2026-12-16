#ifndef GAME_DEBUGINFO_H
#define GAME_DEBUGINFO_H

#include "game/GameLoopInfo.h"

// TODO(header): rmt::Vector (radmath)
// Kept as a stand-in (not radmath/radmath.hpp): DebugInfo.cpp's Graph::Draw / Render functions
// were tuned against a Vector with no user operator= and operator+=(const Vector&); the shared
// header (operator=, by-value operator+=) costs 3% fuzzy there. Only DebugInfo.cpp includes this.
#ifndef RMT_VECTOR_TODO_DECLARED
#define RMT_VECTOR_TODO_DECLARED
namespace rmt {
class Vector {
public:
    Vector() {}
    Vector(float x_, float y_, float z_) : x(x_), y(y_), z(z_) {}
    Vector operator+(const Vector& v) const { return Vector(x + v.x, y + v.y, z + v.z); }
    Vector& operator+=(const Vector& v) {
        x += v.x;
        y += v.y;
        z += v.z;
        return *this;
    }
    float x, y, z;
};
}
#endif

// TODO(header): tColour (pure3d), packed ARGB
#ifndef TCOLOUR_TODO_DECLARED
#define TCOLOUR_TODO_DECLARED
struct tColour {
    tColour() {}
    tColour(unsigned int colour) : c(colour) {}
    int Red() const { return (c >> 16) & 0xFF; }
    int Green() const { return (c >> 8) & 0xFF; }
    int Blue() const { return c & 0xFF; }
    int Alpha() const { return (c >> 24) & 0xFF; }
    unsigned int c;
};
#endif

class tRefCounted;
class tDrawable;
class pddiShader;

// One named page of debug primitives (lines, sprites, text). Allocated by the (dead-stripped)
// DebugInfo page-creation code. size 0xF65BC
class DebugInfoSection {
public:
    struct Line {
        rmt::Vector a;  // 0x0
        rmt::Vector b;  // 0xC
        tColour colour; // 0x18
    };
    struct Sprite {
        tDrawable* drawable;  // 0x0
        rmt::Vector position; // 0x4
    };
    struct Text {
        tColour colour;       // 0x0
        char text[256];       // 0x4
        rmt::Vector position; // 0x104
    };

    ~DebugInfoSection();
    void AddLine(const rmt::Vector& a, const rmt::Vector& b, tColour colour);
    void AddText(const char* text, const rmt::Vector& position, tColour colour);
    void SetName(const char* name);
    const char* GetName() { return m_name; }
    void Reset();
    void Render(); // 0x80051B80

    tRefCounted* m_unk0;       // 0x0
    char m_name[256];          // 0x4
    int m_numScreenLines;      // 0x104
    int m_numSprites;          // 0x108
    int m_numLines;            // 0x10C
    int m_numTexts;            // 0x110
    float m_unk114;            // 0x114
    pddiShader* m_shader;      // 0x118
    Line m_screenLines[30000]; // 0x11C
    Line m_lines[5000];        // 0xCD25C
    Sprite m_sprites[100];     // 0xEF53C
    Text m_texts[100];         // 0xEFB7C
};

// The debug overlay: up to 20 sections, of which the current one is drawn each frame.
// The global instance is lbl_8026AAE8. vtable 0x8020C464. size 0xBC
class DebugInfo : public IRenderable {
public:
    DebugInfo();
    virtual ~DebugInfo();
    virtual void Display();

    void AddLine(const rmt::Vector& a, const rmt::Vector& b, tColour colour); // 0x800523E8
    void AddText(const char* text, const rmt::Vector& position, tColour colour); // 0x800524A8
    void Render();                                                             // 0x80052594

    int m_unk4;                        // 0x4
    int m_unk8;                        // 0x8
    int m_numSections;                 // 0xC
    DebugInfoSection* m_sections[20];  // 0x10
    int m_depth;                       // 0x60
    int m_stack[20];                   // 0x64
    int m_current;                     // 0xB4
    float m_unkB8;                     // 0xB8
};

extern "C" DebugInfo lbl_8026AAE8;

// A scrolling line graph of the last N samples, drawn through the DebugInfo. vtable 0x8020C480.
class Graph : public IRenderable {
public:
    virtual ~Graph();
    virtual void Display();
    void Draw();                                 // 0x80050F90
    rmt::Vector GetPoint(float t, float value);  // 0x80051B18

    float m_x;           // 0x4
    float m_y;           // 0x8
    float m_height;      // 0xC
    float m_width;       // 0x10
    float m_min;         // 0x14
    float m_max;         // 0x18
    bool m_showAverage;  // 0x1C
    int m_numSamples;    // 0x20
    int m_first;         // 0x24
    float* m_samples;    // 0x28
    tColour m_colour;    // 0x2C
    char m_name[32];     // 0x30
};

#endif
