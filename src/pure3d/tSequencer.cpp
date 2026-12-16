// UNIT-NOTE: the tSequencer TU: .text 0x801738F8-0x80178BB8 (tSEQTokenizer, tSequencerState,
// tSequencerTrack, tSequencer, tSEQFileHandler, tSequencerLoader incl. the text-script parser
// members, then the weak ~tSEQFileHandler, tEventOriginSequencer::vf08 and
// tSafeEntityCaster<T>::Cast for tEventAnimation / tAnimation / tBlendFrameController),
// .data 0x80254870-0x80255400, .sdata 0x802A65E8-0x802A66BC, .sdata2 0x802ABA58-0x802ABA68.
#include "pure3d/tSequencer.h"
#include "pure3d/tEntityStore.h"
#include "pure3d/tAnimation.h"

// TODO(header): msl
extern "C" void* memcpy(void* dst, const void* src, unsigned long n);
extern "C" unsigned long strlen(const char* s);
extern "C" unsigned char lbl_801FE4F8[256]; // __ctype_map
extern "C" unsigned char lbl_801FE5F8[256]; // __lower_map
extern "C" int atoi(const char* s);
extern "C" double fn_80100F8C(const char* s); // atof
inline int isalnum(int c) { return lbl_801FE4F8[(unsigned char)c] & 0xD0; }
inline int tolower(int c) { return c == -1 ? -1 : (int)lbl_801FE5F8[(unsigned char)c]; }
// end TODO(header)
// TODO(header): pure3d debug print (0x80150534)
extern "C" void fn_80150534(const char* fmt, ...);
// end TODO(header)

// TODO(header): tSequencer (tSEQTokenizer inline; the original also calls GetToken out of line here,
// so it is defined before GetToken)
// Skips to the "}" that closes the current block.
inline bool SkipToCloseBrace(tSEQTokenizer* tok) {
    char token[128];
    while (tok->m_pos < tok->m_length) {
        tok->GetToken(token, 128);
        if (strcmp(token, "}") == 0) {
            return true;
        }
        tok->NextToken();
    }
    return false;
}
// end TODO(header)

// 0x801738F8
bool tSEQTokenizer::NextToken() {
    if (m_buffer == 0) {
        return false;
    }
    if (m_pos >= 0) {
        m_pos += m_tokenLength + 1;
    } else {
        m_pos = 0;
    }
    m_tokenLength = 0;
    while (m_pos < m_length && IsDelimiter(m_buffer[m_pos])) {
        m_pos++;
    }
    if (m_pos >= m_length) {
        return false;
    }
    int remaining = m_length - m_pos;
    while (m_tokenLength < remaining && !IsDelimiter(m_buffer[m_pos + m_tokenLength])) {
        m_tokenLength++;
    }
    if (IsComment()) {
        m_tokenLength = 0;
        while (m_pos < m_length && m_buffer[m_pos] != '\n') {
            m_pos++;
        }
        if (m_pos >= m_length) {
            return false;
        }
        m_line++;
        return NextToken();
    }
    if (m_tokenLength == 1) {
        if (m_buffer[m_pos] == '{') {
            m_depth++;
        }
        if (m_buffer[m_pos] == '}') {
            m_depth--;
        }
    }
    return true;
}

// 0x80173AC8
int tSEQTokenizer::GetToken(char* buf, int size) {
    if (m_buffer == 0) {
        return 0;
    }
    if (buf == 0 || size == 0) {
        return m_tokenLength;
    }
    if (m_pos < 0) {
        return 0;
    }
    buf[0] = 0;
    if (size < m_tokenLength) {
        memcpy(buf, m_buffer + m_pos, size - 1);
        buf[size - 1] = 0;
    } else {
        memcpy(buf, m_buffer + m_pos, m_tokenLength);
        buf[m_tokenLength] = 0;
    }
    return m_tokenLength;
}

// 0x80173BA8
bool tSEQTokenizer::IsDelimiter(char c) {
    if (c == '\n') {
        m_line++;
    }
    if (isalnum(c)) {
        return false;
    }
    if (c == '_') {
        return false;
    }
    if (c == '+') {
        return false;
    }
    if (c == '-') {
        return false;
    }
    if (c == '{') {
        return false;
    }
    if (c == '}') {
        return false;
    }
    if (c == '/') {
        return false;
    }
    if (c == '.') {
        return false;
    }
    if (c == ':') {
        return false;
    }
    if (c == '\\') {
        return false;
    }
    return true;
}

// 0x80173C80
bool tSEQTokenizer::IsComment() {
    char* p = m_buffer + m_pos;
    if (p[0] == '/' && p[1] == '/') {
        return true;
    }
    return false;
}

#pragma auto_inline off
// 0x80173CB4
int tSEQTokenizer::CountTokens(const char* name) {
    if (!PushState()) {
        return 0;
    }
    int count = 0;
    int depth = m_depth;
    char token[256];
    while (m_depth >= depth) {
        if (m_pos >= m_length) {
            break;
        }
        NextToken();
        GetToken(token, 256);
        if (m_depth == depth && strcmp(name, token) == 0) {
            count++;
        }
    }
    PopState();
    return count;
}
#pragma auto_inline reset

// 0x80173DCC
bool tSEQTokenizer::PushState() {
    if (m_saved) {
        return false;
    }
    m_saved = true;
    m_savedPos = m_pos;
    m_savedLength = m_tokenLength;
    m_savedLine = m_line;
    m_savedDepth = m_depth;
    return true;
}

