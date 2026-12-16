// UNIT-NOTE: the tFileFTT TU: .text 0x801482F0-0x8014910C, .data 0x8024E350-0x8024E450.
#include "pure3d/tFile.h"
#include "pure3d/tFileFTT.h"

extern "C" void* memcpy(void* dst, const void* src, unsigned long n);

// TODO(header): radcore radFileOpen
extern "C" void fn_801DA96C(IRadFile** file, const char* name, int, int, int, int, int, int);
// end TODO(header)

#include "pure3d/tPlatform.h"
#include "pure3d/tLoadManager.h"

// TODO(header): pure3d string helpers
#include "pure3d/utility.h"
// end TODO(header)

// Waits for the pending radcore operation, servicing the load manager unless synchronous.
inline void tFileFTT::Wait() {
    if (!m_sync) {
        m_done = false;
        m_file->AddCompletionCallback(this, 0);
        while (!m_done) {
            tPlatform::Get()->GetContext()->GetLoadManager()->SwitchTask();
        }
    } else {
        m_file->WaitForCompletion();
    }
}

// 0x801482F0
tFileFTT::tFileFTT(const char* name, bool sync)
    : m_file(0), m_fileSize(0), m_prevSize(0), m_position(0), m_readPos(0), m_curBuffer(0),
      m_decompBuffer(0), m_data(0), m_dataPos(0), m_dataSize(0), m_sinceService(0),
      m_compData(0), m_compPos(0), m_compSize(0), m_lastRead(0), m_bufferSize(0) {
    SetFilename(name);
    m_sync = sync;
    unsigned int size = m_sync ? 0x80000 : 0x40000;
    m_raw[0] = new char[size + 0x80];
    m_raw[1] = new char[size + 0x80];
    m_buffers[0] = (char*)(((unsigned int)m_raw[0] & ~0x7F) + 0x80);
    m_buffers[1] = (char*)(((unsigned int)m_raw[1] & ~0x7F) + 0x80);
    m_bufferSize = size;
}

// 0x80148418
tFileFTT::~tFileFTT() {
    if (m_file) {
        m_file->Release();
    }
    delete[] m_raw[0];
    delete[] m_raw[1];
    delete[] m_decompBuffer;
}

// 0x801484B8
bool tFileFTT::EndOfFile() {
    Open();
    return m_position >= m_fileSize;
}

// 0x801484FC
int tFileFTT::GetSize() {
    Open();
    return m_fileSize;
}

// 0x8014852C
void tFileFTT::SetPosition(int position) {
    int delta = position - m_position;
    if (m_dataPos + delta >= 0 && m_dataPos + delta <= m_dataSize) {
        m_dataPos += delta;
        m_position = position;
    } else {
        m_readPos = position & ~0x7FF;
        m_file->SetPositionAsync(m_readPos);
        ReadBlock(m_buffers[!m_curBuffer]);
        m_position = position;
        Refill();
    }
}

// 0x801485D8
void tFileFTT::Advance(int offset) {
    Open();
    unsigned int left = offset;
    if (left != 0) {
        if (m_dataPos + offset <= m_dataSize) {
            m_dataPos += offset;
            m_position += offset;
            return;
        }
        while (left != 0) {
            int n = left;
            if (m_dataPos + (int)left > m_dataSize) {
                n = m_dataSize - m_dataPos;
            }
            left -= n;
            m_dataPos += n;
            m_position += n;
            if (left != 0) {
                Refill();
            }
        }
    }
}

// 0x80148690
int tFileFTT::GetPosition() {
    return m_position;
}

// 0x80148698
void tFileFTT::OnFileOperationsComplete(void* userData) {
    m_done = true;
}

// 0x801486A4
bool tFileFTT::GetData(void* buf, unsigned int count, int size) {
    Open();
    int n = count * size;
    if (n == 0) {
        return true;
    }
    if (m_dataPos + n <= m_dataSize) {
        memcpy(buf, m_data + m_dataPos, n);
        m_dataPos += n;
        m_position += n;
    } else {
        char* dst = (char*)buf;
        while (n > 0) {
            int chunk = n;
            if (m_dataPos + n > m_dataSize) {
                chunk = m_dataSize - m_dataPos;
            }
            memcpy(dst, m_data + m_dataPos, chunk);
            n -= chunk;
            dst += chunk;
            m_dataPos += chunk;
            m_position += chunk;
            if (n > 0) {
                Refill();
            }
        }
    }
    Swap(buf, count, size);
    Service(n);
    return true;
}

