#ifndef PURE3D_TFRAMECONTROLLER_H
#define PURE3D_TFRAMECONTROLLER_H

// pure3d frame controllers: drive a tAnimation's current frame over time.
// The frame controller TU (provisional unit pure3d/tFrameControllerLoader.cpp) is .text
// 0x80164B58-0x80166CBC (+ __sinit 0x80166C80), .data 0x80251878-0x8025220C,
// .sdata 0x802A5EE8-0x802A6008.
//
// vtables:
//   tFrameController          0x80251EB0 { dtor 0x80164BE4, 7 pure slots }
//   tAnimationFrameController 0x80251E70 { dtor 0x80164CC0, 13 pure slots }
//   tSimpleFrameController    0x80251E30 (slots 0x20, 0x24, 0x38 pure)
//   tBlendFrameController     0x80251DA4 (slots 0x20, 0x38, 0x44, 0x48 pure)
//   tFrameControllerLoader    0x80251CD0 (chunk 0x4520)
// Slot names follow the behaviour (Advance scales the time step by 0.001 * frame rate).
#include "pure3d/tEntity.h"
#include "pure3d/tChunkHandler.h"

class tAnimation;
class tChunkFile;
class tEntityStore;

class tFrameController : public tEntity {
public:
    tFrameController() {}
    tFrameController(const tFrameController& c) { SetNameObject(*(const tName*)&c); }
    virtual ~tFrameController() {}                                 // 0x08 0x80164BE4 (weak)
    virtual void Advance(float deltaTime, bool update = true) = 0; // 0x0C deltaTime in ms
    virtual void SetRelativeSpeed(float speed) = 0;                // 0x10
    virtual float GetRelativeSpeed() = 0;                          // 0x14
    virtual void SetFrame(float frame) = 0;                        // 0x18
    virtual float GetFrame() = 0;                                  // 0x1C
    virtual tFrameController* Clone() = 0;                         // 0x20
    virtual void Update() = 0;                                     // 0x24 applies the frame
};

class tAnimationFrameController : public tFrameController {
public:
    tAnimationFrameController() : m_rangeStart(-1.0f), m_rangeEnd(-1.0f) {}
    tAnimationFrameController(const tAnimationFrameController& c) : tFrameController(c) {
        SetFrameRange(c.m_rangeStart, c.m_rangeEnd);
    }
    virtual ~tAnimationFrameController() {}                         // 0x80164CC0 (weak)
    virtual void SetAnimation(tAnimation* anim) = 0;                // 0x28
    virtual void SetAnimation(tAnimation* anim, float frame, float blendFrames) = 0; // 0x2C
    virtual tAnimation* GetAnimation() = 0;                         // 0x30
    virtual bool LastFrameReached() = 0;                            // 0x34
    virtual bool ValidAnimation(tAnimation* anim) = 0;              // 0x38
    virtual void Reset() = 0;                                       // 0x3C

    void SetFrameRange(float start, float end);                     // 0x80164BD8

    // A negative start or end means the whole animation.
    float m_rangeStart; // 0x10
    float m_rangeEnd;   // 0x14
};

// size 0x24
class tSimpleFrameController : public tAnimationFrameController {
public:
    tSimpleFrameController();                                       // 0x80164C48
    virtual ~tSimpleFrameController();                              // 0x80164D34
    virtual void Advance(float deltaTime, bool update);             // 0x80164FAC
    virtual void SetRelativeSpeed(float speed);                     // 0x80164EA4
    virtual float GetRelativeSpeed();                               // 0x80164EAC
    virtual void SetFrame(float frame);                             // 0x80164EB4
    virtual float GetFrame();                                       // 0x80164FA4
    virtual void SetAnimation(tAnimation* anim);                    // 0x80164DD4
    virtual void SetAnimation(tAnimation* anim, float frame, float blendFrames); // 0x80164E34
    virtual tAnimation* GetAnimation();                             // 0x80164E9C
    virtual bool LastFrameReached();                                // 0x80165098
    virtual void Reset();                                           // 0x8016503C

