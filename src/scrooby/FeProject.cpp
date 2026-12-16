// @rename 0x8011DEE0 __nw__17FeAllocatesMemoryFUli

#include "scrooby/FeProject.h"
#include "scrooby/FeResourceTextBible.h" // TODO(header): lPath

// TODO(header): the Scrooby app / core / resource manager (only what is used here)
class FeApp;
class FeResourceManager;
class FeCore {
public:
    virtual void vf08() = 0;
    virtual void vf0C() = 0;
    virtual void vf10() = 0;
    virtual void vf14() = 0;
    virtual void vf18() = 0;
    virtual void vf1C() = 0;
    virtual void vf20() = 0;
    virtual void vf24() = 0;
    virtual void vf28() = 0; // +0x28 (called before the old screens' resources are unloaded)
};
extern "C" FeCore* fn_80104900();
extern "C" FeApp* fn_80104A3C();                                          // FeApp::GetInstance
extern "C" FeResourceManager* fn_80105090(FeApp* app);                    // FeApp::GetResourceManager
extern "C" void fn_801051E8(FeApp* app);
extern "C" void fn_8011B630(FeResourceManager* rm, const char* filename); // load a resource file
extern "C" void fn_8011A354(FeResourceManager* rm, FeParent* screen, Scrooby::ResourceManagerCallback* callback);
extern "C" void fn_8011BB48(FeResourceManager* rm, FeParent* screen);     // unload a screen's resources
extern "C" bool lbl_802A97F4; // FeApp static flag (screen switching disabled?)
extern "C" int sprintf(char* buf, const char* fmt, ...);
// end TODO(header)

// Not in the target as a function; AddOverlay's first test reads like an inlined call.
inline bool IsCurrent(FeProject* project, Scrooby::Screen* screen) {
    if (screen == (Scrooby::Screen*)project->m_current) {
        return true;
    }
    return false;
}

// 0x8010CE20
// NONMATCHING: 98% ignoring reloc names; the heap operator new loads lbl_802A4D4C before `li r3, size` here, and the lPath local sits 4 bytes lower in the target frame (frame 0x728 vs 0x730)
FeProject::FeProject(const char* fileName)
    : m_current(0), m_next(0), m_head(0), m_tail(0), m_loading(false), m_numOverlays(0),
      m_numLoaded(0) {
    lPath path(fileName);
    m_fullPath = path.m_path;
    m_dir = path.m_dir;
    SetName(path.m_name);
    m_pages = new (lbl_802A4D4C) tLinearTable();
    m_pages->AddRef();
    for (int i = 0; i < MAX_PENDING; i++) {
        m_needsLoad[i] = false;
        m_callbacks[i] = 0;
    }
}

// 0x8010CFC8
FeProject::~FeProject() {
    fn_8015A4C0(m_pages);
    m_current = 0;
    m_next = 0;
}

// 0x8010D0C0
FeScreen* FeProject::AddScreen(const char* name) {
    FeScreen* screen = new FeScreen(name, this);
    FeParent::AddChild(screen);
    return screen;
}

// 0x8010D120
// NONMATCHING: 95% ignoring reloc names; same lPath stack-slot and operator-new load-order differences as the ctor
FePage* FeProject::GetPage(const char* name) {
    lPath path(name);
    FePage* page = dynamic_cast<FePage*>(m_pages->Find(MakeUID(path.m_name)));
    if (page == 0) {
        page = new (lbl_802A4D4C) FePage(name, this);
        m_pages->Add(page);
    }
    return page;
}

// 0x8010D1CC
FePage* FeProject::AddPage(FePage* page) {
    m_pages->Add(page);
    return page;
}

// 0x8010D200
Scrooby::Screen* FeProject::GetCurrentScreen() {
    return m_current;
}

// 0x8010D214
int FeProject::GetNumberOfScreens() {
    return GetChildCount();
}

// 0x8010D234
void FeProject::GotoScreenByIndex(int index, Scrooby::GotoScreenCallback* callback) {
    fn_80104A3C();
    if (lbl_802A97F4) {
        if (callback) {
            callback->OnGotoScreenComplete();
        }
    } else {
        FeScreen* screen = dynamic_cast<FeScreen*>(GetChild(index));
        if (screen) {
            SetScreen(screen, callback);
        }
    }
}

