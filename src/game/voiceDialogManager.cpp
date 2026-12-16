// UNIT-NOTE: the voiceDialogManager TU is .text 0x80070364-0x80071214, .data 0x8020F420-0x8020F5E8,
// .sbss lbl_802A9070.
#include "game/voiceDialogManager.h"
#include "game/soundInfo.h" // ISoundInfo
#include "game/passengerDialog.h" // driverDialog, passengerDialog
#include "game/pedestrianDialog.h"

extern "C" char* strcpy(char* dst, const char* src);
extern "C" unsigned long strlen(const char* s);
extern "C" int strcmp(const char* a, const char* b);
extern "C" int sprintf(char* dst, const char* format, ...);

// TODO(header): radcore memory / file helpers
extern "C" void* fn_801D15B8(radMemoryAllocator allocator, unsigned int size, unsigned int align);
extern "C" void fn_801D1654(radMemoryAllocator allocator, void* p);
extern "C" void fn_801DA96C(IRadFile** file, const char* name, int, int, int, int, int, int); // radFileOpen
// end TODO(header)


static const char* s_typeNames[] = {"Driver", "Passenge", "Pedestri"};

voiceDialogManager* voiceDialogManager::s_instance;

// @rename 0x800711F4 @4@Release__18voiceDialogManagerFv
// @rename 0x800711FC @4@AddRef__18voiceDialogManagerFv
// @rename 0x80071204 @4@OnFileOperationsComplete__18voiceDialogManagerFPv
// @rename 0x8007120C @8@fn_slot0__18voiceDialogManagerFv

// 0x80070364
voiceDialogManager::voiceDialogManager(radMemoryAllocator allocator)
    : m_allocator(allocator),
      m_globalSoundReady(false),
      m_library(0),
      m_globalSound(0),
      m_refCount(1),
      m_serial(1),
      m_useLibrary(true) {
    GlobalSound::GetInstance(&m_globalSound, this, m_allocator);
    if (m_globalSoundReady) {
        LoadLibrary();
    }
    for (unsigned int i = 0; i < sizeof(m_dialogs) / sizeof(m_dialogs[0]); i++) {
        m_dialogs[i] = 0;
    }
    DialogQueue::GetInstance(&m_queue, m_allocator);
}

// 0x800704F0
voiceDialogManager::~voiceDialogManager() {
    if (m_useLibrary) {
        m_library->Release();
        m_library = 0;
    }
    m_queue->Release();
    m_queue = 0;
    m_globalSound->Release();
    m_globalSound = 0;
    s_instance = 0;
}

// 0x800705C0
void voiceDialogManager::AddRef() {
    m_refCount++;
}

// 0x800705D0
void voiceDialogManager::Release() {
    m_refCount--;
    if (m_refCount == 0) {
        delete this;
    }
}

// 0x80070620
void voiceDialogManager::StopDialog(IVoiceDialog* owner, int id) {
    m_queue->Stop(owner, id);
}

// 0x80070644
void voiceDialogManager::ClearDialog() {
    m_queue->Clear();
}

// 0x80070668
void voiceDialogManager::GetDriverDialog(const char* name, IVoiceDialog** out, DialogCallback* callback) {
    GetDialog(name, out, callback, 1);
}

// 0x8007068C
void voiceDialogManager::GetPassengerDialog(const char* name, IVoiceDialog** out, DialogCallback* callback) {
    GetDialog(name, out, callback, 2);
}

// 0x800706B0
void voiceDialogManager::GetPedestrianDialog(const char* name, IVoiceDialog** out, DialogCallback* callback) {
    GetDialog(name, out, callback, 3);
}

// 0x800706D4
unsigned int voiceDialogManager::NextSerial() {
    m_serial++;
    return m_serial;
}