// 0x80173E10
bool tSEQTokenizer::PopState() {
    if (!m_saved) {
        return false;
    }
    m_saved = false;
    m_pos = m_savedPos;
    m_tokenLength = m_savedLength;
    m_line = m_savedLine;
    m_depth = m_savedDepth;
    return true;
}

// 0x80173E54
tSequencerState::tSequencerState()
    : m_animation(0), m_eventAnimation(0), m_minFrame(-1.0f), m_maxFrame(-1.0f), m_frame(0.0f),
      m_track(0), m_numTransitions(0), m_transitions(0), m_loopType(0), m_loopCount(0),
      m_outTransition(0), m_frameRate(1.0f) {}

// 0x80173EF0
tSequencerState::~tSequencerState() {
    if (m_animation) {
        m_animation->Release();
    }
    if (m_eventAnimation) {
        m_eventAnimation->Release();
    }
    if (m_transitions) {
        delete[] m_transitions;
    }
    if (m_outTransition) {
        delete m_outTransition;
    }
}

// NONMATCHING: regalloc of this/track/controller (r25.. vs r31..) (97.1%).
// 0x80173F98
tSequencerTransition* tSequencerState::Update(tSequencerTrack* track, float deltaTime) {
    bool loop = false;
    bool out = false;
    tBlendFrameController* controller = track->controller;
    tEventController* events = track->events;
    switch (m_loopType) {
    case 0:
        loop = true;
        break;
    case 1:
    case 2:
        if (m_loops < m_loopCount) {
            loop = true;
        } else {
            loop = false;
            if (m_loopType == 2) {
                out = true;
            }
        }
        break;
    case 3:
        loop = false;
        break;
    }
    if (controller && controller->GetAnimation()) {
        tAnimation* anim = controller->GetAnimation();
        bool cyclic = anim->m_cyclic;
        anim->m_cyclic = loop;
        float prev = m_frame;
        controller->Advance(deltaTime, true);
        m_frame = controller->GetFrame();
        if (m_frame < prev) {
            m_loops++;
        }
        anim->m_cyclic = cyclic;
    }
    if (events && events->GetAnimation()) {
        tAnimation* anim = events->GetAnimation();
        bool cyclic = anim->m_cyclic;
        anim->m_cyclic = loop;
        events->Advance(deltaTime, true);
        anim->m_cyclic = cyclic;
    }
    if (out && m_outTransition && controller->GetAnimation()) {
        if (m_frame >= m_outTransition->outFrame &&
            m_frame <= m_outTransition->outFrame + m_outTransition->outFrameRange) {
            return m_outTransition;
        }
    }
    return 0;
}

// NONMATCHING: target stores frame via stfsx base+(i*32+0xC) instead of stfs 0xC(r3) (94.8%).
// 0x801741A0
tSequencerTransition* tSequencerState::FindTransition(tSequencerState* to) {
    if (to == 0) {
        return 0;
    }
    for (int i = 0; i < to->m_numTransitions; i++) {
        tSequencerTransition* t = &to->m_transitions[i];
        if (t->state == this) {
            if (t->outFrame < 0.0f) {
                to->m_transitions[i].frame = to->m_transitions[i].CalcStartFrame(m_frame - t->outFrame);
                return &to->m_transitions[i];
            }
            float hi = t->outFrame + t->outFrameRange;
            if (!(m_frame < t->outFrame) && !(m_frame > hi)) {
                to->m_transitions[i].frame = to->m_transitions[i].CalcStartFrame(m_frame - t->outFrame);
                return &to->m_transitions[i];
            }
        }
    }
    return to->GetDefaultTransition();
}

// 0x8017429C
tSequencerTransition* tSequencerState::GetDefaultTransition() {
    return &m_default;
}

// 0x801742A4
tSequencerTrack::tSequencerTrack() : state(0), controller(0), events(0) {}

// 0x801742B8
tSequencerTrack::~tSequencerTrack() {
    if (state) {
        state->Release();
    }
    if (controller) {
        controller->Release();
    }
    if (events) {
        events->Release();
    }
}

// NONMATCHING: minor float register order (99.3%).
// 0x80174334
void tSequencerTrack::SetState(tSequencerState* s, float speed, float frame, float blend) {
    if (s) {
        s->AddRef();
    }
    if (state) {
        state->Release();
    }
    state = s;
    state->m_loops = 1;
    tAnimation* anim = s->m_animation;
    float end = s->m_maxFrame + 1.0f;
    tEventAnimation* eventAnim = s->m_eventAnimation;
    float start = s->m_minFrame;
    if (anim && controller) {
        controller->SetRelativeSpeed(speed * s->m_frameRate);
        controller->SetFrameRange(start, end);
        controller->SetAnimation(anim, frame, blend);
    } else if (controller) {
        controller->Reset();
    }
    if (eventAnim && events) {
        events->SetRelativeSpeed(speed * s->m_frameRate);
        events->SetFrameRange(start, end);
        events->SetAnimation(eventAnim, frame, blend);
    } else if (events) {
        events->Reset();
    }
}

// 0x801744F0
tSequencer::~tSequencer() {
    for (int i = 0; i < m_numStates; i++) {
        if (m_states[i]) {
            m_states[i]->Release();
        }
    }
    delete[] m_states;
    if (m_tracks) {
        delete[] m_tracks;
    }
    if (m_controller) {
        m_controller->Release();
    }
    if (m_recipient) {
        m_recipient->Release();
    }
}