// 0x8010D2C8
void FeProject::GotoScreen(const char* name, Scrooby::GotoScreenCallback* callback) {
    tUID uid = MakeUID(name);
    FeScreen* screen = dynamic_cast<FeScreen*>(m_children->Find(uid));
    if (!screen) {
        char message[80];
        sprintf(message, "FeProject::GotoScreen failed - screenname == %s\n", name);
        screen = dynamic_cast<FeScreen*>(GetChild(0));
    }
    SetScreen(screen, callback);
}

// 0x8010D378
void FeProject::GotoScreen(tUID uid, Scrooby::GotoScreenCallback* callback) {
    FeScreen* screen = dynamic_cast<FeScreen*>(m_children->Find(uid));
    if (screen) {
        SetScreen(screen, callback);
    }
}

// 0x8010D3D4
void FeProject::GotoScreen(Scrooby::Screen* screen, Scrooby::GotoScreenCallback* callback) {
    FeScreen* feScreen = dynamic_cast<FeScreen*>(screen);
    if (feScreen) {
        SetScreen(feScreen, callback);
    }
}

// 0x8010D42C
void FeProject::SetString74(const char* string) {
    m_unk74 = string;
}

// 0x8010D450
void FeProject::SetString44(const char* string) {
    m_unk44 = string;
}

// 0x8010D474
void FeProject::LoadResourceFile(const char* string) {
    m_resourceFile = string;
    FeStringBuffer path(m_dir.c_str());
    path.Append(m_resourceFile.c_str());
    fn_8011B630(fn_80105090(fn_80104A3C()), path.c_str());
}

// 0x8010D4F4
void FeProject::SetScreen(FeScreen* screen, Scrooby::GotoScreenCallback* callback) {
    m_next = screen;
    if (m_current) {
        for (int i = 0; i < m_numLoaded; i++) {
            if (m_loaded[i] == m_current) {
                break;
            }
        }
    }
    if (IsScreenLoaded(screen)) {
        ActivateNextScreen();
    } else {
        LoadScreen(screen, callback);
    }
}

// 0x8010D5C0
// NONMATCHING: code identical; reloc names only (one `int i` shared by all loops picks the loop registers)
void FeProject::LoadScreen(Scrooby::Screen* screen, Scrooby::GotoScreenCallback* callback) {
    int i;
    fn_801051E8(fn_80104A3C());
    int pad[2]; // frame filler
    for (i = 0; i < m_numLoaded; i++) {
    }
    if ((Scrooby::Screen*)m_current == screen) {
        screen = 0;
    }
    for (i = m_head; i != m_tail;) {
        if ((Scrooby::Screen*)m_queue[i] == screen) {
            screen = 0;
        }
        i++;
        if (i >= MAX_PENDING) {
            i = 0;
        }
    }
    for (i = 0; i < m_numOverlays; i++) {
        if ((Scrooby::Screen*)m_overlays[i] == screen) {
            m_overlays[i] = m_overlays[--m_numOverlays];
            break;
        }
    }
    if (screen) {
        m_callbacks[m_tail] = callback;
        if (callback) {
            callback->m_screen = screen;
        }
        m_queue[m_tail] = dynamic_cast<FeScreen*>(screen);
        if ((Scrooby::Screen*)m_next != screen) {
            m_needsLoad[m_tail] = true;
        }
        if (++m_tail >= MAX_PENDING) {
            m_tail = 0;
        }
        LoadNext();
    }
}

// 0x8010D764
void FeProject::AddOverlay(Scrooby::Screen* screen) {
    bool loaded = IsCurrent(this, screen);
    if (!loaded) {
        for (int i = 0; i < m_numLoaded; i++) {
            if ((Scrooby::Screen*)m_loaded[i] == screen) {
                loaded = true;
                break;
            }
        }
    }
    if (loaded) {
        for (int i = 0; i < m_numOverlays; i++) {
            if ((Scrooby::Screen*)m_overlays[i] == screen) {
                screen = 0;
                break;
            }
        }
        if (screen) {
            m_overlays[m_numOverlays] = dynamic_cast<FeScreen*>(screen);
            m_numOverlays++;
        }
    }
}

