// UNIT-NOTE: this provisional unit (0x8011E55C-0x8011F99C) starts inside the XML parser TU and
// holds the whole XMLTree TU (both in src/game/XMLNode.cpp, included here); the console function
// TU (Console::Class, Object, tFunction, Closure, Method) starts at 0x8011F438 and ends at
// TU (src/game/Console_ObjectScripter.cpp).
// Built optimised for size like the Scrooby TUs (stmw/lmw for two saved registers).
#ifndef CONSOLE_TFUNCTION_CPP_INCLUDED
#define CONSOLE_TFUNCTION_CPP_INCLUDED
#pragma optimize_for_size on


#include "game/Console_tFunction.h"

// TODO(header): MSL C
extern "C" char* strcpy(char* dst, const char* src);
extern "C" int strcmp(const char* a, const char* b);
extern "C" unsigned long strlen(const char* s);
// end TODO(header)

void* operator new(unsigned long size);
void* operator new[](unsigned long size);
void operator delete(void* p);

namespace Console {

// @rename 0x8011F438 __ct__Q27Console5ClassFPCcPQ27Console5ClassUi
Class::Class(const char* name, Class* parent, unsigned int capacity) {
    strcpy(m_name, name);
    m_parent = parent;
    m_methods = new OwningHashTable<tFunction>(capacity);
}

// @rename 0x8011F498 __dt__Q27Console5ClassFv
Class::~Class() {
    delete m_methods;
}

// @rename 0x8011F53C AddMethod__Q27Console5ClassFPQ27Console9tFunction
void Class::AddMethod(tFunction* function) {
    m_methods->Put(function->GetName(), function);
}

// @rename 0x8011F568 FindMethod__Q27Console5ClassFPCc
tFunction* Class::FindMethod(const char* name) {
    tFunction* function = m_methods->Get(name);
    if (function == 0) {
        if (m_parent == 0) {
            return 0;
        }
        function = m_parent->FindMethod(name);
    }
    return function;
}

// @rename 0x8011F610 __ct__Q27Console6ObjectFPQ27Console5ClassPvb
Object::Object(Class* cls, void* data, bool owned) {
    m_class = cls;
    m_data = data;
    m_owned = owned;
}

// @rename 0x8011F620 __dt__Q27Console6ObjectFv
Object::~Object() {
    int unused[2];
}

// @rename 0x8011F660 __dt__Q27Console11ScriptValueFv
ScriptValue::~ScriptValue() {}

// @rename 0x8011F6A0 __ct__Q27Console9tFunctionFPCcPvPCcPvi
tFunction::tFunction(const char* name, void* function, const char* signature, void* data,
                     int ownsData) {
    strcpy(m_name, name);
    m_function = function;
    m_data = data;
    m_ownsData = ownsData;
    for (int i = 0; i < 8; i++) {
        m_args[i].m_className = 0;
        m_args[i].m_type = 0;
    }
    m_numArgs = 0;
    while (*signature != 0) {
        m_args[m_numArgs].m_type = *signature;
        if (*signature == 'c' || *signature == 'e') {
            signature++;
            m_args[m_numArgs].m_className = new char[0x100];
            char* p = m_args[m_numArgs].m_className;
            while (*signature != ']') {
                *p++ = *signature++;
            }
            *p = 0;
        }
        m_numArgs++;
        signature++;
    }
}

// @rename 0x8011F7C8 __dt__Q27Console9tFunctionFv
tFunction::~tFunction() {
    if (m_ownsData) {
        delete m_data;
    }
    for (int i = 0; i < m_numArgs; i++) {
        delete m_args[i].m_className;
    }
}

// @rename 0x8011F858 GetNumArgs__Q27Console9tFunctionFv
int tFunction::GetNumArgs() {
    return m_numArgs;
}

// @rename 0x8011F860 GetArgType__Q27Console9tFunctionFi
unsigned char tFunction::GetArgType(int index) {
    return m_args[index].m_type;
}

// @rename 0x8011F870 IsArgClass__Q27Console9tFunctionFiPCc
// NONMATCHING: the target narrows the strcmp() == 0 result with extrwi (8 bits) instead of a
// plain srwi; tried !strcmp, casts, named bool, inline StrEq, uchar/char return types, ?:, &&: none reproduce it.
bool tFunction::IsArgClass(int index, const char* className) {
    if (m_args[index].m_type == 'c') {
        return strcmp(m_args[index].m_className, className) == 0;
    }
    return false;
}

typedef int (*FloatFunction)(float, float, float, float, float, float, float, float, float);
typedef int (*IntFunction)(void*, void*, void*, void*, void*, void*, void*, void*, void*);

static void* sFunctionArgs[9];

// @rename 0x8011F8C0 Call__Q27Console9tFunctionFiPPvPv
int tFunction::Call(int argc, void** argv, void* data) {
    if (argv == 0) {
        argv = sFunctionArgs;
    }
    if (m_data) {
        argv[m_numArgs] = m_data;
    } else {
        argv[m_numArgs] = data;
    }
    if (m_numArgs > 0 && m_args[0].m_type == 'f') {
        float* f = (float*)argv;
        return ((FloatFunction)m_function)(f[0], f[1], f[2], f[3], f[4], f[5], f[6], f[7], f[8]);
    }
    return ((IntFunction)m_function)(argv[0], argv[1], argv[2], argv[3], argv[4], argv[5], argv[6],
                                     argv[7], argv[8]);
}

typedef int (Scriptable::*FloatMethod)(float, float, float, float, float, float, float, float);
typedef int (Scriptable::*IntMethod)(void*, void*, void*, void*, void*, void*, void*, void*);

static void* sClosureArgs[9];

// @rename 0x8011FA3C Call__Q27Console7ClosureFiPPvPv
int Closure::Call(int argc, void** argv, void* data) {
    if (argv == 0) {
        argv = sClosureArgs;
    }
    if (m_data) {
        argv[argc - 1] = m_data;
    } else {
        argv[argc - 1] = data;
    }
    if (argc > 0 && m_args[0].m_type == 'f') {
        float* f = (float*)argv;
        return (m_object->*(FloatMethod)m_method)(f[0], f[1], f[2], f[3], f[4], f[5], f[6], f[7]);
    }
    return (m_object->*(IntMethod)m_method)(argv[0], argv[1], argv[2], argv[3], argv[4], argv[5],
                                           argv[6], argv[7]);
}

static void* sMethodArgs[9];

// @rename 0x8011FBB4 Call__Q27Console6MethodFiPPvPv
int Method::Call(int argc, void** argv, void* data) {
    if (argv == 0) {
        argv = sMethodArgs;
    }
    Scriptable* object = (Scriptable*)data;
    if (argc > 0 && m_args[0].m_type == 'f') {
        float* f = (float*)argv;
        return (object->*(FloatMethod)m_method)(f[0], f[1], f[2], f[3], f[4], f[5], f[6], f[7]);
    }
    return (object->*(IntMethod)m_method)(argv[0], argv[1], argv[2], argv[3], argv[4], argv[5],
                                         argv[6], argv[7]);
}

} // namespace Console

// @rename 0x8011F99C __dt__Q27Console7ClosureFv
// @rename 0x8011FB14 __dt__Q27Console6MethodFv

#endif
