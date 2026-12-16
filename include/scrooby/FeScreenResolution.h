#ifndef SCROOBY_FESCREENRESOLUTION_H
#define SCROOBY_FESCREENRESOLUTION_H

// FeScreenResolution: the resolution the front-end project was authored for (default 640x480,
// set from the project file's Resolution element). Singleton; instance pointer lbl_802A9808.
// Code in the FeScreen TU: ctor 0x80111ECC, dtor 0x80111F50, SetResolution 0x80111FB4; the weak
// Singleton<FeScreenResolution> dtor 0x80111EFC. Vtable 0x80249508, Singleton vtable 0x80249514.

#include "scrooby/FeAllocatesMemory.h"

// TODO(header): Singleton<T> (no shared header yet; the instance pointer is a static member)
#ifndef TODO_HEADER_SINGLETON
#define TODO_HEADER_SINGLETON
template <class T>
class Singleton {
public:
    Singleton() { s_instance = static_cast<T*>(this); }
    virtual ~Singleton() { s_instance = 0; }
    static T* GetInstance() { return s_instance; }

    static T* s_instance;
};
#endif
// end TODO(header)

class FeScreenResolution : public Singleton<FeScreenResolution>, public FeAllocatesMemory {
public:
    FeScreenResolution();          // 0x80111ECC
    virtual ~FeScreenResolution(); // 0x80111F50

    void SetResolution(int width, int height); // 0x80111FB4
    int GetWidth() const { return m_width; }
    int GetHeight() const { return m_height; }

    int m_width;  // 0x4
    int m_height; // 0x8
};

#endif