// 0x8010D880
bool FeProject::IsScreenLoaded(Scrooby::Screen* screen) {
    if (screen == (Scrooby::Screen*)m_current) {
        return true;
    }
    for (int i = 0; i < m_numLoaded; i++) {
        if ((Scrooby::Screen*)m_loaded[i] == screen) {
            return true;
        }
    }
    return false;
}

// 0x8010D8E8
Scrooby::Screen* FeProject::GetScreen(const char* name) {
    return dynamic_cast<FeScreen*>(GetChild(name));
}

// 0x8010D928
Scrooby::Screen* FeProject::GetScreen(tUID uid) {
    return dynamic_cast<FeScreen*>(GetChild(uid));
}

// 0x8010D968
void FeProject::OnResourceLoadComplete() {
    Scrooby::GotoScreenCallback* callback = m_callbacks[m_head];
    m_callbacks[m_head] = 0;
    if (m_needsLoad[m_head]) {
        m_needsLoad[m_head] = false;
        m_loaded[m_numLoaded] = m_queue[m_head];
        m_numLoaded++;
    }
    if (m_next == m_queue[m_head]) {
        ActivateNextScreen();
    }
    if (++m_head >= MAX_PENDING) {
        m_head = 0;
    }
    m_loading = false;
    LoadNext();
    if (callback) {
        callback->OnGotoScreenComplete();
    }
}

// 0x8010DA58
void FeProject::LoadNext() {
    if (!m_loading && m_head != m_tail) {
        m_loading = true;
        fn_8011A354(fn_80105090(fn_80104A3C()), m_queue[m_head], this);
    }
}

// 0x8010DAE0
void FeProject::ActivateNextScreen() {
    fn_80104900()->vf28();
    while (m_numOverlays != 0) {
        m_numOverlays--;
        fn_8011BB48(fn_80105090(fn_80104A3C()), m_overlays[m_numOverlays]);
        for (int i = 0; i < m_numLoaded; i++) {
            if (m_loaded[i] == m_overlays[m_numOverlays]) {
                m_loaded[i] = m_loaded[--m_numLoaded];
                break;
            }
        }
        if (m_current == m_overlays[m_numOverlays]) {
            m_current = 0;
        }
    }
    m_current = m_next;
    m_current->fn_8010842C();
}

// 0x8010DC04
bool FeProject::IsLoading() {
    return m_head != m_tail;
}

// Virtual-base thunks (emitted at the end of the TU).
// @rename 0x8010DC1C @708@4@IsLoading__9FeProjectFv
// @rename 0x8010DC30 @708@4@IsScreenLoaded__9FeProjectFPQ27Scrooby6Screen
// @rename 0x8010DC44 @708@4@AddOverlay__9FeProjectFPQ27Scrooby6Screen
// @rename 0x8010DC58 @708@4@LoadScreen__9FeProjectFPQ27Scrooby6ScreenPQ27Scrooby18GotoScreenCallback
// @rename 0x8010DC6C @708@4@GotoScreenByIndex__9FeProjectFiPQ27Scrooby18GotoScreenCallback
// @rename 0x8010DC80 @708@4@GetNumberOfScreens__9FeProjectFv
// @rename 0x8010DC94 @708@4@GotoScreen__9FeProjectFUxPQ27Scrooby18GotoScreenCallback
// @rename 0x8010DCA8 @708@4@GotoScreen__9FeProjectFPQ27Scrooby6ScreenPQ27Scrooby18GotoScreenCallback
// @rename 0x8010DCBC @708@4@GotoScreen__9FeProjectFPCcPQ27Scrooby18GotoScreenCallback
// @rename 0x8010DCD0 @708@4@GetScreen__9FeProjectFUx
// @rename 0x8010DCE4 @708@4@GetScreen__9FeProjectFPCc
// @rename 0x8010DCF8 @708@4@GetCurrentScreen__9FeProjectFv
// @rename 0x8010DD0C @16@__dt__9FeProjectFv
// @rename 0x8010DD14 @44@OnResourceLoadComplete__9FeProjectFv
// @rename 0x8010DD1C @44@__dt__9FeProjectFv
