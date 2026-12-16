// The GUI sequencer TU: .text 0x80048218-0x80048E68.
// The stand-ins below share their include guards with the GUI headers; they come first so this
// TU gets the Drawable slots it calls (GetPosition, RotateX/Y/Z) and CGuiEntity::fn_8001BF6C.
// TODO(header): CGuiEntity (TU 0x8001BF0C-0x8001BF74, see CGuiHudCtf.cpp)
// vtable: { dtor, HandleMessage (pure) }
#ifndef GAME_CGUIENTITY_TODO_GUI2
#define GAME_CGUIENTITY_TODO_GUI2
class CGuiEntity {
public:
    CGuiEntity(CGuiEntity* parent);
    virtual ~CGuiEntity();
    void fn_8001BF6C(CGuiEntity* parent); // set parent
    virtual void HandleMessage(int message, unsigned int param1, unsigned int param2) = 0; // +0xC

    CGuiEntity* m_parent; // 0x4
};
#endif
// end TODO(header)

// TODO(header): pure3d tColour (packed ARGB)
#ifndef PURE3D_TCOLOUR_TODO_GUI2
#define PURE3D_TCOLOUR_TODO_GUI2
struct tColour {
    tColour() {}
    tColour(unsigned int argb) : c(argb) {}
    unsigned int c;
};
#endif
// end TODO(header)

// TODO(header): rmt::Matrix (radmath); Identity() is 0x801A1F58
#include "radmath/radmath.hpp"
// end TODO(header)

// TODO(header): Scrooby (front-end library) stand-ins. Page elements use virtual inheritance:
// word 0 is the virtual-base pointer and the element's own vtable pointer is at +4 (Text,
// Sprite and Group reach Drawable in two hops, Layer and Page in one).
#ifndef SCROOBY_OVERLAY_TODO_GUI2
#define SCROOBY_OVERLAY_TODO_GUI2
#ifdef PORT
#include "port/scrooby_iface.h"
#else
namespace Scrooby {
class Drawable {
public:
    virtual void vf08();
    virtual void vf0C();
    virtual void GetPosition(int& x, int& y); // +0x10 (meaning guessed)
    virtual void GetBoundingBoxSize(int& width, int& height);          // +0x14
    virtual void GetBoundingBox(int& x1, int& y1, int& x2, int& y2);   // +0x18
    virtual rmt::Matrix* GetMatrix();                                  // +0x1C (meaning guessed)
    virtual void vf20();
    virtual void ResetTransform(); // +0x24 (meaning guessed)
    virtual void vf28();
    virtual void RotateX(float degrees); // +0x2C (meaning guessed)
    virtual void RotateY(float degrees); // +0x30 (meaning guessed)
    virtual void RotateZ(float degrees); // +0x34 (meaning guessed)
    virtual void Scale(float scale);                  // +0x38
    virtual void SetScale(float x, float y, float z); // +0x3C (meaning guessed)
    virtual void SetAlpha(float alpha);               // +0x40
    virtual void vf44();
    virtual void vf48();
    virtual void SetTransform(const rmt::Matrix& matrix); // +0x4C
    virtual void SetPosition(int x, int y);               // +0x50 (meaning guessed)
    virtual void SetVisible(bool visible);                // +0x54
    virtual void Translate(int x, int y);                 // +0x58
};

class BoundedDrawable : public virtual Drawable {
public:
    virtual void bvf08();
};

class Text : public virtual BoundedDrawable {
public:
    virtual void tvf08();
    virtual void SetColour(tColour colour); // +0xC
    virtual void tvf10();
    virtual int GetIndex();                 // +0x14 (current string index)
    virtual void SetIndex(int index);       // +0x18
    virtual void tvf1C();
    virtual void tvf20();
    virtual void tvf24();
    virtual void SetString(int index, const char* str); // +0x28
    virtual void SetColour(int r, int g, int b);        // +0x2C
};

class Sprite : public virtual BoundedDrawable {
public:
    virtual void SetIndex(int index); // +0x8
};

class Group : public virtual BoundedDrawable {
public:
    virtual void gvf08();
};

class Layer : public virtual Drawable {
public:
    virtual void lvf08();
};

class PageBase {};

class Page : public virtual Drawable {
public:
    virtual void pvf08();
    virtual Sprite* GetSprite(const char* name); // +0xC
    virtual void pvf10();
    virtual Text* GetText(const char* name);     // +0x14
    virtual void pvf18();
    virtual Group* GetGroup(const char* name);   // +0x1C
    virtual void pvf20();
    virtual void pvf24();
    virtual void pvf28();
    virtual void pvf2C();
    virtual void pvf30();
    virtual void pvf34();
    virtual void pvf38();
    virtual void pvf3C();
    virtual Layer* GetLayer(const char* name);   // +0x40
};

class Screen : public virtual PageBase {
public:
    virtual void svf08();
    virtual void svf0C();
    virtual Page* GetPage(const char* name); // +0x10
};
} // namespace Scrooby
#endif // PORT
#endif
// end TODO(header)

