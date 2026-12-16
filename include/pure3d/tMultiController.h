#ifndef PURE3D_TMULTICONTROLLER_H
#define PURE3D_TMULTICONTROLLER_H

// pure3d tMultiController: drives several frame controllers ("tracks") on one timeline, each track
// active between its start and end frame (chunk 0x48A0, track lists 0x48A1 / single track 0x48A2).
// TU .text 0x8017020C-0x80170C90 (provisional units tMultiController, tChunkHandler_23,
// tMultiControllerLoader, tSafeEntityCaster_tFrameController_), .data 0x80253DD0-0x80254020
// (vtables 0x80253F34 loader, 0x80253FBC tMultiController).
#include "pure3d/tChunkHandler.h"

#include "pure3d/tFrameController.h"

// vtable 0x80253FBC (8 slots). size 0x38
class tMultiController : public tFrameController {
public:
    // Frame range of one track (in source frames). size 0xC
    struct Track {
        float start; // 0x0
        float end;   // 0x4
        float unk8;  // 0x8 third float of the track chunk (unused here)
    };

    tMultiController(unsigned int numTracks, float numFrames); // 0x8017020C
    virtual ~tMultiController();                               // 0x801702EC
    virtual void Advance(float deltaTime, bool update = true); // 0x801703C0
    virtual void SetRelativeSpeed(float speed);                // 0x80170418
    virtual float GetRelativeSpeed();                          // 0x80170420
    virtual void SetFrame(float frame);                        // 0x80170428
    virtual float GetFrame();                                  // 0x80170560
    virtual tFrameController* Clone();                         // 0x801703B8 (returns NULL)
    virtual void Update();                                     // 0x80170578

    void SetTrack(unsigned int i, tFrameController* controller) {
        if (i < m_numTracks) {
            tFrameController** slot = &m_controllers[i];
            if (controller) {
                controller->AddRef();
            }
            if (*slot) {
                (*slot)->Release();
            }
            *slot = controller;
        }
    }
    void SetTrackInfo(unsigned int i, const Track& info) {
        if (i < m_numTracks) {
            m_tracks[i] = info;
        }
    }

    float m_delta;                    // 0x10 time to advance the active tracks by (ms)
    float m_numFrames;                // 0x14
    float m_lastFrame;                // 0x18 (ms)
    float m_frame;                    // 0x1C current time (ms)
    float m_framerate;                // 0x20 frames per second
    float m_relativeSpeed;            // 0x24
    bool m_cycle;                     // 0x28
    unsigned int m_numTracks;         // 0x2C
    Track* m_tracks;                  // 0x30
    tFrameController** m_controllers; // 0x34 (ref-counted)
};

// vtable 0x80253F34. size 0x18
class tMultiControllerLoader : public tSimpleChunkHandler {
public:
    tMultiControllerLoader();            // 0x80170724
    virtual ~tMultiControllerLoader() {} // 0x80170BD8 (weak)
    virtual tEntity* LoadObject(tChunkFile* file, tEntityStore* store); // 0x80170780
};

#endif