// NONMATCHING: frame 0x48 vs 0x38 and the order of the loop-index init after __construct_new_array (96.4%).
// 0x801745D8
tSequencer* tSequencer::Clone() {
    tSequencer* seq = new tSequencer;
    seq->m_controller = 0;
    seq->m_speed = m_speed;
    seq->m_recipient = m_recipient;
    if (seq->m_recipient) {
        seq->m_recipient->AddRef();
    }
    seq->m_numStates = m_numStates;
    seq->m_states = new tSequencerState*[seq->m_numStates];
    for (int i = 0; i < m_numStates; i++) {
        seq->m_states[i] = m_states[i];
        seq->m_states[i]->AddRef();
    }
    seq->m_numTracks = m_numTracks;
    seq->m_tracks = new tSequencerTrack[seq->m_numTracks];
    for (int j = 0; j < seq->m_numTracks; j++) {
        seq->m_tracks[j].SetEvents(new tEventController);
        seq->m_tracks[j].events->SetUserData(&seq->m_origin);
    }
    return seq;
}

// NONMATCHING: frame 0x48 vs 0x40 (temporary transition slot 8 bytes higher) (99.8%).
// 0x801747A4
bool tSequencer::SetState(tUID uid, bool stopOthers) {
    if (stopOthers) {
        StopTracks();
    }
    tSequencerState* state = FindState(uid);
    if (state == 0) {
        return false;
    }
    tSequencerTrack* track = &m_tracks[state->m_track];
    if (track->state) {
        tSequencerTransition* t = track->state->FindTransition(state);
        if (t) {
            if (t->type == 0) {
                return false;
            }
            tSequencerTransitionBase tmp;
            tmp.type = t->type;
            tmp.state = state;
            tmp.blend = t->blend;
            tmp.frame = t->frame;
            ApplyTransition(&tmp, track);
        }
        return true;
    }
    track->SetState(state, m_speed, 0.0f, 0.0f);
    return false;
}

// 0x801748C0
bool tSequencer::StopTracks() {
    for (int i = 1; i < m_numTracks; i++) {
        m_tracks[i].Stop();
    }
    return true;
}

// 0x8017497C
void tSequencer::Advance(float deltaTime) {
    for (int i = 0; i < m_numTracks; i++) {
        tSequencerTransition* t = m_tracks[i].Update(deltaTime);
        if (t) {
            ApplyTransition(t, &m_tracks[i]);
        }
    }
}

// NONMATCHING: frame matches; this/blend/flag register assignment differs (target: this r31, i r25, blend r26) (93.7%).
inline tBlendFrameController* SeqCastBlend(tEntity* e) {
    tBlendFrameController* r = dynamic_cast<tBlendFrameController*>(e);
    return r;
}

// 0x80174A20
void tSequencer::SetController(tFrameController* controller, bool clone) {
    p3dAssign(m_controller, controller);
    tBlendFrameController* blend = SeqCastBlend(GetController());
    for (int i = 0; i < m_numTracks; i++) {
        if (clone && blend) {
            m_tracks[i].SetController((tBlendFrameController*)blend->Clone());
        } else {
            m_tracks[i].SetController(blend);
        }
    }
}

// 0x80174B3C
void tSequencer::SetRecipient(tEventRecipient* recipient) {
    if (recipient) {
        recipient->AddRef();
    }
    if (m_recipient) {
        m_recipient->Release();
    }
    m_recipient = recipient;
    for (int i = 0; i < m_numTracks; i++) {
        m_tracks[i].SetRecipient(GetRecipient());
    }
}

// 0x80174BD8
tSequencerState* tSequencer::FindState(tUID uid) {
    for (int i = 0; i < m_numStates; i++) {
        if (uid == m_states[i]->GetUID()) {
            return m_states[i];
        }
    }
    return 0;
}

// NONMATCHING: switch default branch laid out as beq-to-end vs bne/b (99.0%).
// 0x80174C30
void tSequencer::ApplyTransition(tSequencerTransitionBase* t, tSequencerTrack* track) {
    if (t == 0 || track == 0) {
        return;
    }
    if (t->type == 7) {
        t = t->state->GetDefaultTransition();
    }
    switch (t->type) {
    case 1:
        track->SetState(t->state, m_speed, t->frame, 0.0f);
        break;
    case 2:
        track->Stop();
        track->SetState(t->state, m_speed, t->frame, 0.0f);
        break;
    case 3:
        track->Stop();
        break;
    case 4:
        track->SetState(t->state, m_speed, t->frame, t->blend);
        break;
    case 6:
        track->SetState(t->state, m_speed, t->frame, t->blend);
        break;
    }
}

// NONMATCHING: frame 0x38 vs 0x30 and add operand order filename+len (99.4%).
// 0x80174DD4
bool tSEQFileHandler::CheckExtension(const char* filename) {
    int len = strlen(filename);
    if (len >= 4 && filename[len - 4] == '.' && tolower(filename[len - 3]) == 's' &&
        tolower(filename[len - 2]) == 'e' && tolower(filename[len - 1]) == 'q') {
        return true;
    }
    return false;
}

// 0x80174ECC
int tSEQFileHandler::Load(tFile* file, tEntityStore* store) {
    return m_loader.LoadFile(file, store);
}

// 0x80174EF0
tSequencerLoader::tSequencerLoader() {
    m_target = 0;
    m_store = 0;
}

