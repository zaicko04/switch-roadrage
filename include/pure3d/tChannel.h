#ifndef PURE3D_TCHANNEL_H
#define PURE3D_TCHANNEL_H

// pure3d animation channels (round 15, worker B). One TU: .text 0x80167820-0x8016A570
// (provisional units pure3d/tEulerChannel3DOF.cpp .. pure3d/tSafeEntityCaster_tEntity_.cpp),
// .data 0x80252490-0x80252910 (starts with the 1/n reciprocal table), .sdata2 0x802AB998-0x802AB9B0.
// tVectorChannel's weak dtor (0x80166E18) and vtable (0x80252464) are emitted first by the
// tCameraAnimation TU.
//
// Keyframe channels hold a tTimeIndex (frame number per key, 0xFFFF sentinel after the last
// key) and a parallel value array of numFrames + 1 entries (the last value is duplicated).
#include "radmath/radmath.hpp"
#include "msl/mslconfig"

#include "radmath/quaternion.hpp"

#include "pure3d/tColour.h"

class tChunkFile;
class tEntity;
class tEntityStore;

#include "pure3d/utility.h"

// vtable 0x80252900 { dtor }. size 0xC
class tTimeIndex {
public:
    tTimeIndex(int count, bool temp);                    // 0x80167820
    tTimeIndex(int count, tTimeIndex* src, bool temp);   // 0x80167888 (src NULL: two keys 0, 0xFFFF)
    virtual ~tTimeIndex();                               // 0x80167958
    int FindIndex(int frame, int count);                 // 0x801679D4 binary search (its dead
                                                         // trailing blr is split off as 0x80167A54)
    float GetDelta(float frame, int index);              // 0x80167A58 (frame - key) / span
    unsigned short GetFrame(int index) { return m_frames[index]; }
    // named-temporary shape (tExpressionAnimChannel::GetValue needs it)
    float GetKeyFrame(int index) {
        float f = m_frames[index];
        return f;
    }

    bool m_temp;              // 0x4 allocated from the temporary heap
    unsigned short* m_frames; // 0x8
};

// ---- vector channels ----

// vtable 0x80252464 { dtor, GetValue (pure) }. size 0x4
class tVectorChannel {
public:
    tVectorChannel() {}
    virtual ~tVectorChannel() {}
    virtual void GetValue(float frame, rmt::Vector* out) = 0;
};

// vtable 0x802528D4. size 0xC
class tDynamicVectorChannel : public tVectorChannel {
public:
    tDynamicVectorChannel(int numFrames); // 0x80167AB0
    tDynamicVectorChannel(const tDynamicVectorChannel* src) {
        if (src) {
            m_numFrames = src->m_numFrames;
            m_times = new tTimeIndex(m_numFrames + 1, src->m_times, false);
        } else {
            m_numFrames = 1;
            m_times = new tTimeIndex(2, 0, false);
        }
    }
    // inline: ~tExpressionAnimChannel (0x8016E6B0) inlines it; the out-of-line copy 0x80167B44
    virtual ~tDynamicVectorChannel() { delete m_times; }

    int m_numFrames;     // 0x4
    tTimeIndex* m_times; // 0x8
};

// vtable 0x802528C0 { dtor, GetValue, SetKey }. size 0x10
class tVectorChannel3DOF : public tDynamicVectorChannel {
public:
    tVectorChannel3DOF(int numFrames) : tDynamicVectorChannel(numFrames) {
        m_values = (rmt::Vector*)new char[(m_numFrames + 1) * sizeof(rmt::Vector)];
    }
    tVectorChannel3DOF(const tVectorChannel3DOF* src);                              // 0x80167BD0
    virtual ~tVectorChannel3DOF();                                                  // 0x80167D30
    virtual void GetValue(float frame, rmt::Vector* out);                           // 0x80167E24
    virtual void SetKey(int index, unsigned short frame, const rmt::Vector* value); // 0x80167DD8

    rmt::Vector* m_values; // 0xC
};

// One animated component; the others come from m_default when m_hasDefault.
// vtable 0x80252888 { dtor, GetValue }. size 0x24
class tVectorChannel1DOF : public tDynamicVectorChannel {
public:
    tVectorChannel1DOF(int numFrames) : tDynamicVectorChannel(numFrames) {
        m_values = new float[m_numFrames + 1];
    }
    virtual ~tVectorChannel1DOF();                        // 0x80167F7C
    virtual void GetValue(float frame, rmt::Vector* out); // 0x80168024

    float* m_values;       // 0xC
    int m_hasDefault;      // 0x10 3 when the loader read m_default
    rmt::Vector m_default; // 0x14
    int m_component;       // 0x20 0 = x, 1 = y, 2 = z
};

