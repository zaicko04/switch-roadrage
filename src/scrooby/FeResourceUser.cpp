// FeResourceUser TU: .text 0x801112DC-0x80111A38, .data 0x802492D0-0x80249358,
// .sdata 0x802A4840-0x802A4868.

// @rename 0x8011DEE0 __nw__17FeAllocatesMemoryFUli

#include "scrooby/FeResourceUser.h"
#include "scrooby/FeResourceEntry.h"
#include "scrooby/FeStringBuffer.h"

// TODO(header): FeApp / FeResourceManager (FeApp::GetInstance 0x80104A3C, GetResourceManager
// 0x80105090; FeResourceManager unit scrooby/FeResourceManager.cpp)
#ifndef TODO_HEADER_FEAPP
#define TODO_HEADER_FEAPP
class FeApp;
class FeResourceManager;
extern "C" FeApp* fn_80104A3C();                                // FeApp::GetInstance
extern "C" FeResourceManager* fn_80105090(FeApp* app);          // FeApp::GetResourceManager
extern "C" void fn_801051F4(FeApp* app, void* project);         // FeApp: project loaded
extern "C" int fn_80118708(FeResourceManager* rm, const FeStringBuffer& file); // load image
extern "C" int fn_801189E8(FeResourceManager* rm, const FeStringBuffer& file); // load text bible
extern "C" int fn_80118D6C(FeResourceManager* rm, const FeStringBuffer& file); // load text style
extern "C" int fn_80119054(FeResourceManager* rm, const FeStringBuffer& file); // load movie clip
extern "C" int fn_80119334(FeResourceManager* rm, const FeStringBuffer& file, const FeStringBuffer& name,
                           const FeStringBuffer& inventory, const FeStringBuffer& animation,
                           const FeStringBuffer& camera); // load Pure3D file
#endif
// end TODO(header)

// 0x801112DC
FeResourceUser::FeResourceUser()
    : m_images(0), m_textStyles(0), m_textBibles(0), m_movieClips(0), m_pure3dFiles(0) {}

// 0x80111304
FeResourceUser::~FeResourceUser() {
    if (m_images) {
        fn_8015A4C0(m_images);
    }
    if (m_textBibles) {
        fn_8015A4C0(m_textBibles);
    }
    if (m_textStyles) {
        fn_8015A4C0(m_textStyles);
    }
    if (m_movieClips) {
        fn_8015A4C0(m_movieClips);
    }
    if (m_pure3dFiles) {
        fn_8015A4C0(m_pure3dFiles);
    }
}

// 0x801113A4
void FeResourceUser::AddImage(const char* name, const char* filename) {
    if (m_images == 0) {
        m_images = new (lbl_802A4D4C) tLinearTable();
        m_images->AddRef();
    }
    int resource = fn_80118708(fn_80105090(fn_80104A3C()), filename);
    FeResourceEntry* entry = new (lbl_802A4D4C) FeResourceEntry(name, resource);
    m_images->Add(entry);
}

// 0x80111468
void FeResourceUser::AddTextBible(const char* name, const char* filename) {
    if (m_textBibles == 0) {
        m_textBibles = new (lbl_802A4D4C) tLinearTable();
        m_textBibles->AddRef();
    }
    int resource = fn_801189E8(fn_80105090(fn_80104A3C()), filename);
    FeResourceEntry* entry = new (lbl_802A4D4C) FeResourceEntry(name, resource);
    m_textBibles->Add(entry);
}

// 0x8011152C
void FeResourceUser::AddTextStyle(const char* name, const char* filename) {
    if (m_textStyles == 0) {
        m_textStyles = new (lbl_802A4D4C) tLinearTable();
        m_textStyles->AddRef();
    }
    int resource = fn_80118D6C(fn_80105090(fn_80104A3C()), filename);
    FeResourceEntry* entry = new (lbl_802A4D4C) FeResourceEntry(name, resource);
    m_textStyles->Add(entry);
}

// 0x801115F0
void FeResourceUser::AddMovieClip(const char* name, const char* filename) {
    if (m_movieClips == 0) {
        m_movieClips = new (lbl_802A4D4C) tLinearTable();
        m_movieClips->AddRef();
    }
    int resource = fn_80119054(fn_80105090(fn_80104A3C()), filename);
    FeResourceEntry* entry = new (lbl_802A4D4C) FeResourceEntry(name, resource);
    m_movieClips->Add(entry);
}

// 0x801116B4
void FeResourceUser::AddPure3dFile(const char* name, const char* filename, const char* inventory,
                                   const char* animation, const char* camera) {
    if (m_pure3dFiles == 0) {
        m_pure3dFiles = new (lbl_802A4D4C) tLinearTable();
        m_pure3dFiles->AddRef();
    }
    int resource = fn_80119334(fn_80105090(fn_80104A3C()), filename, name, inventory, animation,
                               camera);
    FeResourceEntry* entry = new (lbl_802A4D4C) FeResourceEntry(name, resource);
    m_pure3dFiles->Add(entry);
}

// 0x801117F4
int FeResourceUser::GetImage(const char* name) {
    tLinearTableIterator it(m_images);
    FeResourceEntry* entry = dynamic_cast<FeResourceEntry*>(it.First(FeEntity::MakeUID(name)));
    int resource = entry->GetResource();
    return resource;
}

// 0x80111868
int FeResourceUser::GetTextStyle(const char* name) {
    tLinearTableIterator it(m_textStyles);
    FeResourceEntry* entry = dynamic_cast<FeResourceEntry*>(it.First(FeEntity::MakeUID(name)));
    int resource = entry->GetResource();
    return resource;
}

// 0x801118DC
int FeResourceUser::GetTextBible(const char* name) {
    tLinearTableIterator it(m_textBibles);
    FeResourceEntry* entry = dynamic_cast<FeResourceEntry*>(it.First(FeEntity::MakeUID(name)));
    int resource = entry->GetResource();
    return resource;
}

// 0x80111950
int FeResourceUser::GetMovieClip(const char* name) {
    tLinearTableIterator it(m_movieClips);
    FeResourceEntry* entry = dynamic_cast<FeResourceEntry*>(it.First(FeEntity::MakeUID(name)));
    int resource = entry->GetResource();
    return resource;
}

// 0x801119C4
int FeResourceUser::GetPure3dFile(const char* name) {
    tLinearTableIterator it(m_pure3dFiles);
    FeResourceEntry* entry = dynamic_cast<FeResourceEntry*>(it.First(FeEntity::MakeUID(name)));
    int resource = entry->GetResource();
    return resource;
}
