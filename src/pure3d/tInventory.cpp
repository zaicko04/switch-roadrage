// UNIT-NOTE: the tInventory TU: .text 0x8014FD2C-0x8015099C (tInventory ctor, the weak tEntityStore
// dtor emitted right after it, tInventory dtor 0x8014FE14, Find 0x8014FE9C, Store 0x8014FF40, ...);
// .data 0x8024F008-0x8024F10C ("Selected invalid section : %s\n", tInventory vtable 0x8024F0E4,
// tEntityStore vtable 0x8024F0FC).
#include "pure3d/tEntityStore.h"

// 0x8014FD2C
tInventory::tInventory() {
    m_count = 0;
    m_current = 0;
    m_stackTop = 0;
    m_stack[m_stackTop] = m_current;
    m_unk10 = false;
    fn_80150090(this, "default");
}

// @rename 0x8014FDB0 __dt__12tEntityStoreFv

extern "C" int strcmp(const char* a, const char* b);

// ---------------------------------------------------------------------------------------------
// tInventory TU tail (0x8014FE14-0x8015099C)
// ---------------------------------------------------------------------------------------------

// TODO(header): MSL <typeinfo> (CW RTTI record { name, bases }; typeid(*p) calls 0x800F9BFC)
#ifdef PORT
// Port: the compiler's own RTTI (a local std::type_info would clash with the C++ runtime's).
#include <typeinfo>
#else
namespace std {
class type_info {
public:
    const char* name() const { return m_name; }
    bool operator==(const type_info& other) const { return strcmp(m_name, other.m_name) == 0; }

    const char* m_name; // 0x0
    const void* m_bases; // 0x4
};
} // namespace std
#endif
// end TODO(header)

// TODO(header): CW va_list (MSL stdarg.h) and vsprintf / debug output
#ifdef PORT
#include <stdarg.h>
#else
typedef struct {
    char gpr;
    char fpr;
    char reserved[2];
    char* input_arg_area;
    char* reg_save_area;
} __attribute__((aligned(8))) __va_list[1];
typedef __va_list va_list;
#define va_start(ap, fmt) ((void)fmt, __builtin_va_info(&ap))
#define va_end(ap) ((void)0)
#endif
extern "C" int fn_800FDDEC(char* buf, const char* fmt, va_list args); // vsprintf
void fn_8013FDD8(int channel, const char* msg);                       // debug message output
// end TODO(header)

// TODO(header): pure3d tEntityTable (one inventory section; TU pure3d/tFile.cpp, ctor 0x801472E4,
// size 0x30) and its iterator (ctor 0x80146FA4, dtor 0x80146FD0).
class tEntityTable : public tEntity {
public:
    tEntityTable(); // 0x801472E4
    void Remove(tEntity* entity); // 0x80147954
    unsigned char m_pad10[0x20];
};
extern "C" void fn_80147868(tEntityTable* table, tEntity* entity); // store
extern "C" void fn_80147414(tEntityTable* table); // remove all
extern "C" int fn_801474C0(tEntityTable* table, int unk);

struct tEntityTableIterator {
    unsigned char m_data[0x1c];
};
extern "C" void fn_80146FA4(tEntityTableIterator* it, tEntityTable* table);
extern "C" void fn_80146FD0(tEntityTableIterator* it, int flags);
extern "C" tEntity* fn_80147024(tEntityTableIterator* it, unsigned long long uid);
extern "C" tEntity* fn_80147128(tEntityTableIterator* it);
// end TODO(header)


extern "C" int fn_80150794(tInventory* inventory, unsigned long long uid);
extern "C" void* fn_801507E0(tInventory* inventory, int section, tSafeEntityCasterBase* caster,
                             unsigned long long uid);
extern "C" void fn_801508A4(tInventory* inventory);

inline unsigned long long GetUID(tEntity* entity) {
    return *(unsigned long long*)entity->m_uid;
}

// Caster that accepts only objects of the same dynamic type as a given object (vtable 0x8024F084).
class tSafeCasterObj : public tSafeEntityCasterBase {
public:
    tSafeCasterObj(tEntity* obj) : m_obj(obj) {}
    virtual void* Cast(tEntity* entity);

