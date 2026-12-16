// UNIT-NOTE: radcore/movieplayer.cpp: .text 0x801FA684-0x801FB800, .ctors 0x801FC5CC-0x801FC5D0,
// .data 0x80269600-0x80269A08, .sbss 0x802A9BA0-0x802A9BB8, .sdata2 0x802AC028-0x802AC048.
#include "radcore/movieplayer.h"

extern "C" void* memset(void* dst, int c, unsigned long n);

MoviePlayer* MoviePlayer::s_instance;

#ifdef PORT
extern "C" int port_movie_frame(const void* yuv, int width, int height); // port/src/sdk/vi.c
#endif

extern "C" {

// 0x801FA684
void fn_801FA684(IRadMoviePlayer** player, radMemoryAllocator allocator) {
    *player = static_cast<IRadMovieScreenPlayer*>(new (allocator) MoviePlayer(false));
}

// 0x801FA6DC
void fn_801FA6DC() {
    if (MoviePlayer::s_instance != 0) {
        MoviePlayer::s_instance->Service();
        fn_801F799C()->Service();
        static unsigned int s_lastTime = 0;
        if (fn_801E389C() - s_lastTime >= 16) {
            s_lastTime = fn_801E389C();
            fn_801F799C()->ServiceOncePerFrame();
        }
        fn_801DA94C();
    }
}

} // extern "C"

// 0x801FA76C
MoviePlayer::MoviePlayer(bool unk)
    : m_refCount(1), m_unk18(unk), m_state(radMoviePlayerState_NoData), m_callback(0),
      m_reader(0), m_recordBuffer(0), m_decoderBuffer(0), m_numFrames(0), m_timerStarted(false),
      m_waitingForReader(false) {
    s_instance = this;
    m_audio = new (m_thisAllocator) MovieAudioBuffer;
    m_xfb = fn_801D15B8(m_thisAllocator, MOVIE_XFB_SIZE, 0x20);
    fn_800DA06C(&lbl_80244818);
    ClearScreen();
    fn_800D9BA4();
    fn_800D9BA4();
}

// 0x801FA8A4
MoviePlayer::~MoviePlayer() {
    s_instance = 0;
    if (m_state != radMoviePlayerState_NoData) {
        Unload();
    }
    m_audio->Release();
    fn_801D1654(m_thisAllocator, m_xfb);
}

// 0x801FA988
void MoviePlayer::Load(const char* fileName) {
    if (m_state != radMoviePlayerState_NoData) {
        Unload();
    }
    m_reader = new (m_thisAllocator) MovieReadBuffer(fileName, 0x64000, 0x1E000);
    m_state = radMoviePlayerState_Loaded;
    m_waitingForReader = false;
    m_parseState = MovieParse_FileHeader;
    m_timerStarted = false;
}

// 0x801FAA20
void MoviePlayer::Unload() {
    for (unsigned int i = 0; i < m_numFrames; i++) {
        fn_801D1508(m_thisAllocator, m_frames[i].m_data);
    }
    m_numFrames = 0;
    ClearScreen();
    if (m_recordBuffer != 0) {
        fn_801D1508(m_thisAllocator, m_recordBuffer);
        m_recordBuffer = 0;
    }
    if (m_decoderBuffer != 0) {
        fn_801D1508(m_thisAllocator, m_decoderBuffer);
        m_decoderBuffer = 0;
    }
    m_audio->Uninitialize();
    m_reader->Release();
    m_state = radMoviePlayerState_NoData;
    m_waitingForReader = false;
}

// 0x801FAAE4
void MoviePlayer::Play() {
    if (m_state == radMoviePlayerState_Paused && m_hasAudio) {
        if (!m_reader->IsReading()) {
            m_waitingForReader = false;
            m_audio->Resume();
        } else {
            m_waitingForReader = true;
        }
    }
    m_state = radMoviePlayerState_Playing;
}

// 0x801FAB58
void MoviePlayer::Pause() {
    if (m_state == radMoviePlayerState_Playing) {
        m_state = radMoviePlayerState_Paused;
        m_waitingForReader = false;
        if (m_hasAudio) {
            m_audio->Pause();
        }
    }
}

