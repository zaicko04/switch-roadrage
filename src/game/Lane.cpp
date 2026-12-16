// UNIT-NOTE: the Lane TU is .text 0x800950CC-0x80096EF0 (__sinit 0x80096AA8, .ctors 0x801FC490),
// .data 0x802137A8-0x80213A78, .sdata 0x802A2F08-0x802A2F70. Its weak tail 0x80096AFC-0x80096EF0
// (the ILaneInformation / ILaneControl thunks, the inline Lane / SplineCVLocator virtuals and the
// implicit spline / lane dtors) is the provisional unit game/SplineCVLocator.cpp, which
// #includes this file.
#include "game/Lane.h"
#include "game/Traffic.h"
#include "game/LaneManager.h"
#include "game/cGridManager.h"

// TODO(header): Traffic::Activate returns whether the car could be placed (game/Traffic.h
// declares it void); called through its mangled name until the header is fixed.
extern "C" bool Activate__7TrafficFv(Traffic* traffic);
// end TODO(header)

// TODO(header): rmt::Vector::MagnitudeSqr (weak, emitted out of line in the Pedestrian TU)
extern "C" float fn_80087A30(const rmt::Vector* v);
// end TODO(header)

// TODO(header): the player objects watched by the TrafficManager (slots used here only): the
// players' tCameras
class TrafficPlayer {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void vf1C(float value);                 // 0x1C
    virtual float vf20();                           // 0x20
    virtual void vf24();
    virtual void vf28();
    virtual void vf2C();
    virtual void vf30();
    virtual void vf34();
    virtual void vf38();
    virtual void vf3C();
    virtual void vf40();
    virtual void vf44();
#ifdef PORT
    // tCamera::WorldSphereVisible(const rmt::Vector&, float): on x86 the order matters
    virtual bool vf48(rmt::Vector* pos, float radius); // 0x48
#else
    virtual bool vf48(float radius, rmt::Vector* pos); // 0x48
#endif
};
// end TODO(header)

// TODO(header): TrafficManager (game/TrafficManager.cpp, global lbl_8026ABF0)
class TrafficManager;
extern "C" Traffic* fn_80093A94(TrafficManager* manager);               // pop a free car
extern "C" void fn_80093A64(TrafficManager* manager, Traffic* traffic); // push a free car
class TrafficManager {
public:
#ifdef PORT
    Traffic* PopFree(); // game/TrafficManager.cpp
#else
    Traffic* PopFree() { return fn_80093A94(this); }
#endif
    void PushFree(Traffic* traffic) { fn_80093A64(this, traffic); }

    unsigned char m_pad0[0x1C];
    rmt::Vector m_playerPositions[2];  // 0x1C
    unsigned char m_pad34[0x18];
    TrafficPlayer* m_players[2];       // 0x4C
    unsigned char m_pad54[0x18];
    rmt::Matrix m_playerMatrices[2];   // 0x6C
    int m_numPlayers;                  // 0xEC
    unsigned char m_padF0[0x40];
};
extern "C" TrafficManager lbl_8026ABF0;
extern "C" float lbl_802A2E20; // traffic clearance radius (35.0)
extern "C" float lbl_802A2E24; // player look-ahead range (100.0)
extern "C" float lbl_802A2E28; // player look-ahead range on the crash lane (60.0)
extern "C" float lbl_802A9218;
// end TODO(header)

// TODO(header): the players (see game/Traffic.cpp)
struct tPlayerDrawableLane {
    unsigned char m_pad0[0xB0];
    rmt::Vector m_velocity; // 0xB0
};
struct tPlayerCarLane {
    unsigned char m_pad0[0x128];
    tPlayerDrawableLane* m_drawable; // 0x128
};
struct tPlayerInfoLane {
    unsigned char m_pad0[0xC];
    tPlayerCarLane* m_car; // 0xC
    unsigned char m_pad10[0x20];
};
extern "C" tPlayerInfoLane lbl_8026AA48[];
// end TODO(header)

extern "C" LaneManager lbl_8026ABDC;
extern "C" cGridManager lbl_8026A92C;

