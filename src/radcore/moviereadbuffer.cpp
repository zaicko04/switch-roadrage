// UNIT-NOTE: radcore/moviereadbuffer.cpp: .text 0x801F9E1C-0x801FA34C, .data 0x80269518-0x802695E0.
#include "radcore/moviereadbuffer.h"
extern "C" void* memcpy(void* dst, const void* src, unsigned long n);

// 0x801F9E1C
MovieReadBuffer::MovieReadBuffer(const char* fileName, unsigned int bufferSize,
                                 unsigned int threshold)
    : m_refCount(1), m_size(bufferSize), m_threshold(threshold) {
    m_buffer = (char*)fn_801D15B8(m_thisAllocator, m_size, 0x20);
    m_readPos = m_buffer;
    m_writePos = m_buffer;
    m_available = 0;
    m_filePos = 0;
    m_pending = 0;
    m_reading = true;
    fn_801DA96C(&m_file, fileName, 0, 0, 1, 0, 1, 0);
    m_file->AddCompletionCallback(this, 0);
}

// 0x801F9F24
MovieReadBuffer::~MovieReadBuffer() {
    m_file->Release();
    fn_801D1654(m_thisAllocator, m_buffer);
}

// 0x801F9FC4
bool MovieReadBuffer::Read(void* dst, unsigned int size) {
    bool ok = false;
    unsigned int rest;
    unsigned int toEnd;
    if (m_available >= size) {
        if ((unsigned int)(m_buffer + m_size - m_readPos) >= size) {
            memcpy(dst, m_readPos, size);
            m_readPos += size;
            if (m_readPos == m_buffer + m_size) {
                m_readPos = m_buffer;
            }
            m_available -= size;
        } else {
            toEnd = m_buffer + m_size - m_readPos;
            memcpy(dst, m_readPos, toEnd);
            dst = (char*)dst + toEnd;
            rest = size - toEnd;
            m_readPos = m_buffer;
            m_available -= toEnd;
            memcpy(dst, m_readPos, rest);
            m_readPos += rest;
            m_available -= rest;
        }
        ok = true;
    }
    if (!m_reading) {
        OnFileOperationsComplete(0);
    }
    return ok;
}

// 0x801FA0E4
void MovieReadBuffer::Reset() {
    m_readPos = m_buffer;
    m_writePos = m_buffer;
    m_available = 0;
    m_filePos = 0;
    m_pending = 0;
    m_file->SetPositionAsync(0);
    if (!m_reading) {
        m_reading = true;
        m_file->AddCompletionCallback(this, 0);
    }
}

// 0x801FA174
void MovieReadBuffer::OnFileOperationsComplete(void* userData) {
    m_reading = false;
    m_filePos += m_pending;
    m_available += m_pending;
    m_writePos += m_pending;
    if (m_writePos == m_buffer + m_size) {
        m_writePos = m_buffer;
    }
    m_pending = 0;
    if (m_available <= m_threshold) {
        m_pending = m_size - m_available;
        unsigned int toEnd = m_buffer + m_size - m_writePos;
        if (toEnd < m_pending) {
            m_pending = toEnd;
        }
        if (m_file->GetSize() - m_filePos < m_pending) {
            m_pending = m_file->GetSize() - m_filePos;
        }
    }
    if (m_pending != 0) {
        m_reading = true;
        m_file->ReadAsync(m_writePos, m_pending);
        m_file->AddCompletionCallback(this, 0);
    }
}

// 0x801FA2CC
bool MovieReadBuffer::IsReading() {
    return m_reading;
}

// 0x801FA2D4
void MovieReadBuffer::AddRef() {
    m_refCount++;
}

// 0x801FA2E4
void MovieReadBuffer::Release() {
    m_refCount--;
    if (m_refCount == 0) {
        delete this;
    }
}

// @rename 0x801FA334 @4@__dt__15MovieReadBufferFv
// @rename 0x801FA33C @12@Release__15MovieReadBufferFv
// @rename 0x801FA344 @12@AddRef__15MovieReadBufferFv