// TODO(header): sound wrapper (CSoundWrapper_2 unit)
extern "C" void fn_8006F3C8(int sound);
// end TODO(header)

#include "game/CGuiSequencerAction.h"

// 0x80048218
CGuiSequencer::CGuiSequencer(CGuiWindow* owner)
    : CGuiEntity(owner), m_current(0), m_unk1C(0), m_loopsLeft(0), m_loops(0), m_done(false),
      m_enabled(true) {}

// 0x8004828C
CGuiSequencer::~CGuiSequencer() {
    m_actions.DeleteAll();
}

// 0x80048368
void CGuiSequencer::HandleMessage(int message, unsigned int param1, unsigned int param2) {
    int unused[6]; // never referenced; the original frame has 0x18 bytes of unused locals
    switch (message) {
    case 0:
        if (!m_done && m_enabled) {
            m_actions[m_current]->HandleMessage(message, param1, param2);
            if (m_actions.Get(m_current)->IsDone()) {
                m_current++;
                if (m_current == m_actions.Count()) {
                    if (m_loopsLeft != 0) {
                        if (m_loopsLeft > 0) {
                            m_loopsLeft--;
                        }
                        m_current = 0;
                        for (int i = 0; i < m_actions.m_count; i++) {
                            m_actions[i]->Reset();
                        }
                    } else {
                        m_done = true;
                    }
                }
            }
        }
        break;
    }
}

// 0x80048474
void CGuiSequencer::AddStep(CGuiSequencerAction* action) {
    action->fn_8001BF6C(this);
    m_actions.Add(action);
}

// 0x800484BC
bool CGuiSequencer::IsLoopingForever() {
    if (m_loops == -1) {
        return true;
    }
    return false;
}

// 0x800484D8
void CGuiSequencer::Start() {
    m_done = false;
    m_current = 0;
    m_loopsLeft = m_loops;
    for (int i = 0; i < m_actions.m_count; i++) {
        m_actions[i]->Reset();
    }
}

// @data 0x8020AAEC __vt__Q22sr30CArray<P19CGuiSequencerAction>
// @rename 0x80048550 __dt__Q22sr30CArray<P19CGuiSequencerAction>Fv
// @rename 0x800485B0 Insert__Q22sr30CArray<P19CGuiSequencerAction>FRCP19CGuiSequencerActioni

// 0x80048758
CGuiSequencerAction::CGuiSequencerAction(Scrooby::Drawable* drawable, unsigned int duration,
                                         CGuiSequencer* sequencer)
    : CGuiEntity(sequencer) {
    m_drawable = drawable;
    m_duration = duration;
    m_elapsed = 0;
    m_done = false;
    m_flags = 0;
    m_spriteIndex = 0;
    m_callback = 0;
    m_drawable->GetPosition(m_x, m_y);
}

// 0x800487F4
CGuiSequencerAction::~CGuiSequencerAction() {}

// 0x80048858
void CGuiSequencerAction::HandleMessage(int message, unsigned int param1, unsigned int param2) {
    switch (message) {
    case 0:
        Update(param1);
        break;
    }
}

// 0x80048894
void CGuiSequencerAction::Reset() {
    m_done = false;
    m_elapsed = 0;
}

// 0x800488A4
void CGuiSequencerAction::Move(int x0, int x1, int y0, int y1) {
    m_flags |= kMove;
    m_moveX0 = x0;
    m_moveX1 = x1;
    m_moveY0 = y0;
    m_moveY1 = y1;
}

// 0x800488C4
void CGuiSequencerAction::MoveTo(int x0, int x1, int y0, int y1) {
    m_flags |= kMoveTo;
    m_moveX0 = x0;
    m_moveX1 = x1;
    m_moveY0 = y0;
    m_moveY1 = y1;
}