// TODO(header): cGridManager inline (the target's grid adds take the position by value)
inline CellObject* GridAdd(void* object, unsigned int flags, rmt::Vector pos) {
    rmt::Vector* p = &pos;
    CellObject* cell = lbl_8026A92C.Add(object, flags, p);
    return cell;
}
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
static rmt::Vector s_unkVector3(4.3f, 1.4f, -9.08f);

unsigned int DirectionalSpline::s_laneCount;
#ifdef PORT
// DrawTraffic reads this through its GameCube name (extern "C" lbl_802A9224).
PORT_ALIAS("lbl_802A9224", "_ZN17DirectionalSpline11s_laneCountE");
#endif

static float s_maxPlayerSpeed = 80.0f;
static float s_crashDistanceSqr = 64.0f;

// TODO(header): rmt::Vector members missing from the shared stand-in
inline void VectorScale(rmt::Vector* out, const rmt::Vector& v, float s) {
    out->x = v.x * s;
    out->y = v.y * s;
    out->z = v.z * s;
}
inline void VectorAdd(rmt::Vector* out, const rmt::Vector* v) {
    out->x += v->x;
    out->y += v->y;
    out->z += v->z;
}
// end TODO(header)

// TODO(header): rmt::Vector operators missing from the shared stand-in
inline rmt::Vector operator*(const rmt::Vector& v, float s) {
    return rmt::Vector(v.x * s, v.y * s, v.z * s);
}
inline rmt::Vector& operator+=(rmt::Vector& a, rmt::Vector b) {
    a.x += b.x;
    a.y += b.y;
    a.z += b.z;
    return a;
}
// end TODO(header)
// 0x800950CC
DirectionalSpline::DirectionalSpline()
    : m_capacity(0), m_count(0), m_lane(0), m_density(0.0f), m_speed(0.0f), m_closed(false),
      m_numChildren(0), m_children(0) {
    s_laneCount++;
}

// 0x8009513C
void DirectionalSpline::Allocate(unsigned int count) {
    m_cvs = new SplineCVLocator[count];
    m_capacity = count;
}

// 0x800951A0
// NONMATCHING: mulli for the CV offset is scheduled before the by-value position copy
void DirectionalSpline::AddCV(const rmt::Vector& pos) {
    if (m_count < m_capacity) {
        m_cvs[m_count].SetPosition(pos);
        m_cvs[m_count].SetSpline(this);
        m_cvs[m_count].SetIndex(m_count);
        m_count++;
    }
}

// 0x8009524C
void Lane::SetSpline(DirectionalSpline* spline) {
    if (m_path) {
        fn_8015A4C0(m_path);
    }
    m_path = spline;
    m_path->AddRef();
    m_path->m_lane = this;
}

// 0x800952AC
void Lane::SetChildSpline(DirectionalSpline* spline) {
    if (m_path) {
        fn_8015A4C0(m_path);
    }
    m_path = spline;
    m_path->AddRef();
}

// 0x80095304
void Lane::SetMaxTraffic(float count) {
    m_maxTraffic = count;
}

// 0x8009530C
void Lane::Clear() {
    if (m_path) {
        fn_8015A4C0(m_path);
        m_path = 0;
    }
    for (unsigned int i = 0; i < m_numChildren; i++) {
        if (m_children[i]) {
            fn_8015A4C0(m_children[i]);
        }
    }
    m_numTraffic = 0.0f;
}

// 0x80095394
// NONMATCHING: the CV count lands in r5 instead of r7 (register allocation)
bool UniformNonRationalBSpline::GetPoint(float t, rmt::Vector* out) {
    bool end = false;
    unsigned int i = t;
    t -= (unsigned int)t;
    if (m_count < 4) {
        return true;
    }
    if (m_closed) {
        i %= m_count;
        if (i == 0) {
            Evaluate(t, out, m_count - 1, i, i + 1, i + 2);
        } else if (i == m_count - 2) {
            Evaluate(t, out, i - 1, i, i + 1, 0);
        } else if (i == m_count - 1) {
            Evaluate(t, out, i - 1, i, 0, 1);
        } else {
            Evaluate(t, out, i - 1, i, i + 1, i + 2);
        }
    } else {
        if (i == 0) {
            Evaluate(t, out, i, i, i + 1, i + 2);
        } else if (i == m_count - 2) {
            Evaluate(t, out, i - 1, i, i + 1, i + 1);
        } else if (i == m_count - 1) {
            Evaluate(t, out, i - 1, i, i, i);
            end = true;
        } else if (i >= m_count) {
            Evaluate(t, out, m_count - 2, m_count - 1, m_count - 1, m_count - 1);
            end = true;
        } else {
            Evaluate(t, out, i - 1, i, i + 1, i + 2);
        }
    }
    return end;
}

