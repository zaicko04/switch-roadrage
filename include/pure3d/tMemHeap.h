#ifndef PURE3D_TMEMHEAP_H
#define PURE3D_TMEMHEAP_H

// pure3d tMemHeap: a grow-only heap carved out of a chain of fixed-size blocks; everything is
// released at once. TU .text 0x801545B4-0x8015491C (head of the provisional unit
// pure3d/tPNGHandler.cpp), .data 0x8024F8A0-0x8024F8B8 ("tMemHeap", vtable 0x8024F8AC),
// .sdata 0x802A5B08 (RTTI). Used by the console scripter (game/Console_ObjectScripter*.cpp, which
// still call it through a `Pool` stand-in). Method names are from behaviour. size 0x28

class tMemHeap {
public:
    // One block: this header, then `size` bytes of storage. size 0xC
    struct Block {
        unsigned int size; // 0x0
        Block* next;       // 0x4
        char* data;        // 0x8 points just past the header
    };

    tMemHeap(unsigned int blockSize); // 0x801545B4 (the argument is ignored: blocks are 0x1000)
    virtual ~tMemHeap();              // 0x80154608
    void Init(unsigned int size);     // 0x80154668 frees everything, then optionally preallocates
    Block* NewBlock(unsigned int size); // 0x801546EC
    void FreeAll();                   // 0x80154754
    void* Allocate(unsigned int size); // 0x801547C0 4-byte granular

    unsigned int m_blockSize;  // 0x4
    unsigned int m_used;       // 0x8 bytes used in the current block
    unsigned int m_totalSize;  // 0xC bytes in all blocks
    int m_blockCount;          // 0x10
    int m_allocCount;          // 0x14
    unsigned int m_wasted;     // 0x18 tails of blocks left unused
    unsigned int m_free;       // 0x1C bytes left in the current block
    Block* m_first;            // 0x20
    Block* m_current;          // 0x24
};

#endif