// 0x801FABA4
void MoviePlayer::Stop() {
    if (m_state != radMoviePlayerState_NoData) {
        for (unsigned int i = 0; i < m_numFrames; i++) {
            fn_801D1508(m_thisAllocator, m_frames[i].m_data);
        }
        m_numFrames = 0;
        ClearScreen();
        m_audio->Uninitialize();
        m_reader->Reset();
        m_state = radMoviePlayerState_Loaded;
        m_timerStarted = false;
        m_waitingForReader = false;
        if (m_recordBuffer != 0) {
            fn_801D1508(m_thisAllocator, m_recordBuffer);
            m_recordBuffer = 0;
        }
        if (m_decoderBuffer != 0) {
            fn_801D1508(m_thisAllocator, m_decoderBuffer);
            m_decoderBuffer = 0;
        }
        m_parseState = MovieParse_FileHeader;
    }
}

// 0x801FAC74
int MoviePlayer::GetState() {
    return m_state;
}

// 0x801FAC7C
void MoviePlayer::SetCallback(IRadMoviePlayerCallback* callback) {
    m_callback = callback;
}

// 0x801FAC84
void MoviePlayer::ClearCallback() {
    m_callback = 0;
}

// 0x801FAC90
void MoviePlayer::SetVolume(float volume) {
    m_audio->SetVolume(volume);
}

// 0x801FACB4
float MoviePlayer::GetVolume() {
    return m_audio->GetVolume();
}

// 0x801FACD8
void MoviePlayer::Service() {
    if (m_state == radMoviePlayerState_NoData) {
        return;
    }
    HVQM4Header header;
    unsigned int size;
    radMemoryAllocator allocator;
    int samples;
    int pixels;
    char unused[12]; // frame filler (0xC unused bytes in the target; maybe a dead HVQM4SeqObj-sized local)
    HVQM4GopHeader gop;
    if (m_waitingForReader) {
        if (!m_reader->IsReading()) {
            m_waitingForReader = false;
            m_audio->Resume();
        } else {
            return;
        }
    }
    switch (m_parseState) {
    case MovieParse_FileHeader: {
        if (m_reader->Read(&header, sizeof(header))) {
#ifdef PORT
            // The .h4m headers are big-endian.
            port_swap32_array(&header.header_size, 9);
            header.video.width = port_swap16(header.video.width);
            header.video.height = port_swap16(header.video.height);
            header.unk3E = port_swap16(header.unk3E);
            header.audio_sample_rate = port_swap32(header.audio_sample_rate);
#endif
            m_videoFramesLeft = header.num_video_frames;
            m_usecPerFrame = header.usec_per_frame;
            m_audioRecordsLeft = header.num_audio_frames;
            size = header.max_video_frame_size;
            if (header.num_audio_frames != 0 && header.max_video_frame_size < header.max_audio_frame_size) {
                size = header.max_audio_frame_size;
            }
            m_recordBuffer = fn_801D1564(m_thisAllocator, size);
            m_hasAudio = false;
            if (header.num_audio_frames != 0) {
                m_hasAudio = true;
                m_audio->Initialize(header.num_audio_frames, header.max_audio_frame_size,
                                    header.audio_channels, header.audio_sample_rate);
            }
            fn_800F350C();
            fn_800F352C(&m_seqObj, &header.video);
            allocator = m_thisAllocator;
            m_decoderBuffer = fn_801D1564(allocator, fn_800F3550(&m_seqObj));
            memset(m_decoderBuffer, 0, fn_800F3550(&m_seqObj));
            fn_800F35C4(&m_seqObj, m_decoderBuffer);
            samples = m_seqObj.h_sampling * m_seqObj.v_sampling;
            pixels = m_seqObj.frame_width * m_seqObj.frame_height;
            m_frameSize = (pixels * (samples + 2) / samples + 31) & ~31;
            m_prevRef = -1;
            m_lastRef = -1;
            m_frameBase = 0;
            m_parseState = MovieParse_GopHeader;
        }
        break;
    }
    case MovieParse_GopHeader: {
        if (m_reader->Read(&gop, sizeof(gop))) {
#ifdef PORT
            port_swap32_array(&gop, sizeof(gop) / 4);
#endif
            m_gopVideoLeft = gop.num_video_frames;
            m_gopAudioLeft = gop.num_audio_frames;
            m_gopFrames = m_gopVideoLeft;
            m_parseState = MovieParse_RecordHeader;
        }
        break;
    }
    case MovieParse_RecordHeader:
        if (m_hasAudio) {
            if (m_state == radMoviePlayerState_Loaded) {
                if (m_audio->IsPlaying()) {
                    break;
                }
            } else if (m_state != radMoviePlayerState_Paused) {
                m_audio->Resume();
            }
        }
        if (m_reader->Read(&m_record, sizeof(m_record))) {
#ifdef PORT
            m_record.m_type = port_swap16(m_record.m_type);
            m_record.m_format = port_swap16(m_record.m_format);
            m_record.m_size = port_swap32(m_record.m_size);
            m_record.m_frame = port_swap32(m_record.m_frame);
#endif
            if (m_record.m_type == 0) {
                m_parseState = MovieParse_Audio;
            } else {
                m_parseState = MovieParse_Video;
            }
        }
        break;
    case MovieParse_Audio:
        if (m_audio->CanAddRecord() && m_reader->Read(m_recordBuffer, m_record.m_size - 4)) {
            m_audio->AddRecord(m_recordBuffer, m_record.m_frame, m_record.m_format);
            m_audioRecordsLeft--;
            m_gopAudioLeft--;
            NextRecord();
        }
        break;
    case MovieParse_Video:
        if (!HasFreeFrame()) {
            if (m_state == radMoviePlayerState_Playing && !m_hasAudio && !m_timerStarted) {
                m_timerStarted = true;
                m_startTime = fn_801E389C();
            }
        } else if (m_reader->Read(m_recordBuffer, m_record.m_size - 4)) {
            DecodeFrame(m_recordBuffer, m_frameBase + m_record.m_frame, m_record.m_format);
            m_videoFramesLeft--;
            m_gopVideoLeft--;
            if (m_gopVideoLeft == 0) {
                m_frameBase += m_gopFrames;
            }
            NextRecord();
        }
        break;
    case MovieParse_Done: {
        unsigned int i;
        for (i = 0; i < m_numFrames; i++) {
            if (m_frames[i].m_valid) {
                break;
            }
        }
        if (i == m_numFrames) {
            Stop();
            if (m_callback != 0) {
                m_callback->OnMovieEvent(static_cast<IRadMovieScreenPlayer*>(this),
                                         radMovieEvent_Finished);
            }
        }
        break;
    }
    }
    if (m_state == radMoviePlayerState_Playing) {
        DisplayFrame();
    }
}

