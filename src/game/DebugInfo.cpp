// The DebugInfo TU: .text 0x80050EFC-0x800527D0 (__sinit at 0x80052794), .data 0x8020C3B0-0x8020C4A0,
// .sdata 0x802A1960-0x802A19A4, .sdata2 0x802AA0C0-0x802AA0E8, .rodata 0x801FCCE0-0x801FCDE0.
// UNIT-NOTE: one TU, no fragments elsewhere. Holds Graph (a scrolling sample graph) and DebugInfo
// (the debug-primitive overlay). The page-creation and font code ("Empty String", "ADLIBN.TTF",
// "AdLib BT", the tSafeEntityCaster<tTypeFace> vtable) was dead-stripped; only its data is left.
// The weak pddiPrimStream vertex-advance inline at 0x800527D0 is in the next provisional unit,
// pure3d/tSafeEntityCaster_tTypeFace_.cpp.
#include "game/DebugInfo.h"

extern "C" int sprintf(char* s, const char* format, ...);
extern "C" int strcmp(const char* a, const char* b);
extern "C" char* fn_80100DFC(char* dst, const char* src, unsigned long n); // strncat
extern "C" char* fn_80100E74(char* dst, const char* src, unsigned long n); // strncpy

// TODO(header): pure3d / pddi (only what is used here)
class tRefCounted;
extern "C" void fn_8015A4C0(tRefCounted* object); // release

class tDrawable {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void Display(); // 0x0C
};

class pddiShader {
public:
    virtual void vf08();
    virtual void Release(); // 0x0C
};

class pddiPrimStream;
extern "C" void fn_800527D0(pddiPrimStream* stream); // next vertex (weak, in the next unit)

class pddiPrimStream {
public:
    struct Vert {
        rmt::Vector position; // 0x0
        unsigned char m_padC[0x2C];
        unsigned int colour;  // 0x38 (RGBA)
    };
    void Vertex(const rmt::Vector& v, tColour c) {
        m_verts[m_count].position = v;
        m_verts[m_count].colour = (c.Red() << 24) | (c.Green() << 16) | (c.Blue() << 8) | c.Alpha();
        fn_800527D0(this);
    }
    unsigned char m_pad0[0x14];
    int m_count;     // 0x14
    Vert m_verts[1]; // 0x18
};

class pddiRenderContext {
public:
    virtual void vf8();
    virtual void vfC();
    virtual void vf10();
    virtual void vf14();
#ifdef PORT
    virtual void port_dtor_slot_vf14(); // GCC's second destructor slot
#endif
    virtual void vf18();
    virtual void vf1C();
    virtual void vf20();
    virtual void vf24();
    virtual void vf28();
    virtual void vf2C();
    virtual void vf30();
    virtual void vf34();
    virtual void vf38();
    virtual void vf3C();
    virtual void vf40();
    virtual void vf44();
    virtual void vf48();
    virtual void vf4C();
    virtual void vf50();
    virtual void SetZWrite(int mode);  // 0x54
    virtual void vf58();
    virtual void vf5C();
    virtual void vf60();
    virtual void vf64();
    virtual void vf68();
    virtual void vf6C();
    virtual void vf70();
    virtual pddiPrimStream* BeginPrims(pddiShader* shader, int type, int format, int count);  // 0x74
    virtual void EndPrims(pddiPrimStream* stream);  // 0x78
    virtual void vf7C();
    virtual void DrawString(const char* text, int x, int y, tColour colour);  // 0x80
    virtual void vf84();
    virtual void vf88();
    virtual void vf8C();
    virtual void vf90();
    virtual void vf94();
    virtual void vf98();
    virtual void vf9C();
    virtual void vfA0();
    virtual void vfA4();
    virtual void vfA8();
    virtual void vfAC();
    virtual void vfB0();
    virtual void vfB4();
    virtual void vfB8();
    virtual void vfBC();
    virtual void vfC0();
    virtual void vfC4();
    virtual void vfC8();
    virtual void vfCC();
    virtual void vfD0();
    virtual void vfD4();
    virtual void vfD8();
    virtual void vfDC();
    virtual void SetZCompare(int mode);  // 0xE0
    virtual void vfE4();
    virtual void vfE8();
    virtual void vfEC();
    virtual void vfF0();
    virtual void vfF4();
    virtual void vfF8();
    virtual void vfFC();
    virtual void vf100();
    virtual void vf104();
    virtual void vf108();
    virtual void vf10C();
    virtual void vf110();
    virtual void vf114();
    virtual void vf118();
    virtual void vf11C();
    virtual void vf120();
    virtual void vf124();
    virtual void vf128();
    virtual void vf12C();
    virtual void vf130();
    virtual void vf134();
    virtual void vf138();
    virtual void vf13C();
    virtual void vf140();
    virtual void vf144();
    virtual void vf148();
    virtual void vf14C();
    virtual void vf150();
    virtual void vf154();
    virtual void vf158();
    virtual void vf15C();
    virtual void vf160();
    virtual void EnableStats(bool enable);  // 0x164
};

