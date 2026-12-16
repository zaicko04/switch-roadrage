// UNIT-NOTE: the geometry TU (tGeometry, tGeometryLoader, tGeometryLoaderV13, then the weak loader
// destructors): .text 0x8014AED4-0x8014B9E4, .data 0x8024E6D0-0x8024E890, .sdata2
// 0x802AB890-0x802AB898.
#include "pure3d/tGeometry.h"
#include "pure3d/tChunkFile.h"

typedef unsigned long size_t;
extern "C" void* memset(void* dst, int c, size_t n);

#include "pure3d/tVertexList.h"

// ---------------------------------------------------------------------------------------------
// tGeometry

// 0x8014AED4
tGeometry::tGeometry(int numPrimGroups) {
    m_unk38 = 0;
    m_unk3C = 0;
    m_numPrimGroups = numPrimGroups;
    m_sphere.m_centre[0] = 0.0f;
    m_sphere.m_centre[1] = 0.0f;
    m_sphere.m_centre[2] = 0.0f;
    m_sphere.m_radius = 1.0f;
    m_box.m_low[0] = 0.0f;
    m_box.m_low[1] = 0.0f;
    m_box.m_low[2] = 0.0f;
    m_box.m_high[0] = 0.0f;
    m_box.m_high[1] = 0.0f;
    m_box.m_high[2] = 0.0f;
    m_primGroups = new tPrimGroup*[m_numPrimGroups];
    memset(m_primGroups, 0, m_numPrimGroups * sizeof(tPrimGroup*));
}

// 0x8014AF94
tGeometry::~tGeometry() {
    delete[] m_unk3C;
    for (int i = 0; i < m_numPrimGroups; i++) {
        tPrimGroup*& primGroup = m_primGroups[i];
        if (primGroup) {
            primGroup->Release();
            primGroup = 0;
        }
    }
    delete[] m_primGroups;
}

// 0x8014B058
tShader* tGeometry::GetShader(int i) {
    tPrimGroup* primGroup = m_primGroups[i];
    if (primGroup) {
        return primGroup->m_shader;
    }
    return 0;
}

// 0x8014B07C
void tGeometry::SetShader(int i, tShader* shader) {
    if (m_primGroups[i]) {
        m_primGroups[i]->SetShader(shader);
    }
}

// 0x8014B0B4
void tGeometry::SetPrimGroup(int i, tPrimGroup* primGroup) {
    tPrimGroup** slot = &m_primGroups[i];
    if (primGroup) {
        primGroup->AddRef();
    }
    if (*slot) {
        (*slot)->Release();
    }
    *slot = primGroup;
}

// 0x8014B114
void tGeometry::Display() {
    for (int i = 0; i < m_numPrimGroups; i++) {
        if (m_primGroups[i]) {
            m_primGroups[i]->Display();
        }
    }
}

// 0x8014B18C
void tGeometry::SetBoundingBox(float x0, float y0, float z0, float x1, float y1, float z1) {
    m_box.m_low[0] = x0;
    m_box.m_low[1] = y0;
    m_box.m_low[2] = z0;
    m_box.m_high[0] = x1;
    m_box.m_high[1] = y1;
    m_box.m_high[2] = z1;
}

// 0x8014B1A8
void tGeometry::SetBoundingSphere(float x, float y, float z, float r) {
    m_sphere.m_centre[0] = x;
    m_sphere.m_centre[1] = y;
    m_sphere.m_centre[2] = z;
    m_sphere.m_radius = r;
}

// ---------------------------------------------------------------------------------------------
// tGeometryLoader

// 0x8014B1BC
tGeometry* tGeometryLoader::CreateGeometry(int numPrimGroups) {
    return new tGeometry(numPrimGroups);
}

