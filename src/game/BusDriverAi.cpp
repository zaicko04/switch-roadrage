// The BusDriverAi TU: .text 0x800BA654-0x800BAF4C (__sinit 0x800BAF10), .data 0x80216C10-0x80216C80
// (RTTI glue, vtable), .sdata 0x802A3878-0x802A3898 (the 2.0f spline step, "bus", RTTI),
// .bss 0x8027CC20 (header statics). Its implicit dtor is emitted in the BurnsDriverAi TU.
#include "game/BusDriverAi.h"
#include "msl/math.h" // MSL float math (fn_801034A4 sinf & co.)
#include "radmath/vector.hpp" // rmt::CartesianToPolar
#include "game/cGridManager.h"
#include "game/CellObject.h"

// NOTE: m_lane->GetPoint makes CW emit a weak copy of the inline Lane::GetPoint (game/Lane.h) in
// this TU; the original has none, so its Lane::GetPoint was not inline here.
// TODO(header): SplineCVLocator (game/DirectionalSpline.h's stand-in lacks the out-of-line
// GetSpline)
#ifndef GAME_SPLINECVLOCATOR_TODO
#define GAME_SPLINECVLOCATOR_TODO
class DirectionalSpline;
class SplineCVLocator {
public:
    virtual ~SplineCVLocator() {}
    virtual unsigned int GetType() { return 0x8000; }

    DirectionalSpline* GetSpline();

    rmt::Vector m_position;      // 0x4
    unsigned int m_index;        // 0x10
    DirectionalSpline* m_spline; // 0x14
};
#endif
// end TODO(header)
#include "game/Lane.h"
#include "game/Locator.h"

extern "C" EventManager lbl_80269D84;
extern "C" cGridManager lbl_8026A92C;

// TODO(header): DynamicEventTriggerMaker (lbl_80276FD8; dynamic trigger volumes)
struct DynamicEventTriggerMaker;
struct DynamicTrigger {
    unsigned char m_pad0[0x10];
    Locator* m_locator; // 0x10
};
extern "C" DynamicEventTriggerMaker lbl_80276FD8;
#ifdef PORT
// DynamicEventTriggerMaker::fn_800C478C(int type, unsigned int mask, Vector* position, float* radius).
// PowerPC passes a struct "by value" as a pointer to a copy, so the GameCube call hands it
// &pos and &scale (read as the radius: scale.x) and an unused &dir; x86 needs the pointers.
extern "C" int fn_800C478C(DynamicEventTriggerMaker* maker, int unk, unsigned int flags,
                           rmt::Vector* pos, float* radius); // Create
#else
extern "C" int fn_800C478C(DynamicEventTriggerMaker* maker, int unk, unsigned int flags,
                           rmt::Vector pos, rmt::Vector scale, rmt::Vector dir); // Create
#endif
extern "C" void fn_800C49C0(DynamicEventTriggerMaker* maker, int handle);         // Remove
extern "C" DynamicTrigger* fn_800C4A98(DynamicEventTriggerMaker* maker, int handle); // Find
// end TODO(header)

// TODO(header): radmath
extern "C" void fn_801A2514(rmt::Matrix* m, rmt::Vector* heading);     // FillHeading
// end TODO(header)

// Header-level statics seen in many game TUs (each TU has its own copy).
// TODO(header): unknown 8-byte type whose constructor sets its first word to -1
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id;   // 0x0
    int m_unk4; // 0x4
};
// end TODO(header)
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector2(0.0f, 0.0f, 0.0f);

static float s_splineStep = 2.0f;

// 0x800BA654
BusDriverAi::BusDriverAi(AiVehicle* vehicle, AiPlayer* player) : DriverAi(vehicle, player) {
    m_stop = 0;
    m_candidate = 0;
    m_lane = 0;
    m_atStop = false;
    m_trigger = -1;
    m_findStop = false;
    m_best = 0.0f;
    lbl_80269D84.AddListener(this, 0x42, 0);
    lbl_80269D84.AddListener(this, 9, 0);
    m_wait = lbl_802A3898;
}

// 0x800BA700
void BusDriverAi::Reset() {
    DriverAi::Reset();
}

// 0x800BA720
void BusDriverAi::Update(float dt) {
    if (m_findStop) {
        FindStop();
        m_findStop = false;
    }
    DriverAi::Update(dt);
}

// 0x800BA77C
void BusDriverAi::HandleEvent(int id, void* data, unsigned int userData) {
    if (m_enabled) {
        if (m_action && m_action->HandleEvent(id, this, data, userData)) {
            return;
        }
        switch (id) {
        case 0x42: {
            EventLocator* locator = (EventLocator*)data;
            unsigned int mask = locator->m_eventMask;
            if (mask & 0x20000000) {
                ReachStop(locator);
            }
            break;
        }
        }
    }
}

