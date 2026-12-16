// UNIT-NOTE: the tAITarget TU (a jump-arc mover used by game/Passenger_2.cpp): .text
// 0x80082484-0x800827B0 (__sinit 0x800826A8, then the weak vector<T*>::erase 0x800826E4),
// .sdata2 0x802AA5F8-0x802AA608, header statics bss 0x8027BE48 / sbss 0x802A9138.
// TODO(header): rmt::Vector (radmath)
#define RMT_VECTOR_COPY_CTOR // see radmath/vector.hpp
#include "radmath/radmath.hpp"
// end TODO(header)
#include "msl/vector"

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


// TODO(header): AccessCounter / the physics gravity object (see game/PhBasicObjParam.cpp)
class AccessCounter {
public:
    virtual ~AccessCounter();
    void AddRef() { m_count++; }
    int m_count; // 0x4
};
extern "C" void fn_8013E7F8(AccessCounter* counter); // AccessCounter::Release
class PhGravity : public AccessCounter {
public:
    unsigned char m_pad8[0x1C];
    float m_gravity; // 0x24
};
// end TODO(header)

// Moves a point along a ballistic arc from one position to another in a given time.
class tAITarget {
public:
    tAITarget();
    ~tAITarget();
    void SetGravity(PhGravity* gravity);
    void Init(const rmt::Vector* from, const rmt::Vector* to, float time);
    void Update(float dt);

    rmt::Vector m_position; // 0x0
    rmt::Vector m_end;      // 0xC
    rmt::Vector m_velocity; // 0x18
    float m_time;           // 0x24
    unsigned char m_pad28[0x4];
    PhGravity* m_gravity;   // 0x2C
};

// 0x80082484
tAITarget::tAITarget() : m_time(0.0f), m_gravity(0) {
    m_position.x = 0.0f;
    m_position.y = 0.0f;
    m_position.z = 0.0f;
}

// 0x800824A4
tAITarget::~tAITarget() {
    if (m_gravity) {
        fn_8013E7F8(m_gravity);
    }
}

// 0x80082500
void tAITarget::SetGravity(PhGravity* gravity) {
    if (m_gravity) {
        fn_8013E7F8(m_gravity);
    }
    m_gravity = gravity;
    if (m_gravity) {
        m_gravity->AddRef();
    }
}

// 0x80082560
void tAITarget::Init(const rmt::Vector* from, const rmt::Vector* to, float time) {
    float inv = 1.0f / time;
    float t2 = time * time;
    rmt::Vector v(to->x - from->x, 0.0f, to->z - from->z);
    float dy = to->y - from->y;
    m_velocity.Scale(v, inv);
    m_velocity.y = -m_gravity->m_gravity * t2 / 2.0f;
    m_velocity.y = inv * (dy - m_velocity.y);
    m_position.x = from->x;
    m_position.y = from->y;
    m_position.z = from->z;
    m_end.x = to->x;
    m_end.y = to->y;
    m_end.z = to->z;
    m_time = time;
}

// 0x80082610
void tAITarget::Update(float dt) {
    if (m_time <= dt) {
        dt = m_time;
    }
    rmt::Vector old(m_velocity);
    m_velocity.y -= dt * m_gravity->m_gravity;
    old.Add(m_velocity);
    old.Scale(0.5f * dt);
    m_position.Add(old);
    m_time -= dt;
}


// @rename 0x800826A8 __sinit_tAITarget_cpp

// The weak vector<T*>::erase(iterator) instantiation (shared __vector_imp<const void*>) is emitted
// after the __sinit. The original user is unknown (dead-stripped); this placeholder instantiates it.
// @stripped
void tAITarget_EraseInstantiation(std::vector<void*>& v, void** position) {
    v.erase(position);
}
// @rename 0x800826E4 erase__Q23std40__vector_imp<PCv,Q23std14allocator<PCv>>FPPCv
