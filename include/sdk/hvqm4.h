#ifndef SDK_HVQM4_H
#define SDK_HVQM4_H

// HVQM4 video decoder library (GameCube SDK add-on, stays linked from asm): the file / GOP header
// layouts radMovie reads and the decoder entry points. fn_ names with the HVQM4 names in comments.
#include "sdk/types.h"

// HVQM4 file header (0x44 bytes, at the start of a .h4m file).
typedef struct HVQM4VideoInfo {
    u16 width;       // 0x0
    u16 height;      // 0x2
    u8 h_sampling;   // 0x4
    u8 v_sampling;   // 0x5
    u8 unk6[2];      // 0x6
} HVQM4VideoInfo;

typedef struct HVQM4Header {
    u8 file_version[16];          // 0x00
    u32 header_size;              // 0x10
    u32 body_size;                // 0x14
    u32 num_gops;                 // 0x18
    u32 num_video_frames;         // 0x1C
    u32 num_audio_frames;         // 0x20
    u32 usec_per_frame;           // 0x24
    u32 max_video_frame_size;     // 0x28
    u32 unk2C;                    // 0x2C
    u32 max_audio_frame_size;     // 0x30
    HVQM4VideoInfo video;         // 0x34
    u8 audio_channels;            // 0x3C
    u8 audio_bits;                // 0x3D
    u16 unk3E;                    // 0x3E
    u32 audio_sample_rate;        // 0x40
} HVQM4Header;

// GOP header (0x14 bytes, before each GOP's records).
typedef struct HVQM4GopHeader {
    u32 prev_gop_size;     // 0x0
    u32 gop_size;          // 0x4
    u32 num_video_frames;  // 0x8
    u32 num_audio_frames;  // 0xC
    u32 unk10;             // 0x10
} HVQM4GopHeader;

// Decoder sequence object (0xC bytes).
typedef struct HVQM4SeqObj {
    void* state;     // 0x0
    u16 frame_width;  // 0x4
    u16 frame_height; // 0x6
    u8 h_sampling;   // 0x8
    u8 v_sampling;   // 0x9
    u8 unkA[2];      // 0xA
} HVQM4SeqObj;

#ifdef __cplusplus
extern "C" {
#endif

void fn_800F350C(void);                                     // HVQM4InitDecoder
void fn_800F352C(HVQM4SeqObj* obj, HVQM4VideoInfo* info);   // HVQM4InitSeqObj
u32 fn_800F3550(HVQM4SeqObj* obj);                          // HVQM4BuffSize
void fn_800F35C4(HVQM4SeqObj* obj, void* buffer);           // HVQM4SetBuffer
void fn_800F3A28(HVQM4SeqObj* obj, void* data, void* out);  // HVQM4DecodeIpic
void fn_800F3F38(HVQM4SeqObj* obj, void* data, void* out, void* ref);  // HVQM4DecodePpic
void fn_800F3F5C(HVQM4SeqObj* obj, void* data, void* out, void* ref1,
                 void* ref2);                               // HVQM4DecodeBpic
// HVQM4 ADPCM audio record decoder (16-bit PCM out; state is 0x30 bytes, zeroed before use).
void fn_800EE3A8(void* data, void* out, u32 channels, u32 format, u32 samples, void* state);

#ifdef __cplusplus
}
#endif

#endif
