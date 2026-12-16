#ifndef PURE3D_TVIEW_H
#define PURE3D_TVIEW_H

// pure3d tView: a viewport (window in 0..1 screen units) with a camera, up to 32 lights, clear and
// fog settings. TU .text 0x8016443C-0x80164B58 (first part of the provisional unit
// pure3d/tFrameControllerLoader.cpp), .data 0x80251868 (vtable), .sdata2 0x802AB948-0x802AB958.
// size 0xC0. Game code still calls these through extern "C" fn_ names.
#include "pure3d/tRefCounted.h"

class tCamera;
class tLight;

#ifndef PURE3D_TCOLOUR_TODO
#define PURE3D_TCOLOUR_TODO
// pure3d tColour (packed ARGB, passed by value)
struct tColour {
    tColour() {}
    tColour(unsigned int v) : c(v) {}
    int Red() const { return (c >> 16) & 0xFF; }
    int Green() const { return (c >> 8) & 0xFF; }
    int Blue() const { return c & 0xFF; }
    int Alpha() const { return c >> 24; }
    unsigned int c; // 0x0
};
#endif

class tView : public tRefCounted {
public:
    enum { MAX_LIGHTS = 32 };

    tView();                                                     // 0x8016443C
    virtual ~tView();                                            // 0x80164550
    void SetCamera(tCamera* camera);                             // 0x801645CC
    void SetWindow(float left, float top, float right, float bottom); // 0x80164624
    void SetBackgroundColour(tColour colour);                    // 0x80164638
    void SetClearColour(tColour colour) { m_clearColour = colour; }
    int AddLight(tLight* light);                                 // 0x80164644 (-1 when full)
    void RemoveLight(int index);                                 // 0x80164694
    void RemoveAllLights();                                      // 0x801646D8
    tLight* GetLight(int index);                                 // 0x8016473C
    void BeginRender();                                          // 0x8016474C
    void EndRender();                                            // 0x80164AE8

    float m_left;               // 0x08
    float m_top;                // 0x0C
    float m_right;              // 0x10
    float m_bottom;             // 0x14
    tCamera* m_camera;          // 0x18
    tColour m_backgroundColour; // 0x1C
    tColour m_clearColour;      // 0x20
    float m_clearDepth;         // 0x24
    int m_clearStencil;         // 0x28
    unsigned int m_clearMask;   // 0x2C (0 = don't clear)
    tColour m_fogColour;        // 0x30
    float m_fogNear;            // 0x34
    float m_fogFar;             // 0x38
    tLight* m_lights[MAX_LIGHTS]; // 0x3C
    bool m_fog;                 // 0xBC
};

#endif
