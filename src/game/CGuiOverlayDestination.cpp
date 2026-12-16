// UNIT-NOTE: the CGuiOverlayDestination TU: .text 0x80025618-0x800262A4 (code here, __sinit in
// CGuiOverlayDestination_2.cpp, MI thunks in CGuiOverlayDestination_3.cpp), .data
// 0x80207440-0x80207680.
#include "game/CGuiOverlayDestination.h"

// Header-level statics seen in many game TUs (each TU's __sinit initialises its own copy).
// TODO(header): unknown 8-byte type whose ctor sets its first word to -1
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id;   // 0x0
    int m_unk4; // 0x4
};
// end TODO(header)
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector2(0.0f, 0.0f, 0.0f);

static const int kDestinationId = 0x19;

// 0x80025618
// NONMATCHING: only reloc names differ (vtable/.data labels)
CGuiOverlayDestination::CGuiOverlayDestination(Scrooby::Screen* screen, CGuiEntity* parent)
    : CGuiOverlay(screen, parent, kDestinationId), m_name(0), m_nameShadow(0), m_loadState(0),
      m_resetPending(false) {
    Scrooby::Page* page = m_screen->GetPage("OvDest");
    page->SetVisible(false);
    m_name = page->GetText("txtDestination");
    m_nameShadow = page->GetText("txtDestinationShadow");
    m_nameShadow->SetShadow(0, 0, 0);
    GetP3dInventory()->AddSection("Dest");
    m_renderHandle = fn_8005EA30(lbl_8026A700.m_layer, &m_picture, 4, 0x13F0);
    lbl_80269D84.AddListener(this, 0x18, 0);
    lbl_80269D84.AddListener(this, 0x1D, 0);
    lbl_80269D84.AddListener(this, 0x20, 0);
}

// 0x800257F0
// NONMATCHING: stack frame 0x40 vs 0x38 (more inline-accessor slots in the original); code otherwise identical
CGuiOverlayDestination::~CGuiOverlayDestination() {
    fn_8005EAAC(lbl_8026A700.m_layer, m_renderHandle);
    m_picture.ReleaseSprite();
    GetP3dInventory()->RemoveSectionElements("Dest");
    GetP3dInventory()->DeleteSection("Dest");
    lbl_80269D84.RemoveListener(this, 0x18);
    lbl_80269D84.RemoveListener(this, 0x1D);
    lbl_80269D84.RemoveListener(this, 0x20);
}

// 0x80025928
void CGuiOverlayDestination::HandleMessage(int message, unsigned int param1, unsigned int param2) {
    if (message == 0x21) {
        LoadPicture();
    } else if (message == 0x25 && m_resetPending) {
        m_resetPending = false;
        Reset();
        m_state = 1;
    } else {
        CGuiWindow::HandleMessage(message, param1, param2);
    }
}

// 0x800259A8
// NONMATCHING: original reserves extra dead stack, which shifts the GetBounds outputs and changes scheduling
void CGuiOverlayDestination::Reset() {
    const char* name = lbl_8027ADAC.GetDestinationName(fn_8009A188(&lbl_8026A434));
    m_name->SetString(0, name);
    m_nameShadow->SetString(0, name);

    Scrooby::Page* page = m_screen->GetPage("OvDest");
    Scrooby::Group* frame = page->GetGroup("grpFrame");
    frame->Translate(-250, 0);
    Scrooby::Polygon* placeholder = page->GetPolygon("plyPlaceholder");

    int x1, y1, x2, y2;
    placeholder->GetBounds(x1, y1, x2, y2);
    y1 = (int)(y1 * 1.1f);
    y2 = (int)(y2 * 1.1f);
    float y = 480.0f * y1 / lbl_8026A700.m_height;
    m_x = (-250.0f + x1) / lbl_8026A700.m_width;
    m_y = y / lbl_8026A700.m_width;
    page->SetVisible(true);
    frame->SetVisible(true);
    m_picture.m_visible = true;

    CGuiSequencer* seq = new CGuiSequencer(this);
    CGuiSequencerStep* step = new CGuiSequencerStep(frame, 700, seq);
    step->Move(-250, 0, 0, 0);
    m_startX = (-250.0f + x1) / lbl_8026A700.m_width;
    m_endX = (float)x1 / lbl_8026A700.m_width;
    m_startY = y / lbl_8026A700.m_width;
    m_endY = y / lbl_8026A700.m_width;
    step->SetCallback(this);
    seq->AddStep(step);
    AddSequencer(seq);
}

