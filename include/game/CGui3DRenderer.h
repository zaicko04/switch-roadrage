#ifndef GAME_CGUI3DRENDERER_H
#define GAME_CGUI3DRENDERER_H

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

// Draws the front end's 3D scene ("RoadScene", see CGuiSystem::DrawScene) with z-writes off.
// A member of CGuiSystem. vtable 0x8020B010. size 0x8
class CGui3DRenderer : public IRenderable {
public:
    CGui3DRenderer() : m_enabled(true) {}
    virtual void Display(); // 0x80049AD8
    // no user-declared dtor: the original's is implicit (0x80049D7C)

    bool m_enabled; // 0x4
};

#endif
