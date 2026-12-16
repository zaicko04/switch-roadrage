// UNIT-NOTE: the tFile TU (tFile, tFileMem): .text 0x80147B10-0x801482F0; .data
// 0x8024E290-0x8024E350.
#include "pure3d/tFile.h"

extern "C" unsigned long strlen(const char* s);
extern "C" char* strcpy(char* dst, const char* src);
extern "C" void* memset(void* dst, int c, unsigned long n);
extern "C" void* memcpy(void* dst, const void* src, unsigned long n);
#include "pure3d/utility.h"
extern "C" int fn_801535EC(const void* src, int srcSize, void* dst, int dstSize); // LZR decompress

// 0x80147B10
tFile::tFile() {
    m_extension = 0;
    m_name = 0;
    m_filename = 0;
    m_swap = false;
    m_compressed = false;
}

// 0x80147B64
tFile::~tFile() {
    fn_80163500(m_filename);
}

// 0x80147BD0
void tFile::SetFilename(const char* name) {
    if (m_filename) {
        fn_80163500(m_filename);
    }
    m_extension = 0;
    m_name = 0;
    m_filename = 0;
    m_filename = (char*)fn_801634D8(strlen(name) + 1);
    strcpy(m_filename, name);
    m_name = m_filename;
    for (int i = strlen(m_filename); i >= 0; i--) {
        char c = m_filename[i];
        if (c == '\\' || c == '/') {
            m_name = &m_filename[i + 1];
            break;
        }
    }
    m_extension = m_filename + strlen(m_filename);
    for (int i = strlen(m_filename); i >= 0; i--) {
        if (m_filename[i] == '.') {
            m_extension = m_filename + i;
            break;
        }
    }
}

// 0x80147CE8
int tFile::Decompress(const void* src, int srcSize, void* dst, int dstSize) {
    return fn_801535EC(src, srcSize, dst, dstSize);
}

// 0x80147D18
tFileMem::tFileMem(void* buffer, int size, bool owns) {
    m_size = size;
    m_buffer = (unsigned char*)buffer;
    m_cursor = (unsigned char*)buffer;
    m_owns = owns;
    SetFilename("temp.p3d");
}


// Reverses the byte order of n bytes in place.
static inline void SwapBytes(unsigned char* p, int n) {
    for (int i = 0; i < n / 2; i++) {
        unsigned char t = p[i];
        p[i] = p[n - i - 1];
        p[n - i - 1] = t;
    }
}

// Copies n bytes from src to dst, reversing their order.
static inline void CopySwapped(unsigned char* dst, const unsigned char* src, int n) {
    for (int i = 0; i < n / 2; i++) {
        unsigned char t = src[i];
        dst[i] = src[n - i - 1];
        dst[n - i - 1] = t;
    }
}

// 0x80147DC4
tFileMem::~tFileMem() {
    if (m_owns) {
        delete m_buffer;
    }
}

// 0x80147E58
bool tFileMem::GetData(void* buf, unsigned int count, int size) {
    unsigned char* dst = (unsigned char*)buf;
    if (!m_swap || size == 1) {
        memcpy(dst, m_cursor, count * size);
        m_cursor += count * size;
    } else {
        for (unsigned int j = 0; j < count; j++) {
            CopySwapped(dst, m_cursor, size);
            dst += size;
            m_cursor += size;
        }
    }
    return true;
}

// 0x8014804C
bool tFileMem::EndOfFile() {
    return m_cursor >= m_buffer + m_size;
}

// 0x8014806C
int tFileMem::GetSize() {
    return m_size;
}

// 0x80148074
void tFileMem::SetPosition(int position) {
    m_cursor = m_buffer + position;
}

// 0x80148084
void tFileMem::Advance(int offset) {
    m_cursor += offset;
}

// 0x80148094
int tFileMem::GetPosition() {
    return m_cursor - m_buffer;
}

// 0x801480A4
// Inflates the whole buffer in place: a sequence of (packed size, unpacked size, LZR data) blocks.
void tFileMem::SetCompressed(bool compressed) {
    if (compressed) {
        unsigned char* data = new unsigned char[m_size];
        unsigned char* out = data;
        for (unsigned int done = 0; done < (unsigned int)m_size;) {
            int packed = GetLong();
            int unpacked = GetLong();
            Decompress(m_cursor, packed, out, unpacked);
            done += unpacked;
            out += unpacked;
            m_cursor += packed;
        }
        if (m_owns) {
            delete[] m_buffer;
        }
        m_owns = true;
        m_buffer = data;
        m_cursor = data;
    }
}

// 0x8014817C
void tFileMem::SetSize(int size) {
    m_size = size;
}

// 0x80148184
unsigned char tFileMem::GetUChar() {
    return *m_cursor++;
}

// 0x80148198
unsigned short tFileMem::GetUWord() {
    short w = *(short*)m_cursor;
    m_cursor += 2;
    if (m_swap) {
        SwapBytes((unsigned char*)&w, 2);
    }
    short r = w;
    short r2 = r; // second named copy reproduces the sp+0x1C slot
    return r2;
}

// 0x801481DC
long tFileMem::GetLong() {
    long l = *(long*)m_cursor;
    m_cursor += 4;
    if (m_swap) {
        SwapBytes((unsigned char*)&l, 4);
    }
    long r = l;
    return r;
}

// 0x80148230
unsigned long long tFileMem::GetUInt64() {
    unsigned long long v = *(unsigned long long*)m_cursor;
    m_cursor += 8;
    if (m_swap) {
        SwapBytes((unsigned char*)&v, 8);
    }
    unsigned long long r = v;
    return r;
}

// @rename 0x801482B0 GetUInt64__5tFileFv
