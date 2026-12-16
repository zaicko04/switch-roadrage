// UNIT-NOTE: a depth-sorted draw list (class name unknown; used by tCompoundMesh,
// tCompositeDrawable, tDrawable_5 and Scenegraph::Transform): .text 0x80146390-0x80146A00, no
// .data, .sdata2 0x802AB878 (1.0f).
#include "pure3d/tRefCounted.h"
#include "pure3d/tFile.h"
#include "radmath/radmath.hpp"
#include "pure3d/tContext.h"
#include "pure3d/tMatrixStack.h"
#include "pure3d/tPlatform.h"

#include "pure3d/utility.h"
extern "C" void fn_800FF7DC(void* base, unsigned long n, unsigned long size,
                            int (*cmp)(const void*, const void*)); // qsort

inline tMatrixStack* p3dStack() {
    tMatrixStack* stack = tPlatform::Get()->m_context->GetMatrixStack(0);
    return stack;
}

#include "pure3d/tDrawable.h"
#include "pure3d/tDrawList.h"

// the entry class (tDrawListEntry is only the symbol name of DisplayListDrawable)
class tDrawListEntry : public DisplayListDrawable {};

static int CompareDepth(const void* a, const void* b);

// 0x80146390
tDrawList::tDrawList() {
    m_size = 0;
    m_count = 0;
    m_items = 0;
    m_unkC = 1.0f;
}

// 0x801463AC
tDrawList::~tDrawList() {
    delete[] m_items;
}

// 0x80146400
void tDrawList::Display(const rmt::Matrix* m) {
    p3dStack()->Load(*m);
    Sort();
    for (int i = 0; i < m_count; i++) {
        if (m_items[i]) {
            p3dStack()->Push();
            rmt::Matrix t;
            t.Mult(*m_items[i]->GetMatrix(), *m);
            p3dStack()->Load(t);
            m_items[i]->GetDrawable()->Display();
            p3dStack()->Pop();
        }
    }
    Clear();
}

// 0x8014655C
void tDrawList::Display() {
    Sort();
    for (int i = 0; i < m_count; i++) {
        if (m_items[i]) {
            p3dStack()->Push();
            if (m_items[i]->GetMatrix()) {
                p3dStack()->Multiply(*m_items[i]->GetMatrix());
            }
            m_items[i]->GetDrawable()->Display();
            p3dStack()->Pop();
        }
    }
    Clear();
}

// 0x801466A4
void tDrawList::Add(tDrawListEntry* e) {
    if (m_count < m_size) {
        m_items[m_count] = e;
        m_count++;
    }
}

// 0x801466D0
void tDrawList::Clear() {
    for (int i = 0; i < m_size; i++) {
        m_items[i] = 0;
    }
    m_count = 0;
}

// 0x80146708
void tDrawList::Resize(int size) {
    if (m_items) {
        delete[] m_items;
    }
    m_size = size;
    m_items = new tDrawListEntry*[m_size];
}

// 0x80146760
void tDrawList::Sort() {
    fn_800FF7DC(m_items, m_count, 4, CompareDepth);
}

// 0x80146798
static int CompareDepth(const void* a, const void* b) {
    tDrawListEntry** pa = (tDrawListEntry**)a;
    tDrawListEntry* ea = *pa;
    tDrawListEntry** pb = (tDrawListEntry**)b;
    tDrawListEntry* eb = *pb;
    p3dStack()->Push();
    const rmt::Matrix* m = ea->GetMatrix();
    if (m == 0) {
        tSphere s;
        ea->GetDrawable()->GetBoundingSphere(&s);
        rmt::Matrix t;
        t.Identity();
        t.FillTranslate(*(rmt::Vector*)s.m_centre);
        p3dStack()->Multiply(t);
    } else {
        p3dStack()->Multiply(*m);
    }
    float za = p3dStack()->Top()->Row(3).z;
    p3dStack()->Pop();

    p3dStack()->Push();
    const rmt::Matrix* m2 = eb->GetMatrix();
    if (m2 == 0) {
        tSphere s;
        eb->GetDrawable()->GetBoundingSphere(&s);
        rmt::Matrix t;
        t.Identity();
        t.FillTranslate(*(rmt::Vector*)s.m_centre);
        p3dStack()->Multiply(t);
    } else {
        p3dStack()->Multiply(*m2);
    }
    float zb = p3dStack()->Top()->Row(3).z;
    p3dStack()->Pop();
    return za < zb;
}
