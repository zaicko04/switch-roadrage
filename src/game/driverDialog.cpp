// The driverDialog TU: .text 0x80073470-0x800739BC, .data 0x8020F6C8-0x8020F860.
#include "game/driverDialog.h"

extern "C" char* strcpy(char* dst, const char* src);

// @data 0x80205BA0 __vt__19GlobalSoundCallback
// @data 0x80205F64 __vt__9IRefCount
// @data 0x8020F80C __vt__12IVoiceDialog
// @data 0x8020F7D4 __vt__13IDriverDialog

// 0x80073470
driverDialog::driverDialog(const char* name, DialogCallback* callback, IVoiceDialog** slot, radMemoryAllocator allocator) {
    m_callback = callback;
    m_slot = slot;
    m_refCount = 1;
    m_loaded = false;
    strcpy(m_name, name);
    m_manager = voiceDialogManager::GetInstance(allocator);
    m_manager->AddRef();
    GlobalSound::GetInstance(&m_globalSound, this, allocator);
}

// 0x8007353C
driverDialog::~driverDialog() {
    m_manager->ReleaseDialog(&m_buffer, (IRefCount**)&m_queue, (IRefCount**)&m_lookUp, (IRefCount**)&m_globalSound, m_slot);
    m_manager = 0;
}

// 0x800735C0
void driverDialog::AddRef() {
    m_refCount++;
}

// 0x800735D0
void driverDialog::Release() {
    m_refCount--;
    if (m_refCount == 0) {
        delete this;
    }
}

// 0x80073620
void driverDialog::vf18() {
    m_queue->Clear();
}

// 0x80073644
void driverDialog::GetCallback(DialogCallback** out) {
    *out = m_callback;
}

// 0x80073650
const char* driverDialog::GetName() {
    return m_name;
}

// 0x80073658
int driverDialog::GetType() {
    return 1;
}

// 0x80073660
void driverDialog::GetLookUp(DialogLookUp** out) {
    if (m_lookUp != 0) {
        m_lookUp->AddRef();
    }
    *out = m_lookUp;
}

// 0x800736B8
void driverDialog::fn_slot0() {
    m_manager->LoadDialogFile(&m_loadState, &m_fileSize, &m_file, (IVoiceDialog*)this, 1, m_name);
}

// 0x80073700
void driverDialog::OnFileLoaded() {
    m_manager->OnFileStep(&m_loadState, &m_fileSize, &m_file, (IVoiceDialog*)this, &m_buffer, &m_loaded, &m_lookUp, 1,
                          &m_queue, (IRefCount*)m_callback);
}

// 0x80073764
bool driverDialog::vf10(int event) {
    unsigned int id = m_manager->NextSerial();
    return m_manager->QueueLine(this, event, m_loaded, m_lookUp, m_queue, 0, id);
}

// 0x800737D0
bool driverDialog::fn_800737D0(int event, int mode, unsigned int id) {
    return m_manager->QueueLine(this, event, m_loaded, m_lookUp, m_queue, mode, id);
}

// 0x80073820
bool driverDialog::fn_80073820(int event, IVoiceDialog* first, IVoiceDialog* second,
                               unsigned int id) {
    unsigned int file1 = 0;
    unsigned int file2 = 0;
    int priority = 0;
    unsigned int volume1 = 0;
    unsigned int volume2 = 0;
    DialogLine* line1 = 0;
    DialogLine* line2 = 0;
    if (m_lookUp->fn_800719BC(event, &file1, &file2, &priority, &volume1, &volume2, &line1, &line2)) {
        m_queue->Add(first, event, file1, priority, 1, volume1, line1, id);
        m_queue->Add(second, event, file2, priority, 2, volume2, line2, id);
        return true;
    }
    return false;
}

// 0x80073904
void driverDialog::vf14(int event) {
    if (m_loaded) {
        m_queue->OnLoaded(this, event);
    }
}

// 0x80073948
void driverDialog::SetCallback(DialogCallback* callback) {
    m_callback = callback;
}

// 0x80073950
void driverDialog::ClearCallback() {
    m_callback = 0;
}

// IDriverDialog-in-driverDialog thunks:
// @rename 0x8007395C @4@Release__12driverDialogFv
// @rename 0x80073964 @4@AddRef__12driverDialogFv
// @rename 0x8007396C @4@GetLookUp__12driverDialogFPP12DialogLookUp
// @rename 0x80073974 @4@OnFileLoaded__12driverDialogFv
// @rename 0x8007397C @4@GetCallback__12driverDialogFPP14DialogCallback
// @rename 0x80073984 @4@GetType__12driverDialogFv
// @rename 0x8007398C @4@GetName__12driverDialogFv
// @rename 0x80073994 @4@ClearCallback__12driverDialogFv
// @rename 0x8007399C @4@SetCallback__12driverDialogFP14DialogCallback
// @rename 0x800739A4 @4@vf18__12driverDialogFv
// @rename 0x800739AC @4@vf14__12driverDialogFi
// @rename 0x800739B4 @4@vf10__12driverDialogFi
