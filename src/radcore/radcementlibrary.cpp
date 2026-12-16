// UNIT-NOTE: radcore cement library TU (cementlibrary.cpp): .text 0x801D9260-0x801DA12C (MI thunks
// 0x801DA10C-0x801DA12C). .data 0x80264340-0x80264640 (strings, type_info lists, vtables).
// No .sdata / .bss / .ctors.
#include "radcore/radcementlibrary.h"

extern "C" int strcmp(const char* a, const char* b);

// 0x801D9260
void radCementLibraryCreate(IRadCementLibrary** library, radDrive* drive, const char* fileName,
                            int priority, radMemoryAllocator allocator, int cacheSpace) {
    IRadFile* file =
        (IRadFile*)new (allocator) radFile(drive, fileName, false, 0, 0, priority, allocator, cacheSpace);
    radCementLibrary* cementLibrary = new (allocator) radCementLibrary(drive, file);
    file->Release();
    *library = cementLibrary;
}

// 0x801D9324
radCementLibrary::radCementLibrary(radDrive* drive, IRadFile* file)
    : m_refCount(1), m_state(0), m_lastError(0), m_header(0), m_priority(3), m_callback(0),
      m_userData(0) {
    m_drive = drive;
    m_drive->AddRef();
    m_file = file;
    m_file->AddRef();
    m_entries = 0;
    m_header = (radCementLibraryHeader*)fn_801D15B8(m_thisAllocator, sizeof(radCementLibraryHeader), 0x80);
    m_file->AddCompletionCallback(this, (void*)0);
}

// 0x801D9448
radCementLibrary::~radCementLibrary() {
    m_file->Release();
    m_file = 0;
    if (m_state != 1) {
        Cancel();
    } else {
        m_drive->UnregisterCementLibrary(this);
    }
    m_drive->Release();
    m_drive = 0;
    if (m_header != 0) {
        fn_801D1654(m_thisAllocator, m_header);
    }
    if (m_entries != 0) {
        fn_801D1654(m_thisAllocator, m_entries);
    }
}

// 0x801D9564
void radCementLibrary::AddRef() {
    m_refCount++;
}

// 0x801D9574
void radCementLibrary::Release() {
    m_refCount--;
    if (m_refCount == 0) {
        delete this;
    }
}

// 0x801D95C4
int radCementLibrary::GetSearchPriority() {
    return m_priority;
}

// 0x801D95CC
void radCementLibrary::SetSearchPriority(int priority) {
    if (m_priority != priority) {
        m_priority = priority;
        if (m_state == 1) {
            m_drive->OnCementLibraryPriorityChanged(this);
        }
    }
}

// 0x801D9620
void radCementLibrary::Cancel() {
    if (!CheckForCompletion()) {
        m_state = 2;
        m_lastError = 7;
        m_file->CancelAsync();
        CallCompletionCallback();
    }
}

// 0x801D968C
void radCementLibrary::SetCompletionCallback(IRadCementLibraryCompletionCallback* callback, void* userData) {
    if (m_callback == 0) {
        m_callback = callback;
        m_userData = userData;
    }
    if (CheckForCompletion()) {
        CallCompletionCallback();
    }
}

// 0x801D96EC
bool radCementLibrary::CheckForCompletion() {
    return m_state != 0;
}

// 0x801D9700
void radCementLibrary::WaitForCompletion() {
    while (!CheckForCompletion()) {
        fn_801DA94C();
    }
}

// 0x801D974C
int radCementLibrary::GetLastError() {
    return m_lastError;
}

// 0x801D9754
bool radCementLibrary::IsLoaded() {
    return m_state == 1;
}