// 0x80025D70
void CGuiOverlayDestination::Show() {
    HandleMessage(0x22, 0, 0);
}

// 0x80025DA8
void CGuiOverlayDestination::Hide() {
    Scrooby::Group* frame = m_screen->GetPage("OvDest")->GetGroup("grpFrame");
    CGuiSequencer* seq = new CGuiSequencer(this);
    CGuiSequencerStep* step = new CGuiSequencerStep(frame, 3000, seq);
    seq->AddStep(step);
    step = new CGuiSequencerStep(frame, 700, seq);
    step->Move(0, -250, 0, 0);
    float tmp = m_startX;
    m_startX = m_endX;
    m_endX = tmp;
    tmp = m_startY;
    m_startY = m_endY;
    m_endY = tmp;
    step->SetCallback(this);
    seq->AddStep(step);
    step = new CGuiSequencerStep(frame, 1, seq);
    step->SetVisible(false);
    seq->AddStep(step);
    AddSequencer(seq);
}

// 0x80025F60
void CGuiOverlayDestination::HandleEvent(int id, void* data, unsigned int userData) {
    switch (id) {
    case 0x18:
        LoadPicture();
        break;
    case 0x1D:
    case 0x20:
        m_loadState = 0;
        m_picture.ReleaseSprite();
        break;
    }
}

// 0x80025FB8
void CGuiOverlayDestination::OnComplete() {
}

// 0x80025FBC
void CGuiOverlayDestination::OnUpdate(float t) {
    float dx = t * (m_endX - m_startX);
    float dy = t * (m_endY - m_startY);
    float x = m_startX + dx;
    float y = m_startY + dy;
    m_x = x;
    m_y = y;
}

// 0x80025FF0
// NONMATCHING: stack frame 0x98 vs 0x88 (more inline-accessor slots in the original); code otherwise identical
void CGuiOverlayDestination::LoadPicture() {
    if (m_loadState == 0) {
        m_loadState = 1;
        char buf[64];
        sprintf(buf, "%d.1.png", fn_8009A188(&lbl_8026A434));
        tFile* file = new tFileFTT(buf, false);
        tImageHandler* handler = (tImageHandler*)GetP3dContext()->m_loadManager->GetHandler("png");
        handler->SetLoadType(2);
        handler->SetFullPath(true);
        GetP3dInventory()->RemoveSectionElements("Dest");
        GetP3dContext()->m_loadManager->AsyncLoad(file, "Dest", this, 0, 0);
    }
}

// 0x8002610C
// NONMATCHING: stack frame 0xC0 vs 0xA0 (more inline-accessor slots in the original, probably a
// deeper find); code otherwise identical
void CGuiOverlayDestination::Done(int status, unsigned int id, void* user) {
    if (status == 0) {
        m_loadState = 2;
        char buf[64];
        sprintf(buf, "%d.1.png", fn_8009A188(&lbl_8026A434));
        GetP3dInventory()->PushSection("Dest");
        tSprite* sprite = p3dFind<tSprite>(buf);
        GetP3dInventory()->PopSection();
        m_picture.m_visible = false;
        m_picture.SetSprite(sprite);
        if (m_state != 3) {
            Reset();
            m_state = 1;
        } else {
            m_resetPending = true;
        }
    }
}

// (merged from game/CGuiOverlayDestination_2.cpp)
// @rename 0x80026240 __sinit_CGuiOverlayDestination_cpp
// (merged from game/CGuiOverlayDestination_3.cpp)
// @rename 0x8002627C @40@HandleEvent__22CGuiOverlayDestinationFiPvUi
// @rename 0x80026284 @40@__dt__22CGuiOverlayDestinationFv
// @rename 0x8002628C @48@Done__22CGuiOverlayDestinationFiUiPv
// @rename 0x80026294 @52@OnComplete__22CGuiOverlayDestinationFv
// @rename 0x8002629C @52@OnUpdate__22CGuiOverlayDestinationFf