// 0x800488E4
void CGuiSequencerAction::Scale(float x0, float x1, float y0, float y1) {
    m_flags |= kScale;
    m_scaleX0 = x0;
    m_scaleX1 = x1;
    m_scaleY0 = y0;
    m_scaleY1 = y1;
}

// 0x80048904
void CGuiSequencerAction::RotateZ(float from, float to) {
    m_flags |= kRotateZ;
    m_rotZ0 = from;
    m_rotZ1 = to;
}

// 0x8004891C
void CGuiSequencerAction::SetVisible(bool visible) {
    m_flags |= kVisible;
    m_visible = visible;
}

// 0x80048930
void CGuiSequencerAction::Fade(float from, float to) {
    m_flags |= kFade;
    m_alpha0 = from;
    m_alpha1 = to;
}

// 0x80048948
void CGuiSequencerAction::PlaySound(int sound) {
    m_flags |= kSound;
    m_sound = sound;
}

// 0x8004895C
void CGuiSequencerAction::SetSpriteIndex(int index) {
    m_flags |= kSpriteIndex;
    m_spriteIndex = index;
}

// 0x80048970
void CGuiSequencerAction::SetCallback(CGuiSequencerCallback* callback) {
    m_flags |= kCallback;
    m_callback = callback;
}

// 0x80048984
void CGuiSequencerAction::Update(unsigned int elapsed) {
    int width;
    int height;
    int unused[2]; // never referenced, but it is in the original frame
    if (!m_done) {
        m_elapsed += elapsed;
        if (m_elapsed > m_duration) {
            m_elapsed = m_duration;
        }
        float t = (float)m_elapsed / (float)m_duration;
        if (m_flags & kTransform) {
            m_drawable->ResetTransform();
            m_drawable->GetBoundingBoxSize(width, height);
            m_drawable->Translate(-width / 2, -height / 2);
        }
        if (m_flags & kRotateX) {
            float turns = m_rotX0 + t * (m_rotX1 - m_rotX0);
            turns -= (int)turns;
            turns *= 360.0f;
            m_drawable->RotateX(turns);
        }
        if (m_flags & kRotateY) {
            float turns = m_rotY0 + t * (m_rotY1 - m_rotY0);
            turns -= (int)turns;
            turns *= 360.0f;
            m_drawable->RotateY(turns);
        }
        if (m_flags & kRotateZ) {
            float turns = m_rotZ0 + t * (m_rotZ1 - m_rotZ0);
            turns -= (int)turns;
            turns *= 360.0f;
            m_drawable->RotateZ(turns);
        }
        if (m_flags & kScale) {
            float x = m_scaleX0 + t * (m_scaleX1 - m_scaleX0);
            float y = m_scaleY0 + t * (m_scaleY1 - m_scaleY0);
            m_drawable->SetScale(x, y, 1.0f);
        }
        if (m_flags & kTransform) {
            int x = 0;
            int y = 0;
            if ((m_flags & kMoveTo) || (m_flags & kMove)) {
                x = (int)(0.5f + (m_moveX0 + t * (m_moveX1 - m_moveX0)));
                y = (int)(0.5f + (m_moveY0 + t * (m_moveY1 - m_moveY0)));
            }
            if (m_flags & kMoveTo) {
                m_drawable->Translate(width / 2 + x - m_x, height / 2 + y - m_y);
            } else {
                m_drawable->Translate(width / 2 + x, height / 2 + y);
            }
        }
        if (m_flags & kFade) {
            m_drawable->SetAlpha(m_alpha0 + t * (m_alpha1 - m_alpha0));
        }
        if (m_flags & kCallback) {
            m_callback->OnUpdate(elapsed, m_duration, t);
        }
        if (m_elapsed >= m_duration) {
            m_done = true;
            if (m_flags & kVisible) {
                m_drawable->SetVisible(m_visible);
            }
            if (m_flags & kSound) {
                fn_8006F3C8(m_sound);
            }
            if (m_flags & kSpriteIndex) {
                dynamic_cast<Scrooby::Sprite*>(m_drawable)->SetIndex(m_spriteIndex);
            }
            if (m_flags & kCallback) {
                m_callback->OnDone();
            }
        }
    }
}
