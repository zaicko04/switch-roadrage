#ifndef GAME_HAPTICRENDER_H
#define GAME_HAPTICRENDER_H

#include "game/CUserController.h"

// One force-feedback effect (one controller output point).
// size 0x1C
class HapticEffect {
public:
    HapticEffect(int index)
        : m_active(false), m_unk1(false), m_digital(true), m_index(index), m_output(0), m_intensity(0.0f),
          m_unk10(0.5f), m_time(0.0f), m_unk18(0.0f) {}

    void Set(IRadControllerOutputPoint* output, bool digital) {
        m_active = true;
        m_output = 0;
        m_output = output;
        m_digital = digital;
    }

    void Stop();
    void Update(float dt, float speed);
    void AddForce(float force);

    bool m_active;                          // 0x00
    bool m_unk1;                            // 0x01
    bool m_digital;                         // 0x02
    int m_index;                            // 0x04
    ref<IRadControllerOutputPoint> m_output; // 0x08
    float m_intensity;                      // 0x0C
    float m_unk10;                          // 0x10
    float m_time;                           // 0x14
    float m_unk18;                          // 0x18
};

// Drives the force-feedback effects of one CUserController from game events.
// size 0x18
class HapticRender : public EventListener {
public:
    HapticRender(int index, unsigned int count);
    virtual ~HapticRender();
    virtual void HandleEvent(int id, void* data, unsigned int userData);

    unsigned int GetCount() { return m_count; }
    void StopEffect(unsigned int i) {
        if (i < m_count) {
            if (m_effects[i]) {
                m_effects[i]->Stop();
            }
        }
    }

    void UpdateEffects(float dt, float speed) {
        for (unsigned int i = 0; i < m_count; i++) {
            if (m_effects[i]->m_active) {
                m_effects[i]->Update(dt, speed);
            }
        }
    }

    void StopAll();
    void SetOutput(unsigned int i, IRadControllerOutputPoint* output, bool digital);
    void CreateEffect(unsigned int i);
    void Enable(bool enable);

    // 0x00 EventListener
    bool m_enabled;           // 0x08
    int m_unkC;               // 0x0C
    unsigned int m_count;     // 0x10
    HapticEffect** m_effects; // 0x14
};

#endif
