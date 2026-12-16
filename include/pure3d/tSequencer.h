#ifndef PURE3D_TSEQUENCER_H
#define PURE3D_TSEQUENCER_H

// pure3d animation sequencer: a text (.seq) script of states (animation + event animation, loop
// mode, transitions) driven per track. TU src/pure3d/tSequencer.cpp:
//   .text 0x801738F8-0x80178BB8 (tokenizer, tSequencerState, tSequencer, tSEQFileHandler::
//   CheckExtension/Load, tSequencerLoader ctor .. ParseEventData, weak dtors,
//   tEventOriginSequencer, tSafeEntityCaster weaks),
//   .data 0x80254870-0x80255400, .sdata2 0x802ABA58-0x802ABA68 (-1.0f, 0.0f, 1.0f).
#include "pure3d/tEntity.h"
#include "pure3d/tChunkHandler.h"
#include "pure3d/tLoadManager.h"
#include "pure3d/tFrameController.h"
#include "pure3d/tEvent.h"

extern "C" int strcmp(const char* a, const char* b);

class tFile;
class tEntityStore;
class tSequencerState;

// Whitespace-separated tokenizer over a whole file read into memory ("//" comments, brace depth).
// Real class name unknown. size 0x2C
class tSEQTokenizer {
public:
    tSEQTokenizer(tFile* file) {
        m_buffer = 0;
        m_length = 0;
        m_depth = 0;
        m_saved = false;
        m_length = file->GetSize();
        m_buffer = new char[m_length];
        file->GetData(m_buffer, m_length, 1);
        m_pos = -1;
        m_tokenLength = 0;
        m_line = 1;
        m_depth = 0;
    }
    ~tSEQTokenizer() {
        if (m_buffer) {
            delete[] m_buffer;
        }
        m_buffer = 0;
        m_length = 0;
        m_pos = 0;
        m_tokenLength = 0;
        m_line = 0;
        m_depth = 0;
        m_saved = false;
    }

    bool NextToken();                       // 0x801738F8
    int GetToken(char* buf, int size);      // 0x80173AC8 copies the current token (NUL-terminated)
    bool IsDelimiter(char c);               // 0x80173BA8 counts lines
    bool IsComment();                       // 0x80173C80 "//"
    int CountTokens(const char* name);      // 0x80173CB4 tokens == name at the current depth
    bool PushState();                       // 0x80173DCC
    bool PopState();                        // 0x80173E10

    // Skips to the next "{" (the copy of the token buffer is a local of this inline; the original
    // calls GetToken out of line here).
    bool FindOpenBrace() {
        char token[128];
        while (m_pos < m_length) {
            GetToken(token, 128);
            if (strcmp(token, "{") == 0) {
                return true;
            }
            NextToken();
        }
        return false;
    }
    bool AtEnd() { return !(m_pos < m_length); }
    int GetLine() { return m_line; }
    int GetDepth() { return m_depth; }

    char* m_buffer;   // 0x0
    int m_length;     // 0x4
    int m_pos;        // 0x8 start of the current token (-1 before the first)
    int m_tokenLength;   // 0xC
    int m_line;       // 0x10
    int m_depth;      // 0x14 brace depth
    bool m_saved;     // 0x18
    int m_savedPos;   // 0x1C
    int m_savedLength;   // 0x20
    int m_savedLine;  // 0x24
    int m_savedDepth; // 0x28
};

// What a transition does to a track; the first 0x10 bytes of tSequencerTransition (also used
// alone as a stack temporary by tSequencer::SetState).
struct tSequencerTransitionBase {
    tSequencerTransitionBase() : type(0), state(0), blend(0.0f), frame(0.0f) {}
    int type;               // 0x0 0 none, 1 play, 2 stop + play, 3 stop, 4/6 blend, 7 the target's default
    tSequencerState* state; // 0x4 target (in a state's transition list: the source state)
    float blend;            // 0x8 blend frames
    float frame;            // 0xC start frame
};