// 0x801FB1A8
bool MoviePlayer::HasFreeFrame() {
    if (m_numFrames < MOVIE_MAX_FRAMES) {
        return true;
    }
    for (unsigned int i = 0; i < m_numFrames; i++) {
        if (!m_frames[i].m_valid) {
            return true;
        }
    }
    return false;
}

// 0x801FB1F4
void MoviePlayer::DecodeFrame(void* data, unsigned int time, int type) {
    unsigned int count = m_numFrames;
    unsigned int slot;
    unsigned int i;
    for (i = 0; i < count; i++) {
        if (!m_frames[i].m_valid) {
            slot = i;
            break;
        }
    }
    if (i == count) {
        slot = count;
        m_numFrames++;
        m_frames[count].m_data = fn_801D1564(m_thisAllocator, m_frameSize);
    }
    switch (type) {
    case 0x10:
        fn_800F3A28(&m_seqObj, data, m_frames[slot].m_data);
        m_prevRef = m_lastRef;
        m_lastRef = slot;
        m_frames[slot].m_valid = true;
        m_frames[slot].m_time = time;
        break;
    case 0x20:
        if (m_lastRef != -1 && m_frames[m_lastRef].m_valid) {
            fn_800F3F38(&m_seqObj, data, m_frames[slot].m_data, m_frames[m_lastRef].m_data);
            m_prevRef = m_lastRef;
            m_lastRef = slot;
            m_frames[slot].m_valid = true;
            m_frames[slot].m_time = time;
        } else {
            fn_801D038C("radMovie: Warning: Discarding P frame because no valid previous frame\n");
        }
        break;
    case 0x30:
        if (m_lastRef != -1 && m_prevRef != -1 && m_frames[m_lastRef].m_valid &&
            m_frames[m_prevRef].m_valid) {
            fn_800F3F5C(&m_seqObj, data, m_frames[slot].m_data, m_frames[m_prevRef].m_data,
                        m_frames[m_lastRef].m_data);
            m_frames[slot].m_valid = true;
            m_frames[slot].m_time = time;
        } else {
            fn_801D038C("radMovie: Warning: Discarding B frame because no valid previous frame\n");
        }
        break;
    }
}

