#ifndef GAME_DRAWTRIGGER_H
#define GAME_DRAWTRIGGER_H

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

class DrawTriggerTarget;
namespace Scenegraph {
class Scenegraph;
class Transform;
}
class tMultiController;

// Draws the drop-off / pick-up / mission zone markers ("dropZoneT", "pickupzone", "missionZone"
// scenegraphs and their multicontrollers) for the current trigger. A member of PedestrianManager
// (constructed at 0x8001914C). vtable 0x8020C6A0. size 0x2C
class DrawTrigger : public IRenderable {
public:
    DrawTrigger();
    virtual ~DrawTrigger();
    virtual void Display();
    void Load();
    void Unload();

    DrawTriggerTarget* m_target;                  // 0x4 (not initialised by the ctor)
    Scenegraph::Scenegraph* m_dropZone;           // 0x8 "dropZoneT"
    Scenegraph::Transform* m_dropZoneNode;        // 0xC "dropzone" in m_dropZone
    Scenegraph::Transform* m_dropZoneBeam;        // 0x10 "dzBeam" in m_dropZone
    tMultiController* m_dropZoneController;       // 0x14 "dropZoneController"
    Scenegraph::Scenegraph* m_pickupZone;         // 0x18 "pickupzone"
    tMultiController* m_pickupZoneController;     // 0x1C "pickZoneController"
    Scenegraph::Scenegraph* m_missionZone;        // 0x20 "missionZone"
    tMultiController* m_missionZoneController;    // 0x24 "missionZoneController"
    bool m_loaded;                                // 0x28
};

#endif
