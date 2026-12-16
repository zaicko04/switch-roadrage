// The CNavMap TU: .text 0x8007DE1C-0x8007F2EC (the __sinit is 0x8007F298), .data
// 0x80210990-0x80210A7C (the sprite names, the IRenderable/tSafeEntityCaster RTTI, the vtable),
// .sdata 0x802A26F0-0x802A2734, .bss 0x8027BD48, .sbss 0x802A90B8-0x802A9114.
#include "game/CNavMap.h"
#include "game/CNavManager.h"
#include "game/CGameSettings.h"

extern "C" float sqrtf(float x);

// TODO(header): Pure3D stand-ins (tRefCounted, tEntity, tSprite, colour, inventory, context,
// matrix stack, pddi render context)
extern "C" void fn_8015A4C0(void* obj); // tRefCounted::Release

class tRefCounted {
public:
    virtual ~tRefCounted();
    void AddRef() { m_refCount++; }

    int m_refCount; // 0x4
};

class tEntity : public tRefCounted {
public:
    unsigned long long m_uid; // 0x8
};

#ifndef PURE3D_TCOLOUR_TODO_GUI2
#define PURE3D_TCOLOUR_TODO_GUI2
struct tColour {
    unsigned int c;
};
#endif

struct NavBox {
    rmt::Vector m_min; // 0x0
    rmt::Vector m_max; // 0xC
};

class tSprite : public tEntity {
public:
    virtual void Display();                   // 0xC
    virtual void vf10();
    virtual void vf14();
    virtual void GetBoundingBox(NavBox* box); // 0x18

    unsigned char m_pad10[0x10];
    tColour m_colour; // 0x20
};
extern "C" void fn_8015D314(tSprite* sprite, tColour colour); // tSprite::SetColour

extern "C" unsigned long long fn_80146F38(const char* name); // tEntity::MakeUID

class tSafeEntityCasterBase {
public:
    tSafeEntityCasterBase();
    virtual tEntity* Cast(tEntity* entity) = 0;
};

template <class T>
class tSafeEntityCaster : public tSafeEntityCasterBase {
public:
    virtual tEntity* Cast(tEntity* entity) { return dynamic_cast<T*>(entity); }
};

class tInventory {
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
    virtual void SetUnk54(int v); // 0x54
    virtual void vf58();
    virtual void vf5C();
    virtual void vf60();
    virtual void SetProjection(float a, float b, float c, float d); // 0x64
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
    virtual void SetZCompare(int mode); // 0xD0
    virtual int GetZCompare(); // 0xD4
    virtual void vfD8();
    virtual void vfDC();
    virtual void SetUnkE0(int v); // 0xE0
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
    virtual void SetUnk138(float v); // 0x138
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
    virtual void Enable(int state); // 0x16C
    virtual void Disable(int state); // 0x170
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
    virtual void Multiply(const rmt::Matrix& m);       // 0x1C
    virtual void vf20();
    virtual void vf24();
    virtual void vf28();
    virtual void vf2C();
    virtual void vf30();
    virtual void Translate(const rmt::Vector& v);      // 0x34
    virtual void Translate(float x, float y, float z); // 0x38
    virtual void vf3C();
    virtual void vf40();
    virtual void Scale(float s);                       // 0x44
};

struct tContextData {
    tInventory* m_inventory;            // 0x0
    unsigned char m_pad4[0xE8];
    pddiRenderContext* m_renderContext; // 0xEC
};

struct tContext {
    tContextData* m_data; // 0x0
};

extern "C" tContext* fn_801402F0();                             // p3d context accessor
extern "C" tMatrixStack* fn_80143198(tContextData* ctx, int i); // matrix stack accessor

inline tContextData* p3dData() {
    tContextData* data = fn_801402F0()->m_data;
    return data;
}
inline tInventory* p3dInventory() { return p3dData()->m_inventory; }