// 0x8014B20C
tEntity* tGeometryLoader::LoadObject(tChunkFile* file, tEntityStore* store) {
    char name[256];
    int pad; // frame filler: the original frame has one more stack slot (an inline temporary)
    file->GetPString(name);
    bool oldVersion = file->GetLong() != 1;
    int numPrimGroups = file->GetLong();
    tGeometry* geometry = CreateGeometry(numPrimGroups);
    geometry->SetName(name);

    int i = 0;
    while (file->ChunksRemaining()) {
        file->BeginChunk();
        unsigned int id = file->GetCurrentID();
        switch (id) {
        case 0x10002: {
            tPrimGroupLoader loader;
            loader.m_formatMask = m_unk1C;
            tPrimGroup* primGroup;
            if (m_unk19 && oldVersion) {
                primGroup = loader.Load(file, store);
            } else {
                primGroup = loader.LoadStreamed(file, store);
            }
            primGroup->AddRef();
            geometry->m_primGroups[i++] = primGroup;
            break;
        }
        case 0x10003: {
            float x0 = file->GetFloat();
            float y0 = file->GetFloat();
            float z0 = file->GetFloat();
            float x1 = file->GetFloat();
            float y1 = file->GetFloat();
            float z1 = file->GetFloat();
            geometry->SetBoundingBox(x0, y0, z0, x1, y1, z1);
            break;
        }
        case 0x10004: {
            float x = file->GetFloat();
            float y = file->GetFloat();
            float z = file->GetFloat();
            float r = file->GetFloat();
            geometry->SetBoundingSphere(x, y, z, r);
            break;
        }
        }
        file->EndChunk();
    }
    return geometry;
}

// ---------------------------------------------------------------------------------------------
// tGeometryLoaderV13

// 0x8014B550
tGeometry* tGeometryLoaderV13::CreateGeometry(int numPrimGroups) {
    return new tGeometry(numPrimGroups);
}

// NONMATCHING: the float spill slots sit 4 bytes lower than in the target (0x88.. vs 0x8C..);
// code otherwise identical (callees unnamed)
// 0x8014B5A0
tEntity* tGeometryLoaderV13::LoadObject(tChunkFile* file, tEntityStore* store) {
    char name[256];
    int pad[6]; // frame filler: the original frame has more stack slots (inline temporaries)
    file->GetPString(name);
    file->GetLong();
    int numPrimGroups = file->GetLong();
    tGeometry* geometry = CreateGeometry(numPrimGroups);
    geometry->SetName(name);

    int i = 0;
    tVertexList* vertexList = 0;
    while (file->ChunksRemaining()) {
        file->BeginChunk();
        unsigned int id = file->GetCurrentID();
        switch (id) {
        case 0x3101: {
            tVertexListLoader loader;
            vertexList = loader.LoadObject(file, m_unk1C);
            vertexList->AddRef();
            break;
        }
        case 0x3107: {
            tPrimGroupLoaderV13 loader;
            tPrimGroup* primGroup = loader.Load(file, store, vertexList, true);
            primGroup->AddRef();
            geometry->m_primGroups[i++] = primGroup;
            break;
        }
        case 0x2008: {
            float x0 = file->GetFloat();
            float y0 = file->GetFloat();
            float z0 = file->GetFloat();
            float x1 = file->GetFloat();
            float y1 = file->GetFloat();
            float z1 = file->GetFloat();
            geometry->SetBoundingBox(x0, y0, z0, x1, y1, z1);
            break;
        }
        case 0x2009: {
            float x = file->GetFloat();
            float y = file->GetFloat();
            float z = file->GetFloat();
            float r = file->GetFloat();
            geometry->SetBoundingSphere(x, y, z, r);
            break;
        }
        }
        file->EndChunk();
    }
    if (vertexList) {
        vertexList->Release();
    }
    return geometry;
}

// @rename 0x8014AF94 __dt__9tGeometryFv
// @rename 0x8014B058 GetShader__9tGeometryFi
// @rename 0x8014B07C SetShader__9tGeometryFiP7tShader
// @rename 0x8014B0B4 SetPrimGroup__9tGeometryFiP10tPrimGroup
// @rename 0x8014B114 Display__9tGeometryFv
// @rename 0x8014B18C SetBoundingBox__9tGeometryFffffff
// @rename 0x8014B1A8 SetBoundingSphere__9tGeometryFffff
// @rename 0x8014B1BC CreateGeometry__15tGeometryLoaderFi
// @rename 0x8014B20C LoadObject__15tGeometryLoaderFP10tChunkFileP12tEntityStore
// @rename 0x8014B550 CreateGeometry__18tGeometryLoaderV13Fi
// @rename 0x8014B5A0 LoadObject__18tGeometryLoaderV13FP10tChunkFileP12tEntityStore
// @rename 0x8014B8DC __dt__18tGeometryLoaderV13Fv
// @rename 0x8014B960 __dt__15tGeometryLoaderFv
