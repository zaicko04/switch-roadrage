// The passengerDialog TU: .text 0x800739BC-0x800744C4, .data 0x8020F860-0x8020FBF8.
#include "game/passengerDialog.h"

extern "C" char* strcpy(char* dst, const char* src);

// @data 0x80205BA0 __vt__19GlobalSoundCallback
// @data 0x80205F64 __vt__9IRefCount
// @data 0x8020F80C __vt__12IVoiceDialog
// @data 0x8020FB38 __vt__16IPassengerDialog
// @data 0x8020F884 s_passengerEvents

// The passengers, with the dialog events of their two lines.
struct PassengerEvents {
    const char* name; // 0x0
    int first;        // 0x4
    int second;       // 0x8
};

static PassengerEvents s_passengerEvents[27] = {
    { "Apu", 211, 286 },
    { "Bart", 212, 296 },
    { "Barney", 213, 306 },
    { "Captain", 214, 316 },
    { "Flanders", 215, 326 },
    { "Frink", 216, 336 },
    { "Grampa", 217, 346 },
    { "Homer", 218, 356 },
    { "Krabapel", 219, 366 },
    { "Milhouse", 225, 426 },
    { "Jasper", 220, 386 },
    { "Krusty", 221, 376 },
    { "Lisa", 222, 396 },
    { "LoveJoy", 223, 406 },
    { "Marge", 224, 416 },
    { "Moe", 226, 436 },
    { "MrPlow", 227, 446 },
    { "Nelson", 228, 456 },
    { "Nick", 229, 466 },
    { "Otto", 230, 476 },
    { "Quimby", 231, 486 },
    { "Ralph", 232, 496 },
    { "Skinner", 233, 506 },
    { "Snake", 234, 516 },
    { "Teen", 235, 526 },
    { "Wiggum", 236, 536 },
    { "Willie", 237, 546 },
};

// 0x800739BC
passengerDialog::passengerDialog(const char* name, DialogCallback* callback, IVoiceDialog** slot,
                                 radMemoryAllocator allocator) {
    m_unkC = 0;
    m_unk10 = 0;
    m_callback = callback;
    m_driver = 0;
    m_unk34 = false;
    m_slot = slot;
    m_refCount = 1;
    m_loaded = false;
    strcpy(m_name, name);
    m_manager = voiceDialogManager::GetInstance(allocator);
    m_manager->AddRef();
    GlobalSound::GetInstance(&m_globalSound, this, allocator);
}

// 0x80073A98
passengerDialog::~passengerDialog() {
    m_manager->ReleaseDialog(&m_buffer, (IRefCount**)&m_queue, (IRefCount**)&m_lookUp, (IRefCount**)&m_globalSound, m_slot);
    m_manager = 0;
}

// 0x80073B1C
void passengerDialog::AddRef() {
    m_refCount++;
}

// 0x80073B2C
void passengerDialog::Release() {
    m_refCount--;
    if (m_refCount == 0) {
        delete this;
    }
}

// 0x80073B7C
void passengerDialog::vf18() {
    m_queue->Clear();
}

// 0x80073BA0
void passengerDialog::GetCallback(DialogCallback** out) {
    *out = m_callback;
}

// 0x80073BAC
const char* passengerDialog::GetName() {
    return m_name;
}

// 0x80073BB4
int passengerDialog::GetType() {
    return 2;
}

// 0x80073BBC
void passengerDialog::GetLookUp(DialogLookUp** out) {
    if (m_lookUp != 0) {
        m_lookUp->AddRef();
    }
    *out = m_lookUp;
}

// 0x80073C14
bool passengerDialog::NameEquals(const char* a, const char* b) {
    while (*a != 0 && *b != 0) {
        char ca = *a;
        if (ca >= 'A' && ca <= 'Z') {
            ca |= 0x20;
        }
        char cb = *b;
        if (cb >= 'A' && cb <= 'Z') {
            cb |= 0x20;
        }
        if (ca != cb) {
            return false;
        }
        a++;
        b++;
    }
    if (*a != 0 || *b != 0) {
        return false;
    }
    return true;
}

inline int passengerDialog::LookupFirst() {
    for (unsigned int i = 0; i < 27; i++) {
        if (NameEquals(m_name, s_passengerEvents[i].name)) {
            return s_passengerEvents[i].first;
        }
    }
    return 0;
}

inline int passengerDialog::LookupSecond(int base) {
    for (unsigned int i = 0; i < 27; i++) {
        if (NameEquals(m_name, s_passengerEvents[i].name)) {
            int event = s_passengerEvents[i].second;
            event += base;
            return event;
        }
    }
    return 0;
}

inline bool passengerDialog::Play(int event, int mode, unsigned int id) {
    return m_manager->QueueLine(this, event, m_loaded, m_lookUp, m_queue, mode, id);
}

// 0x80073CA4
void passengerDialog::fn_slot0() {
    m_manager->LoadDialogFile(&m_loadState, &m_fileSize, &m_file, (IVoiceDialog*)this, 2, m_name);
}

// 0x80073CEC
void passengerDialog::OnFileLoaded() {
    m_manager->OnFileStep(&m_loadState, &m_fileSize, &m_file, (IVoiceDialog*)this, &m_buffer, &m_loaded, &m_lookUp, 2,
                          &m_queue, (IRefCount*)m_callback);
}

