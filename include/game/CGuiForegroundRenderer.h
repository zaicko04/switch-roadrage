#ifndef GAME_CGUIFOREGROUNDRENDERER_H
#define GAME_CGUIFOREGROUNDRENDERER_H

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

// Draws the Scrooby front end's foreground layer (with z-writes off). A member of CGuiSystem.
// vtable 0x8020B044. size 0x4
class CGuiForegroundRenderer : public IRenderable {
public:
    virtual void Display(); // 0x80049A48
    // no user-declared dtor: the original's is implicit (0x80049DD8)
};

#endif
