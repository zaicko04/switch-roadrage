// The CGuiSprite TU: .text 0x800496CC-0x80049A48.
// UNIT-NOTE: game/unk_80049A0C.cpp (0x80049A0C-0x80049A48) is this TU's __sinit (the header-level
// statics below); it #includes this file.
#include "game/CGuiSprite.h"

// TODO(header): pure3d context / matrix stack / pddi render context (only what is used here)
class tSprite {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void Display(); // 0xC
    int m_refCount;         // 0x4
    void AddRef() { m_refCount++; }
};
extern "C" void fn_8015A4C0(tSprite* obj); // tRefCounted::Release

class pddiRenderContext {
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
    virtual void vf54(int mode);                                           // 0x54
    virtual void vf58();
    virtual void vf5C();
    virtual void vf60();
    virtual void SetProjection(float n, float f, float fov, float aspect); // 0x64
    virtual void vf68();
    virtual void vf6C();
    virtual void vf70();
    virtual void vf74();
    virtual void vf78();
    virtual void vf7C();
    virtual void vf80();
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
    virtual void vfE0(int mode); // 0xE0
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
    virtual void vf164();
    virtual void vf168();
    virtual void PushState(int state); // 0x16C
    virtual void PopState(int state);  // 0x170
};

#include "radmath/radmath.hpp"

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
};

struct tContextData {
    unsigned char m_pad0[0xEC];
    pddiRenderContext* m_renderContext; // 0xEC
};

struct tContext {
    tContextData* m_data; // 0x0
};

extern "C" tContext* fn_801402F0();                             // p3d context accessor
extern "C" tMatrixStack* fn_80143198(tContextData* ctx, int i); // matrix stack accessor
inline pddiRenderContext* P3dPddi() { return fn_801402F0()->m_data->m_renderContext; }
inline tMatrixStack* P3dStack() { return fn_80143198(fn_801402F0()->m_data, 0); }
// end TODO(header)

// TODO(header): unknown 8-byte type whose constructor sets its first word to -1
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id;   // 0x0
    int m_unk4; // 0x4
};
// end TODO(header)

// Header-level statics seen in many game TUs (each TU has its own copy).
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector2(0.0f, 0.0f, 0.0f);

// @data 0x802A8F3C s_x__10CGuiSprite
// @data 0x802A8F40 s_y__10CGuiSprite
// @data 0x802A8F44 s_aspect__10CGuiSprite
float CGuiSprite::s_x;
float CGuiSprite::s_y;
float CGuiSprite::s_aspect;

// 0x800496CC
CGuiSprite::CGuiSprite() : m_sprite(0), m_visible(true) {
    s_x = -0.5f;
    s_y = -0.375f;
    s_aspect = 1.3333334f;
}

// 0x80049710
CGuiSprite::~CGuiSprite() {
    if (m_sprite != 0) {
        ReleaseSprite();
    }
}

// 0x80049790
void CGuiSprite::SetSprite(tSprite* sprite) {
    if (m_sprite != 0) {
        ReleaseSprite();
    }
    m_sprite = sprite;
    m_sprite->AddRef();
}

// 0x800497EC
void CGuiSprite::ReleaseSprite() {
    if (m_sprite != 0) {
        fn_8015A4C0(m_sprite);
        m_sprite = 0;
    }
}

// 0x8004982C
// NONMATCHING: the original tests the sprite with `bne draw; b end` (mine: `beq end`); the frame
// (0xB0, like CGuiHudIcon::Display) needs the unused buffer below
void CGuiSprite::Display() {
    char unused[0x98]; // never referenced; keeps the original frame size
    if (m_visible) {
        if (m_sprite == 0) {
            return;
        }
        P3dPddi()->PushState(1);
        P3dPddi()->PushState(2);
        P3dPddi()->vfE0(0);
        P3dPddi()->vf54(1);
        P3dPddi()->SetProjection(0.4f, 10.0f, 1.5707f, s_aspect);
        P3dStack()->Push();
        P3dStack()->LoadIdentity();
        P3dStack()->Translate(s_x + m_x, s_y + m_y, 0.5f);
        m_sprite->Display();
        P3dStack()->Pop();
        P3dPddi()->PopState(1);
        P3dPddi()->PopState(2);
    }
}

// (merged from game/unk_80049A0C.cpp)
// @rename 0x80049A0C __sinit_CGuiSprite_cpp
