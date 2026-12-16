#ifndef GAME_TWORLDOBJECTCOLLISIONSOUND_H
#define GAME_TWORLDOBJECTCOLLISIONSOUND_H

// The world-object collision sounds and the pool of sound players that plays them.
// Real TU: src/pure3d/tWorldObjectPrimaryCollisionSound.cpp, .text 0x8006F614-0x80070364.
#include "radmath/radmath.hpp"

#include "pure3d/tEntity.h"

#include "game/soundPlayer.h" // ISoundPlayer (LevelSound::CreateSoundPlayer), radSoundVector


// One pooled sound player (size 0x10).
struct CollisionSoundSlot {
    CollisionSoundSlot() : m_player(0), m_hash(0), m_time(0) {}
    ~CollisionSoundSlot() {
        if (m_player) {
            m_player->Release();
            m_player = 0;
        }
    }
    void Play(const rmt::Vector* position, bool primary, float impulse); // 0x8006F614
    void Play(unsigned int hash, const rmt::Vector* position, bool primary, float impulse) {
        m_hash = hash;
        Play(position, primary, impulse);
    }

    ISoundPlayer* m_player;        // 0x0
    unsigned int m_hash;           // 0x4 name hash of the sound to play
    bool m_primary;                // 0x8
    unsigned int m_time;           // 0xC
};

// vtable 0x8020F394. A named collision sound (the hash of "<name>Player").
class tWorldObjectCollisionSound : public tEntity {
public:
    tWorldObjectCollisionSound(const char* name) : m_slot(0) { fn_80146EEC(this, name); }
    virtual ~tWorldObjectCollisionSound() {}
    virtual void vf0C() = 0;
    virtual void vf10() = 0;
    virtual void Reset() = 0; // 0x14

    void Play(int player, const rmt::Vector* position, float impulse); // 0x8006FF48

    CollisionSoundSlot* m_slot; // 0x10 the slot that played it last
    unsigned int m_unk14;       // 0x14
    unsigned int m_hash;        // 0x18
};

// vtable 0x8020F37C, size 0x20.
class tWorldObjectPrimaryCollisionSound : public tWorldObjectCollisionSound {
public:
    tWorldObjectPrimaryCollisionSound(const char* name);
    virtual ~tWorldObjectPrimaryCollisionSound();
    virtual void vf0C();
    virtual void vf10();
    virtual void Reset();

    unsigned int m_unk1C; // 0x1C
};

// vtable 0x8020F324, size 0x28: one of three random hit sounds ("plastic", "metal", "tinny").
class tWorldObjectSecondaryCollisionSound : public tWorldObjectCollisionSound {
public:
    tWorldObjectSecondaryCollisionSound(const char* name);
    virtual ~tWorldObjectSecondaryCollisionSound();
    virtual void vf0C();
    virtual void vf10();
    virtual void Reset();

    // m_hash (0x18) and these are its three hashes, indexed as (&m_hash)[i].
    unsigned int m_hashes[2]; // 0x1C
    unsigned int m_unk24;     // 0x24

    unsigned int* GetHashes() { return &m_hash; }
};

// The pool of collision sound players (size 0x30), CSoundWrapper::m_collisionSounds.
class CollisionSoundPlayer {
public:
    enum { kNumSlots = 10 };
    CollisionSoundPlayer();  // 0x8006F7C0
    ~CollisionSoundPlayer(); // 0x8006FA04
    void PlayPrimary(unsigned long long uid, float impulse, const rmt::Vector* position); // 0x8006FAD0
    void Play(tWorldObjectCollisionSound* sound, const rmt::Vector* position, float impulse);
    void PlaySecondary(const rmt::Vector* position, float impulse); // 0x8006FC60

    CollisionSoundSlot* m_slots[kNumSlots];          // 0x0
    tWorldObjectPrimaryCollisionSound* m_primary;     // 0x28
    tWorldObjectSecondaryCollisionSound* m_secondary; // 0x2C
};

#endif