// 0x800BA820
// NONMATCHING: frame 0x38 smaller (same code otherwise); slot order now right (transform, scale, arg copies,
// dir temp) but the target has 0xC more between transform and scale and 0x2C more below dir
void BusDriverAi::ReachStop(EventLocator* locator) {
    if ((int)locator->m_unk3C == m_vehicle->m_player) {
        DynamicTrigger* trigger = fn_800C4A98(&lbl_80276FD8, m_trigger);
        if (trigger && trigger->m_locator == locator) {
            fn_800C49C0(&lbl_80276FD8, m_trigger);
            m_trigger = -1;
            m_splinePos += s_splineStep;
            if (m_lane->GetPoint(m_splinePos, &m_stopPosition)) {
                m_findStop = true;
            } else {
                rmt::Matrix transform;
                m_vehicle->m_physics->GetTransform(&transform);
                m_heading.x = transform.m[2][0];
                m_heading.y = transform.m[2][1];
                m_heading.z = transform.m[2][2];
                m_vehicle->m_unk3D0 = 3.4028235e38f;
                m_target->SetPosition(m_stopPosition);
                rmt::Vector scale(m_unk54, 1.0f, 1.0f);
#ifdef PORT
                m_trigger = fn_800C478C(&lbl_80276FD8, 0, 0x20000000, &m_stopPosition, &scale.x);
#else
                m_trigger = fn_800C478C(&lbl_80276FD8, 0, 0x20000000, m_stopPosition, scale,
                                        rmt::Vector(0.0f, 0.0f, 1.0f));
#endif
            }
        }
    }
}

// 0x800BA9D4
void BusDriverAi::GetTarget(DriverTarget* target) {}

// 0x800BA9D8
void BusDriverAi::FindStop() {
    fn_800B29B4(m_vehicle, &m_position);
    rmt::Matrix transform;
    m_vehicle->GetPhysics()->GetTransform(&transform);
    m_heading.x = transform.m[2][0];
    m_heading.y = transform.m[2][1];
    m_heading.z = transform.m[2][2];
    m_best = 0.0f;
    m_candidate = 0;
    rmt::Vector& p = m_position;
    lbl_8026A92C.ForEach(0x8000, CheckStop, this, false, 0, p.x, p.z, 15.0f);
    SetStop(m_candidate);
}

// 0x800BAA90
// NONMATCHING: frame 0x18 smaller (same code otherwise); slot order right but the target has 4 more
// above scale and 0x14 more below the dir temporary
void BusDriverAi::SetStop(SplineCVLocator* stop) {
    if (!IsWaiting()) {
        m_stop = stop;
        if (m_stop) {
            m_lane = m_stop->GetSpline()->m_lane;
            m_splinePos = 1.0f + m_stop->m_index;
            m_stop->GetSpline()->GetPoint(m_splinePos, &m_stopPosition);
            rmt::Vector scale(m_unk54, 1.0f, 1.0f);
#ifdef PORT
            m_trigger = fn_800C478C(&lbl_80276FD8, 0, 0x20000000, &m_stopPosition, &scale.x);
#else
            m_trigger = fn_800C478C(&lbl_80276FD8, 0, 0x20000000, m_stopPosition, scale,
                                    rmt::Vector(0.0f, 0.0f, 1.0f));
#endif
            SetScript("bus");
            m_target->SetPosition(m_stopPosition);
            m_target->m_unk0 = 0.0f;
            m_player->m_driverAi = 0;
            m_atStop = true;
            SetEnabled(true);
        } else {
            NextAction();
        }
    }
}

// 0x800BAC2C
// NONMATCHING: frame 0x10 smaller and the stop parameter is not kept in r30 before the copy
void BusDriverAi::PlaceAt(SplineCVLocator* stop) {
    rmt::Vector position = stop->m_position;
    rmt::Vector next;
    unsigned int index = stop->m_index;
    stop->GetSpline()->GetPoint(1.0f + index, &next);
    rmt::Vector heading;
    heading.Sub(next, position);
    rmt::Matrix transform;
    transform.Identity();
    fn_801A2514(&transform, &heading);
    float r = 0.0f;
    float theta = 0.0f;
    rmt::CartesianToPolar(heading.z, heading.x, &r, &theta);
    theta *= 57.29578f;
    fn_800B2950(m_vehicle, &position, theta);
    SetStop(stop);
}

// 0x800BAD50
// NONMATCHING: frame 0x38 smaller (delta at 0x20 vs 0x5C, point at 0x10 vs 0x44); code otherwise identical
void BusDriverAi::CheckStop(void* context, CellObject* object) {
    BusDriverAi* self = (BusDriverAi*)context;
    SplineCVLocator* stop = (SplineCVLocator*)object->m_object;
    if (self->m_stop == 0 || self->m_stop->GetSpline() != stop->GetSpline()) {
        rmt::Vector tmp;
        rmt::Vector* pd = &tmp;
        const rmt::Vector& b = self->m_position;
        const rmt::Vector& a = stop->m_position;
        pd->x = a.x - b.x;
        pd->y = a.y - b.y;
        pd->z = a.z - b.z;
        float y, x, z;
        x = pd->x;
        y = pd->y;
        z = pd->z;
        float closeness = 1.0f / sqrtf(x * x + y * y + z * z);
        if (x * self->m_heading.x + y * self->m_heading.y + z * self->m_heading.z >
            fn_80103310(150.0f)) {
            rmt::Vector point;
            unsigned int index = stop->m_index;
            if (!stop->GetSpline()->m_lane->GetPoint(1.0f + index, &point) &&
                closeness > self->m_best) {
                self->m_candidate = stop;
                self->m_best = closeness;
            }
        }
    }
}

// 0x800BAEC0
void BusDriverAi::Finish() {
    fn_800C49C0(&lbl_80276FD8, m_trigger);
    m_trigger = -1;
    m_stop = 0;
    DriverAi::Finish();
}

// 0x800BAF10
// @rename 0x800BAF10 __sinit_BusDriverAi_cpp
// @rename 0x801A1F58 Identity__Q23rmt6MatrixFv
