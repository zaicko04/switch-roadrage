#include "game/CUserController.h"
#include "game/HapticRender.h"

// TODO(header): MSL C library
extern "C" int strcmp(const char* a, const char* b);

// TODO(header): IButtonMapper (game/IButtonMapper.h has the same slots; redeclared because
// game/CMapper.h / game/CMappable.h carry a conflicting CUserController stand-in)
class IButtonMapper {
public:
    virtual int fn_80006FFC(int unk) = 0;
    virtual int SetTarget(CMappable* target) = 0;
    virtual int AddMapping(int from, int to) = 0;
    virtual int fn_800070AC(int to) = 0;
    virtual int fn_80007058(int from) = 0;
    virtual int Reset() = 0;
};

// TODO(header): CMapper (game/CMapper.h needs: inline ctor below, m_unk1A4 is a bool,
// m_next at 0x1AC, and fn_80007194 / fn_800071C4 take two ints)
struct CMapperEntry {
    int from; // 0x0
    int to;   // 0x4
};

class CMapper : public IButtonMapper, public IButtonedObject {
public:
    CMapper() : m_enabled(false), m_next(0) { Reset(); }
    virtual int fn_80006FFC(int unk);
    virtual int SetTarget(CMappable* target);
    virtual int AddMapping(int from, int to);
    virtual int fn_800070AC(int to);
    virtual int fn_80007058(int from);
    virtual int Reset() {
        m_count = 0;
        return m_count;
    }
    virtual ~CMapper();
    virtual int OnButton(int controllerId, int buttonId, float value);

    bool IsEnabled() { return m_enabled; }
    CMapper* GetNext() { return m_next; }
    void fn_80007194(int controllerId, int unk);
    void fn_800071C4(int controllerId, int unk);

    int m_unk8;              // 0x08
    CMappable* m_target;     // 0x0C
    CMapperEntry m_map[50];  // 0x10
    int m_count;             // 0x1A0
    bool m_enabled;          // 0x1A4
    int m_mask;              // 0x1A8
    CMapper* m_next;         // 0x1AC
};

// TODO(header): CMappable (only the vtable slot used here; LoadMappings sits at 0x28)
class CMappable {
public:
    virtual void vf08();
#ifdef PORT
    virtual void port_dtor_slot_vf08(); // GCC's second destructor slot
#endif
#ifndef PORT // CodeWarrior's embedded secondary vtable groups (not in GCC's layout)
    virtual void vf0C();
    virtual void vf10();
    virtual void vf14();
    virtual void vf18();
    virtual void vf1C();
    virtual void vf20();
#endif
    virtual void vf24();
    virtual void LoadMappings(CUserController* controller, IButtonMapper* mapper);
};

// TODO(header): CUserInputButton (game/CUserInputButton.h: m_unk20 must be
// ref<IRadControllerInputPoint>, plus the inline methods below)
class CUserInputButton {
public:
    CUserInputButton(int index)
        : m_active(false), m_value(0.0f), m_unkC(0.0f), m_max(1.0f), m_min(0.0f), m_deadZone(0.0f),
          m_index(index), m_input(0) {}
    virtual ~CUserInputButton();

    void Init(IRadControllerInputPoint* input, float min) {
        m_input = 0;
        m_active = true;
        m_input = input;
        m_max = 1.0f;
        m_min = min;
        m_input->SetRange(m_min, m_max);
        if (m_min == -1.0f && m_max == 1.0f) {
            m_deadZone = 0.33f;
        }
    }
    void Reset() {
        m_active = false;
        m_input = 0;
    }
    ref<IRadControllerInputPoint> GetInputPoint() { return m_input; }
    bool IsAnalog() { return m_max == 1.0f && m_min == -1.0f; }
    bool IsPressed() { return m_value != 0.0f; }

    bool Update();

    bool m_active;                          // 0x04
    float m_value;                          // 0x08
    float m_unkC;                           // 0x0C
    float m_max;                            // 0x10
    float m_min;                            // 0x14
    float m_deadZone;                       // 0x18
    int m_index;                            // 0x1C
    ref<IRadControllerInputPoint> m_input;  // 0x20
};

// 0x8000720C
CUserInputButton::~CUserInputButton() {}

