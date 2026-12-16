// Console scripter stand-ins shared by the Console::ObjectScripter TU and the builtin types TU.
// TODO(header): replace with the real Console_tFunction / radcore headers.
#ifndef GAME_CONSOLE_OBJECTSCRIPTERTODO_H
#define GAME_CONSOLE_OBJECTSCRIPTERTODO_H
#include "game/Console_ObjectScripter.h"

// TODO(header): radcore file / memory
class IRadFile {
public:
    virtual void vf08() = 0;
    virtual void Release() = 0;                                  // 0x0C
    virtual void ReadAsync(void* buffer, unsigned int size) = 0; // 0x10
    virtual void vf14() = 0;
    virtual void vf18() = 0;
    virtual void vf1C() = 0;
    virtual void vf20() = 0;
    virtual unsigned int GetSize() = 0;                          // 0x24
    virtual void vf28() = 0;
    virtual void vf2C() = 0;
    virtual void vf30() = 0;
    virtual void WaitForCompletion() = 0;                        // 0x34
    virtual void vf38() = 0;
    virtual bool IsOpen() = 0;                                   // 0x3C
};
extern "C" void fn_801DA96C(IRadFile** file, const char* name, int, int, int, int, int, int); // radFileOpen
extern "C" void* fn_801D15B8(int allocator, unsigned int size, unsigned int align);
extern "C" void fn_801D1654(int allocator, void* p);
// end TODO(header)

// TODO(header): Console::Class / Object / tFunction (game/Console_tFunction.cpp units) and the
// small-block pool (0x801545B4)
namespace Console {

class Class {
public:
    Class(const char* name, Class* parent, unsigned int capacity); // 0x8011F438
    void AddMethod(tFunction* f);              // 0x8011F53C
    tFunction* FindMethod(const char* name);   // 0x8011F568
    const char* GetName() { return m_name; }
    Class* m_parent;      // 0x00
    char m_name[0x80];    // 0x04
    HashTable* m_methods; // 0x84
};

class Object {
public:
    Object(Class* cls, void* data, bool owned); // 0x8011F610
    Class* m_class; // 0x00
    void* m_data;   // 0x04
    bool m_owned;   // 0x08
};

class tFunction {
public:
    tFunction(const char* name, void* function, const char* signature, void* data, int ownsData); // 0x8011F6A0
    virtual ~tFunction();
    virtual int Call(int argc, void** argv, void* data); // 0x0C

    void* m_function;  // 0x04
    void* m_data;      // 0x08
    int m_ownsData;    // 0x0C
    int m_numArgs;     // 0x10
    struct Arg {
        char m_type;       // 0x00 'i' 'f' 's' 'c'
        char* m_className; // 0x04
    } m_args[8];       // 0x14
    char m_name[0x80]; // 0x54
};

} // namespace Console

class Pool {
public:
    virtual ~Pool(); // 0x08
};

extern "C" void fn_8011F498(Console::Class* cls, short flags);            // ~Class
extern "C" void fn_8011F620(Console::Object* obj, short flags); // ~Object
extern "C" void fn_8011F660(void* obj, short flags);
extern "C" int fn_8011F858(Console::tFunction* f);              // GetNumArgs
extern "C" char fn_8011F860(Console::tFunction* f, int index);  // GetArgType
extern "C" bool fn_8011F870(Console::tFunction* f, int index, const char* className);
extern "C" void fn_801545B4(Pool* pool, unsigned int size);
namespace Console {
inline void DestroyValue(Object* value) { fn_8011F620(value, 1); }
inline void DestroyValue(ScriptValue* value) { fn_8011F660(value, 1); }
inline void DestroyValue(Class* value) { fn_8011F498(value, 1); }
}
// end TODO(header)

#endif
