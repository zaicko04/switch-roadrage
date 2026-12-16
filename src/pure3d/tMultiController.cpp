// UNIT-NOTE: the tMultiController TU: .text 0x8017020C-0x80170C90 (tMultiController ctor .. Update,
// tMultiControllerLoader ctor / LoadObject / weak dtor, weak tSafeEntityCaster<tFrameController>::Cast);
// .data 0x80253DD0-0x80254020 (warning string, caster RTTI
// names / vtable 0x80253E80, loader RTTI + vtable 0x80253F34, tMultiController vtable 0x80253FBC);
// .sdata2 0x802ABA28-0x802ABA38; .sbss 0x802A9950-0x802A9952 (SetFrame's warn-once flag + guard).
#pragma fp_contract off
#include "pure3d/tMultiController.h"
#include "pure3d/tChunkFile.h"
#include "pure3d/tEntityStore.h"

// TODO(header): DebugStream (game/DebugStream.cpp)
void fn_8013FDD8(int channel, const char* msg);
// end TODO(header)

// 0x8017020C
tMultiController::tMultiController(unsigned int numTracks, float numFrames) {
    m_numFrames = numFrames;
    m_numTracks = numTracks;
    m_relativeSpeed = 1.0f;
    m_frame = 0.0f;
    m_framerate = 1.0f;
    m_cycle = true;
    m_tracks = new Track[m_numTracks];
    m_controllers = new tFrameController*[m_numTracks];
    for (unsigned int i = 0; i < m_numTracks; i++) {
        m_controllers[i] = 0;
    }
    m_delta = 0.0f;
}

// 0x801702EC
tMultiController::~tMultiController() {
    for (unsigned int i = 0; i < m_numTracks; i++) {
        if (m_controllers[i]) {
            m_controllers[i]->Release();
        }
    }
    delete[] m_tracks;
    delete[] m_controllers;
}

// 0x801703B8
tFrameController* tMultiController::Clone() {
    return 0;
}

// 0x801703C0
void tMultiController::Advance(float deltaTime, bool update) {
    m_delta += deltaTime * m_relativeSpeed;
    m_frame += m_delta;
    if (update) {
        Update();
    }
}

// 0x80170418
void tMultiController::SetRelativeSpeed(float speed) {
    m_relativeSpeed = speed;
}

// 0x80170420
float tMultiController::GetRelativeSpeed() {
    return m_relativeSpeed;
}

// 0x80170428
void tMultiController::SetFrame(float frame) {
    static bool warn = true;
    if (frame != 0.0f && warn) {
        fn_8013FDD8(0, "WARNING : tMultiController::SetFrame was called, results are probably not what you expect!\n");
        warn = false;
    }
    m_lastFrame = m_frame = 1000.0f * (frame / m_framerate);
    m_delta = 0.0f;
    for (unsigned int i = 0; i < m_numTracks; i++) {
        if (m_controllers[i]) {
            if (frame == 0.0f) {
                if (m_tracks[i].start == 0.0f) {
                    m_controllers[i]->SetFrame(0.0f);
                }
            } else {
                m_controllers[i]->SetFrame(frame);
            }
        }
    }
}

// 0x80170560
float tMultiController::GetFrame() {
    return m_frame * m_framerate / 1000.0f;
}

// 0x80170578
void tMultiController::Update() {
    if (m_frame < 0.0f) {
        m_frame = 0.0f;
    }
    float end = 1000.0f * (m_numFrames / m_framerate);
    if (m_frame > end) {
        if (!m_cycle) {
            m_frame = end;
        } else {
            while (m_frame > end) {
                m_frame -= end;
            }
            m_lastFrame = -1.0f;
        }
    }
    for (unsigned int i = 0; i < m_numTracks; i++) {
        if (m_controllers[i]) {
            float start = 1000.0f * (m_tracks[i].start / m_framerate);
            float stop = 1000.0f * (m_tracks[i].end / m_framerate);
            if (!(m_frame < start) && !(m_lastFrame > stop)) {
                if (m_lastFrame < start) {
                    m_controllers[i]->SetFrame(0.0f);
                    m_delta = m_frame - start;
                }
                if (m_frame > stop) {
                    m_delta = stop - m_lastFrame;
                }
                m_controllers[i]->Advance(m_delta, true);
            }
        }
    }
    m_delta = 0.0f;
    m_lastFrame = m_frame;
}

// 0x80170724
tMultiControllerLoader::tMultiControllerLoader() : tSimpleChunkHandler(0x48A0) {}

inline tFrameController* FindControllerUID(tEntityStore* store, tUID uid) {
    return store->FindUID<tFrameController>(uid);
}

inline tFrameController* FindController(tEntityStore* store, const char* name) {
    return FindControllerUID(store, tName::MakeUID(name));
}

// 0x80170780
// NONMATCHING: stack layout only (name buffer, header float temporaries and casters at
// different offsets)
tEntity* tMultiControllerLoader::LoadObject(tChunkFile* file, tEntityStore* store) {
    char name[256];
    file->GetPString(name);
    file->GetLong();
    float numFrames = file->GetFloat();
    float framerate = file->GetFloat();
    unsigned int numTracks = file->GetLong();

    tMultiController* controller = new tMultiController(numTracks, numFrames);
    controller->SetName(name);
    controller->m_framerate = framerate;

    unsigned int track = 0;
    while (file->ChunksRemaining()) {
        switch (file->BeginChunk()) {
        case 0x48A1: {
            int count = file->GetLong();
            for (int i = 0; i < count; i++) {
                char trackName[256];
                tMultiController::Track info;
                file->GetPString(trackName);
                info.start = file->GetFloat();
                info.end = file->GetFloat();
                info.unk8 = file->GetFloat();
                tFrameController* fc = FindController(store, trackName);
                controller->SetTrack(track, fc);
                controller->SetTrackInfo(track, info);
                track++;
            }
            break;
        }
        case 0x48A2: {
            char trackName[256];
            tMultiController::Track info;
            file->GetPString(trackName);
            info.start = file->GetFloat();
            info.end = file->GetFloat();
            info.unk8 = file->GetFloat();
            tFrameController* fc = FindController(store, trackName);
            controller->SetTrack(track, fc);
            controller->SetTrackInfo(track, info);
            track++;
            break;
        }
        }
        file->EndChunk();
    }
    return controller;
}

// @rename 0x80170BD8 __dt__22tMultiControllerLoaderFv
// @rename 0x80170C5C Cast__37tSafeEntityCaster<16tFrameController>FP7tEntity