// 0x801FB3DC
void MoviePlayer::DisplayFrame() {
    unsigned int time;
    if (m_hasAudio) {
        if (!m_audio->IsPlaying()) {
            return;
        }
        time = m_audio->GetPlaybackTime();
    } else {
        if (!m_timerStarted) {
            return;
        }
        time = fn_801E389C() - m_startTime;
    }
    unsigned int frame = time * 1000 / m_usecPerFrame;
    void* display = 0;
    for (unsigned int i = 0; i < m_numFrames; i++) {
        if (m_frames[i].m_valid) {
            if (m_frames[i].m_time < frame) {
                m_frames[i].m_valid = false;
                if (m_prevRef == i) {
                    m_prevRef = -1;
                } else if (m_lastRef == i) {
                    m_lastRef = -1;
                }
                fn_801D038C("radMovie: Warning: Skipping outdated video frame.\n");
            } else if (m_frames[i].m_time == frame) {
                m_frames[i].m_valid = false;
                display = m_frames[i].m_data;
                if (m_prevRef == i) {
                    m_prevRef = -1;
                } else if (m_lastRef == i) {
                    m_lastRef = -1;
                }
            }
        }
    }
    if (display != 0) {
#ifdef PORT
        // The port's renderer takes the planar frame as it is (the Vita converts it on the GPU):
        // no YUY2 packing, and no retrace wait (presenting is paced by the display).
        if (port_movie_frame(display, m_seqObj.frame_width, m_seqObj.frame_height)) {
            return;
        }
#endif
        fn_800D9BA4();
        m_util.CopyFrame((const unsigned char*)display, (unsigned char*)m_xfb, 0, 0,
                         m_seqObj.frame_width, m_seqObj.frame_height, m_seqObj.frame_width,
                         m_seqObj.frame_height);
        fn_800CDF2C(m_xfb, MOVIE_XFB_SIZE);
        fn_800DA990(0);
        fn_800DA924(m_xfb);
        fn_800DA808();
    }
}

// 0x801FB570
void MoviePlayer::ClearScreen() {
    unsigned int* p = (unsigned int*)m_xfb;
    for (unsigned int i = 0; i < MOVIE_XFB_SIZE; i += 4) {
        *p++ = 0x10801080; // YUY2 black
    }
    fn_800CDF2C(m_xfb, MOVIE_XFB_SIZE);
    fn_800DA990(0);
    fn_800DA924(m_xfb);
    fn_800DA808();
    fn_800D9BA4();
}

// 0x801FB5F4
void MoviePlayer::AddRef() {
    m_refCount++;
}

// 0x801FB604
void MoviePlayer::Release() {
    m_refCount--;
    if (m_refCount == 0) {
        delete this;
    }
}

// 0x801FB654
int MoviePlayer::vf24() {
    return 0;
}

// 0x801FB65C
double MoviePlayer::vf2C() {
    return 0.0;
}

// 0x801FB664
void MoviePlayer::vf30() {}

// 0x801FB668
float MoviePlayer::vf34() {
    return 0.0f;
}

// 0x801FB670
void MoviePlayer::vf48() {}

// 0x801FB674
int MoviePlayer::vf4C() {
    return 0;
}

// 0x801FB67C
int MoviePlayer::vf50() {
    return 0;
}

// 0x801FB684
void MoviePlayer::vf54() {}

// 0x801FB688
int MoviePlayer::vfS58() {
    return 0;
}

// 0x801FB690
int MoviePlayer::vfS5C() {
    return 0;
}

// 0x801FB698
int MoviePlayer::vfS60() {
    return 0;
}

// 0x801FB6A0
int MoviePlayer::vfS64() {
    return 0;
}

// 0x801FB6A8
void MoviePlayer::vfS68() {}

// 0x801FB6AC
int MoviePlayer::vf58() {
    return 2;
}

// 0x801FB6B4
int MoviePlayer::vf5C() {
    return 0;
}

// 0x801FB6BC
int MoviePlayer::vf60() {
    return 0;
}

// 0x801FB6C4
void MoviePlayer::vf64() {}

