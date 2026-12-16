#ifndef SCROOBY_ASYNCFILELOADER_H
#define SCROOBY_ASYNCFILELOADER_H

// AsyncFileLoader: reads a whole file asynchronously through radFile (size first, then the data)
// and hands the buffer to an AsyncFileLoaderCallback. One request at a time.
// TU src/game/AsyncFileLoader.cpp: .text 0x8011D890-0x8011DD8C,
// .data 0x8024B4C8-0x8024B680 (vtable 0x8024B640), .sdata 0x802A4CF0-0x802A4D18,
// .rodata 0x80200EC0 (the zeroed message buffer template).

#include "scrooby/FeAllocatesMemory.h"

#include "radcore/IRefCount.h"

#include "radcore/radfile.h"

// Told when a file has been read: the size and the buffer (owned by the callback), or (0, 0).
class AsyncFileLoaderCallback {
public:
    virtual void OnLoadComplete(int size, char* buffer) = 0;
};

// vtable 0x8024B640 { AddRef, Release, OnFileOperationsComplete, dtor }, 0x20 bytes.
class AsyncFileLoader : public IRadFileCompletionCallback, public FeAllocatesMemory {
public:
    AsyncFileLoader();          // 0x8011D890
    virtual ~AsyncFileLoader(); // 0x8011D8D4

    // Reads `filename` into `buffer` (bufferSize bytes; 0 = allocate size + 10 bytes on the
    // Scrooby heap lbl_802A4D48).
    void LoadFile(const char* filename, AsyncFileLoaderCallback* callback, char* buffer = 0,
                  unsigned int bufferSize = 0);                  // 0x8011D948
    virtual void OnFileOperationsComplete(void* userData);      // 0x8011DA78
    void LoadCementLibrary(const char* filename);               // 0x8011DBC4 (synchronously)
    virtual void AddRef();                                      // 0x8011DC44
    virtual void Release();                                     // 0x8011DC54

    unsigned int m_refCount;            // 0x4
    unsigned int m_size;                // 0x8
    char* m_buffer;                     // 0xC
    unsigned int m_bufferSize;          // 0x10
    IRadFile* m_file;                   // 0x14
    AsyncFileLoaderCallback* m_callback; // 0x18
    bool m_busy;                        // 0x1C
};

#endif
