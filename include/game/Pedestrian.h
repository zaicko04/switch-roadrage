#ifndef GAME_PEDESTRIAN_H
#define GAME_PEDESTRIAN_H

// A walking AI character (vtable 0x80211BDC). The Pedestrian TU is .text 0x8008696C-0x80087A54.

#include "game/Passenger.h"

// TODO(header): the pedestrian voice (an IPedestrianDialog, see game/pedestrianDialog.h)
class PedestrianVoice {
public:
    virtual void AddRef();  // 0x8
    virtual void Release(); // 0xC
};
// end TODO(header)

class tDrawable;

class Pedestrian : public tAIMoveableObject {
public:
    Pedestrian();                                                          // 0x8008696C
    virtual ~Pedestrian();                                                 // 0x800869BC
    virtual void Display();                                                // 0x0C
    virtual void OnCollision(tCollision* collision, const rmt::Vector* pos, float impulse); // 0x30
    virtual bool HandleMessage(unsigned int state, AIMessage* message, int unk);   // 0x68
    virtual void vf6C(unsigned int state) {}                                         // 0x6C
    virtual float vf7C();                                                  // 0x7C
    virtual void vf80();                                                   // 0x80
    virtual void vf84() {}                                                // 0x84

    void Init(const char* name); // 0x80086A3C
    void fn_800874CC();          // reacts to the nearest player car
    float PredictMiss(const rmt::Vector& carPos, const rmt::Vector& velocity, float distance,
                      float& time);

    tDrawable* m_shadow;          // 0x118
    PedestrianVoice* m_voice;     // 0x11C
    unsigned char m_pad120[0x4];
    bool m_unk124;                // 0x124
    unsigned char m_pad125[0xF];
    int m_unk134;                 // 0x134
    float m_unk138;               // 0x138
};

#endif