class pddiDisplay {
public:
    virtual void vf08();
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
#ifdef PORT
    virtual void port_dtor_slot_vf14(); // GCC's second destructor slot
#endif
    virtual void vf18();
    virtual void vf1C();
    virtual int GetHeight(); // 0x20
    virtual int GetWidth();  // 0x24
};

class tMatrixStack {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void vf0C();
    virtual void LoadIdentity();                       // 0x10
    virtual void Push();                               // 0x14
    virtual void Pop();                                // 0x18
    virtual void vf1C();
    virtual void vf20();
    virtual void vf24();
    virtual void vf28();
    virtual void vf2C();
    virtual void vf30();
    virtual void Translate(const rmt::Vector& v);      // 0x34
    virtual void Translate(float x, float y, float z); // 0x38
    virtual void Scale(float x, float y, float z);     // 0x3C
};

class tContext {
public:
    pddiRenderContext* GetPddi() { return m_pddi; }
    pddiDisplay* GetDisplay() { return m_display; }
    unsigned char m_pad0[0xEC];
    pddiRenderContext* m_pddi; // 0xEC
    pddiDisplay* m_display;    // 0xF0
};
struct tContextHolder {
    tContext* Get() { return m_context; }
    tContext* m_context;
};
extern "C" tContextHolder* fn_801402F0();
extern "C" tMatrixStack* fn_80143198(tContext* context, int i);
inline tContext* GetContext() { return fn_801402F0()->Get(); }
inline pddiRenderContext* GetPddi() { return GetContext()->GetPddi(); }
inline tMatrixStack* GetStack() { return fn_80143198(GetContext(), 0); }
// end TODO(header)

// Header-level statics seen in many game TUs (each TU has its own copy).
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id;     // 0x0
    int m_unk4;   // 0x4
};
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector2(0.0f, 0.0f, 0.0f);

// Field-wise vector copy (the original copies with lfs/stfs, not the word copy of an implicit
// struct assignment)
inline void CopyVector(rmt::Vector& dst, const rmt::Vector& src) {
    dst.x = src.x;
    dst.y = src.y;
    dst.z = src.z;
}

// The drop shadow: everything is drawn once in black, one pixel down and right, then in colour.


// 0x80050EFC
Graph::~Graph() {
    delete[] m_samples;
}

// 0x80050F70
void Graph::Display() {
    Draw();
}