template <class T>
inline T* p3dFind(const char* name) {
    T* result = p3dInventory()->Find<T>(name);
    return result;
}
inline pddiRenderContext* p3dPddi() {
    pddiRenderContext* pddi = p3dData()->m_renderContext;
    return pddi;
}
inline tMatrixStack* p3dStack() {
    return fn_80143198(p3dData(), 0);
}

// radmath helpers
extern "C" void fn_801A25BC(rmt::Matrix* m, const rmt::Vector* heading); // rotation from heading
// end TODO(header)

// TODO(header): the vehicle's body (its transform source at +0x128)
class NavBody {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot (PhRgdBody's dtor)
#endif
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void vf1C();
    virtual void vf20();
    virtual void vf24();
    virtual void GetTransform(rmt::Matrix* m); // 0x28
};
struct NavVehicle {
    unsigned char m_pad0[0x128];
    NavBody* m_body; // 0x128
};
// end TODO(header)

// TODO(header): Locator, CTF manager (lbl_8026A4B8)
class Locator : public tEntity {
public:
    virtual unsigned int GetFlags(); // 0xC
    unsigned char m_pad10[0x4];
    rmt::Vector m_position; // 0x14
};
struct CtfManagerNav {
    unsigned char m_pad0[0x44];
    Locator* m_unk44;   // 0x44 flag locator
    Locator* m_unk48;   // 0x48 base locator
    Locator* GetFlag() { return m_unk44; }
    Locator* GetBase() { return m_unk48; }
    unsigned char m_pad4C[0x34];
};
extern "C" CtfManagerNav lbl_8026A4B8;
// end TODO(header)

extern "C" CNavManager lbl_8026A9CC; // the nav manager

// TODO(header): header-level static of an unknown header (CNavArrow has the same one)
static rmt::Vector s_unkVector(4.3f, 1.4f, -9.08f);
// end TODO(header)
// Header-level statics seen in many game TUs (each TU has its own copy).
// TODO(header): unknown 8-byte type whose constructor sets its first word to -1
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id;     // 0x0
    int m_unk4;   // 0x4
};
// end TODO(header)
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector2(0.0f, 0.0f, 0.0f);

static float s_mapUnits = 6.2492f; // map width in world units / 1000
static float s_mapOffsetX = 0.00367405f;
static float s_mapOffsetY = -0.1497535f;
static float s_defaultZoom = 6.0f;
static float s_minZoom = 1.0f;
static float s_maxZoom = 10.0f;
static float s_zoomRange = 2.0f;
static float s_iconSize = 4.5f;
static int s_mapAlpha = 0x80;

static float s_mapY;
static tSprite* s_map;
static float s_mapWidth;
static float s_mapHeight;
static tSprite* s_mapFill;
static float s_mapFillWidth;
static float s_mapFillHeight;
static tSprite* s_carIcon;
static float s_carIconWidth;
static float s_carIconHeight;
static tSprite* s_oppIcon;
static float s_oppIconWidth;
static float s_oppIconHeight;
static tSprite* s_pickIcon;
static float s_pickIconWidth;
static float s_pickIconHeight;
static tSprite* s_dropIcon;
static float s_dropIconWidth;
static float s_dropIconHeight;
static tSprite* s_wayIcon;
static float s_wayIconWidth;
static float s_wayIconHeight;

inline tColour MakeColour(unsigned int c) {
    tColour colour;
    colour.c = c;
    return colour;
}