// TODO(header): radcore string (created by fn_801E29A8)
struct IRadString : IRefCount {
    virtual void vf10() = 0;
    virtual void vf14() = 0;
    virtual void vf18() = 0;
    virtual void vf1C() = 0;
    virtual void vf20() = 0;
    virtual void vf24() = 0;
    virtual void vf28() = 0;
    virtual void vf2C() = 0;
    virtual void Copy(const char* s) = 0; // 0x30
    virtual void vf34() = 0;
    virtual void vf38() = 0;
    virtual void vf3C() = 0;
    virtual void vf40() = 0;
    virtual void vf44() = 0;
    virtual void vf48() = 0;
    virtual void vf4C() = 0;
    virtual void vf50() = 0;
    virtual void ToUpper() = 0;                // 0x54
    virtual bool Matches(const char* pattern) = 0; // 0x58
};

// Event payloads
struct EventPlayer {
    unsigned char m_pad0[0x114]; // 0x0
    int m_playerId;              // 0x114
};

struct EventButtons {
    unsigned int m_unk0; // 0x0
    unsigned int m_unk4; // 0x4
};

struct VehicleState {
    float GetSpeed() { return m_speed; }
    unsigned char m_pad0[0xC8]; // 0x0
    float m_speed;              // 0xC8
};

struct PlayerSlotObj {
    VehicleState* GetVehicle() { return m_vehicle; }
    unsigned char m_pad0[0x11C]; // 0x0
    VehicleState* m_vehicle;     // 0x11C
};

struct PlayerSlot {
    PlayerSlotObj* GetObj() { return m_unkC; }
    unsigned char m_pad0[0xC]; // 0x0
    PlayerSlotObj* m_unkC;     // 0xC
    unsigned char m_pad10[0x20];
};

struct EventCollision {
    unsigned char m_pad0[0x14]; // 0x0
    float m_force;              // 0x14
};

struct EventSurface {
    unsigned int m_unk0; // 0x0
    int m_surface;       // 0x4
};

struct LandObj {
    unsigned char m_pad0[0xB4]; // 0x0
    float m_unkB4;              // 0xB4
};

struct EventLand {
    unsigned char m_pad0[0x128]; // 0x0
    LandObj* m_unk128;           // 0x128
};

// Other units (not named yet)
extern "C" void fn_80010BF0(void* mgr, EventListener* listener, int event, int unk);
extern "C" void fn_80010F80(void* mgr, int event, int data);
extern "C" unsigned int fn_800142AC(void* self);
extern "C" int fn_80017948(void* self, int i);
extern "C" void fn_801E29A8(IRadString** out, int unk);

extern unsigned char lbl_80269D84[];
extern unsigned char lbl_80269D14[];
extern unsigned char lbl_80269DA4[];
extern PlayerSlot lbl_8026AA48[];

static inline PlayerSlot* GetPlayerSlot(int i) { return &lbl_8026AA48[i]; }

// "Controller\Rumble" tweakables
float lbl_80203314[5] = {3.0f, 5.0f, 7.0f, 6.0f}; // Pavement
float lbl_802A04C0 = 30.0f;                        // Rolling Friction Speed Scale
float lbl_802A04C4 = 2.0f;                         // Land Intensity
float lbl_802A04C8 = 160.0f;                       // Time Scale
float lbl_802A04CC = 120.0f;                       // Force Scale
float lbl_802A04D0 = 0.5f;                         // Force Decay / Sec
static bool lbl_802A8C48;

inline float Fabs(float f) {
    int i = *(int*)&f & 0x7FFFFFFF;
    return *(float*)&i;
}

inline bool Epsilon(float v, float c, float e) {
    return v >= c - e && v <= c + e;
}

// @rename 0x8000946C @4@HandleEvent__15CUserControllerFiPvUi
// @rename 0x80009474 @4@__dt__15CUserControllerFv
// @rename 0x8000947C __as__31ref<24IRadControllerInputPoint>FP24IRadControllerInputPoint
// @rename 0x800094F8 __dt__17ref<10IRadString>Fv
// @rename 0x80009568 __as__32ref<25IRadControllerOutputPoint>FP25IRadControllerOutputPoint
// @rename 0x800095E4 GetInputPoint__16CUserInputButtonFv

// 0x80007290
int CUserController::OnButton(int controllerId, int buttonId, float value) {
    for (CMapper* m = m_mappers; m; m = m->GetNext()) {
        if (m->IsEnabled()) {
            m->OnButton(controllerId, buttonId, value);
        }
    }
    return 0;
}