// 0x800706E8
void voiceDialogManager::GetDialog(const char* name, IVoiceDialog** out, DialogCallback* callback, int type) {
    IVoiceDialog* dialog = Find(name, type);
    if (dialog == 0) {
        unsigned int i = 0;
        while (i < 40 && m_dialogs[i] != 0) {
            i++;
        }
        switch (type) {
        case 1:
            dialog = new driverDialog(name, callback, &m_dialogs[i], m_allocator);
            break;
        case 2:
            dialog = new passengerDialog(name, callback, &m_dialogs[i], m_allocator);
            break;
        case 3:
            dialog = new pedestrianDialog(name, callback, &m_dialogs[i], m_allocator);
            break;
        }
        m_dialogs[i] = dialog;
    } else {
        dialog->AddRef();
    }
    *out = dialog;
}

#pragma dont_inline on
// 0x80070878
IVoiceDialog* voiceDialogManager::Find(const char* name, int type) {
    for (unsigned int i = 0; i < 40; i++) {
        IVoiceDialog* dialog = m_dialogs[i];
        if (dialog != 0 && strcmp(dialog->GetName(), name) == 0) {
            int t = dialog->GetType();
            if (t == type) {
                return dialog;
            }
        }
    }
    return 0;
}

#pragma dont_inline reset

// 0x80070918
void voiceDialogManager::ReleaseDialog(void** buffer, IRefCount** a, IRefCount** b, IRefCount** c,
                                       IVoiceDialog** slot) {
    IRefCount* p = *a;
    if (p != 0) {
        p->Release();
        *a = 0;
    }
    IRefCount* q = *b;
    if (q != 0) {
        q->Release();
        *b = 0;
    }
    fn_801D1654(0, *buffer);
    *buffer = 0;
    (*c)->Release();
    *c = 0;
    *slot = 0;
    Release();
}

// 0x800709E8
void voiceDialogManager::LoadDialogFile(int* state, unsigned int* size, IRadFile** file, void* userData,
                                        int type, const char* name) {
    char shortName[20];
    ISoundInfo* info;
    char path[256];
    *state = 0;
    *size = 0;
    const char* typeName = s_typeNames[(unsigned int)(type - 1)];
    strcpy(shortName, name);
    if (strlen(shortName) > 8) {
        shortName[8] = 0;
    }
    info = 0;
    m_globalSound->FindObject((IRefCount**)&info, "SoundInfo");
    const char* dir = info->GetDirectory();
    info->Release();
    sprintf(path, "%s\\%s\\%s\\%s.dlg", dir, shortName, typeName, shortName);
    fn_801DA96C(file, path, 0, 0, 1, 0, 1, 0);
    (*file)->AddCompletionCallback(this, userData);
}

// 0x80070B10
void voiceDialogManager::OnFileOperationsComplete(void* userData) {
    ((IVoiceDialog*)userData)->OnFileLoaded();
}

// 0x80070B40
void voiceDialogManager::fn_slot0() {
    m_globalSoundReady = true;
    if (m_globalSound != 0) {
        LoadLibrary();
    }
}

// 0x80070B74
void voiceDialogManager::LoadLibrary() {
    m_globalSound->fn_80063C0C("VoiceDialogManager", (IVoiceDialogManager*)this);
    ISoundInfo* info = 0;
    m_globalSound->FindObject((IRefCount**)&info, "SoundInfo");
    const char* dir = info->GetDirectory();
    m_useLibrary = info->fn_8006C750();
    info->Release();
    if (m_useLibrary) {
        char path[64];
        sprintf(path, "%s\\dialog.rcf", dir);
        fn_801DA9AC(&m_library, path, 0, 0, 0);
        m_library->WaitForCompletion();
    }
}

