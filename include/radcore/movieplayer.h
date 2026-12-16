#ifndef RADCORE_MOVIEPLAYER_H
#define RADCORE_MOVIEPLAYER_H

// radMovie GameCube player: parses an HVQM4 movie from a MovieReadBuffer, decodes the video
// records into a pool of frames and shows each one in the external frame buffer when its time
// comes (audio clock from the MovieAudioBuffer, or the system timer for silent movies).
// TU radcore/moviePlayer (src/radcore/radObject_4.cpp): .text 0x801FA684-0x801FB800 (static
// init 0x801FB6C8, thunks 0x801FB720-0x801FB800), .data 0x80269600-0x80269A08,
// .sbss 0x802A9BA0-0x802A9BB8. size 0x154.

#include "radcore/radmovie.h"
#include "radcore/movieplayerutil.h"
#include "radcore/moviereadbuffer.h"
#include "radcore/movieaudiobuffer.h"
#include "sdk/hvqm4.h"
#include "sdk/vi.h"
#include "radcore/raddebug.h" // fn_801D038C (debug print)
#include "radcore/radtimer.h" // fn_801E389C (radTimeGetMilliseconds)
#include "sdk/os.h"          // fn_800CDF2C (DCStoreRange)

extern "C" {

void fn_801FA684(IRadMoviePlayer** player, radMemoryAllocator allocator); // create the player
void fn_801FA6DC();                                                       // service it
}

#define MOVIE_XFB_SIZE 0xA5000 // 640 x 528 YUY2
#define MOVIE_MAX_FRAMES 16

// HVQM4 record header (+ the first word of the record's data). 0xC bytes.
struct MovieRecordHeader {
    unsigned short m_type;   // 0x0 0 = audio, else video
    unsigned short m_format; // 0x2 video: 0x10 I, 0x20 P, 0x30 B frame
    unsigned int m_size;     // 0x4
    unsigned int m_frame;    // 0x8 video: frame number in the GOP; audio: sample count
};

struct MovieFrame {
    bool m_valid;         // 0x0
    unsigned int m_time;  // 0x4 frame number
    void* m_data;         // 0x8
};

// Parse states (m_parseState).
enum {
    MovieParse_FileHeader = 0,
    MovieParse_GopHeader = 1,
    MovieParse_RecordHeader = 2,
    MovieParse_Audio = 3,
    MovieParse_Video = 4,
    MovieParse_Done = 5
};

// vtable: [IRadMovieTexturePlayer 0x8-0x64][IRadMovieScreenPlayer 0x68-0xD0][radObject 0xD4]
//         [IRefCount 0xE0-0xEC][screen-only slots 0xF0-0x100][~ 0x104]
class MoviePlayer : public IRadMovieTexturePlayer,
                    public IRadMovieScreenPlayer,
                    public radObject,
                    public IRefCount {
public:
    MoviePlayer(bool unk);

    virtual void AddRef();
    virtual void Release();
    virtual void Load(const char* fileName);
    virtual void Unload();
    virtual void Play();
    virtual void Pause();
    virtual void Stop();
    virtual int vf24();
    virtual int GetState();
    virtual double vf2C();
    virtual void vf30();
    virtual float vf34();
    virtual void SetVolume(float volume);
    virtual float GetVolume();
    virtual void SetCallback(IRadMoviePlayerCallback* callback);
    virtual void ClearCallback();
    virtual void vf48();
    virtual int vf4C();
    virtual int vf50();
    virtual void vf54();
    virtual int vfS58();
    virtual int vfS5C();
    virtual int vfS60();
    virtual int vfS64();
    virtual void vfS68();
    virtual int vf58();
    virtual int vf5C();
    virtual int vf60();
    virtual void vf64();
    virtual ~MoviePlayer();

    void Service();
    bool HasFreeFrame();
    void DecodeFrame(void* data, unsigned int time, int type);
    void DisplayFrame();
    void ClearScreen();

    void NextRecord() {
        if (m_audioRecordsLeft == 0 && m_videoFramesLeft == 0) {
            m_parseState = MovieParse_Done;
        } else if (m_gopAudioLeft == 0 && m_gopVideoLeft == 0) {
            m_parseState = MovieParse_GopHeader;
        } else {
            m_parseState = MovieParse_RecordHeader;
        }
    }

    static MoviePlayer* s_instance;

    unsigned int m_refCount;             // 0x14
    bool m_unk18;                        // 0x18
    int m_state;                         // 0x1C radMoviePlayerState
    IRadMoviePlayerCallback* m_callback; // 0x20
    MoviePlayerUtil m_util;              // 0x24
    MovieAudioBuffer* m_audio;           // 0x28
    MovieReadBuffer* m_reader;           // 0x2C
    int m_parseState;                    // 0x30
    void* m_recordBuffer;                // 0x34
    unsigned int m_videoFramesLeft;      // 0x38
    unsigned int m_audioRecordsLeft;     // 0x3C
    unsigned int m_usecPerFrame;         // 0x40
    bool m_hasAudio;                     // 0x44
    unsigned int m_gopVideoLeft;         // 0x48
    unsigned int m_gopAudioLeft;         // 0x4C
    unsigned int m_frameBase;            // 0x50 frame number of the GOP's first frame
    unsigned int m_gopFrames;            // 0x54
    HVQM4SeqObj m_seqObj;                // 0x58
    void* m_decoderBuffer;               // 0x64
    MovieRecordHeader m_record;          // 0x68
    void* m_xfb;                         // 0x74
    unsigned int m_frameSize;            // 0x78
    MovieFrame m_frames[MOVIE_MAX_FRAMES]; // 0x7C
    unsigned int m_numFrames;            // 0x13C
    unsigned int m_prevRef;              // 0x140 the two reference frames (-1: none)
    unsigned int m_lastRef;              // 0x144
    bool m_timerStarted;                 // 0x148
    unsigned int m_startTime;            // 0x14C
    bool m_waitingForReader;             // 0x150 resume the audio once the reader is idle
};

#endif
