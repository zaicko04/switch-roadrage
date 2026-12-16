#ifndef SCROOBY_PURE3DOBJECT_H
#define SCROOBY_PURE3DOBJECT_H

// Scrooby::Pure3dObject: public interface of a front-end element that draws a Pure3D scene
// (drawable + camera + animation, loaded from a Pure3dFile resource). Implemented by
// FePure3dObject. Vtable group 0x802490CC (emitted in the FePure3dObject TU): 5 slots, then the
// BoundedDrawable and Drawable parts.

#include "scrooby/BoundedDrawable.h"

class tDrawable;
class tCamera;

namespace Scrooby {

class Pure3dObject : public virtual BoundedDrawable {
public:
    virtual void RestartAnimation() = 0;            // +0x08 (name guessed)
    virtual tCamera* GetCamera() = 0;               // +0x0C
    virtual tDrawable* GetDrawable() = 0;           // +0x10
    virtual void SetCamera(tCamera* camera) = 0;    // +0x14
    virtual void SetDrawable(tDrawable* drawable) = 0; // +0x18
};

} // namespace Scrooby

#endif
