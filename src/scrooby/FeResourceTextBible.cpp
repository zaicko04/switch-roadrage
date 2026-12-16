// The FeResourceTextBible TU (FeResourceTextBible + lPath): .text 0x801142A0-0x8011492C,
// .data 0x8024A258-0x8024A2C8, .sdata 0x802A49B8-0x802A49E8.

#include "scrooby/FeResourceTextBible.h"

extern "C" {
char* strcpy(char* dst, const char* src);
unsigned long strlen(const char* s);
int sprintf(char* buf, const char* format, ...);
}

// TODO(header): the Scrooby string with a grow size (0x8011C720..; called FeString in
// scrooby/FeResourceManager.h, which clashes with scrooby/FeString.h)
class FeNameString {
public:
    FeNameString(const char* str); // 0x8011C7CC
    ~FeNameString();               // 0x8011C780
    char* m_buffer;
    int m_length;
    int m_capacity;
    int m_grow;
};
// end TODO(header)

// TODO(header): Scrooby app / resource manager (scrooby/FeResourceManager.h not included, see above)
extern "C" void* fn_80104A3C();                                    // the Scrooby app
extern "C" void* fn_80105090(void* app);                           // app -> resource manager
extern "C" int fn_80118408(void* manager, const FeNameString& name); // AddMemoryBuffer
extern "C" void* fn_8011A1A0(void* manager, int handle);           // memory buffer data
extern "C" int fn_80119E5C(void* manager);
extern "C" void fn_8011ADC4(void* manager, int handle, int unk);   // (re)load the buffer
// end TODO(header)

// 0x801142A0
FeResourceTextBible::FeResourceTextBible(const char* unused, const char* name) {
    m_language = 0;
    strcpy(m_name, "");
    m_unk220 = 0;
    SetName(name);
    for (int i = 0; i < 10; i++) {
        m_handles[i] = -1;
        m_tables[i].SetLanguage(i);
        char fileName[0x100];
        const char* separator = "";
        sprintf(fileName, "%s%s%s", m_name, separator, m_tables[i].GetSuffix());
        AddBuffer(fileName, i);
    }
}

// 0x801143A0
FeResourceTextBible::~FeResourceTextBible() {
    FeTextBibleTable::fn_8011513C();
}

// 0x8011440C
void FeResourceTextBible::AddBuffer(const char* fileName, int language) {
    int handle;
    {
        FeNameString name(fileName);
        handle = fn_80118408(fn_80105090(fn_80104A3C()), name);
    }
    m_handles[language] = handle;
}

// 0x8011446C
bool FeResourceTextBible::Load() {
    int handle = m_handles[m_language];
    void* buffer = fn_8011A1A0(fn_80105090(fn_80104A3C()), handle);
    if (buffer == 0) {
        fn_8011ADC4(fn_80105090(fn_80104A3C()), handle, fn_80119E5C(fn_80105090(fn_80104A3C())));
        return false;
    }
    m_tables[m_language].SetBuffer(buffer);
    return true;
}

// 0x80114504
FeString FeResourceTextBible::GetString(const char* key) {
    unsigned int hash;
    if (m_tables[m_language].IsLoaded()) {
        hash = m_tables[m_language].Find(key);
    } else {
        hash = 0;
    }
    return GetString(hash);
}

// 0x80114580
FeString FeResourceTextBible::GetString(unsigned int hash) {
    if (m_tables[m_language].IsLoaded()) {
        if (hash == 0) {
            FeString s;
            s = "HASH == 0";
            return s;
        }
        FeString s = m_tables[m_language].GetString(hash);
        return s;
    }
    Load();
    FeString s;
    s = "BIBLE NOT LOADED";
    return s;
}

// 0x801146F8
void FeResourceTextBible::SetName(const char* name) {
    strcpy(m_name, name);
}

// 0x8011471C
void FeResourceTextBible::SetLanguage(int language) {
    m_language = language;
    m_tables->SetLanguage(language);
    char fileName[0x100];
    const char* separator = "";
    sprintf(fileName, "%s%s%s", m_name, separator, m_tables->GetSuffix());
    AddBuffer(fileName, language);
}

// 0x801147B4
// NONMATCHING: target loads k = 0 into r28 and stores it to m_name[j], and computes (i + 1) before adding j;
// ours stores a constant 0 and reassociates to (i + j) + 1 (tried i++ / start locals / start += j). Frame matches with `start`.
lPath::lPath(const char* path) {
    strcpy(m_path, path);
    strcpy(m_dir, path);
    int i;
    for (i = strlen(m_dir) - 1; i >= 0; i--) {
        char c = m_dir[i];
        if (c == '/' || c == '\\') {
            break;
        }
        m_dir[i] = 0;
    }
    int j;
    int count = strlen(path) - i - 1;
    for (j = 0; j < count; j++) {
        char c = path[i + j + 1];
        if (c == '.') {
            break;
        }
        m_name[j] = c;
    }
    int k = 0;
    m_name[j] = k;
    int start = i + 1;
    i = j + start;
    count = strlen(path) - i - 1;
    for (; k < count; k++) {
        m_ext[k] = path[i + k + 1];
    }
    m_ext[k] = 0;
}

// 0x801148E0
lPath::~lPath() {}
