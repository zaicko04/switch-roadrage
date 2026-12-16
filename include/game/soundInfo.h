#ifndef GAME_SOUNDINFO_H
#define GAME_SOUNDINFO_H

// The soundInfo / masterVolumeKnob TU: .text 0x8006C500-0x8006CFDC,
// .data 0x8020E938-0x8020EC60, .sdata2 0x802AA348-0x802AA368.

#include "game/duckInfo.h" // IRefCount, radObject, radRefCount, radMemoryAllocator

// Sound resource settings created by name from the sound scripts ("soundInfo").
// Slot names follow the field they touch; the setters of 0x3C, 0x4C and 0x50 are empty.
class ISoundInfo : public IRefCount {
public:
    virtual void fn_8006C758(unsigned int value) = 0;     // 0x10 (0x44, 0 -> 1)
    virtual unsigned int fn_8006C6C0() = 0;               // 0x14 (0x44)
    virtual void fn_8006C6C8(bool value) = 0;             // 0x18 (0x48)
    virtual bool fn_8006C6D0() = 0;                       // 0x1C (0x48)
    virtual void fn_8006C734(unsigned int value) = 0;     // 0x20 (empty)
    virtual unsigned int fn_8006C6A8() = 0;               // 0x24 (0x3C)
    virtual void fn_8006C72C(unsigned int value) = 0;     // 0x28 (empty)
    virtual unsigned int fn_8006C6D8() = 0;               // 0x2C (0x4C)
    virtual void fn_8006C730(unsigned int value) = 0;     // 0x30 (empty)
    virtual unsigned int fn_8006C6E0() = 0;               // 0x34 (0x50)
    virtual void fn_8006C738(unsigned int value) = 0;     // 0x38 (0x54)
    virtual unsigned int fn_8006C6E8() = 0;               // 0x3C (0x54)
    virtual void fn_8006C740(unsigned int value) = 0;     // 0x40 (0x58)
    virtual unsigned int fn_8006C6F0() = 0;               // 0x44 (0x58)
    virtual void SetDirectory(const char* dir) = 0;       // 0x48
    virtual const char* GetDirectory() = 0;               // 0x4C
    virtual void fn_8006C748(bool value) = 0;             // 0x50 (0x9C)
    virtual bool fn_8006C750() = 0;                       // 0x54 (0x9C)
    virtual void fn_8006C76C(float* a, float* b) = 0;     // 0x58 (0x34, 0x30)
    virtual void fn_8006C780(float a, float b) = 0;       // 0x5C
    virtual float fn_8006C78C() = 0;                      // 0x60 (0x28)
    virtual void fn_8006C794(float value) = 0;            // 0x64
    virtual void fn_8006C79C(float* a, float* b) = 0;     // 0x68 (0x2C, 0x38)
    virtual void fn_8006C7B0(float a, float b) = 0;       // 0x6C
    virtual void fn_8006C7BC(float* a, float* b) = 0;     // 0x70 (0x20, 0x1C)
    virtual void fn_8006C7D0(float a, float b) = 0;       // 0x74
    virtual float fn_8006C7DC() = 0;                      // 0x78 (0x14)
    virtual void fn_8006C7E4(float value) = 0;            // 0x7C
    virtual void fn_8006C7EC(float* a, float* b) = 0;     // 0x80 (0x18, 0x24)
    virtual void fn_8006C800(float a, float b) = 0;       // 0x84
    virtual void fn_8006C724(bool value) = 0;             // 0x88 (0x41)
    virtual bool fn_8006C6B8() = 0;                       // 0x8C (0x41)
    virtual void fn_8006C71C(bool value) = 0;             // 0x90 (0x40)
    virtual bool fn_8006C6B0() = 0;                       // 0x94 (0x40)
};

class soundInfo : public ISoundInfo, public radRefCount {
public:
    IMPLEMENT_REFCOUNTED(soundInfo)

    soundInfo(radMemoryAllocator allocator);
    virtual ~soundInfo();

    virtual const char* GetDirectory();
    virtual unsigned int fn_8006C6A8();
    virtual bool fn_8006C6B0();
    virtual bool fn_8006C6B8();
    virtual unsigned int fn_8006C6C0();
    virtual void fn_8006C6C8(bool value);
    virtual bool fn_8006C6D0();
    virtual unsigned int fn_8006C6D8();
    virtual unsigned int fn_8006C6E0();
    virtual unsigned int fn_8006C6E8();
    virtual unsigned int fn_8006C6F0();
    virtual void SetDirectory(const char* dir);
    virtual void fn_8006C71C(bool value);
    virtual void fn_8006C724(bool value);
    virtual void fn_8006C72C(unsigned int value);
    virtual void fn_8006C730(unsigned int value);
    virtual void fn_8006C734(unsigned int value);
    virtual void fn_8006C738(unsigned int value);
    virtual void fn_8006C740(unsigned int value);
    virtual void fn_8006C748(bool value);
    virtual bool fn_8006C750();
    virtual void fn_8006C758(unsigned int value);
    virtual void fn_8006C76C(float* a, float* b);
    virtual void fn_8006C780(float a, float b);
    virtual float fn_8006C78C();
    virtual void fn_8006C794(float value);
    virtual void fn_8006C79C(float* a, float* b);
    virtual void fn_8006C7B0(float a, float b);
    virtual void fn_8006C7BC(float* a, float* b);
    virtual void fn_8006C7D0(float a, float b);
    virtual float fn_8006C7DC();
    virtual void fn_8006C7E4(float value);
    virtual void fn_8006C7EC(float* a, float* b);
    virtual void fn_8006C800(float a, float b);

    radMemoryAllocator m_allocator; // 0x10
    float m_unk14;                  // 0x14 (1.0)
    float m_unk18;                  // 0x18 (360)
    float m_unk1C;                  // 0x1C (50)
    float m_unk20;                  // 0x20 (10)
    float m_unk24;                  // 0x24 (360)
    float m_unk28;                  // 0x28 (1.0)
    float m_unk2C;                  // 0x2C (360)
    float m_unk30;                  // 0x30 (50)
    float m_unk34;                  // 0x34 (10)
    float m_unk38;                  // 0x38 (360)
    unsigned int m_unk3C;           // 0x3C (3)
    bool m_unk40;                   // 0x40
    bool m_unk41;                   // 0x41
    unsigned int m_unk44;           // 0x44 (8, never 0)
    bool m_unk48;                   // 0x48
    unsigned int m_unk4C;           // 0x4C (50)
    unsigned int m_unk50;           // 0x50 (1)
    unsigned int m_unk54;           // 0x54 (0x31000)
    unsigned int m_unk58;           // 0x58 (0x410000)
    char m_directory[0x40];         // 0x5C ("sound\dialog")
    bool m_unk9C;                   // 0x9C
};

extern "C" IRefCount* fn_8006C80C(radMemoryAllocator allocator);

#endif
