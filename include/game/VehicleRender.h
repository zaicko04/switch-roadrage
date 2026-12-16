#ifndef GAME_VEHICLERENDER_H
#define GAME_VEHICLERENDER_H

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

// Draws the players' vehicles (one model per player, taken from the player table when a race
// starts) and the two AI players. The global instance is lbl_8026A6E8, registered with the
// render engine's player views. vtable 0x8020D790. size 0xC
class VehicleRender : public IRenderable {
public:
    VehicleRender();
    virtual ~VehicleRender();
    void Setup(int count);
    void Release(int count);
    void fn_8005E198();
    virtual void Display();

    // 0x0 IRenderable vptr
    int m_count;     // 0x4
    void** m_models; // 0x8
};

#endif