// 0x801D9768
void radCementLibrary::OnFileOperationsComplete(void* userData) {
    unsigned int stage = (unsigned int)userData;
    if (CheckForCompletion()) {
        return;
    }
    if (stage == 0) {
        if (!m_file->IsOpen()) {
            m_state = 2;
            m_lastError = m_file->GetLastError();
            CallCompletionCallback();
        } else {
            m_file->SetPositionAsync(0);
            m_file->ReadAsync(m_header, sizeof(radCementLibraryHeader));
            m_file->AddCompletionCallback(this, (void*)1);
        }
    } else if (stage == 1) {
#ifdef PORT
        port_swap32_array(&m_header->m_unk24, 3); // the disc's RCF is big-endian
#endif
        bool valid = true;
        if (strcmp(m_header->m_tag, "RADCORE CEMENT LIBRARY") != 0) {
            valid = false;
        }
        if (m_header->m_versionMajor != 1 || m_header->m_versionMinor != 2 || m_header->m_unk23 == 0) {
            fn_801D038C("Unsupported library version\n");
            valid = false;
        }
        if (valid) {
            m_file->SetPositionAsync(m_header->m_tableOffset);
            m_file->ReadAsync(&m_numEntries, 0x10);
            m_file->AddCompletionCallback(this, (void*)2);
        } else {
            m_state = 2;
            m_lastError = 1;
            CallCompletionCallback();
        }
        fn_801D1654(m_thisAllocator, m_header);
        m_header = 0;
    } else if (stage == 2) {
#ifdef PORT
        port_swap32_array(&m_numEntries, 3);
#endif
        m_entries = 0;
        if (m_numEntries != 0) {
            m_entries = (radCementLibraryEntry*)fn_801D15B8(
                m_thisAllocator, m_numEntries * sizeof(radCementLibraryEntry), 0x80);
            m_file->ReadAsync(m_entries, m_numEntries * sizeof(radCementLibraryEntry));
        }
        m_file->AddCompletionCallback(this, (void*)3);
    } else if (stage == 3) {
#ifdef PORT
        port_swap32_array(m_entries, m_numEntries * 3);
#endif
        m_state = 1;
        m_lastError = 0;
        Register();
        CallCompletionCallback();
    }
}

// Case-folded name hash of the entry table.
static inline unsigned int HashFileName(const char* fileName) {
    unsigned int hash = 0;
    while (*fileName != 0) {
        int c = *fileName;
        if (c < 'a') {
            c += 'a' - 'A';
        }
        hash = c + ((hash << 5) - hash);
        fileName++;
    }
    return hash;
}

// Binary search of the entry table (sorted by hash).
inline radCementLibraryEntry* radCementLibrary::FindEntry(unsigned int hash) {
    unsigned int high = m_numEntries;
    unsigned int low = 0;
    while (low <= high) {
        unsigned int middle = (low >> 1) + (high >> 1);
        if ((low & 1) && (high & 1)) {
            middle++;
        }
        radCementLibraryEntry* entry = &m_entries[middle];
        if (hash == entry->m_hash) {
            radCementLibraryEntry* found = entry;
            return found;
        }
        if (entry->m_hash < hash) {
            low = middle + 1;
        } else {
            if (middle == 0) {
                break;
            }
            high = middle - 1;
        }
    }
    return 0;
}

// 0x801D99FC
// NONMATCHING: regalloc only: hash / high / middle get r6/r8/r4 instead of r8/r4/r6
int radCementLibrary::FindFile(const char* fileName, void* arg, IRadFile** file, unsigned int* offset,
                               unsigned int* size) {
    int result = 3;
    if (m_state == 1) {
        radCementLibraryEntry* entry = FindEntry(HashFileName(fileName));
        if (entry != 0) {
            result = 1;
            m_file->vf44(arg);
            *file = m_file;
            (*file)->AddRef();
            *offset = entry->m_offset;
            *size = entry->m_size;
        } else {
            result = 3;
        }
    }
    return result;
}

// 0x801D9B40
IRadFile* radCementLibrary::GetFile() {
    return m_file;
}

// 0x801D9B48
void radCementLibrary::Register() {
    m_drive->RegisterCementLibrary(this);
}

// 0x801D9B7C
void radCementLibrary::CallCompletionCallback() {
    if (m_callback != 0) {
        m_callback->OnCementLibraryLoaded(m_userData);
        m_callback = 0;
        m_userData = 0;
    }
}

