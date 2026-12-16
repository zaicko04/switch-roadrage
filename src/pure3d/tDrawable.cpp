// UNIT-NOTE: this provisional unit is the start of the Pure2D::Poly TU (Scrooby's 2D polygon
// drawable). The real TU is .text 0x80117114-0x80117528: the ctor here, then dtor 0x80117354,
// Display 0x801173E4 and SetColour 0x8011751C at the start of the provisional unit
// scrooby/FeResourceManager.cpp, which includes this file.
// .data 0x8024A628-0x8024A6C8 ("Pure2D::Poly", RTTI, vtable 0x8024A6A8).
// The FeResourceManager TU starts at 0x80117528.

// TODO(flags): Scrooby TUs are built optimised for size (stmw/lmw prologues, no loop
// unrolling); configure.py builds them with -O4,p. Remove the pragma once the flags are fixed.
#pragma optimize_for_size on

#include "pure3d/Pure2DPoly.h"
#include "pddi/pddiTypes.h"
namespace Pure2D {

// NONMATCHING: the fan loop recomputes j+1/j+2 offsets with addi on the j*4 offset instead of
// slwi, frame 8 bytes too big
// 0x80117114
// Triangle-fans the polygon into a triangle list.
Poly::Poly(int count, const rmt::Vector* points, const tColour* colours)
    : m_points(0), m_colours(0), m_shader(0) {
    m_colour.c = 0xFFFFFFFF;
    m_count = (count - 2) * 3;
    m_shader = 0;
    tShader* shader = new tShader;
    m_shader = shader;
    m_shader->AddRef();
    m_points = 0;
    m_points = new rmt::Vector[m_count];
    m_colours = new tColour[m_count];
    m_shader->m_pddiShader->SetInt('DMLB', 1);
    m_shader->m_pddiShader->SetInt('DMHS', 1);
    int j = 0;
    for (int i = 1; i < count - 1; i++) {
        m_points[j].Set(points[0].x, points[0].y, points[0].z);
        m_colours[j] = colours[0];
        m_points[j + 1].Set(points[i].x, points[i].y, points[i].z);
        m_colours[j + 1] = colours[i];
        m_points[j + 2].Set(points[i + 1].x, points[i + 1].y, points[i + 1].z);
        m_colours[j + 2] = colours[i + 1];
        j += 3;
    }
}

// 0x80117354
Poly::~Poly() {
    delete[] m_points;
    delete[] m_colours;
    fn_8015A4C0(m_shader);
}

// NONMATCHING: frame 0x48 vs 0x80 (target has 0x38 more bytes of slots below the colour temp;
// code otherwise identical)
// 0x801173E4
void Poly::Display() {
    pddiShader* shader = m_shader->m_pddiShader;
    gcPrimStream* stream = (*fn_801402F0())->m_pddi->BeginPrims(shader, 0, 0x20, 0);
    for (int i = 0; i < m_count; i++) {
        tColour c = m_colours[i];
        fn_80107BF0(c, m_colour);
        stream->Colour(c);
        stream->Coord(m_points[i].x, m_points[i].y, m_points[i].z);
        stream->Next();
    }
    (*fn_801402F0())->m_pddi->EndPrims(stream);
}

// 0x8011751C
void Poly::SetColour(const tColour& colour) {
    m_colour = colour;
}

} // namespace Pure2D