    tEntity* m_obj; // 0x4
};

extern "C" void fn_80150534(const char* fmt, ...);

// 0x8014FE14
tInventory::~tInventory() {
    fn_801508A4(this);
    m_sections[0]->Release();
}

// 0x8014FE9C
void* tInventory::Find(tSafeEntityCasterBase* caster, unsigned long long uid) {
    void* result = fn_801507E0(this, m_current, caster, uid);
    if (!result && !m_unk10) {
        for (int i = 0; i < m_count; i++) {
            if (i != m_current) {
                result = fn_801507E0(this, i, caster, uid);
                if (result) {
                    return result;
                }
            }
        }
    }
    return result;
}

#ifdef PORT
// PORT_WORLD loads six level files that share some names (camera splines, effects, scenegraphs).
// Store drops the second copy, but its loader may already have stored parts of it under their own
// names, which would then point at freed memory. Keep the dropped copy alive instead (a leak of a
// few hundred small objects per race).
static bool PortWorldKeepDuplicate(tEntity* entity) {
    if (!port_world()) {
        return false;
    }
    entity->AddRef();
    static unsigned long long s_horizonUID;
    if (!s_horizonUID) {
        s_horizonUID = tName::MakeUID("horizonShape1");
    }
    if (GetUID(entity) == s_horizonUID) {
        port_world_add_horizon(entity);
    }
    return true;
}
#endif

// 0x8014FF40
void tInventory::Store(tEntity* entity) {
    tSafeCasterObj caster(entity);
    void* found = fn_801507E0(this, m_current, &caster, GetUID(entity));
    if (found) {
        if (found != entity) {
#ifdef PORT
            if (PortWorldKeepDuplicate(entity)) {
                return;
            }
#endif
            entity->Release();
        }
        return;
    }
    for (int i = 0; i < m_count; i++) {
        if (i != m_current) {
            found = fn_801507E0(this, i, &caster, GetUID(entity));
            if (found) {
                i = m_count;
            }
        }
    }
    if (found) {
        if (found != entity) {
#ifdef PORT
            if (PortWorldKeepDuplicate(entity)) {
                return;
            }
#endif
            entity->Release();
        } else {
            fn_80147868(m_sections[m_current], entity);
        }
    } else {
        fn_80147868(m_sections[m_current], entity);
    }
}

// 0x80150060
void tInventory::Remove(tEntity* entity) {
    m_sections[m_current]->Remove(entity);
}

// 0x80150090
extern "C" void fn_80150090(tInventory* inventory, const char* name) {
    if (fn_80150794(inventory, tName::MakeUID(name)) == -1) {
        inventory->m_sections[inventory->m_count] = new tEntityTable;
        inventory->m_sections[inventory->m_count]->AddRef();
        inventory->m_sections[inventory->m_count]->SetName(name);
        inventory->m_count++;
    }
}

// 0x80150154
extern "C" void fn_80150154(tInventory* inventory, const char* name) {
    int index = fn_80150794(inventory, tName::MakeUID(name));
    if (index > 0) {
        inventory->m_sections[index]->Release();
        inventory->m_sections[index] = 0;
        if (index == inventory->m_current) {
            inventory->m_current = 0;
        }
        for (int i = index; i < 255; i++) {
            inventory->m_sections[i] = inventory->m_sections[i + 1];
        }
        if (inventory->m_current > index) {
            inventory->m_current--;
        }
        inventory->m_sections[inventory->m_count + 1] = 0;
        inventory->m_count--;
    }
}

// 0x80150290
extern "C" void fn_80150290(tInventory* inventory, unsigned long long uid) {
    int index = fn_80150794(inventory, uid);
    if (index > 0) {
        inventory->m_sections[index]->Release();
        inventory->m_sections[index] = 0;
        if (index == inventory->m_current) {
            inventory->m_current = 0;
        }
        for (int i = index; i < 255; i++) {
            inventory->m_sections[i] = inventory->m_sections[i + 1];
        }
        if (inventory->m_current > index) {
            inventory->m_current--;
        }
        inventory->m_sections[inventory->m_count + 1] = 0;
        inventory->m_count--;
    }
}

