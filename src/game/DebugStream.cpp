// UNIT-NOTE: debug message output TU: .text 0x8013FCD0-0x801400C0, .data 0x8024DB30-0x8024DB60
// (callback table), .bss 0x8029B428 (line buffer), .sbss 0x802A9900-0x802A9910. GC/1.2.5.
// TU 2: debug message output (.text 0x8013FCD0-0x801400C0)

extern "C" char* strcat(char* dst, const char* src);
extern "C" void fn_800FCE00(const char* msg); // default output (OSReport-style)
extern "C" void __register_global_object(void* object, void* dtor, void* list);

typedef void (*MessageCallback)(const char* msg);

static void fn_8013FD98(const char* msg);
static void fn_8013FDB8(const char* msg);
void fn_8013FDD8(int channel, const char* msg);

// channel x callback slot (0x8024DB30)
static MessageCallback s_messageCallbacks[3][4] = {
    {0, fn_8013FD98, 0, 0},
    {0, fn_8013FD98, 0, 0},
    {0, fn_8013FD98, 0, fn_8013FDB8},
};

static char s_lineBuffer[0x400]; // 0x8029B428

// 0x8013FCD0
// Concatenates up to five strings and sends the result to channel 2.
void fn_8013FCD0(int disabled, const char* s0, const char* s1, const char* s2, const char* s3,
                 const char* s4) {
    if (disabled == 0) {
        char buffer[0x100];
        buffer[0] = 0;
        if (s0 != 0) {
            strcat(buffer, s0);
        }
        if (s1 != 0) {
            strcat(buffer, s1);
        }
        if (s2 != 0) {
            strcat(buffer, s2);
        }
        if (s3 != 0) {
            strcat(buffer, s3);
        }
        if (s4 != 0) {
            strcat(buffer, s4);
        }
        fn_8013FDD8(2, buffer);
    }
}

// 0x8013FD98
static void fn_8013FD98(const char* msg) {
    fn_800FCE00(msg);
}

// 0x8013FDB8
static void fn_8013FDB8(const char* msg) {
    fn_800FCE00(msg);
}

// 0x8013FDD8
void fn_8013FDD8(int channel, const char* msg) {
    for (int i = 0; i < 4; i++) {
        if (s_messageCallbacks[channel][i] != 0) {
            s_messageCallbacks[channel][i](msg);
        }
    }
}

// A line-buffered message stream: text accumulates in s_lineBuffer and Flush() sends it, with a
// newline, to every callback of the stream's channel.
class DebugStream {
public:
    DebugStream();                            // 0x8013FF44
    ~DebugStream();                           // 0x8013FF54
    void SetChannel(int channel);             // 0x8013FEF4
    DebugStream& operator<<(const char* s);   // 0x8013FFB8
    DebugStream& operator<<(int manip);       // 0x8014000C (0 = end of line)

    int m_channel;  // 0x0
    bool m_pending; // 0x4
};

// 0x8013FE4C
DebugStream& fn_8013FE4C(int channel) {
    static DebugStream* s_stream;
    static bool s_first = true;
    if (s_first) {
        static DebugStream s_instance;
        s_stream = &s_instance;
        s_first = false;
    }
    s_stream->SetChannel(channel);
    s_stream->m_pending = true;
    return *s_stream;
}

// 0x8013FEF4
void DebugStream::SetChannel(int channel) {
    if (m_pending) {
        *this << 0;
    }
    m_channel = channel;
}

// 0x8013FF44
DebugStream::DebugStream() {
    m_channel = 0;
    m_pending = false;
}

// 0x8013FF54
DebugStream::~DebugStream() {
    if (m_pending) {
        *this << 0;
    }
}

// 0x8013FFB8
DebugStream& DebugStream::operator<<(const char* s) {
    if (s != 0) {
        strcat(s_lineBuffer, s);
    } else {
        strcat(s_lineBuffer, "(null)");
    }
    return *this;
}

// 0x8014000C
// NONMATCHING: frame 8 bytes larger than the target (the inlined fn_8013FDD8 gets an extra frame
// slot); instructions otherwise identical under GC/1.2.5. Tried if instead of switch, hand-inlined
// loop with a channel local, row-pointer / callback locals in fn_8013FDD8: frame unchanged or worse.
DebugStream& DebugStream::operator<<(int manip) {
    switch (manip) {
    case 0:
        strcat(s_lineBuffer, "\n");
        fn_8013FDD8(m_channel, s_lineBuffer);
        s_lineBuffer[0] = 0;
        m_channel = 0;
        m_pending = false;
        break;
    }
    return *this;
}
