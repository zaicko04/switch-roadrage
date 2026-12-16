#ifndef GAME_CPRIMGROUPSHADOW_H
#define GAME_CPRIMGROUPSHADOW_H

// The CPrimGroupShadow TU (src/game/CPrimGroupShadow.cpp): .text 0x800BC38C-0x800BE7D0.
// Projected (stencil volume) shadows of primitive groups and the shadow generator / renderer.

#include "pure3d/tDrawable.h"
#include "pure3d/tPrimGroup.h"
#include "pure3d/tVertexList.h"
#include "pddi/pddiTypes.h"

// TODO(header): rmt::Vector (radmath)
#include "radmath/radmath.hpp"
// end TODO(header)


// Light / projection setup shared by the shadows. vtable 0x80217174 (CShadowGenerator), size 0x38
class CShadowGenerator : public tRefCounted {
public:
    CShadowGenerator();
    virtual ~CShadowGenerator();
    void SetPosition(rmt::Vector position);

    rmt::Vector m_lightDir;  // 0x8
    rmt::Vector m_position;  // 0x14
    tRefCounted* m_unk20;    // 0x20
    float m_unk24;           // 0x24
    tRefCounted* m_unk28;    // 0x28
    float m_length;          // 0x2C shadow volume length
    unsigned char m_pad30[0x4];
    pddiColour m_colour;     // 0x34
};

// TODO(header): IRenderable (vtable 0x80205A94)
#ifndef GAME_IRENDERABLE_DECLARED
#define GAME_IRENDERABLE_DECLARED
class IRenderable {
public:
    virtual ~IRenderable() {}
    virtual void Display() = 0;
};
#endif
// end TODO(header)

// Draws the shadow pass (registered with the render engine). vtable 0x802170AC, size 0x3C
class ShadowRenderable : public IRenderable {
public:
    ShadowRenderable();
    virtual ~ShadowRenderable();
    virtual void Display();

    CShadowGenerator m_generator; // 0x4
};


// Shadow volume of one primitive group: the triangles with their neighbours, face normals,
// light-facing flags and the silhouette edges. vtable 0x80217134, size 0x38
class CPrimGroupShadow : public tDrawable {
public:
    struct Triangle {
        unsigned short m_vertex[3];    // 0x0
        unsigned short m_neighbour[3]; // 0x6 0xFFFF: none
    };

    CPrimGroupShadow(tPrimGroup* primGroup);
    virtual ~CPrimGroupShadow();
    virtual void Display();
    int GetNumTriangles(int primType, int numVertices);
    void FindNeighbours();
    void Build();
    void FindSilhouette();
    void SetBlendMode2();
    void SetBlendMode3();
    void SetGenerator(CShadowGenerator* generator);

    unsigned short m_primType;       // 0x10
    unsigned short m_numTriangles;   // 0x12
    unsigned short m_numEdges;       // 0x14
    unsigned short m_maxEdges;       // 0x16
    Triangle* m_triangles;           // 0x18
    rmt::Vector* m_vertices;         // 0x1C
    rmt::Vector* m_normals;          // 0x20
    unsigned char* m_facing;         // 0x24
    unsigned short* m_edges;         // 0x28 pairs of vertex indices
    tPrimGroupStreamed* m_primGroup; // 0x2C
    CShadowGenerator* m_generator;   // 0x30
    unsigned char m_pad34[0x4];
};

#endif