// 0x80073D50
bool passengerDialog::vf10(int event) {
    unsigned int id = m_manager->NextSerial();
    return m_manager->QueueLine(this, event, m_loaded, m_lookUp, m_queue, 0, id);
}

// 0x80073DBC
void passengerDialog::vf48() {
    vf10(11);
}

// 0x80073DEC
bool passengerDialog::vf50(int event) {
    bool driverPlayed = false;
    m_unk10 = event;
    unsigned int id = m_manager->NextSerial();
    if (m_driver != 0) {
        driverPlayed = m_driver->fn_800737D0(20, 1, id);
    }
    bool played = Play(event, 2, id);
    return driverPlayed || played;
}

// 0x80073EB4
void passengerDialog::vf38(int base, IDriverDialog* driver) {
    m_driver = (driverDialog*)driver;
    m_event = LookupSecond(base);
    driverDialog* d = (driverDialog*)driver;
    unsigned int id = m_manager->NextSerial();
    d->fn_80073820(m_event, this, driver, id);
}

// 0x80073F94
bool passengerDialog::vf3C(IDriverDialog* driver, int event) {
    m_driver = (driverDialog*)driver;
    m_unkC = event;
    m_event = LookupFirst();
    driverDialog* d = (driverDialog*)driver;
    unsigned int id = m_manager->NextSerial();
    m_unk34 = d->fn_80073820(m_event, driver, this, id);
    if (!m_unk34) {
        d->fn_800737D0(1, 1, id);
    }
    if (Play(m_unkC, 3, id) &&
        d->fn_800737D0(25, 4, id)) {
        return true;
    }
    return false;
}

// 0x80074110
void passengerDialog::vf14(int event) {
    if (m_loaded) {
        m_queue->OnLoaded(this, event);
    }
}

// 0x80074154
void passengerDialog::vf4C() {
    vf14(11);
}

// 0x80074184
void passengerDialog::vf40() {
    vf14(m_event);
    if (m_driver != 0) {
        m_driver->vf14(m_event);
    }
}

// 0x800741E0
void passengerDialog::vf44() {
    if (m_driver != 0) {
        int event = m_event;
        if (!m_unk34) {
            event = 1;
        }
        m_driver->vf14(event);
    }
    vf14(m_event);
    vf14(m_unkC);
    if (m_driver != 0) {
        m_driver->vf14(25);
    }
}

// 0x80074288
void passengerDialog::vf54() {
    if (m_driver != 0) {
        m_driver->vf14(20);
        m_driver = 0;
    }
    vf14(m_unk10);
}

// 0x800742F0
void passengerDialog::SetCallback(DialogCallback* callback) {
    m_callback = callback;
}

// 0x800742F8
void passengerDialog::vf58(float x, float y, float z) {
    if (m_loaded) {
        m_queue->fn_80072E40(this, x, y, z);
    }
}

// 0x80074338
void passengerDialog::vf5C(float x, float y, float z) {
    if (m_loaded) {
        m_queue->fn_80072ED8(this, x, y, z);
    }
}

// 0x80074378
void passengerDialog::vf60(float x, float y, float z) {
    if (m_loaded) {
        m_queue->fn_80072F70(this, x, y, z);
    }
}

// 0x800743B8
void passengerDialog::vf64(float x, float y, float z) {
    if (m_loaded) {
        m_queue->fn_80073008(this, x, y, z);
    }
}

// 0x800743F8
void passengerDialog::ClearCallback() {
    m_callback = 0;
}

// IPassengerDialog-in-passengerDialog thunks:
// @rename 0x80074404 @4@Release__15passengerDialogFv
// @rename 0x8007440C @4@AddRef__15passengerDialogFv
// @rename 0x80074414 @4@GetLookUp__15passengerDialogFPP12DialogLookUp
// @rename 0x8007441C @4@OnFileLoaded__15passengerDialogFv
// @rename 0x80074424 @4@GetCallback__15passengerDialogFPP14DialogCallback
// @rename 0x8007442C @4@GetType__15passengerDialogFv
// @rename 0x80074434 @4@GetName__15passengerDialogFv
// @rename 0x8007443C @4@ClearCallback__15passengerDialogFv
// @rename 0x80074444 @4@SetCallback__15passengerDialogFP14DialogCallback
// @rename 0x8007444C @4@vf18__15passengerDialogFv
// @rename 0x80074454 @4@vf14__15passengerDialogFi
// @rename 0x8007445C @4@vf10__15passengerDialogFi
// @rename 0x80074464 @4@vf64__15passengerDialogFfff
// @rename 0x8007446C @4@vf60__15passengerDialogFfff
// @rename 0x80074474 @4@vf5C__15passengerDialogFfff
// @rename 0x8007447C @4@vf58__15passengerDialogFfff
// @rename 0x80074484 @4@vf54__15passengerDialogFv
// @rename 0x8007448C @4@vf50__15passengerDialogFi
// @rename 0x80074494 @4@vf4C__15passengerDialogFv
// @rename 0x8007449C @4@vf48__15passengerDialogFv
// @rename 0x800744A4 @4@vf44__15passengerDialogFv
// @rename 0x800744AC @4@vf40__15passengerDialogFv
// @rename 0x800744B4 @4@vf3C__15passengerDialogFP13IDriverDialogi
// @rename 0x800744BC @4@vf38__15passengerDialogFiP13IDriverDialog