// 0x80095638
// NONMATCHING: frame 0x38 vs 0x78 (the original keeps more Vector temporaries on the stack)
void UniformNonRationalBSpline::Evaluate(float t, rmt::Vector* out, unsigned int i0,
                                         unsigned int i1, unsigned int i2, unsigned int i3) {
    float t2 = t * t;
    float t3 = t2 * t;
    float b0 = (1.0f + ((-t3 + 3.0f * t2) - 3.0f * t)) / 6.0f;
    float b1 = (4.0f + (3.0f * t3 - 6.0f * t2)) / 6.0f;
    float b2 = (1.0f + (3.0f * t + (-3.0f * t3 + 3.0f * t2))) / 6.0f;
    float b3 = t3 / 6.0f;
    rmt::Vector tmp;
    rmt::Vector* pt = &tmp;
    VectorScale(out, m_cvs[i0].m_position, b0);
    VectorScale(pt, m_cvs[i1].m_position, b1);
    VectorAdd(out, pt);
    VectorScale(pt, m_cvs[i2].m_position, b2);
    VectorAdd(out, pt);
    VectorScale(pt, m_cvs[i3].m_position, b3);
    VectorAdd(out, pt);
}

// 0x80095808
bool CatmullRomSpline::GetPoint(float t, rmt::Vector* out) {
    bool end = false;
    unsigned int i = t;
    t -= i;
    unsigned int count = m_count;
    i %= count;
    if (i == 0) {
        Evaluate(t, out, count - 1, i, i + 1, i + 2);
    } else if (i == count - 2) {
        Evaluate(t, out, i - 1, i, i + 1, 0);
        end = true;
    } else if (i == count - 1) {
        Evaluate(t, out, i - 1, i, 0, 1);
        end = true;
    } else {
        Evaluate(t, out, i - 1, i, i + 1, i + 2);
    }
    return end;
}

// 0x80095958
// NONMATCHING: frame 0x38 vs 0x78 (the original keeps more Vector temporaries on the stack)
void CatmullRomSpline::Evaluate(float t, rmt::Vector* out, unsigned int i0, unsigned int i1,
                                unsigned int i2, unsigned int i3) {
    float t2 = t * t;
    float t3 = t2 * t;
    float b0 = (-0.5f * t3 + t2) - 0.5f * t;
    float b1 = 1.0f + (1.5f * t3 - 2.5f * t2);
    float b2 = 0.5f * t + (-1.5f * t3 + 2.0f * t2);
    float b3 = 0.5f * t3 - 0.5f * t2;
    rmt::Vector tmp;
    rmt::Vector* pt = &tmp;
    VectorScale(out, m_cvs[i0].m_position, b0);
    VectorScale(pt, m_cvs[i1].m_position, b1);
    VectorAdd(out, pt);
    VectorScale(pt, m_cvs[i2].m_position, b2);
    VectorAdd(out, pt);
    VectorScale(pt, m_cvs[i3].m_position, b3);
    VectorAdd(out, pt);
}

// 0x80095B24
// NONMATCHING: addi r4 scheduling around the two GetPoint calls
float Lane::GetDistanceToEnd(float t) {
    DirectionalSpline* path = m_path;
    float end = path->m_count;
    rmt::Vector b;
    rmt::Vector a;
    path->GetPoint(t, &a);
    path->GetPoint(end, &b);
    a.Sub(a, b);
    float d = a.Magnitude();
    return d;
}

// 0x80095BF8
// NONMATCHING: loop counter/pointer register order of the child loop
void Lane::SetUnk24(bool value) {
    m_unk24 = value;
    if (!IsUnk24()) {
        for (unsigned int i = 0; i < m_path->m_count; i++) {
        }
    }
}