// 0x80174F44
tSequencerLoader::~tSequencerLoader() {
    if (m_target) {
        m_target->Release();
    }
    if (m_store) {
        m_store->Release();
    }
}

// 0x80174FDC
int tSequencerLoader::Load(tChunkFile* file, tEntityStore* store) {
    return 0;
}

// 0x80174FE4
int tSequencerLoader::LoadFile(tFile* file, tEntityStore* store) {
    m_store = store;
    m_target = 0;
    if (file == 0) {
        m_store = 0;
        return 1;
    }
    tSEQTokenizer* tok = new tSEQTokenizer(file);
    int result = Parse(tok);
    delete tok;
    m_store = 0;
    return result;
}

// 0x80175120
bool tSequencerLoader::CheckChunkID(unsigned int id) {
    return true;
}

// 0x80175128
int tSequencerLoader::Parse(tSEQTokenizer* tok) {
    char token[128];
    while (tok->m_pos < tok->m_length) {
        if (!tok->NextToken()) {
            continue;
        }
        tok->GetToken(token, 128);
        if (strcmp(token, "sequencer") == 0) {
            tSequencer* seq = ParseSequencer(tok);
            if (seq) {
                m_store->Store(seq);
            }
        } else if (strcmp(token, "eventanim") == 0) {
            tEventAnimation* anim = ParseEventAnim(tok);
            if (anim) {
                m_store->Store(anim);
            }
        } else {
            fn_80150534("Script Unrecognised token on line %d: %s\n", tok->m_line, token);
        }
    }
    return 0;
}

// NONMATCHING: frame 0x1e8 vs 0x1d8 with a one-register shift in callee-saved allocation (96.8%).
// 0x80175290
tSequencer* tSequencerLoader::ParseSequencer(tSEQTokenizer* tok) {
    char token[128];
    char value[128];
    tok->GetToken(token, 128);
    if (strcmp(token, "sequencer") != 0) {
        return 0;
    }
    int line = tok->m_line;
    if (!tok->FindOpenBrace()) {
        fn_80150534("Sequencer definition on line %d missing open brace.\n", line);
        return 0;
    }
    tSequencer* seq = new tSequencer;
    while (tok->m_pos < tok->m_length) {
        tok->NextToken();
        tok->GetToken(token, 128);
        if (strcmp("name", token) == 0) {
            tok->NextToken();
            tok->GetToken(value, 128);
            seq->SetName(value);
        } else if (strcmp("animtarget", token) == 0) {
            tok->NextToken();
            tok->GetToken(value, 128);
            tBlendFrameController* target = m_store->FindUID<tBlendFrameController>(tName::MakeUID(value));
            if (target) {
                m_target = target;
                m_target->AddRef();
            }
        } else if (strcmp("speed", token) == 0) {
            tok->NextToken();
            tok->GetToken(value, 128);
            float speed = fn_80100F8C(value);
            if (speed > 0.0f) {
                seq->m_speed = speed;
            }
        } else if (strcmp("states", token) == 0) {
            ParseStates(tok, seq);
        } else if (strcmp("}", token) == 0) {
            break;
        } else {
            fn_80150534("Sequencer Unrecognised token on line %d: %s\n", tok->m_line, token);
        }
    }
    if (tok->m_pos >= tok->m_length) {
        fn_80150534("Error parsing sequener defined on line %d  No end brace!\n", line);
        seq->Release();
        return 0;
    }
    if (!FixupTransitions(seq)) {
        fn_80150534("Error fixing up the state transitions.\n");
        seq->Release();
        return 0;
    }
    if (!BuildTracks(seq)) {
        fn_80150534("Error building the subparts.\n");
        seq->Release();
        return 0;
    }
    return seq;
}

// NONMATCHING: one register swap (99.6%).
// 0x801757F4
bool tSequencerLoader::ParseStates(tSEQTokenizer* tok, tSequencer* seq) {
    char token[128];
    tok->GetToken(token, 128);
    if (strcmp(token, "states") != 0) {
        return false;
    }
    int line = tok->m_line;
    if (!tok->FindOpenBrace()) {
        fn_80150534("States definition on line %d missing open brace.\n", line);
        return false;
    }
    seq->m_numStates = tok->CountTokens("state");
    seq->m_states = new tSequencerState*[seq->m_numStates];
    for (int i = 0; i < seq->m_numStates; i++) {
        seq->m_states[i] = new tSequencerState;
        seq->m_states[i]->AddRef();
    }
    int n = 0;
    while (tok->m_pos < tok->m_length) {
        tok->NextToken();
        tok->GetToken(token, 128);
        if (strcmp("state", token) == 0) {
            if (n < 0) {
                fn_80150534("Error parsing states line %d, must set count before defining a state.\n",
                            tok->m_line);
            } else if (n >= seq->m_numStates) {
                fn_80150534("Error parsing states line %d, more states have been defined thet the count specifies.\n",
                            tok->m_line);
            } else if (ParseState(tok, seq->m_states[n])) {
                n++;
            }
        } else if (strcmp("}", token) == 0) {
            break;
        } else {
            fn_80150534("States Unrecognised token on line %d: %s\n", tok->m_line, token);
        }
    }
    if (tok->m_pos >= tok->m_length) {
        fn_80150534("Error parsing states defined on line %d  No end brace!\n", line);
        seq->Release();
        return false;
    }
    return true;
}


