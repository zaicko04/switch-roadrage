#ifndef RADCORE_RADMOVIE_H
#define RADCORE_RADMOVIE_H

// radcore movie player (radMovie2): the public interfaces and the C entry points. The GameCube
// implementation (MoviePlayer, HVQM4 video + an RSD audio stream fed to a radSound stream player)
// is in radcore/movieplayer.h.

#include "game/duckInfo.h" // radMemoryAllocator, IRefCount

class IRadMoviePlayer;

// Movie events (the callback's event argument).
enum radMovieEvent {
    radMovieEvent_Finished = 0 // the last frame was shown; the player has been stopped
};

class IRadMoviePlayerCallback {
public:
    // FMVPlayer's override returns true; MoviePlayer ignores the result.
    virtual bool OnMovieEvent(IRadMoviePlayer* player, int event) = 0; // 0x8
};

// Player states (GetState).
enum radMoviePlayerState {
    radMoviePlayerState_NoData = 0,
    radMoviePlayerState_Loaded = 1, // loaded / stopped
    radMoviePlayerState_Playing = 2,
    radMoviePlayerState_Paused = 3
};

class IRadMoviePlayer : public IRefCount {
public:
    virtual void Load(const char* fileName) = 0;  // 0x10
    virtual void Unload() = 0;                    // 0x14
    virtual void Play() = 0;                      // 0x18
    virtual void Pause() = 0;                     // 0x1C
    virtual void Stop() = 0;                      // 0x20
    virtual int vf24() = 0;                       // 0x24
    virtual int GetState() = 0;                   // 0x28
    virtual double vf2C() = 0;                    // 0x2C
    virtual void vf30() = 0;                      // 0x30
    virtual float vf34() = 0;                     // 0x34
    virtual void SetVolume(float volume) = 0;     // 0x38
    virtual float GetVolume() = 0;                // 0x3C
    virtual void SetCallback(IRadMoviePlayerCallback* callback) = 0; // 0x40
    virtual void ClearCallback() = 0;             // 0x44
    virtual void vf48() = 0;                      // 0x48
    virtual int vf4C() = 0;                       // 0x4C
    virtual int vf50() = 0;                       // 0x50
};

class IRadMovieTexturePlayer : public IRadMoviePlayer {
public:
    virtual void vf54() = 0;      // 0x54
    virtual int vf58() = 0;       // 0x58 (2 on GameCube)
    virtual int vf5C() = 0;       // 0x5C
    virtual int vf60() = 0;       // 0x60
    virtual void vf64() = 0;      // 0x64
};

class IRadMovieScreenPlayer : public IRadMoviePlayer {
public:
    virtual void vf54() = 0;      // 0x54
    virtual int vfS58() = 0;      // 0x58
    virtual int vfS5C() = 0;      // 0x5C
    virtual int vfS60() = 0;      // 0x60
    virtual int vfS64() = 0;      // 0x64
    virtual void vfS68() = 0;     // 0x68
};

// radMovieCreate2 / radMovieService2 (TU radcore/radMovie, src/radcore/radMovie.cpp). Kept on
// their fn_ names like the callers.
extern "C" {
void fn_801F9D84(IRadMoviePlayer** player, radMemoryAllocator allocator); // radMovieCreate2
void fn_801F9DA4();                                                       // radMovieService2
}

#endif