// 0x8000731C
void CUserController::fn_8000731C(int unk) {
    for (CMapper* m = m_mappers; m; m = m->GetNext()) {
        if (m->IsEnabled()) {
            m->fn_80007194(m_index, unk);
        }
    }
    fn_80010F80(lbl_80269D84, 0x3e, m_index);
}

// 0x8000739C
void CUserController::fn_8000739C(int unk) {
    for (CMapper* m = m_mappers; m; m = m->GetNext()) {
        if (m->IsEnabled()) {
            m->fn_800071C4(m_index, unk);
        }
    }
    fn_80010F80(lbl_80269D84, 0x3d, m_index);
}

// 0x8000741C
void CUserController::fn_8000741C(int mask) {
    for (CMapper* m = m_mappers; m; m = m->m_next) {
        if (mask & m->m_mask) {
            m->m_enabled = true;
        } else {
            m->m_enabled = false;
        }
    }
}

// 0x80007454
CUserController::CUserController(int index)
    : m_unkC(-1), m_index(index), m_unk28(false), m_haptic(0), m_numInputs(0), m_paused(false),
      m_pauseChanged(false) {
    m_mappers = 0;
    RegisterEvents(m_index);
}

// 0x80007514
void CUserController::Pause() {
    if (!m_paused) {
        if (!m_paused) {
            m_pauseChanged = true;
        }
        m_paused = true;
    }
}

// 0x80007538
void CUserController::Resume() {
    if (m_paused) {
        if (m_paused) {
            m_pauseChanged = true;
        }
        m_paused = false;
    }
}

// 0x8000755C
void CUserController::Init() {
    unsigned int j;
    unsigned int i;
    m_buttons.reserve(0x22);
    for (i = 0; i < 0x22; i++) {
        CUserInputButton* b = new CUserInputButton(i);
        m_buttons.push_back(b);
    }
    m_haptic = new HapticRender(m_index, 2);
    for (j = 0; j < m_haptic->GetCount(); j++) {
        m_haptic->CreateEffect(j);
    }
}

// 0x80007684
void CUserController::SetConnected(bool connected) {
    if (connected) {
        if (fn_800142AC(lbl_80269D14) & 0x13f0) {
            m_unk28 = false;
            for (int i = 0; i < 2; i++) {
                if (m_index == fn_80017948(lbl_80269DA4, i)) {
                    m_unk28 = true;
                    m_unkC = i;
                    return;
                }
            }
        } else {
            m_unk28 = connected;
        }
    } else {
        m_unkC = -1;
        m_unk28 = connected;
    }
}

// 0x8000773C
void CUserController::SetController(IRadController* controller) {
    SetConnected(true);
    m_controller = controller;
    ref<IRadControllerInputPoint> input;
    unsigned int n = m_controller->GetNumberOfInputPoints();
    m_numInputs = 0;
    while (m_numInputs < n) {
        input = m_controller->GetInputPointByIndex(m_numInputs);
        CUserInputButton* b = m_buttons[m_numInputs];
        ref<IRadString> name;
        fn_801E29A8(&name, 0);
        name->Copy(input->GetName());
        name->ToUpper();
        if (name->Matches("*AXIS*") || name->Matches("*STICK*") || name->Matches("*ROT*")) {
            b->Init(input, -1.0f);
        } else {
            b->Init(input, 0.0f);
        }
        m_numInputs++;
        input = 0;
    }
    unsigned int numOutputs = m_controller->GetNumberOfOutputPoints();
    ref<IRadControllerOutputPoint> output;
    if (numOutputs) {
        for (unsigned int i = 0; i < numOutputs; i++) {
            output = m_controller->GetOutputPointByIndex(i);
            if (output) {
                m_haptic->SetOutput(i, output, strcmp(output->GetType(), "Digital") == 0);
            }
            output = 0;
        }
    }
    char unused[0x2C]; // TODO: frame space of the original (inline slots, source unknown)
}

// 0x80007BFC
void CUserController::ReleaseController() {
    SetConnected(false);
    m_controller = 0;
    for (unsigned int i = 0; i < m_numInputs; i++) {
        m_buttons[m_numInputs]->Reset();
    }
    m_haptic->StopAll();
}

// 0x80007CC8
void HapticRender::StopAll() {
    for (unsigned int i = 0; i < GetCount(); i++) {
        StopEffect(i);
    }
}