// TODO(header): tSequencer (tSEQTokenizer inline) A new[] copy of the current token, or 0.
inline char* CopyToken(tSEQTokenizer* tok) {
    if (!tok->m_buffer) {
        return 0;
    }
    if (tok->m_pos >= tok->m_length) {
        return 0;
    }
    if (tok->m_tokenLength == 0) {
        return 0;
    }
    if (tok->m_pos < 0) {
        return 0;
    }
    char* s = new char[tok->m_tokenLength + 1];
    memcpy(s, tok->m_buffer + tok->m_pos, tok->m_tokenLength);
    s[tok->m_tokenLength] = 0;
    return s;
}
// end TODO(header)

// 0x80175B14
// NONMATCHING: every inlined GetToken in the original keeps an unfolded `buf != 0` test on the stack
// buffer (addic. r0, r1, X) and the frame is 8-0x18 bytes bigger, which shifts the buffers and the
// register allocation; the code is otherwise the same (source shape of that inline unknown)
bool tSequencerLoader::ParseState(tSEQTokenizer* tok, tSequencerState* state) {
    char token[128];
    char value[128];
    tok->GetToken(token, 128);
    if (strcmp(token, "state") != 0) {
        return false;
    }
    int line = tok->m_line;
    if (!tok->FindOpenBrace()) {
        fn_80150534("State definition on line %d missing open brace.\n", line);
        return false;
    }
    while (tok->m_pos < tok->m_length) {
        tok->NextToken();
        tok->GetToken(token, 128);
        if (strcmp("name", token) == 0) {
            tok->NextToken();
            tok->GetToken(value, 128);
            state->SetName(value);
        } else if (strcmp("anim", token) == 0) {
            tok->NextToken();
            tok->GetToken(value, 128);
            tAnimation* anim = m_store->FindUID<tAnimation>(tName::MakeUID(value));
            if (anim) {
                state->m_animation = anim;
                state->m_animation->AddRef();
            }
        } else if (strcmp("event", token) == 0) {
            tok->NextToken();
            tok->GetToken(value, 128);
            state->m_eventAnimation = m_store->FindUID<tEventAnimation>(tName::MakeUID(value));
            if (state->m_eventAnimation) {
                state->m_eventAnimation->AddRef();
            }
        } else if (strcmp("minframe", token) == 0) {
            tok->NextToken();
            tok->GetToken(value, 128);
            state->m_minFrame = fn_80100F8C(value);
        } else if (strcmp("maxframe", token) == 0) {
            tok->NextToken();
            tok->GetToken(value, 128);
            state->m_maxFrame = fn_80100F8C(value);
        } else if (strcmp("subpart", token) == 0) {
            tok->NextToken();
            tok->GetToken(value, 128);
            state->m_track = atoi(value);
        } else if (strcmp("loop", token) == 0) {
            tok->NextToken();
            tok->GetToken(value, 128);
            if (strcmp("loopforever", value) == 0) {
                state->m_loopType = 0;
            } else if (strcmp("loopnhold", value) == 0) {
                state->m_loopType = 1;
            } else if (strcmp("loopnout", value) == 0) {
                state->m_loopType = 2;
            } else if (strcmp("playkill", value) == 0) {
                state->m_loopType = 3;
            } else {
                state->m_loopType = 0;
                fn_80150534("Error parsing State, Bad loop type on line %d\n", tok->m_line);
            }
        } else if (strcmp("loopcount", token) == 0) {
            tok->NextToken();
            tok->GetToken(value, 128);
            state->m_loopCount = atoi(value);
        } else if (strcmp("speed", token) == 0) {
            tok->NextToken();
            tok->GetToken(value, 128);
            state->m_frameRate = fn_80100F8C(value);
        } else if (strcmp("outtransition", token) == 0) {
            state->m_outTransition = new tSequencerTransition;
            ParseTransition(tok, state->m_outTransition);
        } else if (strcmp("transitions", token) == 0) {
            ParseTransitions(tok, state);
        } else if (strcmp("}", token) == 0) {
            break;
        } else {
            fn_80150534("State Unrecognised token on line %d: %s\n", tok->m_line, token);
        }
    }
    if (tok->m_pos >= tok->m_length) {
        fn_80150534("Error parsing state defined on line %d.  No end brace!\n", line);
        return false;
    }
    return true;
}

// 0x801764B4
// NONMATCHING: every inlined GetToken in the original keeps an unfolded `buf != 0` test on the stack
// buffer (addic. r0, r1, X) and the frame is 8-0x18 bytes bigger, which shifts the buffers and the
// register allocation; the code is otherwise the same (source shape of that inline unknown)
bool tSequencerLoader::ParseTransitions(tSEQTokenizer* tok, tSequencerState* state) {
    char token[128];
    tok->GetToken(token, 128);
    if (strcmp(token, "transitions") != 0) {
        return false;
    }
    int line = tok->m_line;
    if (!tok->FindOpenBrace()) {
        fn_80150534("Transitions definition on line %d missing open brace.\n", line);
        return false;
    }
    int n = 0;
    state->m_transitions = 0;
    state->m_numTransitions = tok->CountTokens("transition");
    if (state->m_numTransitions > 0) {
        state->m_transitions = new tSequencerTransition[state->m_numTransitions];
        for (int i = 0; i < state->m_numTransitions; i++) {
            state->m_transitions[i].state = 0;
            state->m_transitions[i].blend = 0.0f;
            state->m_transitions[i].outFrame = -1.0f;
            state->m_transitions[i].outFrameRange = 0.0f;
            state->m_transitions[i].startFrame = 0.0f;
            state->m_transitions[i].startFrameRange = 0.0f;
        }
    }
    while (tok->m_pos < tok->m_length) {
        tok->NextToken();
        tok->GetToken(token, 128);
        if (strcmp("transition", token) == 0 || strcmp("default", token) == 0) {
            if (token[0] == 'd') {
                ParseTransition(tok, &state->m_default);
            } else if (ParseTransition(tok, &state->m_transitions[n])) {
                n++;
            }
        } else if (strcmp("}", token) == 0) {
            break;
        } else {
            fn_80150534("Transitions unrecognised token on line %d: %s\n", tok->m_line, token);
        }
    }
    if (tok->m_pos >= tok->m_length) {
        fn_80150534("Error parsing transitions defined on line %d.  No end brace!\n", line);
        return false;
    }
    return true;
}

