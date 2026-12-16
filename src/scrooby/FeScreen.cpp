// UNIT-NOTE: this provisional unit (0x801112DC-0x80111ECC) is two real TUs:
//   FeResourceUser: .text 0x801112DC-0x80111A38, .data 0x802492D0-0x80249358 (source in
//     src/scrooby/FeResourceUser.cpp, included below);
//   FeScreen: .text 0x80111A38-0x801121DC (continues through scrooby/FeScreenResolution.cpp,
//     game/Singleton_FeScreenResolution_.cpp and scrooby/FeScreen_2.cpp), .data from 0x80249378.

// ---- FeScreen TU (0x80111A38-0x801121DC) ----
// (In the real build this is a separate TU; it has its own includes so it can be split out.)

#include "scrooby/FeScreen.h"
#include "scrooby/FeScreenResolution.h"

#include "scrooby/FePage.h"
#include "scrooby/FeProject.h"

// TODO(header): Fe2DCore (singleton 0x80104900; screen size)
#ifndef TODO_HEADER_FE2DCORE
#define TODO_HEADER_FE2DCORE
class Fe2DCore;
extern "C" Fe2DCore* fn_80104900();             // Fe2DCore::GetInstance
extern "C" int fn_80116420(Fe2DCore* core);     // screen width
extern "C" int fn_80116458(Fe2DCore* core);     // screen height
#endif
// end TODO(header)

// TODO(header): lPath (path splitter, 0x708 bytes; ctor 0x801147B4, dtor 0x801148E0)
#ifndef TODO_HEADER_LPATH
#define TODO_HEADER_LPATH
class lPath;
extern "C" void fn_801147B4(lPath* path, const char* name);
extern "C" void fn_801148E0(lPath* path, int flags);
class lPath {
public:
#ifdef PORT
    lPath(const char* name); // scrooby/FeResourceTextBible.cpp
    // Virtual, as in the real class: GCC puts its vptr first (CodeWarrior put it at 0x704), so
    // the members below sit 4 bytes further on.
    virtual ~lPath();
#else
    lPath(const char* name) { fn_801147B4(this, name); }
    ~lPath() { fn_801148E0(this, -1); }
#endif
    const char* GetBaseName() const { return m_baseName; }

    char m_unk0[0x103];
    char m_baseName[0x605]; // 0x103
};
#endif
// end TODO(header)

// 0x80111A38
FeScreen::FeScreen(const char* name, FeProject* project) : FeOwner(name), m_project(project) {
    m_fileName = name;
    lPath path(name);
    SetName(path.GetBaseName());
}

// 0x80111B80
FeScreen::~FeScreen() {}

// 0x80111C54
void FeScreen::GetBoundingBox(int& x1, int& y1, int& x2, int& y2) {
    x1 = 0;
    y1 = 0;
    x2 = fn_80116420(fn_80104900()) - 1;
    y2 = fn_80116458(fn_80104900()) - 1;
}

// 0x80111CAC
void FeScreen::GetBoundingBoxSize(int& width, int& height) {
    width = fn_80116420(fn_80104900());
    height = fn_80116458(fn_80104900());
}

// 0x80111CF0
const char* FeScreen::GetFileName() {
    return m_fileName.c_str();
}

// 0x80111D14
FePage* FeScreen::AddPage(const char* name) {
    FePage* page = m_project->GetPage(name);
    page->fn_80108280(this);
    FeParent::AddChild(page);
    return page;
}

// 0x80111D60
void FeScreen::Refresh() {}

// 0x80111D64
void FeScreen::fn_8010842C() {
    tLinearTableIterator it(m_children);
    for (FePage* page = dynamic_cast<FePage*>(it.First()); page;
         page = dynamic_cast<FePage*>(it.Next())) {
        page->fn_80108280(this);
    }
    FeOwner::fn_8010842C();
}

// 0x80111DFC
Scrooby::Page* FeScreen::GetPage(const char* name) {
    return dynamic_cast<Scrooby::Page*>(GetChild(name));
}

// 0x80111E34
Scrooby::Page* FeScreen::GetPage(tUID uid) {
    return dynamic_cast<Scrooby::Page*>(GetChild(uid));
}

// 0x80111E6C
void FeScreen::fn_80111E6C() {}

// 0x80111E70
Scrooby::Page* FeScreen::GetPage(int index) {
    return dynamic_cast<Scrooby::Page*>(GetChild(index));
}

// 0x80111EA8
int FeScreen::GetNumberOfPages() {
    return GetChildCount();
}

// 0x80111ECC
FeScreenResolution::FeScreenResolution() : m_width(640), m_height(480) {}

