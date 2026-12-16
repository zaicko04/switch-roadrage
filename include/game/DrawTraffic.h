#ifndef GAME_DRAWTRAFFIC_H
#define GAME_DRAWTRAFFIC_H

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

// Draws the traffic cars of every lane (through the TrafficManager lbl_8026ABF0).
// vtable 0x8020C544 (implicit weak dtor 0x80053894). size 0x4
class DrawTraffic : public IRenderable {
public:
    virtual void Display();
};

#endif