// 0x8007DE1C
// NONMATCHING: frame 0x228 vs 0x1f0 (the original builds the colour temps in the low outgoing area)
CNavMap::CNavMap(NavPlayer* player) {
    m_player = player;
    m_visible = true;
    NavBox box;

    s_map = p3dFind<tSprite>("navmap.png");
    s_map->AddRef();
    fn_8015D314(s_map, MakeColour(0x80FFFFFF));
    s_map->GetBoundingBox(&box);
    s_mapWidth = box.m_max.x - box.m_min.x;
    s_mapHeight = box.m_max.y - box.m_min.y;

    s_mapFill = p3dFind<tSprite>("mapfill.png");
    s_mapFill->AddRef();
    fn_8015D314(s_mapFill, MakeColour(0x80FFFFFF));
    s_mapFill->GetBoundingBox(&box);
    s_mapFillWidth = box.m_max.x - box.m_min.x;
    s_mapFillHeight = box.m_max.y - box.m_min.y;

    s_carIcon = p3dFind<tSprite>("caricon.png");
    s_carIcon->AddRef();
    fn_8015D314(s_carIcon, MakeColour(0xFFC000C0));
    s_carIcon->GetBoundingBox(&box);
    s_carIconWidth = box.m_max.x - box.m_min.x;
    s_carIconHeight = box.m_max.y - box.m_min.y;

    s_oppIcon = p3dFind<tSprite>("oppicon.png");
    s_oppIcon->AddRef();
    fn_8015D314(s_oppIcon, MakeColour(0xFFF97D19));
    s_oppIcon->GetBoundingBox(&box);
    s_oppIconWidth = box.m_max.x - box.m_min.x;
    s_oppIconHeight = box.m_max.y - box.m_min.y;

    s_pickIcon = p3dFind<tSprite>("pickicon.png");
    s_pickIcon->AddRef();
    fn_8015D314(s_pickIcon, MakeColour(0xFF00FF00));
    s_pickIcon->GetBoundingBox(&box);
    s_pickIconWidth = box.m_max.x - box.m_min.x;
    s_pickIconHeight = box.m_max.y - box.m_min.y;

    s_dropIcon = p3dFind<tSprite>("dropicon.png");
    s_dropIcon->AddRef();
    fn_8015D314(s_dropIcon, MakeColour(0xFFFF0000));
    s_dropIcon->GetBoundingBox(&box);
    s_dropIconWidth = box.m_max.x - box.m_min.x;
    s_dropIconHeight = box.m_max.y - box.m_min.y;

    s_wayIcon = p3dFind<tSprite>("wayicon.png");
    s_wayIcon->AddRef();
    fn_8015D314(s_wayIcon, MakeColour(0xFFFFFFFF));
    s_wayIcon->GetBoundingBox(&box);
    s_wayIconWidth = box.m_max.x - box.m_min.x;
    s_wayIconHeight = box.m_max.y - box.m_min.y;
}

// 0x8007E340
CNavMap::~CNavMap() {
    fn_8015A4C0(s_map);
    fn_8015A4C0(s_mapFill);
    fn_8015A4C0(s_carIcon);
    fn_8015A4C0(s_oppIcon);
    fn_8015A4C0(s_pickIcon);
    fn_8015A4C0(s_dropIcon);
    fn_8015A4C0(s_wayIcon);
}

