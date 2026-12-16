#ifndef PURE3D_TVERTEXOFFSETEXPRESSION_H
#define PURE3D_TVERTEXOFFSETEXPRESSION_H

// pure3d vertex-offset (morph) animation and expressions (round 16, worker C).
//
// Vertex offset animation TU: .text 0x80179A44-0x80179DAC
// (src/pure3d/tVertexOffsetAnimation.cpp):
//   tVertexOffsetAnimation       vtable 0x80255944, size 0x28
//   tVertexOffsetAnimationLoader (chunk 0x4A81, offsets 0x4A80)
// Vertex offset expression TU: .text 0x80179DAC-0x8017B180
// (src/pure3d/tVertexOffsetExpression.cpp; the weak loader dtor at 0x8017B0FC):
//   tVertexOffsetExpression       size 0x30
//   tVertexOffsetExpressionLoader (chunk 0x4A82)
//   tVertexOffsetExpressionMixer  size 0x38 (applies the weighted expressions to a tPolySkin)
#include "pure3d/tAnimation.h"
#include "pure3d/tExpression.h"
#include "pure3d/tChunkHandler.h"

class tDrawable;

// One vertex offset. size 0x10
struct tVertexOffset {
    int index;          // 0x0 vertex index
    rmt::Vector offset; // 0x4
};

// size 0x28
class tVertexOffsetAnimation : public tAnimation {
public:
    tVertexOffsetAnimation() {
        m_numOffsets = 0;
        m_offsets = 0;
    }
    virtual ~tVertexOffsetAnimation(); // 0x80179A44

    tVertexOffset* GetOffsets() { return m_offsets; }

    unsigned int m_unk1C;     // 0x1C
    int m_numOffsets;         // 0x20
    tVertexOffset* m_offsets; // 0x24 new[]
};

class tVertexOffsetAnimationLoader : public tSimpleChunkHandler {
public:
    tVertexOffsetAnimationLoader(); // 0x80179AD0
    virtual ~tVertexOffsetAnimationLoader() {} // 0x80179D28 (weak)
    virtual tEntity* LoadObject(tChunkFile* file, tEntityStore* store); // 0x80179B2C
};

// One expression stage: a list of (offset animation index, weight) pairs. size 0x30
class tVertexOffsetExpression : public tAnimation {
public:
    tVertexOffsetExpression() {
        m_indices = 0;
        m_weights = 0;
        m_count = 0;
    }
    virtual ~tVertexOffsetExpression(); // 0x80179DAC

    unsigned int m_unk1C;    // 0x1C
    unsigned int* m_indices; // 0x20
    float* m_weights;        // 0x24
    unsigned int m_count;    // 0x28
    unsigned int m_unk2C;    // 0x2C
};

class tVertexOffsetExpressionLoader : public tSimpleChunkHandler {
public:
    tVertexOffsetExpressionLoader(); // 0x80179E44
    virtual ~tVertexOffsetExpressionLoader() {} // 0x8017B0FC (weak)
    virtual tEntity* LoadObject(tChunkFile* file, tEntityStore* store); // 0x80179EA0
};

// Applies the weighted vertex offset expressions of its group to a tPolySkin: SetTarget copies the
// positions of every skinned prim group and builds the sorted offset table, Apply blends the offsets
// of the active stages (stages sharing a stage index are blended into one bin, interpolated between
// their expression keys) and writes the positions back. size 0x38
class tVertexOffsetExpressionMixer : public tExpressionMixer {
public:
    // One vertex offset of one expression stage. size 0x18 (ctor weak 0x8017B064)
    struct Offset {
        Offset() : vertex(0), stage(-1), key(-1.0f) {}
        // qsort order: vertex, then stage, then key (weak 0x8017B080)
        static int Compare(const void* pa, const void* pb) {
            const Offset* a = (const Offset*)pa;
            const Offset* b = (const Offset*)pb;
            if (a->vertex < b->vertex) {
                return -1;
            }
            if (a->vertex > b->vertex) {
                return 1;
            }
            if (a->stage < b->stage) {
                return -1;
            }
            if (a->stage > b->stage) {
                return 1;
            }
            if (a->key < b->key) {
                return -1;
            }
            if (a->key > b->key) {
                return 1;
            }
            return 0;
        }

        rmt::Vector* vertex; // 0x0 in m_positions
        int stage;           // 0x4 group stage
        float key;           // 0x8 expression weight this offset belongs to
        rmt::Vector offset;  // 0xC
    };

    tVertexOffsetExpressionMixer();          // 0x8017A03C
    virtual ~tVertexOffsetExpressionMixer(); // 0x8017A090
    virtual void Apply();                                  // 0x0C 0x8017A860
    virtual void SetTarget(tDrawable* target);             // 0x10 0x8017A23C
    virtual tDrawable* GetTarget() { return m_target; }    // 0x14 0x8017B0F4 (weak)
    virtual bool ValidGroup(tExpressionGroup* group);      // 0x18 0x8017A164
    virtual bool ValidTarget(tEntity* entity);             // 0x20 0x8017A1F4
    virtual void RestorePositions();                       // 0x24 0x8017A7A0

    void AssignBins();   // 0x8017A3F0 packs the group's stage indices into bins 0..2
    void BuildOffsets(); // 0x8017AD84

    rmt::Vector** m_basePositions; // 0x20 per prim group (NULL when it has no matrix groups)
    rmt::Vector** m_positions;     // 0x24 per prim group, the blended positions
    tDrawable* m_target;           // 0x28 a tPolySkin, referenced
    Offset* m_offsets;             // 0x2C new[m_numOffsets], sorted
    int m_numBins;                 // 0x30
    int m_numOffsets;              // 0x34
};

#endif