// 0x801487C4
void tFileFTT::SetCompressed(bool compressed) {
    m_compressed = compressed;
    if (compressed) {
        m_compPos = m_dataPos;
        m_compData = m_data;
        m_compSize = m_dataSize;
        m_decompBuffer = new char[0x1000];
        m_data = 0;
        m_dataPos = 0;
        m_dataSize = 0;
    }
}

// 0x8014882C
void tFileFTT::SetSize(int size) {
    m_prevSize = m_fileSize;
    m_fileSize = size;
}

// 0x8014883C
void tFileFTT::Service(int bytes) {
    if (!m_sync) {
        if (m_sinceService > 0x7000) {
            m_sinceService = 0;
            tPlatform::Get()->GetContext()->GetLoadManager()->SwitchTask();
        } else {
            m_sinceService += bytes;
        }
    }
}

// Reverses the byte order of n bytes in place.
static inline void SwapEndian(unsigned char* p, int n) {
    for (int i = 0; i < n / 2; i++) {
        unsigned char t = p[i];
        p[i] = p[n - i - 1];
        p[n - i - 1] = t;
    }
}

// 0x80148894
void tFileFTT::Swap(void* buf, unsigned int count, int size) {
    if (m_swap && size != 1) {
        unsigned char* p = (unsigned char*)buf;
        for (unsigned int j = 0; j < count; j++) {
            SwapEndian(p, size);
            p += size;
        }
    }
}

// 0x80148A50
void tFileFTT::ReadBlock(char* buf) {
    unsigned int size = m_bufferSize;
    if (m_readPos < m_fileSize) {
        if (m_readPos + size > m_fileSize) {
            size = m_fileSize - m_readPos;
        }
        m_file->ReadAsync(buf, size);
        m_readPos += size;
        m_lastRead = size;
    }
}

// 0x80148ACC
// Makes the next block of data current: waits for the pending read, flips the buffers and
// starts reading the following block. Compressed files are (packed size, unpacked size, LZR
// data) blocks that may straddle two read buffers.
void tFileFTT::Refill() {
    if (m_compressed) {
        int header[2];
        int pad[3]; // frame filler
        if (m_compPos + 8 <= m_compSize) {
            memcpy(header, m_compData + m_compPos, 8);
            m_compPos += 8;
        } else {
            char* p = (char*)header;
            int n = m_compSize - m_compPos;
            memcpy(p, m_compData + m_compPos, n);
            p += n;
            Wait();
            m_curBuffer = !m_curBuffer;
            m_compData = m_buffers[m_curBuffer];
            m_compPos = 0;
            m_compSize = m_lastRead;
            ReadBlock(m_buffers[!m_curBuffer]);
            int rest = 8 - n;
            memcpy(p, m_compData + m_compPos, rest);
            m_compPos += rest;
        }
        if (m_compPos + header[0] <= m_compSize) {
            Decompress(m_compData + m_compPos, header[0], m_decompBuffer, header[1]);
            m_compPos += header[0];
            m_data = m_decompBuffer;
            m_dataPos = 0;
            m_dataSize = 0x1000;
        } else {
            int n = m_compSize - m_compPos;
            char* p = m_buffers[m_curBuffer];
            memcpy(p, m_compData + m_compPos, n);
            p += n;
            Wait();
            m_curBuffer = !m_curBuffer;
            m_compData = m_buffers[m_curBuffer];
            m_compPos = 0;
            m_compSize = m_lastRead;
            memcpy(p, m_compData + m_compPos, header[0] - n);
            m_compPos += header[0] - n;
            Decompress(m_buffers[!m_curBuffer], header[0], m_decompBuffer, header[1]);
            m_data = m_decompBuffer;
            m_dataPos = 0;
            m_dataSize = 0x1000;
            ReadBlock(m_buffers[!m_curBuffer]);
        }
    } else {
        Wait();
        m_curBuffer = !m_curBuffer;
        m_data = m_buffers[m_curBuffer];
        m_dataPos = 0;
        m_dataSize = m_lastRead;
        ReadBlock(m_buffers[!m_curBuffer]);
    }
}

// 0x80148FA8
void tFileFTT::Open() {
    if (!m_file) {
        fn_801DA96C(&m_file, m_filename, 0, 0, 1, 0, 1, 0);
        Wait();
        m_fileSize = m_file->GetSize();
        ReadBlock(m_buffers[!m_curBuffer]);
    }
}

// The this-adjusting thunks for the IRadFileCompletionCallback part follow.
// @rename 0x801490F4 @24@Release__8tFileFTTFv
// @rename 0x801490FC @24@AddRef__8tFileFTTFv
// @rename 0x80149104 @24@OnFileOperationsComplete__8tFileFTTFPv
