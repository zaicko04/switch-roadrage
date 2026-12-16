// UNIT-NOTE: the CGuiOverlayCtfDestination TU: .text 0x80024204-0x80024FFC (code here, __sinit in
// CGuiOverlayCtfDestination_2.cpp, MI thunks in CGuiOverlayCtfDestination_3.cpp, then the weak
// tSafeEntityCaster<tSprite>::Cast at 0x80024FC8, provisional unit
// pure3d/tSafeEntityCaster_tSprite_.cpp), .data 0x802070A8-0x80207330.
#include "game/CGuiOverlayCtfDestination.h"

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

static const int kCtfDestinationId = 0x20;

// 0x80024204
// NONMATCHING: only reloc names differ (.data label)
CGuiOverlayCtfDestination::CGuiOverlayCtfDestination(Scrooby::Screen* screen, CGuiEntity* parent)
    : CGuiOverlay(screen, parent, kCtfDestinationId), m_name(0), m_nameShadow(0), m_name2(0),
      m_nameShadow2(0), m_loadState(0) {
    Scrooby::Page* page = m_screen->GetPage("CtfDest");
    page->SetVisible(false);
    m_name = page->GetText("txtDestination");
    m_nameShadow = page->GetText("txtDestinationShadow");
    m_nameShadow->SetShadow(0, 0, 0);
    m_name2 = page->GetText("txtDestination2");
    m_nameShadow2 = page->GetText("txtDestinationShadow2");
    m_nameShadow2->SetShadow(0, 0, 0);
    GetP3dInventory()->AddSection("Dest");
    m_renderHandle = fn_8005EA30(lbl_8026A700.m_layer, &m_picture, 4, 0x13F0);
    lbl_80269D84.AddListener(this, 0x28, 0);
    LoadPicture();
}

// 0x80024400
// NONMATCHING: stack frame 0x58 vs 0x48; routing the pddi access through a further inline
// accessor gives 0x58 but swaps r30/r31 (this / delete flag); code otherwise identical
CGuiOverlayCtfDestination::~CGuiOverlayCtfDestination() {
    fn_8005EAAC(lbl_8026A700.m_layer, m_renderHandle);
    GetP3dContext()->m_renderContext->vf17C();
    m_picture.ReleaseSprite();
    GetP3dInventory()->RemoveSectionElements("Dest");
    GetP3dInventory()->DeleteSection("Dest");
    lbl_80269D84.RemoveListener(this, 0x28);
}

// 0x80024514
void CGuiOverlayCtfDestination::HandleMessage(int message, unsigned int param1, unsigned int param2) {
    CGuiWindow::HandleMessage(message, param1, param2);
}

// 0x80024534
// NONMATCHING: original reserves 0x38 more bytes of dead stack, which shifts the GetBounds outputs and changes scheduling
void CGuiOverlayCtfDestination::Reset() {
    if (!lbl_80269DA4.fn_80017A8C(0x80)) {
        const char* name = lbl_8027ADAC.GetDestinationName(lbl_8026A4B8.m_flag->m_unk10);
        m_name->SetString(0, name);
        m_nameShadow->SetString(0, name);
        m_name2->SetString(0, name);
        m_nameShadow2->SetString(0, name);

        Scrooby::Page* page = m_screen->GetPage("CtfDest");
        Scrooby::Group* frame = page->GetGroup("grpFrame");
        Scrooby::Polygon* placeholder = page->GetPolygon("plyPlaceholder");
        Scrooby::Group* frame2 = page->GetGroup("grpFrame2");
        Scrooby::Polygon* placeholder2 = page->GetPolygon("plyPlaceholder2");
        frame->SetVisible(false);
        frame2->SetVisible(false);
        placeholder->SetVisible(false);
        placeholder2->SetVisible(false);
        if (lbl_8026A4B8.m_flagCarrier == 0) {
            m_frame = frame;
            m_placeholder = placeholder;
        } else {
            m_frame = frame2;
            m_placeholder = placeholder2;
        }
        m_frame->Translate(250, 0);

        int x1, y1, x2, y2;
        m_placeholder->GetBounds(x1, y1, x2, y2);
        y1 = (int)(y1 * 1.1f);
        y2 = (int)(y2 * 1.1f);
        float y = 480.0f * y1 / lbl_8026A700.m_height;
        m_x = (250.0f + x1) / lbl_8026A700.m_width;
        m_y = y / lbl_8026A700.m_width;
        page->SetVisible(true);
        m_frame->SetVisible(true);
        m_picture.m_visible = true;

        CGuiSequencer* seq = new CGuiSequencer(this);
        CGuiSequencerStep* step = new CGuiSequencerStep(m_frame, 700, seq);
        step->Move(250, 0, 0, 0);
        m_startX = (250.0f + x1) / lbl_8026A700.m_width;
        m_endX = (float)x1 / lbl_8026A700.m_width;
        m_startY = y / lbl_8026A700.m_width;
        m_endY = y / lbl_8026A700.m_width;
        step->SetCallback(this);
        seq->AddStep(step);
        AddSequencer(seq);
    }
}