// 0x8007E3E4
// NONMATCHING: if-chain layout (beq/b), colour alpha insert, fmuls operand order, frame 0x10 short
void CNavMap::Display() {
    if (m_visible && !lbl_80269DA4.fn_80017A8C(0x8000)) {
        tColour colour = s_map->m_colour;
        fn_8015D314(s_map, MakeColour((colour.c & 0xFFFFFF) | (s_mapAlpha << 24)));

        p3dPddi()->Enable(1);
        p3dPddi()->Enable(2);
        p3dPddi()->SetUnkE0(0);
        p3dPddi()->SetUnk54(1);
        p3dPddi()->SetProjection(0.4f, 10.0f, 1.5707f, 1.0f);
        p3dPddi()->SetUnk138(1.0f / 127.0f);
        int zcompare = p3dPddi()->GetZCompare();
        p3dPddi()->SetZCompare(0);

        p3dStack()->Push();
        p3dStack()->LoadIdentity();
        p3dStack()->Scale(20.0f);
        p3dStack()->Translate(-(0.5f * s_mapFillWidth), -(0.5f * s_mapFillHeight), 0.5f);
        s_mapFill->Display();
        p3dStack()->Pop();

        p3dStack()->Push();
        p3dStack()->LoadIdentity();
        p3dStack()->Translate(0.0f, s_mapY, 0.0f);
        UpdateZoom();
        p3dStack()->Scale(m_zoom);

        rmt::Matrix transform;
        m_player->m_vehicle->m_body->GetTransform(&transform);
        rmt::Vector heading(transform.Row(2));
        heading.y = heading.x;
        heading.x = heading.z;
        heading.z = 0.0f;
        rmt::Matrix rotation;
        rotation.Identity();
        fn_801A25BC(&rotation, &heading);
        p3dStack()->Multiply(rotation);

        rmt::Vector position;
        fn_800B29B4(m_player->m_vehicle, &position);
        float scale = s_mapWidth / (1000.0f * s_mapUnits);
        position.x *= scale;
        position.y *= scale;
        position.z *= scale;
        position.x = -position.x;
        position.y = -position.z;
        position.z = 0.0f;
        p3dStack()->Translate(position);

        p3dStack()->Push();
        p3dStack()->Translate(-(0.5f * s_mapWidth) + s_mapOffsetX,
                              -(0.5f * s_mapHeight) + s_mapOffsetY, 0.5f);
        s_map->Display();
        p3dStack()->Pop();

        DrawTargets();
        for (int i = 0; i < lbl_80269DA4.fn_8001825C(); i++) {
            if (&lbl_8026AA48[i] != m_player) {
                DrawIcon(&lbl_8026AA48[i], s_oppIcon, s_oppIconWidth, s_oppIconHeight);
            }
        }
        DrawIcon(m_player, s_carIcon, s_carIconWidth, s_carIconHeight);
        p3dStack()->Pop();

        p3dPddi()->SetZCompare(zcompare);
        p3dPddi()->Disable(1);
        p3dPddi()->Disable(2);
    }
}

// 0x8007E984
// NONMATCHING: frame 0x48 vs 0xc8 (vector temporaries) and FPR numbering in the distance math
void CNavMap::UpdateZoom() {
    m_zoom = s_defaultZoom;
    if (lbl_80269DA4.fn_8001825C() == 1) {
        rmt::Vector start;
        if (lbl_8026A9CC.m_solver.GetStartPosition(&start) == true) {
            rmt::Vector position;
            fn_800B29B4(m_player->m_vehicle, &position);
            start.Sub(position);
            float dist = sqrtf(start.MagnitudeSqr());
            m_zoom = 1000.0f * s_mapUnits / (dist * s_zoomRange) / s_mapWidth;
        }
    } else {
        float dist = 1000.0f;
        rmt::Vector position;
        fn_800B29B4(m_player->m_vehicle, &position);
        int index = m_player->m_index;
        int* state = &lbl_8026A9CC.m_state[index];
        switch (*state) {
        case 1: {
            rmt::Vector& flag = lbl_8026A4B8.m_unk44->m_position;
            float dx = flag.x - position.x;
            float dy = flag.y - position.y;
            float dz = flag.z - position.z;
            dist = sqrtf(dx * dx + dy * dy + dz * dz);
            break;
        }
        case 2:
        case 3: {
            rmt::Vector& base = lbl_8026A4B8.m_unk48->m_position;
            float dx = base.x - position.x;
            float dy = base.y - position.y;
            float dz = base.z - position.z;
            dist = sqrtf(dx * dx + dy * dy + dz * dz);
            if (*state == 3) {
                rmt::Vector other;
                fn_800B29B4(lbl_8026AA48[(index + 1) % 2].m_vehicle, &other);
                other.Sub(position);
                float otherDist = sqrtf(other.MagnitudeSqr());
                if (otherDist > dist) {
                    dist = otherDist;
                }
            }
            break;
        }
        }
        m_zoom = 1000.0f * s_mapUnits / (dist * s_zoomRange) / s_mapWidth;
    }
    if (m_zoom > s_maxZoom) {
        m_zoom = s_maxZoom;
    } else if (m_zoom < s_minZoom) {
        m_zoom = s_minZoom;
    }
}