// @rename 0x80176808 __ct__20tSequencerTransitionFv

// 0x80176838
// NONMATCHING: every inlined GetToken in the original keeps an unfolded `buf != 0` test on the stack
// buffer (addic. r0, r1, X) and the frame is 8-0x18 bytes bigger, which shifts the buffers and the
// register allocation; the code is otherwise the same (source shape of that inline unknown)
bool tSequencerLoader::ParseTransition(tSEQTokenizer* tok, tSequencerTransition* transition) {
    char token[128];
    char value[128];
    tok->GetToken(token, 128);
    if (strcmp(token, "transition") != 0 && strcmp(token, "default") != 0 &&
        strcmp(token, "outtransition") != 0) {
        return false;
    }
    bool notOut = strcmp(token, "outtransition") != 0;
    int line = tok->m_line;
    if (!tok->FindOpenBrace()) {
        fn_80150534("%s definition on line %d missing open brace.\n", token, line);
        return false;
    }
    while (tok->m_pos < tok->m_length) {
        tok->NextToken();
        tok->GetToken(token, 128);
        if (strcmp("from", token) == 0 && notOut) {
            tok->NextToken();
            tok->GetToken(value, 128);
            transition->state = (tSequencerState*)CopyToken(tok); // the name until FixupTransitions
        } else if (strcmp("dest", token) == 0 && !notOut) {
            tok->NextToken();
            tok->GetToken(value, 128);
            transition->state = (tSequencerState*)CopyToken(tok); // the name until FixupTransitions
        } else if (strcmp("time", token) == 0) {
            tok->NextToken();
            tok->GetToken(value, 128);
            transition->blend = fn_80100F8C(value);
        } else if (strcmp("outframe", token) == 0) {
            tok->NextToken();
            tok->GetToken(value, 128);
            transition->outFrame = fn_80100F8C(value);
            transition->outFrameRange = 1.0f;
        } else if (strcmp("outframerange", token) == 0) {
            tok->NextToken();
            tok->GetToken(value, 128);
            transition->outFrame = fn_80100F8C(value);
            tok->NextToken();
            tok->GetToken(value, 128);
            transition->outFrameRange = 1.0f + ((float)fn_80100F8C(value) - transition->outFrame);
        } else if (strcmp("startframe", token) == 0) {
            tok->NextToken();
            tok->GetToken(value, 128);
            transition->startFrame = fn_80100F8C(value);
            transition->startFrameRange = 0.0f;
        } else if (strcmp("startframerange", token) == 0) {
            tok->NextToken();
            tok->GetToken(value, 128);
            transition->startFrame = fn_80100F8C(value);
            tok->NextToken();
            tok->GetToken(value, 128);
            transition->startFrameRange = fn_80100F8C(value);
        } else if (strcmp("command", token) == 0) {
            tok->NextToken();
            tok->GetToken(value, 128);
            if (strcmp("invalid", value) == 0) {
                transition->type = 0;
            } else if (strcmp("start", value) == 0) {
                transition->type = 1;
            } else if (strcmp("replace", value) == 0) {
                transition->type = 2;
            } else if (strcmp("kill", value) == 0) {
                transition->type = 3;
            } else if (strcmp("blendin", value) == 0) {
                transition->type = 4;
            } else if (strcmp("blendout", value) == 0) {
                transition->type = 5;
            } else if (strcmp("crossfade", value) == 0) {
                transition->type = 6;
            } else if (strcmp("usedefault", value) == 0) {
                transition->type = 7;
            } else {
                transition->type = 2;
                fn_80150534("Error parsing Transition, Bad command on line %d\n", tok->m_line);
            }
        } else if (strcmp("}", token) == 0) {
            break;
        } else {
            fn_80150534("Transition Unrecognised token on line %d: %s\n", tok->m_line, token);
        }
    }
    if (tok->m_pos >= tok->m_length) {
        fn_80150534("Error parsing transition defined on line %d.  No end brace!\n", line);
        return false;
    }
    return true;
}

// 0x80177300
bool tSequencerLoader::FixupTransitions(tSequencer* sequencer) {
    for (int i = 0; i < sequencer->m_numStates; i++) {
        tSequencerState* state = sequencer->m_states[i];
        if (state->m_outTransition) {
            char* name = (char*)state->m_outTransition->state;
            state->m_outTransition->state = FindState(sequencer, name);
            delete[] name;
        }
        for (int j = 0; j < state->m_numTransitions; j++) {
            char* name = (char*)state->m_transitions[j].state;
            state->m_transitions[j].state = FindState(sequencer, name);
            delete[] name;
        }
    }
    return true;
}

