// The AsyncFileLoader TU: .text 0x8011D890-0x8011DD8C, .data 0x8024B4C8-0x8024B680,
// .sdata 0x802A4CF0-0x802A4D18, .rodata 0x80200EC0-0x80200FC0.
// Built optimised for size like the scrooby/ TUs (stmw/lmw for two saved registers).
#pragma optimize_for_size on

#include "scrooby/FeStringBuffer.h"
#include "scrooby/FeString.h"
#include "scrooby/UnicodeChar.h"
#include "scrooby/AsyncFileLoader.h"
#include "scrooby/FeTextStyle.h"
#include "scrooby/XMLTree.h"
#include "scrooby/App.h"

// TODO(header): MSL C
extern "C" unsigned long strlen(const char* s);
extern "C" char* strcpy(char* dst, const char* src);
extern "C" char* strcat(char* dst, const char* src);
extern "C" int strcmp(const char* a, const char* b);
extern "C" void* memset(void* dst, int c, unsigned long n);
extern "C" void* memcpy(void* dst, const void* src, unsigned long n);
extern "C" int sprintf(char* buf, const char* fmt, ...);
extern "C" char* fn_80100A78(const char* s, const char* find);          // strstr
extern "C" char* fn_80100E74(char* dst, const char* src, unsigned long n); // strncpy
extern "C" unsigned char lbl_801FE6F8[256];                             // __upper_map
inline int msl_toupper(int c) {
    return c == -1 ? -1 : lbl_801FE6F8[(unsigned char)c];
}
// end TODO(header)

// TODO(header): FeApp / FeResourceManager (only what the text style needs; FeResourceManager.h
// can't be included next to scrooby/rVector.h, see there)
class FeApp : public Scrooby::App {};
class FeResourceManager {
public:
    int AddFont(const FeStringBuffer& name, int size); // 0x80117FA0
};
extern "C" FeApp* fn_80104A3C();                         // FeApp::GetInstance (creates it)
extern "C" void fn_80104AD8();                           // FeApp::DeleteInstance
extern "C" FeResourceManager* fn_80105090(FeApp* app);   // FeApp::GetResourceManager
// end TODO(header)

#include "radcore/radcementlibrary.h"

// TODO(header): radLoadCementLibrary (0x801DA9AC) is not declared in radcore/radcementlibrary.h yet
extern "C" void fn_801DA9AC(IRadCementLibrary** library, const char* name, int, int, int);
// end TODO(header)

// Scrooby heaps and debug output (defined further down, in their own TUs).
extern "C" int lbl_802A4D48;
extern "C" int lbl_802A4D4C;
extern "C" bool lbl_802A4D18;
extern "C" void fn_8011DD8C(const char* message);
extern "C" void fn_8011DD90(int condition, const char* message);


static bool IsValidFileName(const char* filename);

// 0x8011D890
AsyncFileLoader::AsyncFileLoader()
    : m_refCount(1), m_buffer(0), m_bufferSize(0), m_callback(0), m_busy(false) {}

// 0x8011D8D4
AsyncFileLoader::~AsyncFileLoader() {
    if (m_refCount != 0) {
        m_refCount = 0;
    }
    fn_8011DE4C(m_buffer);
    m_buffer = 0;
}

// NONMATCHING: reloc names only (string literal labels).
// 0x8011D948
void AsyncFileLoader::LoadFile(const char* filename, AsyncFileLoaderCallback* callback, char* buffer,
                               unsigned int bufferSize) {
    if (lbl_802A4D18) {
        fn_8011DD8C("AsyncFileLoader::LoadFile( ");
        fn_8011DD8C(filename);
        fn_8011DD8C(" )\n");
    }
    if (!IsValidFileName(filename)) {
        char message[256] = "";
        sprintf(message, "NON 8.3 file on PS2 \"%s\"\n", filename);
        fn_8011DD90(true, message);
    }
    if (m_busy) {
        fn_8011DD90(false, "AsyncFileLoader::Still busy loading a file. Request was ignored!\n");
        return;
    }
    m_busy = true;
    m_callback = callback;
    m_buffer = buffer;
    m_bufferSize = bufferSize;
    fn_801DA96C(&m_file, filename, 0, 0, 1, 0, lbl_802A4D48, 0);
    m_file->AddCompletionCallback(this, 0);
}

// 0x8011DA78
void AsyncFileLoader::OnFileOperationsComplete(void* userData) {
    if (userData == 0) {
        m_size = m_file->GetSize();
        if (m_buffer != 0 && m_bufferSize < m_size) {
            m_busy = false;
            m_file->Release();
            m_callback->OnLoadComplete(0, 0);
        } else {
            if (m_buffer == 0) {
                m_buffer = (char*)fn_8011DE6C(lbl_802A4D48, m_size + 10);
                memset(m_buffer, 0, m_size + 10);
            }
            m_file->ReadAsync(m_buffer, m_size);
            m_file->AddCompletionCallback(this, (void*)1);
        }
    } else {
        m_file->Release();
        m_busy = false;
        char* buffer = m_buffer;
        m_buffer = 0;
        m_bufferSize = 0;
        m_callback->OnLoadComplete(m_size, buffer);
    }
}

// 0x8011DBC4
void AsyncFileLoader::LoadCementLibrary(const char* filename) {
    IRadCementLibrary* library = 0;
    fn_801DA9AC(&library, filename, 0, 0, 0);
    fn_8011DD90(false, "SCROOBY is not actually registering the cement library asynchronously\n");
    library->WaitForCompletion();
    fn_8011DD90(library->IsLoaded(), "SCROOBY could not find the cement file - proceeding from disk\n");
}

// 0x8011DC44
void AsyncFileLoader::AddRef() {
    m_refCount++;
}

// 0x8011DC54
void AsyncFileLoader::Release() {
    m_refCount--;
    if (m_refCount == 0) {
        delete this;
    }
}

// 0x8011DCA4
static bool IsValidFileName(const char* filename) {
    bool extension = false;
    int length = strlen(filename);
    int count = 0;
    for (int i = 0; i < length; i++) {
        char c = filename[i];
        if (c == '/' || c == '\\') {
            if (count > 11) {
                return false;
            }
            extension = false;
            count = 0;
        } else if (c == '.') {
            extension = true;
            if (count > 8) {
                return false;
            }
            count = 0;
        } else if (c == ' ') {
            return false;
        } else {
            count++;
        }
    }
    if (extension == true) {
        if (count > 3) {
            return false;
        }
    } else if (count > 8) {
        return false;
    }
    return true;
}