// @data 0x802A9BAC s_instance__11MoviePlayer
// @data 0x802A9BB0 s_lastTime$73
// @data 0x802A9BB4 init$74
// @data 0x802697A0 __vt__11MoviePlayer
// @data 0x802698D0 __vt__21IRadMovieScreenPlayer
// @data 0x8026993C __vt__22IRadMovieTexturePlayer
// @data 0x802699A4 __vt__15IRadMoviePlayer
// @data 0x80205F64 __vt__9IRefCount
// @rename 0x801F9E1C __ct__15MovieReadBufferFPCcUiUi
// @rename 0x801F9FC4 Read__15MovieReadBufferFPvUi
// @rename 0x801FA0E4 Reset__15MovieReadBufferFv
// @rename 0x801FA2CC IsReading__15MovieReadBufferFv
// @rename 0x801FA374 __ct__15MoviePlayerUtilFv
// @rename 0x801FA3D4 CopyFrame__15MoviePlayerUtilFPCUcPUciiiiii
// @rename 0x801FA60C __dt__15MoviePlayerUtilFv
// @rename 0x801FB800 __ct__16MovieAudioBufferFv
// @rename 0x801FB940 Initialize__16MovieAudioBufferFUiUiUiUi
// @rename 0x801FBA90 Uninitialize__16MovieAudioBufferFv
// @rename 0x801FBB48 Resume__16MovieAudioBufferFv
// @rename 0x801FBB88 Pause__16MovieAudioBufferFv
// @rename 0x801FBBC4 GetPlaybackTime__16MovieAudioBufferFv
// @rename 0x801FBC2C IsPlaying__16MovieAudioBufferFv
// @rename 0x801FBCC4 CanAddRecord__16MovieAudioBufferFv
// @rename 0x801FBD0C AddRecord__16MovieAudioBufferFPvUiUs
// @rename 0x801FBF24 SetVolume__16MovieAudioBufferFf
// @rename 0x801FBF54 GetVolume__16MovieAudioBufferFv
// @data 0x802A9BA0 s_crv
// @data 0x802A9BA2 s_cgu
// @data 0x802A9BA4 s_cgv
// @data 0x802A9BA6 s_cbu
// @data 0x802A9BA8 s_cy
// @rename 0x801FA34C fn_801FA34C__Ff

// @rename 0x801FB6C8 __sinit_movieplayer_cpp
// @rename 0x801FB720 @4@Release__11MoviePlayerFv
// @rename 0x801FB728 @4@AddRef__11MoviePlayerFv
// @rename 0x801FB730 @4@vf50__11MoviePlayerFv
// @rename 0x801FB738 @4@vf4C__11MoviePlayerFv
// @rename 0x801FB740 @4@vf48__11MoviePlayerFv
// @rename 0x801FB748 @4@ClearCallback__11MoviePlayerFv
// @rename 0x801FB750 @4@SetCallback__11MoviePlayerFP23IRadMoviePlayerCallback
// @rename 0x801FB758 @4@GetVolume__11MoviePlayerFv
// @rename 0x801FB760 @4@SetVolume__11MoviePlayerFf
// @rename 0x801FB768 @4@vf34__11MoviePlayerFv
// @rename 0x801FB770 @4@vf30__11MoviePlayerFv
// @rename 0x801FB778 @4@vf2C__11MoviePlayerFv
// @rename 0x801FB780 @4@GetState__11MoviePlayerFv
// @rename 0x801FB788 @4@vf24__11MoviePlayerFv
// @rename 0x801FB790 @4@Stop__11MoviePlayerFv
// @rename 0x801FB798 @4@Pause__11MoviePlayerFv
// @rename 0x801FB7A0 @4@Play__11MoviePlayerFv
// @rename 0x801FB7A8 @4@Unload__11MoviePlayerFv
// @rename 0x801FB7B0 @4@Load__11MoviePlayerFPCc
// @rename 0x801FB7B8 @4@vfS68__11MoviePlayerFv
// @rename 0x801FB7C0 @4@vfS64__11MoviePlayerFv
// @rename 0x801FB7C8 @4@vfS60__11MoviePlayerFv
// @rename 0x801FB7D0 @4@vfS5C__11MoviePlayerFv
// @rename 0x801FB7D8 @4@vfS58__11MoviePlayerFv
// @rename 0x801FB7E0 @4@vf54__11MoviePlayerFv
// @rename 0x801FB7E8 @8@__dt__11MoviePlayerFv
// @rename 0x801FB7F0 @16@Release__11MoviePlayerFv
// @rename 0x801FB7F8 @16@AddRef__11MoviePlayerFv
