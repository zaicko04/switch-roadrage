#ifndef GAME_CONSOLE_TFUNCTION_H
#define GAME_CONSOLE_TFUNCTION_H

// The console scripter's classes, functions and objects: Console::Class (a named method table with a
// parent), Console::Object (a typed pointer), Console::tFunction (a C function with a type
// signature) and its Closure (bound member function) and Method (member function called on the
// object) subclasses.
// TU .text 0x8011F438-0x8011FC64 (provisional units game/Console_tFunction.cpp tail,
// game/Console_Closure.cpp, game/Console_Method.cpp head), .data 0x8024B738-0x8024B7B8,
// .sdata 0x802A4DB8-0x802A4DD0, .bss 0x8029A9F0-0x8029AA60 (the argument buffers).
// Code in src/game/Console_tFunction.cpp.

#include "game/Console_ObjectScripter.h" // Console::HashTable

namespace Console {

// 0x88 bytes, no vtable.
class Class {
public:
    Class(const char* name, Class* parent, unsigned int capacity); // 0x8011F438
    ~Class();                                                      // 0x8011F498
    void AddMethod(tFunction* function);                           // 0x8011F53C
    tFunction* FindMethod(const char* name);                       // 0x8011F568 (then the parents)

    Class* m_parent;      // 0x00
    char m_name[0x80];    // 0x04
    OwningHashTable<tFunction>* m_methods; // 0x84
};

// 0xC bytes, no vtable.
class Object {
public:
    Object(Class* cls, void* data, bool owned); // 0x8011F610
    ~Object();                                  // 0x8011F620

    Class* m_class; // 0x00
    void* m_data;   // 0x04
    bool m_owned;   // 0x08
};

// Kept in ObjectScripter's second table (m_unk08); real name unknown. Empty destructor 0x8011F660.
class ScriptValue {
public:
    ~ScriptValue(); // 0x8011F660
};

// vtable 0x8024B7A0 { dtor, Call }, 0xD4 bytes.
// The signature has one character per argument: 'i' int, 'f' float, 's' string, 'c[Class]' object
// of a class, 'e[...]' enumeration.
class tFunction {
public:
    tFunction(const char* name, void* function, const char* signature, void* data,
              int ownsData);                                // 0x8011F6A0
    virtual ~tFunction();                                   // 0x8011F7C8
    const char* GetName() { return m_name; }
    int GetNumArgs();                                       // 0x8011F858
    unsigned char GetArgType(int index);                    // 0x8011F860
    bool IsArgClass(int index, const char* className);      // 0x8011F870
    // argv holds up to 9 words (0: a static buffer); the bound data, or `data`, is appended.
    virtual int Call(int argc, void** argv, void* data);    // 0x8011F8C0

    void* m_function;  // 0x04
    void* m_data;      // 0x08
    int m_ownsData;    // 0x0C
    int m_numArgs;     // 0x10
    struct Arg {
        unsigned char m_type; // 0x00 'i' 'f' 's' 'c' 'e'
        char* m_className;    // 0x04 for 'c' / 'e'
    } m_args[8];       // 0x14
    char m_name[0x80]; // 0x54
};

// The object type of the bound member functions.
class Scriptable;
typedef int (Scriptable::*ScriptMethod)();

// A member function bound to an object. vtable 0x8024B790, 0xE4 bytes.
class Closure : public tFunction {
public:
    Closure(const char* name, Scriptable* object, ScriptMethod method, const char* signature); // not in this TU
    virtual ~Closure() {}                                   // 0x8011F99C
    virtual int Call(int argc, void** argv, void* data);    // 0x8011FA3C

    Scriptable* m_object;  // 0xD4
    ScriptMethod m_method; // 0xD8
};

// A member function called on the object passed as `data`. vtable 0x8024B760, 0xE0 bytes.
class Method : public tFunction {
public:
    Method(const char* name, ScriptMethod method, const char* signature); // not in this TU
    virtual ~Method() {}                                    // 0x8011FB14
    virtual int Call(int argc, void** argv, void* data);    // 0x8011FBB4

    ScriptMethod m_method; // 0xD4
};

// The values of Class::m_methods (OwningHashTable<tFunction>).
inline void DestroyValue(tFunction* value) { delete value; }

} // namespace Console

#endif
