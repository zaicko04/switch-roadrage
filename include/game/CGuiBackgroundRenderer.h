#ifndef GAME_CGUIBACKGROUNDRENDERER_H
#define GAME_CGUIBACKGROUNDRENDERER_H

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

// Draws the Scrooby front end's background layer (with z-writes off). A member of CGuiSystem.
// vtable 0x8020AFE4. size 0x4
class CGuiBackgroundRenderer : public IRenderable {
public:
    virtual void Display(); // 0x80049B6C
    // no user-declared dtor: the original's is implicit (0x80049D20)
};

#endif