// 0x80024A20
void CGuiOverlayCtfDestination::Show() {
    if (!lbl_80269DA4.fn_80017A8C(0x80)) {
        HandleMessage(0x22, 0, 0);
    }
}

// 0x80024A84
void CGuiOverlayCtfDestination::Hide() {
    if (!lbl_80269DA4.fn_80017A8C(0x80)) {
        CGuiSequencer* seq = new CGuiSequencer(this);
        CGuiSequencerStep* step = new CGuiSequencerStep(m_frame, 2000, seq);
        seq->AddStep(step);
        step = new CGuiSequencerStep(m_frame, 700, seq);
        step->Move(0, 250, 0, 0);
        float tmp = m_startX;
        m_startX = m_endX;
        m_endX = tmp;
        tmp = m_startY;
        m_startY = m_endY;
        m_endY = tmp;
        step->SetCallback(this);
        seq->AddStep(step);
        step = new CGuiSequencerStep(m_frame, 1, seq);
        step->SetVisible(false);
        seq->AddStep(step);
        AddSequencer(seq);
    }
}

// 0x80024C1C
void CGuiOverlayCtfDestination::HandleEvent(int id, void* data, unsigned int userData) {
    if (!lbl_80269DA4.fn_80017A8C(0x80)) {
        switch (id) {
        case 0x28:
            m_loadState = 0;
            m_picture.ReleaseSprite();
            LoadPicture();
            break;
        }
    }
}

// 0x80024C90
// NONMATCHING: stack frame 0x80 vs 0x68 (inline-accessor slots of the original's find, source
// unknown); code otherwise identical
void CGuiOverlayCtfDestination::Done(int status, unsigned int id, void* user) {
    if (!lbl_80269DA4.fn_80017A8C(0x80) && status == 0) {
        m_loadState = 2;
        GetP3dInventory()->PushSection("Dest");
        tSprite* sprite = GetP3dInventory()->FindUID<tSprite>(m_pictureUID);
        GetP3dInventory()->PopSection();
        m_picture.m_visible = false;
        m_picture.SetSprite(sprite);
    }
}

// 0x80024D7C
void CGuiOverlayCtfDestination::OnComplete() {
}

// 0x80024D80
void CGuiOverlayCtfDestination::OnUpdate(float t) {
    if (!lbl_80269DA4.fn_80017A8C(0x80)) {
        float dx = t * (m_endX - m_startX);
        float dy = t * (m_endY - m_startY);
        float x = m_startX + dx;
        float y = m_startY + dy;
        m_x = x;
        m_y = y;
    }
}

// 0x80024E00
// NONMATCHING: stack frame 0xB8 vs 0x90; the original loads lbl_8026A4B8.m_flag through r5, and the
// tFile new-temp is copied r29->r30
void CGuiOverlayCtfDestination::LoadPicture() {
    if (!lbl_80269DA4.fn_80017A8C(0x80) && m_loadState == 0) {
        m_loadState = 1;
        char buf[64];
        sprintf(buf, "%d.1.png", lbl_8026A4B8.m_flag->m_unk10);
        m_pictureUID = tName::MakeUID(buf);
        tFile* file = new tFileFTT(buf, false);
        tImageHandler* handler = (tImageHandler*)GetP3dContext()->m_loadManager->GetHandler("png");
        handler->SetLoadType(2);
        handler->SetFullPath(true);
        GetP3dContext()->m_renderContext->vf17C();
        GetP3dInventory()->RemoveSectionElements("Dest");
        GetP3dContext()->m_loadManager->AsyncLoad(file, "Dest", this, 0, 0);
    }
}

// (merged from game/CGuiOverlayCtfDestination_2.cpp)
// @rename 0x80024F64 __sinit_CGuiOverlayCtfDestination_cpp
// (merged from game/CGuiOverlayCtfDestination_3.cpp)
// @rename 0x80024FA0 @40@HandleEvent__25CGuiOverlayCtfDestinationFiPvUi
// @rename 0x80024FA8 @40@__dt__25CGuiOverlayCtfDestinationFv
// @rename 0x80024FB0 @48@Done__25CGuiOverlayCtfDestinationFiUiPv
// @rename 0x80024FB8 @52@OnComplete__25CGuiOverlayCtfDestinationFv
// @rename 0x80024FC0 @52@OnUpdate__25CGuiOverlayCtfDestinationFf