// 0x80007D3C
void HapticRender::SetOutput(unsigned int i, IRadControllerOutputPoint* output, bool digital) {
    if (i < m_count && m_effects[i]) {
        m_effects[i]->Set(output, digital);
    }
}

// 0x80007DBC
void HapticRender::CreateEffect(unsigned int i) {
    if (i < m_count) {
        m_effects[i] = new HapticEffect(i);
    }
}

// 0x80007E70
HapticRender::HapticRender(int index, unsigned int count) : m_enabled(true), m_unkC(index), m_count(count), m_effects(0) {
    m_effects = new HapticEffect*[m_count];
    for (unsigned int i = 0; i < m_count; i++) {
        m_effects[i] = 0;
    }
}

// 0x80007F24
HapticRender::~HapticRender() {
    StopAll();
    for (unsigned int i = 0; i < m_count; i++) {
        if (m_effects[i]) {
            delete m_effects[i];
            m_effects[i] = 0;
        }
    }
    delete[] m_effects;
}

// 0x80008044
void CUserController::EnableHaptics(bool enable) {
    if (m_haptic) {
        m_haptic->Enable(enable);
    }
}

// 0x80008070
bool CUserController::HapticsEnabled() {
    if (m_haptic) {
        return m_haptic->m_enabled;
    }
    return false;
}

// 0x8000808C
void HapticRender::Enable(bool enable) {
    if (!enable && m_enabled) {
        StopAll();
    } else if (enable && !m_enabled) {
        StopAll();
    }
    m_enabled = enable;
}

// 0x80008178
void HapticEffect::Stop() {
    if (m_active) {
        m_intensity = 0.0f;
        m_time = 0.0f;
        m_unk18 = 0.0f;
        m_output->SetGain(0.0f);
    }
}

// 0x800081C4
// NONMATCHING: frame/stack-slot differences in the event switch
void CUserController::HandleEvent(int id, void* data, unsigned int unk) {
    if (m_haptic) {
        switch (id) {
        case 0xa: {
            EventPlayer* p = *(EventPlayer**)data;
            if (p && fn_80017948(lbl_80269DA4, p->m_playerId) == m_index) {
                m_haptic->HandleEvent(id, data, unk);
            }
            break;
        }
        case 0x12:
            if (fn_80017948(lbl_80269DA4, (*(EventPlayer**)data)->m_playerId) == m_index) {
                m_haptic->HandleEvent(id, data, unk);
            }
            break;
        case 0x13:
        case 0x14:
            if (fn_80017948(lbl_80269DA4, ((EventPlayer*)data)->m_playerId) == m_index) {
                m_haptic->HandleEvent(id, data, unk);
            }
            break;
        case 0x1: {
            EventButtons* b = (EventButtons*)data;
            if ((b->m_unk0 & 0x10) && (b->m_unk4 & 0x20)) {
                for (int i = 0; i < 2; i++) {
                    if (fn_80017948(lbl_80269DA4, i) == m_index) {
                        m_unkC = i;
                        m_haptic->m_unkC = i;
                        break;
                    }
                }
            }
            if (b->m_unk0 & 0x480c) {
                for (int i = 0; i < 2; i++) {
                    if (fn_80017948(lbl_80269DA4, i) == m_index) {
                        if (!m_paused) {
                            m_pauseChanged = true;
                        }
                        break;
                    }
                }
            }
        }
        case 0x18:
        case 0x1c:
        case 0x2c:
        case 0x39:
        case 0x50:
        case 0x51:
            m_haptic->HandleEvent(id, data, unk);
            break;
        }
    }
}

// 0x80008414
// NONMATCHING: original has a dead lis/addi of the TU .data base (probably empty radDbgWatch* inlines with string args)
void CUserController::RegisterEvents(int index) {
    fn_80010BF0(lbl_80269D84, this, 0xa, index);
    fn_80010BF0(lbl_80269D84, this, 0x9, index);
    fn_80010BF0(lbl_80269D84, this, 0x12, index);
    fn_80010BF0(lbl_80269D84, this, 0x13, index);
    fn_80010BF0(lbl_80269D84, this, 0x14, index);
    fn_80010BF0(lbl_80269D84, this, 0x1, index);
    fn_80010BF0(lbl_80269D84, this, 0x18, index);
    fn_80010BF0(lbl_80269D84, this, 0x1c, index);
    fn_80010BF0(lbl_80269D84, this, 0x39, index);
    fn_80010BF0(lbl_80269D84, this, 0x51, index);
    fn_80010BF0(lbl_80269D84, this, 0x50, index);
    fn_80010BF0(lbl_80269D84, this, 0x2c, index);
}