// 0x80050F90
// NONMATCHING: frame 0x4E0 vs 0x488 (each `temp += shadow` costs two hidden slots the original does not have); code identical otherwise
void Graph::Draw() {
    rmt::Vector shadow(1.0f / (float)GetContext()->GetDisplay()->GetWidth(),
                       1.0f / (float)GetContext()->GetDisplay()->GetHeight(), 0.0f);
    tColour black(0xFF000000);

    rmt::Vector c0 = GetPoint(0.0f, m_min);
    rmt::Vector c1 = GetPoint(1.0f, m_min);
    rmt::Vector c2 = GetPoint(1.0f, m_max);
    rmt::Vector c3 = GetPoint(0.0f, m_max);

    lbl_8026AAE8.AddLine(c0 + shadow, c1 + shadow, black);
    lbl_8026AAE8.AddLine(c1 + shadow, c2 + shadow, black);
    lbl_8026AAE8.AddLine(c2 + shadow, c3 + shadow, black);
    lbl_8026AAE8.AddLine(c3 + shadow, c0 + shadow, black);
    lbl_8026AAE8.AddLine(c0, c1, m_colour);
    lbl_8026AAE8.AddLine(c1, c2, m_colour);
    lbl_8026AAE8.AddLine(c2, c3, m_colour);
    lbl_8026AAE8.AddLine(c3, c0, m_colour);

    int i;
    for (i = 0; i < 5; i++) {
        lbl_8026AAE8.AddLine(
            rmt::Vector(m_x - 0.01f, m_y + m_height * (float)i * 0.25f, 0.0f) += shadow,
            rmt::Vector(m_x + 0.01f, m_y + m_height * (float)i * 0.25f, 0.0f) += shadow, black);
        lbl_8026AAE8.AddLine(rmt::Vector(m_x - 0.01f, m_y + m_height * (float)i * 0.25f, 0.0f),
                             rmt::Vector(m_x + 0.01f, m_y + m_height * (float)i * 0.25f, 0.0f), m_colour);
    }

    float value = 0.0f;
    for (i = 0; i < m_numSamples; i++) {
        float last = value;
        value = m_samples[(m_first + i) % m_numSamples];
        if (i > 0) {
            lbl_8026AAE8.AddLine(
                GetPoint((float)(i - 1) / (float)(m_numSamples - 1), last) += shadow,
                GetPoint((float)i / (float)(m_numSamples - 1), value) += shadow, black);
            lbl_8026AAE8.AddLine(GetPoint((float)(i - 1) / (float)(m_numSamples - 1), last),
                                 GetPoint((float)i / (float)(m_numSamples - 1), value), m_colour);
        }
    }

    float average = 0.0f;
    for (i = 0; i < m_numSamples; i++) {
        average += m_samples[i];
    }
    average /= (float)m_numSamples;

    if (m_showAverage) {
        lbl_8026AAE8.AddLine(GetPoint(0.0f, average) += shadow, GetPoint(1.0f, average) += shadow, black);
        lbl_8026AAE8.AddLine(GetPoint(0.0f, average) += shadow, GetPoint(1.0f, average) += shadow, m_colour);
    }

    char text[256];
    sprintf(text, "%3.1f %s", average, m_name);
    lbl_8026AAE8.AddText(text, rmt::Vector(m_x + 0.15f, m_y, 0.0f) += shadow, black);
    lbl_8026AAE8.AddText(text, rmt::Vector(m_x + 0.15f, m_y, 0.0f), m_colour);
    sprintf(text, "%3.1f", m_max);
    lbl_8026AAE8.AddText(text, rmt::Vector(m_x, m_y, 0.0f) += shadow, black);
    lbl_8026AAE8.AddText(text, rmt::Vector(m_x, m_y, 0.0f), m_colour);
    sprintf(text, "%3.1f", m_min);
    lbl_8026AAE8.AddText(text, rmt::Vector(m_x, m_y + m_height - 0.03f, 0.0f) += shadow, black);
    lbl_8026AAE8.AddText(text, rmt::Vector(m_x, m_y + m_height - 0.03f, 0.0f), m_colour);
}

// 0x80051B18
// NONMATCHING: register allocation: f4/f5 swapped and the (1 - t) * height operands commuted; same instructions
rmt::Vector Graph::GetPoint(float t, float value) {
    if (value > m_max) {
        value = m_max;
    }
    if (value < m_min) {
        value = m_min;
    }
    return rmt::Vector(m_x + t * m_width, m_y + (1.0f - (value - m_min) / (m_max - m_min)) * m_height, 0.0f);
}

template <class T>
inline void ReleaseRef(T*& object) {
    if (object != 0) {
        fn_8015A4C0((tRefCounted*)object);
        object = 0;
    }
}

inline DebugInfoSection::~DebugInfoSection() {
    for (int i = 0; i < 100; i++) {
        ReleaseRef(m_sprites[i].drawable);
    }
    if (m_shader != 0) {
        m_shader->Release();
        m_shader = 0;
    }
    ReleaseRef(m_unk0);
}

inline void DebugInfoSection::AddLine(const rmt::Vector& a, const rmt::Vector& b, tColour colour) {
    if (m_numLines < 5000) {
        CopyVector(m_lines[m_numLines].a, a);
        CopyVector(m_lines[m_numLines].b, b);
        m_lines[m_numLines].colour = colour;
        m_numLines++;
    }
}

inline void DebugInfoSection::AddText(const char* text, const rmt::Vector& position, tColour colour) {
    Text* t = &m_texts[m_numTexts];
    if (m_numTexts < 100 && t->text != 0) {
        if (t->text != 0) {
            fn_80100E74(t->text, text, 256);
        }
        t->colour = colour;
        CopyVector(t->position, position);
        m_numTexts++;
    }
}

inline void DebugInfoSection::SetName(const char* name) {
    fn_80100E74(m_name, name, 256);
}

inline void DebugInfoSection::Reset() {
    char* name = m_name;
    fn_80100E74(name, GetName(), 256);
    m_numTexts = 0;
    m_numLines = 0;
    m_numSprites = 0;
    m_numScreenLines = 0;
    m_numTexts = 0;
    m_unk114 = 0.05f;
}

