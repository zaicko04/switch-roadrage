// UNIT-NOTE: radcore radPlatform TU (the platform object and radGcnMemcardInformation): .text
// 0x801E33B0-0x801E3854 (radPlatform's inline virtuals follow the static initializer; ends with
// the radGcnMemcardInformation dtor thunk 0x801E384C), .data 0x802656B8-0x80265870,
// .bss 0x802A0118-0x802A0188, .ctors 0x801FC5B4.
#include "radcore/radplatform.h"

extern "C" {
char* strcpy(char* dst, const char* src);
void OSInit(void);
void fn_800DD358(unsigned int* stack, unsigned int numEntries); // ARInit
void fn_800DDF70(void);                                         // ARQInit
void fn_800DE134(unsigned int size);                            // ARQSetChunkSize
}

static radPlatform s_thePlatform;

// 0x801E33B0
void fn_801E33B0() {
    s_thePlatform.m_initialized = true;
    OSInit();
    fn_800DD358(s_thePlatform.m_aramStack,
                sizeof(s_thePlatform.m_aramStack) / sizeof(s_thePlatform.m_aramStack[0]));
    fn_800DDF70();
    fn_800DE134(0x1000);
    s_thePlatform.m_pMemcardInformation = 0;
}

// 0x801E3408
void fn_801E3408() {
    s_thePlatform.m_initialized = false;
    if (s_thePlatform.m_pMemcardInformation != 0) {
        s_thePlatform.m_pMemcardInformation->Release();
        s_thePlatform.m_pMemcardInformation = 0;
    }
}

// 0x801E3460
IRadPlatform* fn_801E3460() {
    return &s_thePlatform;
}

// 0x801E346C
void fn_801E346C(IRadGcnMemcardInformation** information, radMemoryAllocator allocator) {
    *information = new (allocator) radGcnMemcardInformation;
    (*information)->AddRef();
}

// 0x801E34C8
radGcnMemcardInformation::radGcnMemcardInformation() : radRefCount(0), m_format(2), m_unk54(0) {
    strcpy(m_title, "Radical Entertainment Ltd.");
    strcpy(m_iconFile, "");
}

// 0x801E3574
radGcnMemcardInformation::~radGcnMemcardInformation() {}

// 0x801E35FC
void radGcnMemcardInformation::AddRef() {
    radRefCount::AddRef();
}

// 0x801E360C
void radGcnMemcardInformation::Release() {
    radRefCount::Release();
}

// 0x801E3668
void radGcnMemcardInformation::SetTitle(const char* title) {
    strcpy(m_title, title);
}

// 0x801E368C
const char* radGcnMemcardInformation::GetTitle() {
    return m_title;
}

// 0x801E3694
void radGcnMemcardInformation::SetIconFile(const char* name) {
    strcpy(m_iconFile, name);
}

// 0x801E36B8
const char* radGcnMemcardInformation::GetIconFile() {
    return m_iconFile;
}

// 0x801E36C0
void radGcnMemcardInformation::SetFormat(int format) {
    m_format = format;
}

// 0x801E36C8
int radGcnMemcardInformation::GetFormat() {
    return m_format;
}

// 0x801E36D0
void radGcnMemcardInformation::SetUnk54(int value) {
    m_unk54 = value;
}

// 0x801E36D8
int radGcnMemcardInformation::GetUnk54() {
    return m_unk54;
}

// @rename 0x801E36E0 __sinit_radplatform_cpp
// @rename 0x801E3738 AddRef__11radPlatformFv
// @rename 0x801E3748 Release__11radPlatformFv
// @rename 0x801E3758 SetMemcardInformation__11radPlatformFP25IRadGcnMemcardInformation
// @rename 0x801E37C0 GetMemcardInformation__11radPlatformFPP25IRadGcnMemcardInformation
// @rename 0x801E3800 __dt__11radPlatformFv
// @rename 0x801E384C @4@__dt__24radGcnMemcardInformationFv