// 0x80008604
// NONMATCHING: register allocation / scheduling differences in the surface and collision cases
void HapticRender::HandleEvent(int id, void* data, unsigned int unk) {
    switch (id) {
    case 0xa:
        for (unsigned int i = 0; i < m_count; i++) {
            m_effects[i]->AddForce(((EventCollision*)data)->m_force / m_count);
        }
        break;
    case 0x12: {
        float* f = &lbl_80203314[((EventSurface*)data)->m_surface];
        for (unsigned int i = 0; i < m_count; i++) {
            m_effects[i]->AddForce(*f);
        }
        break;
    }
    case 0x14: {
        float f = ((EventLand*)data)->m_unk128->m_unkB4 * lbl_802A04C4;
        for (unsigned int i = 0; i < m_count; i++) {
            m_effects[i]->AddForce(f);
            m_effects[i]->m_unk1 = false;
        }
        break;
    }
    case 0x13:
        for (unsigned int i = 0; i < m_count; i++) {
            m_effects[i]->m_unk1 = true;
        }
        break;
    case 0x1: {
        EventButtons* b = (EventButtons*)data;
        if ((b->m_unk0 & 0x10) && (b->m_unk4 & 0x20)) {
            for (unsigned int i = 0; i < m_count; i++) {
                m_effects[i]->AddForce(lbl_80203314[0]);
            }
        } else if ((b->m_unk0 & 0x20) && (b->m_unk4 & 0x200)) {
            for (unsigned int i = 0; i < m_count; i++) {
                if (i < m_count && m_effects[i]) {
                    m_effects[i]->Stop();
                }
            }
        } else if ((b->m_unk0 & 0x20) && (b->m_unk4 & 0x40)) {
            for (unsigned int i = 0; i < m_count; i++) {
                if (i < m_count && m_effects[i]) {
                    m_effects[i]->Stop();
                }
            }
        } else if (b->m_unk4 & 0x480c) {
            lbl_802A8C48 = false;
            for (unsigned int i = 0; i < m_count; i++) {
                if (i < m_count && m_effects[i]) {
                    m_effects[i]->Stop();
                }
            }
        }
        break;
    }
    case 0x2c:
    case 0x39:
    case 0x50:
    case 0x51:
        lbl_802A8C48 = true;
        for (unsigned int i = 0; i < m_count; i++) {
            if (i < m_count && m_effects[i]) {
                m_effects[i]->Stop();
            }
        }
        break;
    }
}

// 0x80008A0C
void HapticEffect::Update(float dt, float speed) {
    char unused[0x4]; // TODO: frame space of the original (inline slots, source unknown)
    if (m_time > 0.0f) {
        m_time -= dt;
        if (m_time > 0.0f && !lbl_802A8C48) {
            m_output->SetGain(m_intensity);
            float decay = dt * (m_intensity * lbl_802A04D0);
            m_intensity -= decay;
        } else {
            m_time = 0.0f;
            m_output->SetGain(0.0f);
        }
    } else {
        m_time = 0.0f;
    }
}

// 0x80008AC8
// NONMATCHING: frame 8 bytes too small (one missing inline level)
void HapticEffect::AddForce(float force) {
    if (fn_800142AC(lbl_80269D14) & 0x20) {
        float f = Fabs(force);
        m_time += f / lbl_802A04C8;
        m_intensity += f / lbl_802A04CC;
        m_intensity = (1.0f < m_intensity) ? 1.0f : m_intensity;
    }
}

// 0x80008B6C
void CUserController::Update(float dt) {
    HapticRender* h = m_haptic;
    if (h && h->m_enabled && h->m_unkC < 2 && (fn_800142AC(lbl_80269D14) & 0x3b0)) {
        PlayerSlotObj* p = GetPlayerSlot(h->m_unkC)->GetObj();
        if (p) {
            float speed = p->GetVehicle()->GetSpeed();
            speed /= lbl_802A04C0;
            h->UpdateEffects(dt, speed);
        }
    }
}