// 0x80051B80
// NONMATCHING: frame 0x248 vs 0x240 (one hidden inline slot too many); code and registers identical
void DebugInfoSection::Render() {
    GetContext()->GetPddi()->EnableStats(strcmp(m_name, "pddi") == 0);

    pddiPrimStream* stream = GetContext()->GetPddi()->BeginPrims(m_shader, 2, 0x20, 0);
    int i;
    if (stream != 0) {
        for (i = 0; i < m_numScreenLines; i++) {
            Line& line = m_screenLines[i];
            rmt::Vector a = line.a;
            rmt::Vector b = line.b;
            stream->Vertex(a, line.colour);
            stream->Vertex(b, line.colour);
        }
    }
    GetContext()->GetPddi()->EndPrims(stream);

    for (i = 0; i < m_numSprites; i++) {
        GetStack()->Push();
        GetStack()->Translate(m_sprites[i].position);
        m_sprites[i].drawable->Display();
        GetStack()->Pop();
    }

    GetStack()->Push();
    GetContext()->GetPddi()->SetZCompare(0);
    GetStack()->LoadIdentity();
    GetStack()->Scale((float)GetContext()->GetDisplay()->GetWidth(), (float)GetContext()->GetDisplay()->GetHeight(), 1.0f);
    GetContext()->GetPddi()->SetZWrite(2);

    stream = GetContext()->GetPddi()->BeginPrims(m_shader, 2, 0x20, 0);
    if (stream != 0) {
        for (i = 0; i < m_numLines; i++) {
            Line& line = m_lines[i];
            rmt::Vector a(line.a.x, line.a.y, 1.0f);
            rmt::Vector b(line.b.x, line.b.y, 1.0f);
            stream->Vertex(a, line.colour);
            stream->Vertex(b, line.colour);
        }
    }
    GetContext()->GetPddi()->EndPrims(stream);
    GetContext()->GetPddi()->SetZWrite(0);
    GetContext()->GetPddi()->SetZCompare(1);
    GetStack()->Pop();

    GetStack()->Push();
    GetStack()->LoadIdentity();
    int height = GetContext()->GetDisplay()->GetHeight();
    int width = GetContext()->m_display->GetWidth();
    for (i = 0; i < m_numTexts; i++) {
        Text* t = &m_texts[i];
        if (t->text != 0) {
            GetContext()->GetPddi()->DrawString(t->text, (int)(t->position.x * (float)width),
                                                (int)(t->position.y * (float)height), t->colour);
        }
    }
    GetStack()->Pop();
}

// 0x80052228
DebugInfo::DebugInfo()
    : m_unk4(0), m_unk8(0), m_numSections(0), m_depth(0), m_current(0), m_unkB8(0.0f) {
    for (int i = 0; i < 20; i++) {
        m_sections[i] = 0;
    }
}

// 0x800522D8
DebugInfo::~DebugInfo() {
    for (int i = 0; i < 20; i++) {
        if (m_sections[i] != 0) {
            delete m_sections[i];
        }
    }
}

// 0x800523E8
void DebugInfo::AddLine(const rmt::Vector& a, const rmt::Vector& b, tColour colour) {
    if (m_stack[m_depth - 1] == m_current) {
        m_sections[m_stack[m_depth - 1]]->AddLine(a, b, colour);
    }
}

// 0x800524A8
void DebugInfo::AddText(const char* text, const rmt::Vector& position, tColour colour) {
    if (m_stack[m_depth - 1] == m_current) {
        m_sections[m_stack[m_depth - 1]]->AddText(text, position, colour);
    }
}

// 0x80052574
void DebugInfo::Display() {
    Render();
}

// 0x80052594
// NONMATCHING: reset loop counter in r26 (reused from the draw loop) vs r29 in the target, so the i++ / pointer bump order differs; code otherwise identical
void DebugInfo::Render() {
    char text[255] = "DebugInfo:";
    if (m_numSections > 0) {
        DebugInfoSection* section = m_sections[m_current];
        section->Render();
        fn_80100DFC(text, "\"", 255);
        fn_80100DFC(text, section->GetName(), 255);
        fn_80100DFC(text, "\"", 255);
        GetPddi()->DrawString(text, 10, 0, tColour(0xFF00FFFF));
        if (m_unkB8 > 0.0f) {
            tColour normal(0xFF00FFFF);
            tColour selected(0xFFFF0000);
            for (int i = 0; i < m_numSections; i++) {
                GetPddi()->DrawString(m_sections[i]->GetName(), 250, 100 + i * 15, i == m_current ? selected : normal);
            }
        }
    }
    for (int i = 0; i < m_numSections; i++) {
        DebugInfoSection* section = m_sections[i];
        section->Reset();
    }
}

// 0x80052794
// @rename 0x80052794 __sinit_DebugInfo_cpp