// 0x80070C70
void voiceDialogManager::OnFileStep(int* state, unsigned int* size, IRadFile** file, void* userData, void** buffer,
                                    bool* loaded, DialogLookUp** lookUp, int type, DialogQueue** queue,
                                    IRefCount* owner) {
    IRadFile* f = *file;
    switch (*state) {
    case 0:
        (*state)++;
        f->GetSizeAsync(size);
        f->AddCompletionCallback(this, userData);
        break;
    case 1:
        (*state)++;
        *buffer = fn_801D15B8(0, *size, 0x80);
        f->ReadAsync(*buffer, *size);
        f->AddCompletionCallback(this, userData);
        break;
    default:
        f->Release();
        *file = 0;
        DialogFile* data = (DialogFile*)*buffer;
        *loaded = true;
        *lookUp = new DialogLookUp(data, type);
        DialogQueue::GetInstance(queue, m_allocator);
        if (owner != 0) {
            owner->AddRef();
        }
        break;
    }
}

// 0x80070E00
bool voiceDialogManager::QueueLine(IVoiceDialog* owner, int id, bool loaded, DialogLookUp* lookUp,
                                   DialogQueue* queue, unsigned int unk, unsigned int serial) {
    if (loaded) {
        loaded = true;
    }
    if (loaded) {
        unsigned int file = 0;
        int priority = 0;
        unsigned int volume = 0;
        DialogLine* line = 0;
        unsigned int unused; // a stack slot the original reserves (likely an optimised-away local)
        if (lookUp->fn_800718D0(id, &file, &priority, &volume, &line)) {
            queue->Add(owner, id, file, priority, unk, volume, line, serial);
            return true;
        }
    }
    return false;
}

static inline bool QueueIndexedLine(IVoiceDialog* owner, int id, DialogLookUp* lookUp, DialogQueue* queue,
                                    unsigned int index, unsigned int serial) {
    unsigned int file = 0;
    int priority = 0;
    unsigned int volume = 0;
    DialogLine* line = 0;
    bool ok = lookUp->fn_80071944(id, &file, &priority, &volume, index, &line);
    if (ok) {
        queue->Add(owner, id, file, priority, 0, volume, line, serial);
    }
    return ok;
}

// 0x80070EB8
void voiceDialogManager::PlayLine(int type, const char* name, int id, unsigned int index) {
    if (type != 0) {
        IVoiceDialog* found;
        IVoiceDialog* dialog = 0;
        found = Find(name, type);
        if (found != 0) {
            found->AddRef();
            dialog = found;
        }
        if (dialog != 0) {
            DialogLookUp* lookUp = 0;
            dialog->GetLookUp(&lookUp);
            if (lookUp != 0) {
                DialogQueue* queue = 0;
                DialogQueue::GetInstance(&queue, m_allocator);
                DialogQueue* q;
                unsigned int serial;
                serial = NextSerial();
                q = queue;
                bool ok = QueueIndexedLine(dialog, id, lookUp, q, index, serial);
                if (ok) {
                    dialog->vf14(id);
                }
                queue->Release();
                lookUp->Release();
            }
            dialog->Release();
        }
    }
}

// 0x8007103C
void voiceDialogManager::ResumeDialog() {
    m_queue->ResumeActive();
}

// 0x80071060
void voiceDialogManager::SetVolume(unsigned int volume) {
    m_globalSound->fn_80064D84(volume);
}

// 0x80071084
void voiceDialogManager::PauseDialog() {
    m_queue->PauseActive();
}

// 0x800710A8
void voiceDialogManager::SetLineVolume(int type, const char* name, int id, unsigned int index,
                                       unsigned int volume) {
    if (type != 0) {
        IVoiceDialog* found;
        IVoiceDialog* dialog = 0;
        found = Find(name, type);
        if (found != 0) {
            found->AddRef();
            dialog = found;
        }
        if (dialog != 0) {
            DialogLookUp* lookUp = 0;
            dialog->GetLookUp(&lookUp);
            if (lookUp != 0) {
                lookUp->SetVolume(id, index, volume);
                lookUp->Release();
            }
            dialog->Release();
        }
    }
}

// 0x8007117C
voiceDialogManager* voiceDialogManager::GetInstance(radMemoryAllocator allocator) {
    if (s_instance == 0) {
        s_instance = new voiceDialogManager(allocator);
    } else {
        s_instance->AddRef();
    }
    return s_instance;
}