// 0x80111F50
FeScreenResolution::~FeScreenResolution() {}

// 0x80111FB4
void FeScreenResolution::SetResolution(int width, int height) {
    m_width = width;
    m_height = height;
}

// (merged from scrooby/FeScreenResolution.cpp)
// 0x801112DC
// 0x80111304
// 0x801113A4
// 0x80111468
// 0x8011152C
// 0x801115F0
// 0x801116B4
// 0x801117F4
// 0x80111868
// 0x801118DC
// 0x80111950
// 0x801119C4
// 0x80111A38
// 0x80111B80
// 0x80111C54
// 0x80111CAC
// 0x80111CF0
// 0x80111D14
// 0x80111D60
// 0x80111D64
// 0x80111DFC
// 0x80111E34
// 0x80111E6C
// 0x80111E70
// 0x80111EA8
// 0x80111ECC
// 0x80111F50
// 0x80111FB4
// (merged from game/Singleton_FeScreenResolution_.cpp)
// 0x801112DC
// 0x80111304
// 0x801113A4
// 0x80111468
// 0x8011152C
// 0x801115F0
// 0x801116B4
// 0x801117F4
// 0x80111868
// 0x801118DC
// 0x80111950
// 0x801119C4
// 0x80111A38
// 0x80111B80
// 0x80111C54
// 0x80111CAC
// 0x80111CF0
// 0x80111D14
// 0x80111D60
// 0x80111D64
// 0x80111DFC
// 0x80111E34
// 0x80111E6C
// 0x80111E70
// 0x80111EA8
// 0x80111ECC
// 0x80111F50
// 0x80111FB4
// @rename 0x80111EFC __dt__31Singleton<18FeScreenResolution>Fv
// (merged from scrooby/FeScreen_2.cpp)
// 0x801112DC
// 0x80111304
// 0x801113A4
// 0x80111468
// 0x8011152C
// 0x801115F0
// 0x801116B4
// 0x801117F4
// 0x80111868
// 0x801118DC
// 0x80111950
// 0x801119C4
// 0x80111A38
// 0x80111B80
// 0x80111C54
// 0x80111CAC
// 0x80111CF0
// 0x80111D14
// 0x80111D60
// 0x80111D64
// 0x80111DFC
// 0x80111E34
// 0x80111E6C
// 0x80111E70
// 0x80111EA8
// 0x80111ECC
// 0x80111F50
// 0x80111FB4
// @rename 0x80111FC0 @188@8@GetNumberOfPages__8FeScreenFv
// @rename 0x80111FD4 @188@8@GetPage__8FeScreenFi
// @rename 0x80111FE8 @188@8@GetPage__8FeScreenFUx
// @rename 0x80111FFC @188@8@GetPage__8FeScreenFPCc
// @rename 0x80112010 @188@8@fn_80111E6C__8FeScreenFv
// @rename 0x80112024 @180@4@Translate__10FeDrawableFii
// @rename 0x80112038 @180@4@SetVisible__10FeDrawableFb
// @rename 0x8011204C @180@4@SetTranslation__10FeDrawableFii
// @rename 0x80112060 @180@4@SetTransform__10FeDrawableFRCQ23rmt6Matrix
// @rename 0x80112074 @180@4@SetPosition__10FeDrawableFii
// @rename 0x80112088 @180@4@SetColour__10FeDrawableF7tColour
// @rename 0x8011209C @180@4@SetAlpha__10FeDrawableFf
// @rename 0x801120B0 @180@4@Scale__10FeDrawableFf
// @rename 0x801120C4 @180@4@Scale__10FeDrawableFfff
// @rename 0x801120D8 @180@4@RotateZ__10FeDrawableFf
// @rename 0x801120EC @180@4@RotateY__10FeDrawableFf
// @rename 0x80112100 @180@4@RotateX__10FeDrawableFf
// @rename 0x80112114 @180@4@Rotate__10FeDrawableFffff
// @rename 0x80112128 @180@4@ResetTransformation__10FeDrawableFv
// @rename 0x8011213C @180@4@IsVisible__10FeDrawableFv
// @rename 0x80112150 @180@4@GetMatrix__10FeDrawableFv
// @rename 0x80112164 @180@4@GetBoundingBox__8FeScreenFRiRiRiRi
// @rename 0x80112178 @180@4@GetBoundingBoxSize__8FeScreenFRiRi
// @rename 0x8011218C @180@4@GetPosition__10FeDrawableFRiRi
// @rename 0x801121A0 @180@4@GetColour__10FeDrawableFv
// @rename 0x801121B4 @180@4@GetAlpha__10FeDrawableFv
// @rename 0x801121C8 @204@12@__dt__8FeScreenFv
