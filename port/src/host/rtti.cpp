// RTTI helpers for #ifdef PORT branches in the decompiled code, which can't include the C++
// runtime's headers (they clash with the decomp's own).
// Built with the toolchain's default ABI, like the C++ runtime (libsupc++) whose type_info
// virtuals it calls. It must not emit inline functions the game also uses (type_info::name and
// the like): their COMDAT copies would be merged across the two ABIs.
#include <cxxabi.h>
#include <stddef.h>
#include <typeinfo>

// The game's Task (game/Task.h); its type_info is emitted by the units that use it.
#define PORT_STR2(x) #x
#define PORT_STR(x) PORT_STR2(x)
extern const std::type_info port_typeinfo_Task __asm__(PORT_STR(__USER_LABEL_PREFIX__) "_ZTI4Task");

// CodeWarrior puts the bases in declaration order; GCC (Itanium ABI) puts the first polymorphic
// base first. So the stand-in casts the decomp uses to reach an object's Task base (a struct
// with the right padding before it, or a plain pointer cast) land on the object's start. This
// finds the real Task subobject from the object's dynamic type.
extern "C" void* port_task_base(void* object) {
    if (!object) {
        return object;
    }
    void** vptr = *(void***)object;
    if (!vptr || (ptrdiff_t)vptr[-2] != 0) {
        return object; // not a constructed object, or not its start
    }
    // The upcast the runtime uses to match a thrown object against a catch clause's base class.
    // (__dynamic_cast won't do it: it stops at a source type that is already the whole object.)
    const std::type_info* dynamicType = (const std::type_info*)vptr[-1];
    void* task = object;
    if (dynamicType->__do_upcast((const abi::__class_type_info*)&port_typeinfo_Task, &task)) {
        return task;
    }
    return object;
}