// vtable 0x8025282C { dtor (weak 0x8016A50C), GetValue }. size 0x10
class tStaticVectorChannel : public tVectorChannel {
public:
    tStaticVectorChannel() {}
    virtual ~tStaticVectorChannel() {}
    virtual void GetValue(float frame, rmt::Vector* out); // 0x80168164

    rmt::Vector m_value; // 0x4
};

// ---- rotation channels ----

// vtable 0x802527E0 { dtor, GetEuler, GetQuaternion, GetMatrix } (all pure). size 0x4
class tRotationChannel {
public:
    tRotationChannel() {}
    virtual ~tRotationChannel();                                  // 0x80168180
    virtual void GetEuler(float frame, rmt::Vector* out) = 0;     // 0xC
    virtual void GetQuaternion(float frame, rmt::Quaternion* out) = 0; // 0x10
    virtual void GetMatrix(float frame, rmt::Matrix* out) = 0;    // 0x14
};

// vtable 0x802527C8. size 0xC
class tDynamicRotationChannel : public tRotationChannel {
public:
    tDynamicRotationChannel(int numFrames) {
        m_numFrames = numFrames;
        m_times = new tTimeIndex(m_numFrames + 1, false);
    }
    tDynamicRotationChannel(const tDynamicRotationChannel* src) {
        if (src) {
            m_numFrames = src->m_numFrames;
            m_times = new tTimeIndex(m_numFrames + 1, src->m_times, false);
        } else {
            m_numFrames = 1;
            m_times = new tTimeIndex(2, 0, false);
        }
    }
    virtual ~tDynamicRotationChannel(); // 0x801681CC

    int m_numFrames;     // 0x4
    tTimeIndex* m_times; // 0x8
};

// vtable 0x802527B0. size 0x10
class tQuaternionChannel : public tDynamicRotationChannel {
public:
    tQuaternionChannel(int numFrames) : tDynamicRotationChannel(numFrames) {
        m_values = 0;
        m_values = (rmt::Quaternion*)new char[(m_numFrames + 1) * sizeof(rmt::Quaternion)];
    }
    virtual ~tQuaternionChannel();                                 // 0x80168258
    virtual void GetEuler(float frame, rmt::Vector* out);          // 0x80168310
    virtual void GetQuaternion(float frame, rmt::Quaternion* out); // 0x80168358
    virtual void GetMatrix(float frame, rmt::Matrix* out);         // 0x80168378
    void Evaluate(float frame, rmt::Quaternion* out);              // 0x801683B4 (slerp)

    rmt::Quaternion* m_values; // 0xC
};

// Keys are packed angles: bits 0-9 x, 10-20 y, 21-31 z (unit 2pi/65536 after scaling).
// vtable 0x8025276C { dtor, GetEuler, GetQuaternion, GetMatrix, SetKey }. size 0x10
class tEulerChannel3DOF : public tDynamicRotationChannel {
public:
    tEulerChannel3DOF(int numFrames) : tDynamicRotationChannel(numFrames) {
        m_values = 0;
        m_values = new unsigned int[m_numFrames + 1];
    }
    tEulerChannel3DOF(const tEulerChannel3DOF* src);                                // 0x801684DC
    virtual ~tEulerChannel3DOF();                                                   // 0x8016861C
    virtual void GetEuler(float frame, rmt::Vector* out);                           // 0x8016870C
    virtual void GetQuaternion(float frame, rmt::Quaternion* out);                  // 0x8016872C
    virtual void GetMatrix(float frame, rmt::Matrix* out);                          // 0x80168770
    virtual void SetKey(int index, unsigned short frame, const unsigned int* value); // 0x801686D4
    void Evaluate(float frame, rmt::Vector* out);                                   // 0x801687B4

    unsigned int* m_values; // 0xC
};

// vtable 0x8025272C. size 0x24
class tEulerChannel1DOF : public tDynamicRotationChannel {
public:
    tEulerChannel1DOF(int numFrames) : tDynamicRotationChannel(numFrames) {
        m_values = 0;
        m_values = new unsigned short[m_numFrames + 1];
    }
    virtual ~tEulerChannel1DOF();                                  // 0x801689D0
    virtual void GetEuler(float frame, rmt::Vector* out);          // 0x80168A88
    virtual void GetQuaternion(float frame, rmt::Quaternion* out); // 0x80168AA8
    virtual void GetMatrix(float frame, rmt::Matrix* out);         // 0x80168AEC
    void Evaluate(float frame, rmt::Vector* out);                  // 0x80168B30

    unsigned short* m_values; // 0xC
    int m_hasDefault;         // 0x10
    rmt::Vector m_default;    // 0x14
    int m_component;          // 0x20
};