// 0x80095C94
float Lane::GetDensity() {
    return m_numTraffic / m_maxTraffic;
}

// 0x80095CA4
bool Lane::AddTraffic(Traffic* traffic, float t) {
    traffic->SetLane(this, t);
    bool added = Activate__7TrafficFv(traffic);
    if (added) {
        lbl_8026ABF0.PopFree();
        m_numTraffic += 1.0f;
        fn_80080514(traffic, 3, traffic, 0, 0);
        InsertTraffic(traffic);
    }
    return added;
}

// 0x80095D44
bool CrashLane::AddTraffic(Traffic* traffic, float t) {
    traffic->SetLane(this, t);
    InsertTraffic(traffic);
    return true;
}

// 0x80095D94
void Lane::InsertTraffic(Traffic* traffic) {
    if (m_traffic == 0) {
        m_traffic = traffic;
        m_traffic->m_follow = 0;
        m_traffic->m_unk17C = 0;
        return;
    }
    Traffic* current = m_traffic;
    bool done = false;
    bool first = true;
    if (current->m_follow == 0) {
        traffic->m_follow = current;
        traffic->m_unk17C = m_traffic;
        m_traffic->m_follow = traffic;
        m_traffic->m_unk17C = traffic;
        if (m_traffic->m_t > traffic->m_t) {
            m_traffic = traffic;
        }
        done = true;
    }
    while (!done) {
        if (current->m_t > traffic->m_t) {
            traffic->m_follow = current;
            traffic->m_unk17C = current->m_unk17C;
            ((Traffic*)current->m_unk17C)->m_follow = traffic;
            current->m_unk17C = traffic;
            if (current == m_traffic) {
                m_traffic = traffic;
            }
            done = true;
        } else {
            if (!first && current == m_traffic) {
                traffic->m_follow = current;
                done = true;
                traffic->m_unk17C = current->m_unk17C;
                ((Traffic*)current->m_unk17C)->m_follow = traffic;
                current->m_unk17C = traffic;
            }
            current = (Traffic*)current->m_follow;
            first = false;
        }
    }
}

// 0x80095E94
bool Lane::RemoveTraffic(Traffic* traffic) {
    Traffic* next = (Traffic*)traffic->m_follow;
    if (traffic == m_traffic) {
        m_traffic = next;
    }
    if (traffic->m_follow != 0 && traffic->m_follow == traffic->m_unk17C) {
        ((Traffic*)traffic->m_follow)->SetUnk17C(0);
        ((Traffic*)traffic->m_unk17C)->SetFollow(0);
    } else {
        if (traffic->m_follow != 0) {
            ((Traffic*)traffic->m_follow)->SetUnk17C(traffic->m_unk17C);
        }
        if (traffic->m_unk17C != 0) {
            ((Traffic*)traffic->m_unk17C)->SetFollow(traffic->m_follow);
        }
    }
    traffic->m_follow = 0;
    traffic->m_unk17C = 0;
    m_numTraffic -= 1.0f;
    return true;
}

// 0x80095F50
void DirectionalSpline::SetChildren(const LaneChildInfo* children, unsigned int count) {
    if (m_children) {
        delete[] m_children;
    }
    m_children = new LaneChildInfo[count];
    for (unsigned int i = 0; i < count; i++) {
        m_children[i] = children[i];
    }
}

// 0x80096194
void DirectionalSpline::SetNumChildren(unsigned int count) {
    m_numChildren = count;
    s_laneCount += count;
}

// 0x800961A8
DirectionalSpline::~DirectionalSpline() {
    Free();
}

// 0x80096214
void DirectionalSpline::Free() {
    m_count = 0;
    m_capacity = 0;
    s_laneCount--;
    s_laneCount -= m_numChildren;
    delete[] m_cvs;
    delete[] m_children;
}

// 0x8009627C
void Lane::AddChild(Lane* child) {
    if (m_numChildren < 3) {
        m_children[m_numChildren] = child;
        m_children[m_numChildren]->AddRef();
        m_numChildren++;
    }
}

// 0x800962C0
bool Lane::GetStart(rmt::Vector* out) {
    return GetPoint(0.0f, out);
}

