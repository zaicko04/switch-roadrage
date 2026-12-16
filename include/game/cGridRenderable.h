#ifndef GAME_CGRIDRENDERABLE_H
#define GAME_CGRIDRENDERABLE_H

// TODO(header): IRenderable (vtable 0x80205A94)
#ifndef GAME_IRENDERABLE_DECLARED
#define GAME_IRENDERABLE_DECLARED
class IRenderable {
public:
    virtual ~IRenderable() {}
    virtual void Display() = 0;
};
#endif
// end TODO(header)

class cGrid;
class CellObject;

// Draws the objects of the visible cells of a cGrid whose flags match m_flags (one per player
// view and object class, created by cGridManager). vtable 0x8020D748. size 0x10
class cGridRenderable : public IRenderable {
public:
    cGridRenderable(cGrid* grid, unsigned int flags);
    virtual ~cGridRenderable();
    void SetFarPlane(float farPlane);
    static void DrawObject(void* context, CellObject* object);
    static void DrawShadow(void* context, CellObject* object);
    virtual void Display();

    // 0x0 IRenderable vptr
    cGrid* m_grid;        // 0x4
    unsigned int m_flags; // 0x8
    float m_farPlane;     // 0xC
};

#endif