// 0x801503B8
extern "C" void fn_801503B8(tInventory* inventory, const char* name) {
    int index = fn_80150794(inventory, tName::MakeUID(name));
    if (index > 0) {
        fn_80147414(inventory->m_sections[index]);
    }
}

// 0x80150410
extern "C" int fn_80150410(tInventory* inventory, unsigned long long uid, int unk) {
    int index = fn_80150794(inventory, uid);
    int result = 0;
    if (index > 0) {
        result = fn_801474C0(inventory->m_sections[index], unk);
    }
    return result;
}

// 0x80150470
extern "C" int fn_80150470(tInventory* inventory, const char* name) {
    if (inventory->m_current > -1 && GetUID(inventory->m_sections[inventory->m_current]) == tName::MakeUID(name)) {
        return inventory->m_current;
    }
    int index = fn_80150794(inventory, tName::MakeUID(name));
    if (index >= 0) {
        inventory->m_current = index;
        return index;
    }
    fn_80150534("Selected invalid section : %s\n", name);
    return -1;
}

// 0x80150534
extern "C" void fn_80150534(const char* fmt, ...) {
    va_list args;
    char buffer[256] = {0};
    va_start(args, fmt);
    fn_800FDDEC(buffer, fmt, args);
    va_end(args);
    fn_8013FDD8(0, buffer);
}

// 0x801505F4
int tInventory::SelectSection(unsigned long long uid) {
    if (GetUID(m_sections[m_current]) == uid) {
        return m_current;
    }
    int index = fn_80150794(this, uid);
    if (index >= 0) {
        m_current = index;
        return index;
    }
    fn_80150534("Selected invalid section : <unknown>\n");
    return -1;
}

// 0x80150674
extern "C" void fn_80150674(tInventory* inventory, const char* name) {
    int section = fn_80150470(inventory, name);
    inventory->m_stackTop++;
    inventory->m_stack[inventory->m_stackTop] = section;
}

// 0x80150754
extern "C" void fn_80150754(tInventory* inventory) {
    inventory->m_stackTop--;
    inventory->m_current = inventory->m_stack[inventory->m_stackTop];
}

// 0x80150778
unsigned long long tInventory::GetCurrentSectionUID() {
    return GetUID(m_sections[m_current]);
}

// 0x80150794
extern "C" int fn_80150794(tInventory* inventory, unsigned long long uid) {
    for (int i = 0; i < inventory->m_count; i++) {
        if (GetUID(inventory->m_sections[i]) == uid) {
            return i;
        }
    }
    return -1;
}

// 0x801507E0
extern "C" void* fn_801507E0(tInventory* inventory, int section, tSafeEntityCasterBase* caster,
                             unsigned long long uid) {
    tEntityTableIterator it;
    fn_80146FA4(&it, inventory->GetSection(section));
    tEntity* entity = fn_80147024(&it, uid);
    while (entity) {
        if (caster->Cast(entity)) {
            fn_80146FD0(&it, -1);
            return entity;
        }
        entity = fn_80147128(&it);
    }
    fn_80146FD0(&it, -1);
    return 0;
}

// 0x801508A4
// Release is called directly (not through the inline tRefCounted::Release wrapper): with the
// wrapper CW folds the loop start pointer to addi instead of li 1; slwi; add.
extern "C" void fn_801508A4(tInventory* inventory) {
    for (int i = 1; i < inventory->m_count; i++) {
        fn_8015A4C0(inventory->m_sections[i]);
        inventory->m_sections[i] = 0;
    }
    inventory->m_count = 1;
    inventory->m_current = 0;
}

// 0x80150928
void* tSafeCasterObj::Cast(tEntity* entity) {
#ifdef PORT
    // std::type_info::operator== is an out-of-line thiscall member in the MinGW runtime, which
    // this cdecl-member code cannot call; compare the names (name() is inline) as it does.
    const char* a = typeid(*entity).name();
    const char* b = typeid(*m_obj).name();
    return (a == b || strcmp(a, b) == 0) ? entity : 0;
#else
    return (typeid(*entity) == typeid(*m_obj)) ? entity : 0;
#endif
}

// @rename 0x801472E4 __ct__12tEntityTableFv