// 0x800962F0
bool Lane::GetEnd(rmt::Vector* out) {
    return GetPoint(m_path->GetCount(), out);
}

// 0x8009633C
void DirectionalSpline::AddToGrid() {
    for (unsigned int i = 0; i < m_count; i++) {
        CellObject* cell = GridAdd(&m_cvs[i], 0x8000, m_cvs[i].m_position);
    }
}

// 0x800963D0
// NONMATCHING: frame size and register allocation differ slightly
bool Lane::IsClear(const rmt::Vector* pos) {
    bool clear = true;
    if (m_traffic) {
        Traffic* traffic = m_traffic;
        bool first = true;
        while (first || (traffic != m_traffic && traffic != 0)) {
            rmt::Vector d;
            rmt::Vector* pd = &d;
            Traffic* next = (Traffic*)traffic->m_follow;
            rmt::Vector* p = traffic->GetPosition();
            pd->x = p->x;
            pd->y = p->y;
            pd->z = p->z;
            pd->x = pd->x - pos->x;
            pd->y = pd->y - pos->y;
            pd->z = pd->z - pos->z;
            float radius = lbl_802A2E20;
            float radiusSqr = radius * radius;
            if (fn_80087A30(pd) < radiusSqr) {
                clear = false;
                break;
            }
            traffic = next;
            first = false;
        }
    }
    return clear;
}

// 0x800964C8
void Lane::Update(float dt) {
    rmt::Vector unused[2]; // frame filler
    if (m_traffic) {
        Traffic* traffic = m_traffic;
        bool first = true;
        while (first || (traffic != m_traffic && traffic != 0)) {
            Traffic* next = (Traffic*)traffic->m_follow;
            traffic->vf64(dt);
            traffic = next;
            first = false;
        }
    }
    UpdateTraffic();
}

// 0x8009656C
void CrashLane::UpdateTraffic() {
    float range = lbl_802A2E24;
    lbl_802A2E24 = lbl_802A2E28;
    Lane::UpdateTraffic();
    lbl_802A2E24 = range;
}

// 0x800965A4
// NONMATCHING: frame 0xB8 vs 0x80 and a shifted register allocation
void Lane::UpdateTraffic() {
    if (m_traffic) {
        Traffic* traffic = m_traffic;
        bool first = true;
        while (first || (traffic != m_traffic && traffic != 0)) {
            rmt::Vector d;
            rmt::Vector* pd = &d;
            int behind = 0;
            for (int i = 0; i < lbl_8026ABF0.m_numPlayers; i++) {
                float speed = lbl_8026AA48[0].m_car->m_drawable->m_velocity.Magnitude();
                float range = lbl_802A2E24;
                if (speed > s_maxPlayerSpeed) {
                    s_maxPlayerSpeed = speed;
                }
                float distance = range - range * (speed / s_maxPlayerSpeed);
                pd->Sub(*traffic->GetPosition(), lbl_8026ABF0.m_playerPositions[i]);
                float distanceSqr = fn_80087A30(pd);
                float saved = lbl_8026ABF0.m_players[i]->vf20();
                lbl_8026ABF0.m_players[i]->vf1C(lbl_802A9218);
#ifdef PORT
                bool hit = lbl_8026ABF0.m_players[i]->vf48(traffic->GetPosition(), 5.0f);
#else
                bool hit = lbl_8026ABF0.m_players[i]->vf48(5.0f, traffic->GetPosition());
#endif
                float* heading = lbl_8026ABF0.m_playerMatrices[i].m[2];
                if (d.x * heading[0] + d.y * heading[1] + d.z * heading[2] < -0.5f &&
                    distanceSqr > distance * distance && !hit) {
                    behind++;
                }
                if (!hit) {
                    traffic->SetLookAhead(1.0f);
                } else {
                    traffic->SetLookAhead(0.125f);
                }
                lbl_8026ABF0.m_players[i]->vf1C(saved);
            }
            Traffic* next = (Traffic*)traffic->m_follow;
            if (behind == lbl_8026ABF0.m_numPlayers) {
                traffic->Deactivate();
                lbl_8026ABF0.PushFree(traffic);
            }
            traffic = next;
            first = false;
        }
    }
}