// 0x801D9BD0
radCementLibraryList::radCementLibraryList() : radRefCount(1) {
    m_library = 0;
    m_prev = 0;
    m_next = 0;
}

// 0x801D9C18
radCementLibraryList::~radCementLibraryList() {
}

// 0x801D9C90
void radCementLibraryList::Add(radCementLibraryList** head, IRadCementLibrary* library,
                               radMemoryAllocator allocator) {
    radCementLibraryList* node = new (allocator) radCementLibraryList();
    node->m_library = library;
    node->m_prev = 0;
    node->m_next = 0;
    Insert(head, node);
}

// 0x801D9D00
void radCementLibraryList::Remove(radCementLibraryList** head, IRadCementLibrary* library) {
    radCementLibraryList* node = *head;
    while (node != 0) {
        if (node->GetLibrary() == library) {
            if (node->m_next != 0) {
                node->m_next->m_prev = node->m_prev;
            }
            if (node->m_prev == 0) {
                *head = node->m_next;
            } else {
                node->m_prev->m_next = node->m_next;
            }
            node->m_prev = 0;
            node->m_next = 0;
            node->Release();
            return;
        }
        node = node->GetNext();
    }
}

// 0x801D9E20
void radCementLibraryList::Resort(radCementLibraryList** head, IRadCementLibrary* library) {
    radCementLibraryList* node;
    radCementLibraryList* found = 0;
    node = *head;
    while (node != 0) {
        if (node->IsLibrary() && node->GetLibrary() == library) {
            found = node;
            if (node->m_prev == 0) {
                *head = node->m_next;
            } else {
                node->m_prev->m_next = node->m_next;
            }
            if (node->m_next != 0) {
                node->m_next->m_prev = node->m_prev;
            }
            node->m_prev = 0;
            node->m_next = 0;
            break;
        }
        node = node->GetNext();
    }
    if (found != 0) {
        Insert(head, found);
    }
}

// 0x801D9F0C
void radCementLibraryList::RemoveAll(radCementLibraryList** head) {
    while (*head != 0) {
        radCementLibraryList* node = *head;
        *head = node->m_next;
        node->m_prev = 0;
        node->m_next = 0;
        node->Release();
    }
}

// 0x801D9F6C
bool radCementLibraryList::IsLibrary() {
    return m_library != 0;
}

// 0x801D9F80
IRadCementLibrary* radCementLibraryList::GetLibrary() {
    return m_library;
}

// 0x801D9F88
int radCementLibraryList::GetSearchPriority() {
    int priority = 1;
    if (IsLibrary()) {
        priority = GetLibrary()->GetSearchPriority();
    }
    return priority;
}

// 0x801D9FF8
radCementLibraryList* radCementLibraryList::GetNext() {
    return m_next;
}

// 0x801DA000
void radCementLibraryList::Insert(radCementLibraryList** head, radCementLibraryList* node) {
    if (*head == 0) {
        *head = node;
        return;
    }
    radCementLibraryList* current = *head;
    do {
        if (node->GetSearchPriority() > current->GetSearchPriority()) {
            node->m_prev = current->m_prev;
            node->m_next = current;
            if (current->m_prev != 0) {
                current->m_prev->m_next = node;
                node->m_prev = current->m_prev;
                node->m_next = current;
                current->m_prev = node;
            } else {
                *head = node;
                node->m_next = current;
                current->m_prev = node;
            }
            return;
        }
        if (current->GetNext() == 0) {
            current->m_next = node;
            node->m_prev = current;
            return;
        }
        current = current->GetNext();
    } while (current != 0);
}

// @rename 0x801D9DC8 Release__20radCementLibraryListFv
// @rename 0x801DA0FC AddRef__20radCementLibraryListFv
// @rename 0x801DA10C @4@Release__16radCementLibraryFv
// @rename 0x801DA114 @4@AddRef__16radCementLibraryFv
// @rename 0x801DA11C @4@OnFileOperationsComplete__16radCementLibraryFPv
// @rename 0x801DA124 @8@__dt__16radCementLibraryFv