// 0x80008C5C
// NONMATCHING: block ordering / register allocation in the pressed-state test
bool CUserController::Poll() {
    bool changed = false;
    if (m_pauseChanged && (fn_800142AC(lbl_80269D14) & 0x5bec)) {
        if (m_paused) {
            fn_8000739C(fn_800142AC(lbl_80269D14));
        } else {
            fn_8000731C(fn_800142AC(lbl_80269D14));
        }
        m_pauseChanged = false;
    }
    for (unsigned int i = 0; i < m_numInputs; i++) {
        CUserInputButton* b = m_buttons[i];
        bool wasPressed = b->IsPressed();
        if (b->Update()) {
            changed = true;
            if (fn_800142AC(lbl_80269D14) & 0x584c) {
                if (b->IsAnalog() || wasPressed != b->IsPressed()) {
                    float v;
                    if (b->IsAnalog()) {
                        v = b->m_value;
                    } else {
                        v = b->IsPressed() ? 1.0f : 0.0f;
                    }
                    OnButton(m_index, b->m_index, v);
                }
            } else {
                OnButton(m_index, b->m_index, b->m_value);
            }
        }
    }
    return changed;
}

// 0x80008E5C
// NONMATCHING: frame 8 bytes too small and i/b registers swapped
void CUserController::ForceUpdate() {
    for (unsigned int i = 0; i < m_numInputs; i++) {
        CUserInputButton* b = m_buttons[i];
        b->Update();
        float v = b->m_value;
        int idx = b->m_index;
        OnButton(m_index, idx, v);
    }
}

// 0x80008EEC
// NONMATCHING: float scheduling / register differences
bool CUserInputButton::Update() {
    float old = m_value;
    m_value = m_input->GetCurrentValue(0);
    if (Epsilon(m_value, 0.0f, m_deadZone)) {
        m_value = 0.0f;
    }
    float sign = 0.0f;
    if (m_value < sign) {
        sign = -1.0f;
    } else if (m_value > sign) {
        sign = 1.0f;
    }
    float v = (Fabs(m_value) - m_deadZone) * (1.0f / (1.0f - m_deadZone)) * sign;
    bool changed = !Epsilon(old, v, 0.05f);
    if (changed) {
        m_value = v;
    } else {
        m_value = old;
    }
    return changed;
}

// 0x80009024
void CUserController::AddMapper(CMappable* target) {
    CMapper* m = new CMapper();
    CMapper* first = m_mappers; // TODO: unused; stands in for the original's extra stack slot (source unknown)
    m->SetTarget(target);
    m->fn_80006FFC((int)this);
    if (m_mappers) {
        CMapper* p;
        for (p = m_mappers; p && p->m_next; p = p->m_next) {
        }
        p->m_next = m;
    } else {
        m_mappers = m;
    }
}

// 0x80009124
void CUserController::LoadMappings() {
    for (CMapper* m = m_mappers; m; m = m->m_next) {
        m->m_target->LoadMappings(this, m);
    }
}

// 0x80009184
// NONMATCHING: prev/cur registers swapped (r5/r6)
void CUserController::RemoveMapper(CMappable* target) {
    CMapper* prev = 0;
    for (CMapper* m = m_mappers; m; m = m->m_next) {
        if (m->m_target == target) {
            if (prev) {
                prev->m_next = m->m_next;
            } else {
                m_mappers = m->m_next;
            }
            delete m;
            return;
        }
        prev = m;
    }
}

// 0x80009208
CUserController::~CUserController() {
    CMapper* m = m_mappers;
    while (m) {
        CMapper* cur = m;
        m = m->m_next;
        delete cur;
    }
    if (m_haptic) {
        delete m_haptic;
        m_haptic = 0;
    }
}

// 0x80009328
bool CUserController::AddMapping(const char* name, int to, IButtonMapper* mapper) {
    int i = FindButton(name);
    if (i >= 0) {
        mapper->AddMapping(i, to);
        return true;
    }
    return false;
}

// 0x80009398
int CUserController::FindButton(const char* name) {
    for (unsigned int i = 0; i < m_buttons.size(); i++) {
        CUserInputButton* button = m_buttons[i]; // TODO: unused; stands in for the original's extra stack slot (source unknown)
        if (m_buttons[i]->m_active) {
            if (strcmp(name, m_buttons[i]->GetInputPoint()->GetName()) == 0) {
                return i;
            }
        }
    }
    return -1;
}