// 0x8007EC58
// NONMATCHING: frame 0x80 vs 0x88 (start/flag vectors 8 and 4 bytes low); code identical
void CNavMap::DrawTargets() {
    if (lbl_80269DA4.fn_8001825C() == 1) {
        rmt::Vector start;
        if (lbl_8026A9CC.m_solver.GetStartPosition(&start) == true) {
            p3dStack()->Push();
            start.y = start.z;
            start.z = 0.0f;
            float scale = s_mapWidth / (1000.0f * s_mapUnits);
            start.x *= scale;
            start.y *= scale;
            start.z *= scale;
            p3dStack()->Translate(start);
            p3dStack()->Scale(s_iconSize / m_zoom);
            p3dStack()->Translate(-(s_dropIconWidth / 2.0f), -(s_dropIconHeight / 2.0f), 0.5f);
            s_dropIcon->Display();
            p3dStack()->Pop();
        }
    } else {
        if (lbl_8026A4B8.GetFlag()) {
            rmt::Vector flag;
            const rmt::Vector& p = lbl_8026A4B8.GetFlag()->m_position;
            flag.x = p.x;
            flag.y = p.y;
            flag.z = p.z;
            p3dStack()->Push();
            flag.y = flag.z;
            flag.z = 0.0f;
            float scale = s_mapWidth / (1000.0f * s_mapUnits);
            flag.x *= scale;
            flag.y *= scale;
            flag.z *= scale;
            p3dStack()->Translate(flag);
            p3dStack()->Scale(s_iconSize / m_zoom);
            p3dStack()->Translate(-(s_pickIconWidth / 2.0f), -(s_pickIconHeight / 2.0f), 0.5f);
            s_pickIcon->Display();
            p3dStack()->Pop();
        }
        if (lbl_8026A4B8.GetBase()) {
            rmt::Vector base;
            const rmt::Vector& p = lbl_8026A4B8.GetBase()->m_position;
            base.x = p.x;
            base.y = p.y;
            base.z = p.z;
            p3dStack()->Push();
            base.y = base.z;
            base.z = 0.0f;
            float scale = s_mapWidth / (1000.0f * s_mapUnits);
            base.x *= scale;
            base.y *= scale;
            base.z *= scale;
            p3dStack()->Translate(base);
            p3dStack()->Scale(s_iconSize / m_zoom);
            p3dStack()->Translate(-(s_dropIconWidth / 2.0f), -(s_dropIconHeight / 2.0f), 0.5f);
            s_dropIcon->Display();
            p3dStack()->Pop();
        }
    }
}

// 0x8007F08C
// NONMATCHING: frame 0x14 short and this/sprite/vehicle register order
void CNavMap::DrawIcon(NavPlayer* player, tSprite* sprite, float width, float height) {
    p3dStack()->Push();
    NavVehicle* vehicle = player->m_vehicle;
    rmt::Vector position;
    fn_800B29B4(vehicle, &position);
    float scale = s_mapWidth / (1000.0f * s_mapUnits);
    position.x *= scale;
    position.y *= scale;
    position.z *= scale;
    position.y = position.z;
    position.z = 0.0f;
    p3dStack()->Translate(position);

    rmt::Matrix transform;
    vehicle->m_body->GetTransform(&transform);
    rmt::Vector heading(transform.Row(2));
    heading.y = -heading.x;
    heading.x = heading.z;
    heading.z = 0.0f;
    rmt::Matrix rotation;
    rotation.Identity();
    fn_801A25BC(&rotation, &heading);
    p3dStack()->Multiply(rotation);

    p3dStack()->Scale(s_iconSize / m_zoom);
    p3dStack()->Translate(-(0.5f * width), -(0.5f * height), 0.5f);
    sprite->Display();
    p3dStack()->Pop();
}

// @rename 0x8007F298 __sinit_CNavMap_cpp
// @rename 0x801A1F58 Identity__Q23rmt6MatrixFv
