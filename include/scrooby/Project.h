#ifndef SCROOBY_PROJECT_H
#define SCROOBY_PROJECT_H

// Scrooby::Project: public interface of a loaded front-end project (a set of screens and pages).
// Implemented by FeProject. Plain class (vptr @0x0; 8 bytes as a virtual base). Vtable 0x80248564
// (emitted in the FeProject TU): 12 slots.
// Also Scrooby::GotoScreenCallback (called when a screen switch completes) and
// Scrooby::ResourceManagerCallback (called when a resource load completes).

#include "scrooby/FeEntity.h" // tUID

namespace Scrooby {

class Screen;

class GotoScreenCallback {
public:
    GotoScreenCallback() : m_screen(0) {}
    virtual void OnGotoScreenComplete() = 0; // +0x08

    Screen* m_screen; // 0x4 (the screen being switched to; set by FeProject)
};

class ResourceManagerCallback {
public:
    virtual ~ResourceManagerCallback() {}     // +0x08 (weak)
    virtual void OnResourceLoadComplete() = 0; // +0x0C
};

class Project {
public:
    virtual Screen* GetCurrentScreen() = 0;                                         // +0x08
    virtual Screen* GetScreen(tUID uid) = 0;                                        // +0x0C
    virtual void GotoScreen(tUID uid, GotoScreenCallback* callback) = 0;            // +0x10
    virtual void GotoScreen(Screen* screen, GotoScreenCallback* callback) = 0;      // +0x14
    virtual Screen* GetScreen(const char* name) = 0;                                // +0x18
    virtual void GotoScreen(const char* name, GotoScreenCallback* callback) = 0;    // +0x1C
    virtual int GetNumberOfScreens() = 0;                                           // +0x20
    virtual void GotoScreenByIndex(int index, GotoScreenCallback* callback) = 0;    // +0x24
    virtual void LoadScreen(Screen* screen, GotoScreenCallback* callback) = 0;      // +0x28 (queue a resource load)
    virtual void AddOverlay(Screen* screen) = 0;                                    // +0x2C (meaning guessed)
    virtual bool IsScreenLoaded(Screen* screen) = 0;                                // +0x30 (always false)
    virtual bool IsLoading() = 0;                                                   // +0x34
};

} // namespace Scrooby

#endif
