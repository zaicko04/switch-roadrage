#ifndef GAME_HORIZON_H
#define GAME_HORIZON_H

// The Horizon TU: .text 0x80061D60-0x80062244, .data 0x8020DB50-0x8020DCE0.
// The sky: a horizon drawable plus an animated cloud group, drawn centred on the player.

// TODO(header): IRenderable (vtable { dtor, Display })
#ifndef GAME_IRENDERABLE_DECLARED
#define GAME_IRENDERABLE_DECLARED
class IRenderable {
public:
    virtual ~IRenderable() {}
    virtual void Display() = 0;
};
#endif
class tDrawable;
class tMultiController;
// end TODO(header)

// vtable 0x8020DC2C, size 0x10
class Horizon : public IRenderable {
public:
    Horizon();
    virtual ~Horizon();
    void Update(unsigned int elapsed);
    void Load();
    void Unload();
    virtual void Display();

    tDrawable* m_horizon;            // 0x4 "horizonShape1"
    tDrawable* m_clouds;             // 0x8 "CloudGroup"
    tMultiController* m_controller;  // 0xC "CloudController"
};

#endif