// 0x8009682C
void CrashLane::Update(float dt) {
    CheckCollisions();
    UpdateTraffic();
}

// 0x8009686C
// NONMATCHING: frame 0x18 larger in the original
void CrashLane::CheckCollisions() {
    if (m_traffic) {
        Traffic* traffic = m_traffic;
        bool first = true;
        while (first || (traffic != m_traffic && traffic != 0)) {
            rmt::Vector* p = traffic->GetPosition();
            rmt::Vector pos;
            pos.x = p->x;
            pos.y = p->y;
            pos.z = p->z;
            lbl_8026ABDC.CheckCrash(&pos);
            traffic = (Traffic*)traffic->m_follow;
            first = false;
        }
    }
}

// 0x80096920
void Lane::DeleteAllTraffic() {
    if (m_traffic) {
        Traffic* traffic = m_traffic;
        bool first = true;
        while (first || (traffic != m_traffic && traffic != 0)) {
            Traffic* next = (Traffic*)traffic->m_follow;
            delete traffic;
            traffic = next;
            first = false;
        }
    }
    m_traffic = 0;
}

// 0x800969B4
bool Lane::CheckCrash(const rmt::Vector* pos) {
    bool crashed = false;
    if (m_traffic) {
        Traffic* traffic = m_traffic;
        bool first = true;
        while (first || (traffic != m_traffic && traffic != 0)) {
            Traffic* next = (Traffic*)traffic->m_follow;
            if (traffic->m_state == 3) {
                rmt::Vector d;
                d.Sub(*pos, *traffic->GetPosition());
                if (fn_80087A30(&d) < s_crashDistanceSqr) {
                    fn_80080514(traffic, 0, traffic, 0, 0);
                    crashed = true;
                }
            }
            traffic = next;
            first = false;
        }
    }
    double unused; // frame filler
    return crashed;
}

// @rename 0x80096AA8 __sinit_Lane_cpp
// @rename 0x800A67D0 __ct__15SplineCVLocatorFv

// (merged from game/SplineCVLocator.cpp)
// @rename 0x80096AFC @16@RemoveTraffic__4LaneFP7Traffic
// @rename 0x80096B04 @16@GetOffset__4LaneFv
// @rename 0x80096B0C @16@GetLength__4LaneFv
// @rename 0x80096B14 @16@IsUnk25__4LaneFv
// @rename 0x80096B1C @16@IsUnk24__4LaneFv
// @rename 0x80096B24 @16@GetDensity__4LaneFv
// @rename 0x80096B2C @16@GetPoint__4LaneFfPQ23rmt6Vector
// @rename 0x80096B34 @16@GetCV__4LaneFUiPQ23rmt6Vector
// @rename 0x80096B3C @16@GetEnd__4LaneFPQ23rmt6Vector
// @rename 0x80096B44 @16@GetStart__4LaneFPQ23rmt6Vector
// @rename 0x80096B4C @16@GetDistanceToEnd__4LaneFf
// @rename 0x80096B54 @20@SetUnk25__4LaneFb
// @rename 0x80096B5C @20@SetUnk24__4LaneFb
// @rename 0x80096B64 @20@SetIndex__4LaneFi
// @rename 0x80096B6C @20@SetSpeed__4LaneFf
// @rename 0x80096B74 __dt__15SplineCVLocatorFv
// @rename 0x80096BC0 GetType__15SplineCVLocatorFv
// @rename 0x80096BCC IsUnk24__4LaneFv
// @rename 0x80096BD4 __dt__9CrashLaneFv
// @rename 0x80096C80 IsUnk25__4LaneFv
// @rename 0x80096C88 GetCV__4LaneFUiPQ23rmt6Vector
// @rename 0x80096CE4 SetUnk25__4LaneFb
// @rename 0x80096CEC SetIndex__4LaneFi
// @rename 0x80096CF4 SetSpeed__4LaneFf
// @rename 0x80096CFC __dt__16CatmullRomSplineFv
// @rename 0x80096DB0 __dt__25UniformNonRationalBSplineFv
// @rename 0x80096E64 __dt__4LaneFv
