#ifndef GAME_CGUISPRITE_H
#define GAME_CGUISPRITE_H

// The CGuiSprite TU (.text 0x800496CC-0x80049A48): a pure3d sprite drawn over the front end in
// its own projection (used for the destination pictures of the overlays).

// TODO(header): IRenderable (vtable 0x80205A94; weak dtor 0x800174E4 lives in GameLoopInfo)
#ifndef GAME_IRENDERABLE_DECLARED
#define GAME_IRENDERABLE_DECLARED
class IRenderable {
public:
    virtual ~IRenderable() {}
    virtual void Display() = 0;
};
#endif
// end TODO(header)

class tSprite;

// vtable 0x8020ABF4. size 0x14
class CGuiSprite : public IRenderable {
public:
    CGuiSprite();           // 0x800496CC
    virtual ~CGuiSprite();  // 0x80049710
    virtual void Display(); // 0x8004982C

    void SetSprite(tSprite* sprite); // 0x80049790 (takes a reference)
    void ReleaseSprite();            // 0x800497EC

    tSprite* m_sprite; // 0x4
    bool m_visible;    // 0x8
    float m_x;         // 0xC (offset from the default position)
    float m_y;         // 0x10

    static float s_x;      // lbl_802A8F3C: default position
    static float s_y;      // lbl_802A8F40
    static float s_aspect; // lbl_802A8F44: projection aspect ratio
};

#endif
