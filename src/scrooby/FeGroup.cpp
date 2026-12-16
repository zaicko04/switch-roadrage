// The FeGroup TU: .text 0x80108C48-0x80109430, .data from 0x80246970.
#include "scrooby/FeGroup.h"

// TODO(header): the Scrooby core object returned by fn_80104900 (FeApp / Fe2DCore; slots used here)
class FeCore {
public:
    virtual void vf08() = 0;
    virtual void vf0C() = 0;
    virtual void* vf10(FeDrawable* drawable) = 0; // +0x10 (create the drawable's resource)
};
extern "C" FeCore* fn_80104900();
// end TODO(header)

// 0x80108C48
FeGroup::FeGroup(const char* name) : FeOwner(name) {
    m_normalised = false;
    m_resource = fn_80104900()->vf10(this);
}

// 0x80108DCC
FeGroup::~FeGroup() {
}

// 0x80108EA8
void FeGroup::GetBoundingBox(int& x1, int& y1, int& x2, int& y2) {
    bool first = false;
    int count = GetChildCount();
    for (int i = 0; i < count; i++) {
        FeDrawable* child = dynamic_cast<FeDrawable*>(GetChild(i));
        if (child != 0) {
            int cx1;
            int cx2;
            int cy1;
            int cy2;
            child->GetBoundingBox(cx1, cy1, cx2, cy2);
            if (!first) {
                first = true;
                x1 = cx1;
                x2 = cx2;
                y1 = cy1;
                y2 = cy2;
            } else {
                if (cx1 < x1) {
                    x1 = cx1;
                }
                if (cx2 > x2) {
                    x2 = cx2;
                }
                if (cy1 < y1) {
                    y1 = cy1;
                }
                if (cy2 > y2) {
                    y2 = cy2;
                }
            }
        }
    }
    int x;
    int y;
    GetPosition(x, y);
    x1 += x;
    x2 += x;
    y1 += y;
    y2 += y;
}

// 0x80109028
void FeGroup::fn_8010842C() {
    if (!m_normalised) {
        NormalisePosition();
    }
    FeOwner::fn_8010842C();
}

// 0x8010906C
void FeGroup::GetBoundingBoxSize(int& width, int& height) {
    int x1;
    int x2;
    int y1;
    int y2;
    GetBoundingBox(x1, y1, x2, y2);
    width = x2 - x1;
    height = y2 - y1;
}

// 0x801090D8
void FeGroup::NormalisePosition() {
    int minX = 0xFFFF;
    int minY = minX;
    tLinearTableIterator it(m_children);
    for (FeDrawable* child = dynamic_cast<FeDrawable*>(it.First()); child != 0;
         child = dynamic_cast<FeDrawable*>(it.Next())) {
        int x1;
        int x2;
        int y1;
        int y2;
        child->GetBoundingBox(x1, y1, x2, y2);
        if (x1 < minX) {
            minX = x1;
        }
        if (y1 < minY) {
            minY = y1;
        }
    }
    tLinearTableIterator it2(m_children);
    for (FeDrawable* child = dynamic_cast<FeDrawable*>(it2.First()); child != 0;
         child = dynamic_cast<FeDrawable*>(it2.Next())) {
        child->fn_80108840(-minX, -minY);
    }
    SetPosition(minX, minY);
    m_normalised = true;
}

// Compiler-generated thunks (Scrooby::Group, Scrooby::Drawable, FeParent dtor), in reverse slot order.
// @rename 0x80109250 @180@8@GetBoundingBox__7FeGroupFRiRiRiRi
// @rename 0x80109264 @180@8@GetBoundingBoxSize__7FeGroupFRiRi
// @rename 0x80109278 @164@4@Translate__10FeDrawableFii
// @rename 0x8010928C @164@4@SetVisible__10FeDrawableFb
// @rename 0x801092A0 @164@4@SetTranslation__10FeDrawableFii
// @rename 0x801092B4 @164@4@SetTransform__10FeDrawableFRCQ23rmt6Matrix
// @rename 0x801092C8 @164@4@SetPosition__10FeDrawableFii
// @rename 0x801092DC @164@4@SetColour__10FeDrawableF7tColour
// @rename 0x801092F0 @164@4@SetAlpha__10FeDrawableFf
// @rename 0x80109304 @164@4@Scale__10FeDrawableFf
// @rename 0x80109318 @164@4@Scale__10FeDrawableFfff
// @rename 0x8010932C @164@4@RotateZ__10FeDrawableFf
// @rename 0x80109340 @164@4@RotateY__10FeDrawableFf
// @rename 0x80109354 @164@4@RotateX__10FeDrawableFf
// @rename 0x80109368 @164@4@Rotate__10FeDrawableFffff
// @rename 0x8010937C @164@4@ResetTransformation__10FeDrawableFv
// @rename 0x80109390 @164@4@IsVisible__10FeDrawableFv
// @rename 0x801093A4 @164@4@GetMatrix__10FeDrawableFv
// @rename 0x801093B8 @164@4@GetBoundingBox__7FeGroupFRiRiRiRi
// @rename 0x801093CC @164@4@GetBoundingBoxSize__7FeGroupFRiRi
// @rename 0x801093E0 @164@4@GetPosition__10FeDrawableFRiRi
// @rename 0x801093F4 @164@4@GetColour__10FeDrawableFv
// @rename 0x80109408 @164@4@GetAlpha__10FeDrawableFv
// @rename 0x8010941C @196@12@__dt__7FeGroupFv