// size 0x20
struct tSequencerTransition : public tSequencerTransitionBase {
    tSequencerTransition() : outFrame(-1.0f), outFrameRange(0.0f), startFrame(0.0f), startFrameRange(0.0f) {}
    float outFrame;        // 0x10 (< 0: any frame)
    float outFrameRange;   // 0x14
    float startFrame;      // 0x18
    float startFrameRange; // 0x1C
    float CalcStartFrame(float t) { float x = t * startFrameRange; return startFrame + x; }
};

// Ref-counted pointer assignment (pure3d's tRefCounted::Assign pattern).
template <class T>
inline void p3dAssign(T*& dst, T* const& src) {
    if (src) {
        src->AddRef();
    }
    if (dst) {
        dst->Release();
    }
    dst = src;
}

// One track of a sequencer. size 0xC
struct tSequencerTrack {
    tSequencerTrack();                                        // 0x801742A4
    void SetRecipient(tEventRecipient* recipient);            // inline
    ~tSequencerTrack();                                       // 0x801742B8 (releases all three)

    void SetState(tSequencerState* state, float speed, float frame, float blend); // 0x80174334
    tSequencerTransition* Update(float deltaTime);
    void SetController(tBlendFrameController* const& c) {
        if (c) {
            c->AddRef();
        }
        if (controller) {
            controller->Release();
        }
        controller = c;
    }
    void SetEvents(tEventController* c) { p3dAssign(events, c); }
    void Stop();

    tSequencerState* state;            // 0x0 (ref-counted)
    tBlendFrameController* controller; // 0x4 (ref-counted)
    tEventController* events;          // 0x8 (ref-counted)
};

// vtable 0x802553A4 { dtor }. size 0x68
class tSequencerState : public tEntity {
public:
    tSequencerState();          // 0x80173E54
    virtual ~tSequencerState(); // 0x80173EF0

    // Advances the track; returns the out transition when the state is done.
    tSequencerTransition* Update(tSequencerTrack* track, float deltaTime); // 0x80173F98
    // The transition into `to` from this state (the target's default when none matches).
    tSequencerTransition* FindTransition(tSequencerState* to); // 0x801741A0
    tSequencerTransition* GetDefaultTransition();               // 0x8017429C

    tAnimation* m_animation;              // 0x10 (ref-counted)
    tEventAnimation* m_eventAnimation;    // 0x14 (ref-counted)
    float m_minFrame;                     // 0x18 -1
    float m_maxFrame;                     // 0x1C -1
    float m_frame;                        // 0x20
    tSequencerTransition m_default;       // 0x24
    int m_track;                          // 0x44
    int m_numTransitions;                 // 0x48
    tSequencerTransition* m_transitions;  // 0x4C new[]
    int m_loopType;                       // 0x50 0 loopforever, 1 loopnhold, 2 loopnout, 3 playkill
    int m_loopCount;                      // 0x54
    int m_loops;                          // 0x58
    tSequencerTransition* m_outTransition; // 0x5C
    float m_frameRate;                    // 0x60 speed scale (1.0)
    int m_unk64;                          // 0x64 never touched in this TU
};

// The event origin handed to the event controllers. vtable 0x80255368
class tEventOrigin {
public:
    virtual int vf08() { return 0; }
};
class tEventOriginSequencer : public tEventOrigin {
public:
    virtual int vf08() { return 1; } // 0x80178B14 (weak)
};

inline tSequencerTransition* tSequencerTrack::Update(float deltaTime) {
    if (state == 0) {
        return 0;
    }
    return state->Update(this, deltaTime);
}

inline void tSequencerTrack::SetRecipient(tEventRecipient* recipient) {
    if (events) {
        events->SetRecipient(recipient);
    }
}

inline void tSequencerTrack::Stop() {
    if (state) {
        state->Release();
        state = 0;
    }
    if (controller) {
        controller->Reset();
    }
    if (events) {
        events->Reset();
    }
}