// vtable 0x802526C8 { dtor (weak 0x8016A4B0), ... }. size 0x14
class tStaticQuaternionChannel : public tRotationChannel {
public:
    tStaticQuaternionChannel() {}
    virtual ~tStaticQuaternionChannel() {}
    virtual void GetEuler(float frame, rmt::Vector* out);          // 0x80168CCC
    virtual void GetQuaternion(float frame, rmt::Quaternion* out); // 0x80168CF4
    virtual void GetMatrix(float frame, rmt::Matrix* out);         // 0x80168D18

    rmt::Quaternion m_value; // 0x4
};

// vtable 0x80252688 { dtor (weak 0x8016A454), ... }. size 0x10
class tStaticEulerChannel : public tRotationChannel {
public:
    tStaticEulerChannel() {}
    virtual ~tStaticEulerChannel() {}
    virtual void GetEuler(float frame, rmt::Vector* out);          // 0x80168D3C
    virtual void GetQuaternion(float frame, rmt::Quaternion* out); // 0x80168D58
    virtual void GetMatrix(float frame, rmt::Matrix* out);         // 0x80168D8C

    rmt::Vector m_value; // 0x4
};

// ---- colour / visibility / entity channels ----

// vtable 0x8025263C { dtor, SetFrame (weak), SetValue (weak), GetValue }. size 0x14
class tColourChannel {
public:
    tColourChannel(int numFrames, bool temp);                    // 0x80168DC0
    tColourChannel(const tColourChannel* src, bool temp);        // 0x80168EF4
    virtual ~tColourChannel();                                   // 0x801690C0
    virtual void SetFrame(int index, unsigned short frame) { m_times->m_frames[index] = frame; }
    virtual void SetValue(int index, tColour* value) { m_values[index] = *value; }
    virtual void GetValue(float frame, tColour* out);            // 0x8016917C

    bool m_temp;         // 0x4
    int m_numFrames;     // 0x8
    tTimeIndex* m_times; // 0xC
    tColour* m_values;   // 0x10
};

// vtable 0x802525FC { dtor }. size 0x1C
class tVisibilityChannel {
public:
    tVisibilityChannel();                        // 0x8016A00C
    void SetUID(unsigned long long uid);         // 0x8016A038
    unsigned long long GetUID() { return m_uid; }
    void SetVisible(short visible);              // 0x8016A044
    void SetNumFrames(int count);                // 0x8016A060
    void SetFrame(int index, int frame);         // 0x8016A098
    int GetFrame(int index);                     // 0x8016A0A8
    virtual ~tVisibilityChannel();               // 0x8016A0B8

    int m_unk4;               // 0x4
    unsigned long long m_uid; // 0x8
    bool m_visible;           // 0x10
    int m_numFrames;          // 0x14
    int* m_frames;            // 0x18
};

// Entity swap channel (no RTTI; name assumed). size 0xC
class tEntityChannel {
public:
    tEntityChannel(int numFrames) {
        m_numFrames = numFrames;
        m_times = new tTimeIndex(m_numFrames + 1, false);
        m_values = new tEntity*[m_numFrames + 1];
    }
    ~tEntityChannel();                                                // 0x8016A118
    void GetValue(float frame, tEntity** out);                        // 0x8016A1F0
    static tEntityChannel* Load(tChunkFile* file, tEntityStore* store); // 0x8016A250 (chunk 0x42A0)

    int m_numFrames;     // 0x0
    tTimeIndex* m_times; // 0x4
    tEntity** m_values;  // 0x8 referenced (AddRef'd)
};

// ---- loaders ----

// No vtable. Chunk 0x4702 header, channels 0x4800 (1DOF), 0x4801 (3DOF), 0x4804 (static).
class tVectorChannelLoader {
public:
    tVectorChannel* Load(tChunkFile* file);        // 0x8016935C
    bool CheckChunkID(unsigned int id);            // 0x80169444
    tVectorChannel* LoadChannel(tChunkFile* file); // 0x80169474

    int m_version; // 0x0
};

// vtable 0x80252620 { Load }. Channels 0x4802 (euler 1DOF), 0x4803 (euler 3DOF), 0x4805 (static
// euler), 0x4806 (quaternion), 0x4807 (static quaternion).
class tRotationChannelLoader {
public:
    virtual tRotationChannel* Load(tChunkFile* file); // 0x80169828
    bool CheckChunkID(unsigned int id);               // 0x80169910
    tRotationChannel* LoadChannel(tChunkFile* file);  // 0x80169940

    int m_version; // 0x4
};

// No vtable. Chunk 0x4216.
class tColourChannelLoader {
public:
    tColourChannel* Load(tChunkFile* file, bool temp); // 0x80169EDC
};

#endif
