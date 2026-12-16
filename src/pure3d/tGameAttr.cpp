// UNIT-NOTE: the gameattr TU: .text 0x8014A474-0x8014AED4, .data 0x8024E5D0-0x8024E6D0 (no
// .sdata2). The tGameAttr vtable (key function: the destructor) is the last object of the TU's
// .data, so the destructor is defined first.
#include "pure3d/tGameAttr.h"
#include "pure3d/tChunkFile.h"

// TODO(header): MSL C library
typedef unsigned long size_t;
extern "C" size_t strlen(const char* s);
extern "C" char* strcpy(char* dst, const char* src);
extern "C" void* memcpy(void* dst, const void* src, size_t n);
// end TODO(header)

// TODO(header): rmt::Vector / rmt::Matrix and pure3d tColour (only the layout is used here)
struct tGameAttrVector {
    float x, y, z;
};
struct tGameAttrMatrix {
    float m[4][4];
};
struct tGameAttrColour {
    unsigned int c;
};
// end TODO(header)
inline tGameAttrColour MakeAttrColour(unsigned int v) { tGameAttrColour c; c.c = v; return c; }

// 0x8014A474
tGameAttr::~tGameAttr() {
    if (m_ints) {
        delete[] m_ints;
    }
    if (m_floats) {
        delete[] m_floats;
    }
    if (m_matrices) {
        delete[] m_matrices;
    }
    if (m_vectors) {
        delete[] m_vectors;
    }
    if (m_colours) {
        delete[] m_colours;
    }
}

// 0x8014A550
tGameAttrLoader::tGameAttrLoader() : tSimpleChunkHandler(0x12000) {
}

inline tGameAttr* NewGameAttr(tGameAttr* attr) {
    if (!attr) {
        attr = new tGameAttr;
    }
    return attr;
}

inline void AllocParams(tGameAttr::Param*& params, int numParams) {
    if (!params) {
        params = new tGameAttr::Param[numParams];
    }
}

inline void AddParam(tGameAttr::Param*& params, const char* name, const void* data, int size) {
    tGameAttr::Param* p = params;
    int i = 0;
    while (p[i].m_name) {
        i++;
    }
    p[i].SetName(name);
    params[i].SetData(data, size);
}

// NONMATCHING: same instruction count and structure (97.2%); register allocation of the result
// (the target keeps attr in r31, news into r29 and copies with `mr r31, r29`) and the stack layout
// (frame 0x260 vs 0x298): the target puts the case values in order vector 0xD4, matrix 0x94,
// colour 0x90 (+ GetLong temp 0x8C), int 0x88, float 0x80 (+ temp 0x84), with all conversion
// temps packed below. Declaring the values at function scope in that order reproduces the order
// but not the packing. The colour copy through a temp is reproduced by MakeAttrColour.
// 0x8014A5B0
tEntity* tGameAttrLoader::LoadObject(tChunkFile* file, tEntityStore* store) {
    char name[128];
    char paramName[128];
    file->GetPString(name);
    int version = file->GetLong();
    int numParams = file->GetLong();
    tGameAttr* attr = 0;

    while (file->ChunksRemaining()) {
        file->BeginChunk();
        switch (file->GetCurrentID()) {
        case 0x12001: {
            attr = NewGameAttr(attr);
            AllocParams(attr->m_ints, numParams);
            char* n = file->GetPString(paramName);
            int value = file->GetLong();
            AddParam(attr->m_ints, n, &value, sizeof(value));
            break;
        }
        case 0x12002: {
            attr = NewGameAttr(attr);
            AllocParams(attr->m_floats, numParams);
            char* n = file->GetPString(paramName);
            float value = file->GetFloat();
            AddParam(attr->m_floats, n, &value, sizeof(value));
            break;
        }
        case 0x12003: {
            attr = NewGameAttr(attr);
            AllocParams(attr->m_colours, numParams);
            char* n = file->GetPString(paramName);
            tGameAttrColour value;
            value = MakeAttrColour(file->GetLong());
            AddParam(attr->m_colours, n, &value, sizeof(value));
            break;
        }
        case 0x12004: {
            attr = NewGameAttr(attr);
            AllocParams(attr->m_vectors, numParams);
            char* n = file->GetPString(paramName);
            tGameAttrVector value;
            value.x = file->GetFloat();
            value.y = file->GetFloat();
            value.z = file->GetFloat();
            AddParam(attr->m_vectors, n, &value, sizeof(value));
            break;
        }
        case 0x12005: {
            attr = NewGameAttr(attr);
            AllocParams(attr->m_matrices, numParams);
            char* n = file->GetPString(paramName);
            tGameAttrMatrix value;
            file->GetData(&value, 16, 4);
            AddParam(attr->m_matrices, n, &value, sizeof(value));
            break;
        }
        }
        file->EndChunk();
    }

    attr = NewGameAttr(attr);
    attr->m_numParams = numParams;
    fn_80146EEC(attr, name);
    attr->m_version = version;
    return attr;
}

// 0x8014AD20
tGameAttr::Param::Param() {
    m_name = 0;
    m_data = 0;
}

// 0x8014AD30
tGameAttr::Param::~Param() {
    if (m_name) {
        delete[] m_name;
    }
    if (m_data) {
        delete[] (char*)m_data;
    }
}

// 0x8014AD9C
void tGameAttr::Param::SetName(const char* name) {
    m_name = new char[strlen(name) + 1];
    strcpy(m_name, name);
}

// 0x8014ADF4
void tGameAttr::Param::SetData(const void* data, int size) {
    m_data = new char[size];
    memcpy(m_data, data, size);
}

// @rename 0x8014A5B0 LoadObject__15tGameAttrLoaderFP10tChunkFileP12tEntityStore
// @rename 0x8014AD20 __ct__Q29tGameAttr5ParamFv
// @rename 0x8014AD30 __dt__Q29tGameAttr5ParamFv
// @rename 0x8014AD9C SetName__Q29tGameAttr5ParamFPCc
// @rename 0x8014ADF4 SetData__Q29tGameAttr5ParamFPCvi
// @rename 0x8014AE50 __dt__15tGameAttrLoaderFv