// vtable 0x80255328 { dtor }. size 0x30
class tSequencer : public tEntity {
public:
    tSequencer() : m_numStates(0), m_states(0), m_numTracks(0), m_tracks(0), m_controller(0),
                   m_speed(1.0f), m_recipient(0) {}
    virtual ~tSequencer(); // 0x801744F0

    tSequencer* Clone();                                           // 0x801745D8
    bool SetState(tUID uid, bool stopOthers);                      // 0x801747A4
    bool StopTracks();                                             // 0x801748C0 (tracks 1..n-1)
    void Advance(float deltaTime);                                 // 0x8017497C
    void SetController(tFrameController* controller, bool clone);  // 0x80174A20
    void SetRecipient(tEventRecipient* recipient);                 // 0x80174B3C
    tSequencerState* FindState(tUID uid);                          // 0x80174BD8
    tEventRecipient* GetRecipient() { return m_recipient; }
    tFrameController* GetController() { return m_controller; }
    void ApplyTransition(tSequencerTransitionBase* transition, tSequencerTrack* track); // 0x80174C30

    int m_numStates;                 // 0x10
    tSequencerState** m_states;      // 0x14 (each ref-counted)
    int m_numTracks;                 // 0x18
    tSequencerTrack* m_tracks;       // 0x1C new[]
    tFrameController* m_controller;  // 0x20 (ref-counted) animtarget
    float m_speed;                   // 0x24
    tEventRecipient* m_recipient;    // 0x28 (ref-counted)
    tEventOriginSequencer m_origin;  // 0x2C
};

// vtable 0x80255278 { dtor, Load (0), CheckChunkID (1), ... }. size 0x18
class tSequencerLoader : public tChunkHandler {
public:
    tSequencerLoader();                                              // 0x80174EF0
    virtual ~tSequencerLoader();                                     // 0x80174F44
    virtual int Load(tChunkFile* file, tEntityStore* store);         // 0x80174FDC (returns 0)
    virtual bool CheckChunkID(unsigned int id);                      // 0x80175120 (returns 1)
    // The vtable slot is 0 in the DOL (followed by 4 more zero words); declared so the class is
    // not abstract. Never defined.
    virtual void ReleaseObject(tEntity* object);

    int LoadFile(tFile* file, tEntityStore* store);                  // 0x80174FE4
    int Parse(tSEQTokenizer* tok);                                   // 0x80175128
    tSequencer* ParseSequencer(tSEQTokenizer* tok);                  // 0x80175290
    bool ParseStates(tSEQTokenizer* tok, tSequencer* sequencer);     // 0x801757F4
    bool ParseState(tSEQTokenizer* tok, tSequencerState* state);     // 0x80175B14
    bool FixupTransitions(tSequencer* sequencer);                    // 0x80177300
    bool BuildTracks(tSequencer* sequencer);                         // 0x801773D4
    bool ParseTransitions(tSEQTokenizer* tok, tSequencerState* state);          // 0x801764B4
    bool ParseTransition(tSEQTokenizer* tok, tSequencerTransition* transition);  // 0x80176838
    tSequencerState* FindState(tSequencer* sequencer, const char* name);         // 0x80177624
    tEventAnimation* ParseEventAnim(tSEQTokenizer* tok);             // 0x801776A8
    tGenericEvent* ParseEvent(tSEQTokenizer* tok, float* time);                  // 0x80177D8C
    bool ParseEventData(tSEQTokenizer* tok, tGenericEvent* event);               // 0x801782F4

    tEntityStore* m_store;              // 0x10
    tBlendFrameController* m_target;    // 0x14 (AddRef'd) animtarget of the sequencer being parsed
};

// vtable 0x802552E0 { dtor, CheckExtension, Load }. size 0x20
class tSEQFileHandler : public tFileHandler {
public:
    virtual ~tSEQFileHandler() {}                              // 0x80178A48 (weak)
    virtual bool CheckExtension(const char* filename);        // 0x80174DD4 ".seq"
    virtual int Load(tFile* file, tEntityStore* store);       // 0x80174ECC

    tSequencerLoader m_loader; // 0x8
};

#endif