void AssignTrackController(tBlendFrameController*& dst, tBlendFrameController* const& src);

// 0x801773D4
// NONMATCHING: the original passes the cast `blend` through a stack temporary in both branches and
// keeps it in a register; here CW binds the reference to the variable itself (frame 0x20 smaller)
bool tSequencerLoader::BuildTracks(tSequencer* sequencer) {
    int maxTrack = 0;
    int i;
    for (i = 0; i < sequencer->m_numStates; i++) {
        if (sequencer->m_states[i]->m_track > maxTrack) {
            maxTrack = sequencer->m_states[i]->m_track;
        }
    }
    sequencer->m_numTracks = maxTrack + 1;
    sequencer->m_tracks = new tSequencerTrack[sequencer->m_numTracks];
    tFrameController* controller = m_target;
    if (controller) {
        controller->AddRef();
    }
    if (sequencer->m_controller) {
        sequencer->m_controller->Release();
    }
    sequencer->m_controller = controller;
    tFrameController* blend = dynamic_cast<tBlendFrameController*>((tEntity*)sequencer->m_controller);
    for (i = 0; i < sequencer->m_numTracks; i++) {
        if (blend) {
            AssignTrackController(sequencer->m_tracks[i].controller, (tBlendFrameController*)blend->Clone());
        } else {
            AssignTrackController(sequencer->m_tracks[i].controller, (tBlendFrameController*)blend);
        }
    }
    if (m_target) {
        m_target->Release();
        m_target = 0;
    }
    for (i = 0; i < sequencer->m_numTracks; i++) {
        tEventController* events = new tEventController;
        tSequencerTrack* subpart = &sequencer->m_tracks[i];
        if (events) {
            events->AddRef();
        }
        if (subpart->events) {
            subpart->events->Release();
        }
        subpart->events = events;
        sequencer->m_tracks[i].events->SetUserData(&sequencer->m_origin);
    }
    return true;
}

// 0x801775C0
void AssignTrackController(tBlendFrameController*& dst, tBlendFrameController* const& src) {
    if (src) {
        src->AddRef();
    }
    if (dst) {
        dst->Release();
    }
    dst = src;
}

// 0x80177624
tSequencerState* tSequencerLoader::FindState(tSequencer* sequencer, const char* name) {
    tUID uid = tName::MakeUID(name);
    for (int i = 0; i < sequencer->m_numStates; i++) {
        if (sequencer->m_states[i]->GetUID() == uid) {
            return sequencer->m_states[i];
        }
    }
    return 0;
}

// 0x801776A8
// NONMATCHING: every inlined GetToken in the original keeps an unfolded `buf != 0` test on the stack
// buffer (addic. r0, r1, X) and the frame is 8-0x18 bytes bigger, which shifts the buffers and the
// register allocation; the code is otherwise the same (source shape of that inline unknown)
tEventAnimation* tSequencerLoader::ParseEventAnim(tSEQTokenizer* tok) {
    char token[128];
    char value[128];
    tok->GetToken(token, 128);
    if (strcmp(token, "eventanim") != 0) {
        return 0;
    }
    int line = tok->m_line;
    if (!tok->FindOpenBrace()) {
        fn_80150534("EventAnim definition on line %d missing open brace.\n", line);
        return 0;
    }
    tEventAnimation* anim = new tEventAnimation(0);
    int count = tok->CountTokens("event");
    anim->m_count = count;
    anim->m_times = new float[count];
    anim->m_events = new tEvent*[count];
    for (int i = 0; i < count; i++) {
        anim->m_times[i] = 0.0f;
        anim->m_events[i] = 0;
    }
    int n = 0;
    while (tok->m_pos < tok->m_length) {
        tok->NextToken();
        tok->GetToken(token, 128);
        if (strcmp("name", token) == 0) {
            tok->NextToken();
            tok->GetToken(value, 128);
            anim->SetName(value);
        } else if (strcmp("framerate", token) == 0) {
            tok->NextToken();
            tok->GetToken(value, 128);
            anim->m_frameRate = fn_80100F8C(value);
        } else if (strcmp("length", token) == 0) {
            tok->NextToken();
            tok->GetToken(value, 128);
            anim->m_numFrames = atoi(value);
        } else if (strcmp("cyclic", token) == 0) {
            tok->NextToken();
            tok->GetToken(value, 128);
            anim->m_cyclic = atoi(value) != 0;
        } else if (strcmp("event", token) == 0) {
            if (n >= count) {
                fn_80150534("ParseEventAnim error: more events in an event animation then specified, line %d\n",
                            tok->m_line);
                SkipToCloseBrace(tok);
            } else {
                float time;
                tGenericEvent* event = ParseEvent(tok, &time);
                if (event) {
                    event->AddRef();
                    anim->m_events[n] = event;
                    anim->m_times[n] = time;
                    n++;
                }
            }
        } else if (strcmp("}", token) == 0) {
            break;
        } else {
            fn_80150534("ParseEventAnim Unrecognised token on line %d: %s\n", tok->m_line, token);
        }
    }
    if (tok->m_pos >= tok->m_length) {
        fn_80150534("Error parsing event anim defined on line %d  No end brace!\n", line);
        anim->Release();
        return 0;
    }
    return anim;
}

