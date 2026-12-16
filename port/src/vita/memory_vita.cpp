// The global operator new / delete on the Vita: zero-filled memory, as on PC (see
// port/src/pc/memory.cpp for why the game needs it). No heap checking here; use the PC build's
// PORT_HEAPCHECK for that.
#include <new>
#include <stdlib.h>

#include "port/platform.h"

static void* Allocate(size_t size) {
    void* p = calloc(1, size ? size : 1);
    if (!p) {
        port_fatal("out of memory allocating %u bytes", (unsigned)size);
    }
    return p;
}

void* operator new(size_t size) {
    return Allocate(size);
}

void* operator new[](size_t size) {
    return Allocate(size);
}

void* operator new(size_t size, const std::nothrow_t&) noexcept {
    return calloc(1, size ? size : 1);
}

void* operator new[](size_t size, const std::nothrow_t&) noexcept {
    return calloc(1, size ? size : 1);
}

void operator delete(void* p) noexcept {
    free(p);
}

void operator delete[](void* p) noexcept {
    free(p);
}

void operator delete(void* p, size_t) noexcept {
    free(p);
}

void operator delete[](void* p, size_t) noexcept {
    free(p);
}
