// UNIT-NOTE: pddiObject + the pddi aligned allocator TU: .text 0x801A1D94-0x801A1EEC,
// .data 0x8025C670-0x8025C698. No .sdata / .bss / .ctors.
#include "pddi/gc/gcShader.h"
#include "pddi/pddiRenderContext.h"
#include "pddi/pddiDevice.h"
#include "pddi/pddiPrimStream.h"
#include "radmath/matrix.hpp"

// ---------------------------------------------------------------------------------------------
// pddiObject

// 0x801A1D94
pddiObject::pddiObject() {
    m_refCount = 0;
    m_lastError = 1;
}

// 0x801A1DB4
pddiObject::~pddiObject() {}

// 0x801A1E00
void pddiObject::AddRef() {
    m_refCount++;
}

// 0x801A1E10
void pddiObject::Release() {
    m_refCount--;
    if (m_refCount < 1) {
        delete this;
    }
}

// 0x801A1E60
int pddiObject::GetLastError() {
    return m_lastError;
}

// 0x801A1E68
// Aligned allocation: the block start is kept in the word before the aligned pointer.
static inline unsigned int* pddiAllocWords(unsigned int bytes) { unsigned int* p = new unsigned int[bytes / 4]; return p; }
extern "C" void* fn_801A1E68(unsigned int size, unsigned int alignment) {
    unsigned int mask = ~(alignment - 1);
    unsigned int total = alignment + size;
    unsigned int* memory = pddiAllocWords(mask & (total + 3));
    unsigned int* aligned = (unsigned int*)(mask & (alignment - 1 + (unsigned int)memory + sizeof(void*)));
    aligned[-1] = (unsigned int)memory;
    return aligned;
}

// 0x801A1EC8
extern "C" void fn_801A1EC8(void* memory) {
    delete[] (unsigned int*)((unsigned int*)memory)[-1];
}