    tAnimation* m_animation; // 0x18
    float m_frame;           // 0x1C
    float m_speed;           // 0x20
};

// size 0xC0. Up to five animations blended together; layer 0 is the oldest, new animations are
// faded in over their blend time with a smoothstep weight.
class tBlendFrameController : public tAnimationFrameController {
public:
    enum { MAX_LAYERS = 5 };

    // size 0x20
    struct Layer {
        Layer();                                               // 0x80165B98
        ~Layer();                                              // 0x80165BC0
        void Set(tAnimation* anim, float start, float end);    // 0x80165C24
        void Clear();                                          // 0x80165C9C (no release)

        float frame;         // 0x00
        float blendTime;     // 0x04
        float invBlendTime;  // 0x08
        float elapsed;       // 0x0C
        float weight;        // 0x10
        float rangeStart;    // 0x14
        float rangeEnd;      // 0x18
        tAnimation* anim;    // 0x1C
    };

    tBlendFrameController();                                        // 0x80165104
    tBlendFrameController(const tBlendFrameController& c);          // 0x801651AC
    virtual ~tBlendFrameController();                               // 0x80165274
    virtual void Advance(float deltaTime, bool update);             // 0x80165788
    virtual void SetRelativeSpeed(float speed) { m_speed = speed; } // 0x80166A9C (weak)
    virtual float GetRelativeSpeed() { return m_speed; }            // 0x80166AA4 (weak)
    virtual void SetFrame(float frame);                             // 0x8016566C
    virtual float GetFrame();                                       // 0x80165768
    virtual void Update();                                          // 0x80165A7C
    virtual void SetAnimation(tAnimation* anim);                    // 0x80165314
    virtual void SetAnimation(tAnimation* anim, float frame, float blendFrames); // 0x80165468
    virtual tAnimation* GetAnimation();                             // 0x80165644
    virtual bool LastFrameReached();                                // 0x80165D54
    virtual void Reset();                                           // 0x80165CA8
    virtual void SetAnimationNoBlend(tAnimation* anim, float frame); // 0x40 0x801653B8
    virtual void UpdateSingle() = 0;                                // 0x44 one layer
    virtual void UpdateBlended() = 0;                               // 0x48 several layers
    virtual void RemoveOldestLayer();                               // 0x4C 0x80165AD4

    float m_speed;              // 0x18
    int m_numLayers;            // 0x1C
    Layer m_layers[MAX_LAYERS]; // 0x20
};

// size 0x20. Built-in controller types are created by Create(); other types are offered to up to
// four registered handlers.
class tFrameControllerLoader : public tSimpleChunkHandler {
public:
    // Built-in controller types (the chunk's type field).
    enum {
        CAMERA = 1,
        EXPRESSION = 2,
        LIGHT = 3,
        POLYSKIN_POSE = 4,
        COMPOUNDMESH_POSE = 5,
        SCENEGRAPH_VISIBILITY = 6,
        TEXTURE = 8,
        EFFECT = 13,
        COMPOSITEDRAWABLE_POSE = 14,
        COMPOSITEDRAWABLE_VISIBILITY = 15
    };

    class Handler : public tRefCounted {
    public:
        Handler() {}
        virtual ~Handler() {} // 0x8004DAC8 (weak)
        virtual bool CheckType(int type) = 0; // 0x0C
        virtual tFrameController* Load(const char* name, int version, int type, tChunkFile* file,
                                       tEntityStore* store) = 0; // 0x10
    };

    tFrameControllerLoader();                                              // 0x80165DCC
    virtual ~tFrameControllerLoader();                                     // 0x80165E60
    virtual tEntity* LoadObject(tChunkFile* file, tEntityStore* store);    // 0x80165FB0
    virtual bool CheckType(int type);                                      // 0x1C 0x80166134
    virtual tFrameController* Create(const char* name, int version, int type, tChunkFile* file,
                                     tEntityStore* store);                 // 0x20 0x80166170

    void AddHandler(Handler* handler);                                     // 0x80165F20

    int m_unk18;          // 0x18
    Handler** m_handlers; // 0x1C new[4]
};

#endif