// 0x80177D8C
// NONMATCHING: every inlined GetToken in the original keeps an unfolded `buf != 0` test on the stack
// buffer (addic. r0, r1, X) and the frame is 8-0x18 bytes bigger, which shifts the buffers and the
// register allocation; the code is otherwise the same (source shape of that inline unknown)
tGenericEvent* tSequencerLoader::ParseEvent(tSEQTokenizer* tok, float* time) {
    char token[128];
    char value[128];
    tok->GetToken(token, 128);
    if (strcmp(token, "event") != 0) {
        return 0;
    }
    int line = tok->m_line;
    if (!tok->FindOpenBrace()) {
        fn_80150534("Event definition on line %d missing open brace.\n", line);
        return 0;
    }
    tGenericEvent* event = new tGenericEvent;
    event->SetType(0);
    event->SetData(0, false);
    while (tok->m_pos < tok->m_length) {
        tok->NextToken();
        tok->GetToken(token, 128);
        if (strcmp("name", token) == 0) {
            tok->NextToken();
            tok->GetToken(value, 128);
            event->SetName(value);
        } else if (strcmp("address", token) == 0) {
            tok->NextToken();
            tok->GetToken(value, 128);
            event->SetSubName(value);
        } else if (strcmp("param", token) == 0) {
            tok->NextToken();
            tok->GetToken(value, 128);
            event->SetValue(atoi(value));
        } else if (strcmp("time", token) == 0) {
            tok->NextToken();
            tok->GetToken(value, 128);
            *time = fn_80100F8C(value);
        } else if (strcmp("data", token) == 0) {
            ParseEventData(tok, event);
        } else if (strcmp("}", token) == 0) {
            break;
        } else {
            fn_80150534("ParseEvent Unrecognised token on line %d: %s\n", tok->m_line, token);
        }
    }
    if (tok->m_pos >= tok->m_length) {
        fn_80150534("Error parsing event defined on line %d  No end brace!\n", line);
        delete event;
        *time = 0.0f;
        return 0;
    }
    return event;
}

// 0x801782F4
// NONMATCHING: every inlined GetToken in the original keeps an unfolded `buf != 0` test on the stack
// buffer (addic. r0, r1, X) and the frame is 8-0x18 bytes bigger, which shifts the buffers and the
// register allocation; the code is otherwise the same (source shape of that inline unknown)
bool tSequencerLoader::ParseEventData(tSEQTokenizer* tok, tGenericEvent* event) {
    char token[128];
    char value[128];
    tok->GetToken(token, 128);
    if (strcmp(token, "data") != 0) {
        return false;
    }
    int line = tok->m_line;
    if ((unsigned int)event->GetType() != 0) { // GetType really returns an unsigned size
        fn_80150534("ParesEventData error: Data already defined for event. error on line %d\n", tok->m_line);
        return false;
    }
    if (!tok->FindOpenBrace()) {
        fn_80150534("EventData definition on line %d missing open brace.\n", line);
        return false;
    }
    tok->PushState();
    int size = 0;
    int stringOffset = 0;
    int slot = 0;
    while (tok->m_pos < tok->m_length) {
        tok->NextToken();
        tok->GetToken(token, 128);
        if (strcmp("int", token) == 0) {
            size += 4;
            stringOffset += 4;
            tok->NextToken();
        } else if (strcmp("float", token) == 0) {
            size += 4;
            stringOffset += 4;
            tok->NextToken();
        } else if (strcmp("string", token) == 0) {
            tok->NextToken();
            size += 4;
            stringOffset += 4;
            tok->GetToken(value, 128);
            size += (strlen(value) + 4) & ~3;
        } else if (strcmp("}", token) == 0) {
            break;
        } else {
            fn_80150534("ParseEventData Unrecognised token on line %d: %s\n", tok->m_line, token);
        }
    }
    char* data = new char[size];
    event->SetType(size);
    event->SetData(data, true);
    tok->PopState();
    int* p = (int*)data;
    while (tok->m_pos < tok->m_length) {
        tok->NextToken();
        tok->GetToken(token, 128);
        if (strcmp("int", token) == 0) {
            tok->NextToken();
            tok->GetToken(value, 128);
            *p = atoi(value);
            slot += 4;
            p++;
        } else if (strcmp("float", token) == 0) {
            tok->NextToken();
            tok->GetToken(value, 128);
            slot += 4;
            *(float*)p = fn_80100F8C(value);
            p++;
        } else if (strcmp("string", token) == 0) {
            tok->NextToken();
            int length = tok->GetToken(0, 0);
            char** s = (char**)(data + slot);
            *s = data + stringOffset;
            slot += 4;
            p++;
            tok->GetToken(*s, length + 1);
            stringOffset += (length + 3) & ~3;
        } else if (strcmp("}", token) == 0) {
            break;
        } else {
            fn_80150534("ParseEventData Unrecognised token on line %d: %s\n", tok->m_line, token);
        }
    }
    if (tok->m_pos >= tok->m_length) {
        fn_80150534("Error parsing event data defined on line %d  No end brace!\n", line);
        return false;
    }
    return true;
}

// @rename 0x80178A48 __dt__15tSEQFileHandlerFv
// @rename 0x80178B14 vf08__21tEventOriginSequencerFv
// @rename 0x80178B1C Cast__36tSafeEntityCaster<15tEventAnimation>FP7tEntity
// @rename 0x80178B50 Cast__31tSafeEntityCaster<10tAnimation>FP7tEntity
// @rename 0x80178B84 Cast__42tSafeEntityCaster<21tBlendFrameController>FP7tEntity
