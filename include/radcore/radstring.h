#ifndef RADCORE_RADSTRING_H
#define RADCORE_RADSTRING_H

// radcore radString: a heap-allocated, ref-counted C string (IRadString).
// TU radstring.cpp: .text 0x801E29A8-0x801E33B0, .data 0x80265548-0x802656B8.

#include "radcore/radmemory.h" // radMemoryAllocator, radObject, radRefCount, IRefCount

class IRadString : public IRefCount {
public:
    virtual bool Equals(const char* string) = 0;                    // 0x10
    virtual bool Equals(IRadString* string) = 0;                    // 0x14
    virtual void Copy(const char* string) = 0;                      // 0x18
    virtual void Copy(IRadString* string) = 0;                      // 0x1C
    virtual void GetChars(char* buffer, unsigned int size) = 0;     // 0x20 (strncpy)
    virtual const char* GetChars() = 0;                             // 0x24
    virtual unsigned int GetLength() = 0;                           // 0x28
    virtual void Append(IRadString* string) = 0;                    // 0x2C
    virtual void Append(const char* string) = 0;                    // 0x30
    virtual void Append(unsigned int value) = 0;                    // 0x34 (forwards to int)
    virtual void Append(int value) = 0;                             // 0x38 ("%d")
    virtual void Append(char value) = 0;                            // 0x3C
    virtual void Append(long value) = 0;                            // 0x40 (forwards to unsigned int)
    virtual void Append(float value) = 0;                           // 0x44 ("%f")
    virtual void Append(bool value) = 0;                            // 0x48 ("true" / "false")
    virtual void Indent(unsigned int spaces) = 0;                   // 0x4C (every line)
    virtual void ToLower() = 0;                                     // 0x50
    virtual void ToUpper() = 0;                                     // 0x54
    virtual bool Matches(const char* pattern) = 0;                  // 0x58 ('*' and '?' wildcards)
    virtual bool Matches(IRadString* pattern) = 0;                  // 0x5C
};

class radString : public IRadString, public radRefCount {
public:
    virtual void AddRef();
    virtual void Release();
    virtual bool Equals(const char* string);
    virtual bool Equals(IRadString* string);
    virtual void Copy(const char* string);
    virtual void Copy(IRadString* string);
    virtual void GetChars(char* buffer, unsigned int size);
    virtual const char* GetChars();
    virtual unsigned int GetLength();
    virtual void Append(IRadString* string);
    virtual void Append(const char* string);
    virtual void Append(unsigned int value);
    virtual void Append(int value);
    virtual void Append(char value);
    virtual void Append(long value);
    virtual void Append(float value);
    virtual void Append(bool value);
    virtual void Indent(unsigned int spaces);
    virtual void ToLower();
    virtual void ToUpper();
    virtual bool Matches(const char* pattern);
    virtual bool Matches(IRadString* pattern);

    radString();
    virtual ~radString();

    // TODO(header): belongs to radObject (radobject.hpp); the inline call is what makes CW load
    // the allocator before evaluating the size in Copy / Append.
    radMemoryAllocator GetThisAllocator() { return m_thisAllocator; }

    char* m_pString; // 0x10
};

// radStringCreate. Kept on its fn_ name: done units call it that way.
extern "C" void fn_801E29A8(IRadString** string, radMemoryAllocator allocator);
// radStringMatch: '*' matches any run of characters, '?' any one character.
extern "C" bool fn_801E2A50(const char* string, const char* pattern);

#endif
