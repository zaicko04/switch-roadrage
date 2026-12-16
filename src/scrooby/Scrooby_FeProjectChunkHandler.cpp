// The FeProjectChunkHandler TU: .text 0x80105C2C-0x8010788C, .rodata 0x801FEE80-0x80200690
// (zero templates of the local name buffers), .data vtable 0x802466F0.
#include "scrooby/FeProjectChunkHandler.h"
#include "scrooby/FeGroup.h"
#include "scrooby/FeLayer.h"
#include "scrooby/FePolygon.h"
#include "scrooby/FePure3dObject.h"
#include "scrooby/FeSprite.h"
#include "scrooby/FeText.h"
#include "scrooby/FeResourceUser.h"
#include "scrooby/FeScreenResolution.h"
#include "scrooby/Screen.h"
#include "scrooby/FeProject.h"
#include "scrooby/FePage.h"
#include "scrooby/FeScreen.h"
#include "scrooby/FeStringBuffer.h"
#include "scrooby/FeResourceManager.h"

#include "pure3d/tChunkFile.h"

// TODO(header): the Scrooby core objects (fn_80104A3C instance getter)
extern "C" void* fn_80104A3C();
extern "C" FeResourceManager* fn_80105090(void* app);
extern "C" void fn_801051F4(void* app, Scrooby::Project* project);
// end TODO(header)

// From a shared Scrooby header (as in scrooby/FeResourceManager.cpp): the first .rodata object.
static const char sLanguageLetters[] = "EFGUDNISRJ";

namespace Scrooby {

// 0x80105C2C
FeProjectChunkHandler::FeProjectChunkHandler() : tSimpleChunkHandler(0x18000) {
    m_project = 0;
    m_page = 0;
}

// 0x80105C98
FeGroup* FeProjectChunkHandler::LoadGroup(tChunkFile* file) {
    char name[256];
    file->GetPString(name);
    FeGroup* group = new FeGroup(name);
    short version = file->GetLong();
    short numChildren = file->GetLong();
    while (file->ChunksRemaining()) {
        FeDrawable* child = 0;
        switch (file->BeginChunk()) {
        case 0x18004:
            child = LoadGroup(file);
            break;
        case 0x18006:
            child = LoadSprite(file);
            break;
        case 0x18007:
            child = LoadText(file);
            break;
        case 0x18009:
            child = LoadPolygon(file);
            break;
        case 0x18008:
            child = LoadPure3dObject(file);
            break;
        case 0x18005:
            child = LoadMovie(file);
            break;
        }
        file->EndChunk();
        child->fn_80108280(group);
        group->FeParent::AddChild(child);
    }
    return group;
}

// 0x80105E5C
// NONMATCHING: only reloc names differ (.rodata name template; FeScreenResolution singleton is lbl_802A9808 in the target)
tEntity* FeProjectChunkHandler::LoadObject(tChunkFile* file, tEntityStore* store) {
    m_project = new FeProject(file->m_stream->GetFilename());
    char name[256] = "";
    int pad; // frame filler
    file->GetPString(name);
    m_project->SetName(name);
    file->GetLong();
    int width = file->GetLong();
    int height = file->GetLong();
    FeScreenResolution::GetInstance()->SetResolution(width, height);
    char unused[256];
    file->GetPString(unused);
    char string2[256];
    m_project->SetString44(file->GetPString(string2));
    char string3[256];
    file->GetPString(string3);
    m_project->LoadResourceFile(string3);
    char string4[256];
    m_project->SetString74(file->GetPString(string4));
    FeStringBuffer path(m_project->m_dir.c_str());
    path.Append(string3);
    fn_80105090(fn_80104A3C())->SetPath(path.c_str());
    while (file->ChunksRemaining()) {
        unsigned int id = file->BeginChunk();
        if (id == 0x18001) {
            FeScreen* screen = LoadScreen(file);
            m_project->AddChild(screen);
        } else if (id == 0x18002) {
            FePage* page = LoadPage(file);
            m_project->AddPage(page);
        }
        file->EndChunk();
    }
    fn_801051F4(fn_80104A3C(), m_project);
    m_project = 0;
    return 0;
}

// 0x80106188
// NONMATCHING: only the .rodata name-template label differs (reloc name)
FeLayer* FeProjectChunkHandler::LoadLayer(tChunkFile* file) {
    char name[256] = "";
    file->GetPString(name);
    FeLayer* layer = new FeLayer(name);
    short version = file->GetLong();
    bool visible = file->GetLong() != 0;
    layer->SetVisible(visible);
    short alpha = file->GetLong();
    short numChildren = file->GetLong();
    while (file->ChunksRemaining()) {
        FeDrawable* child = 0;
        switch (file->BeginChunk()) {
        case 0x18004:
            child = LoadGroup(file);
            break;
        case 0x18006:
            child = LoadSprite(file);
            break;
        case 0x18007:
            child = LoadText(file);
            break;
        case 0x18009:
            child = LoadPolygon(file);
            break;
        case 0x18008:
            child = LoadPure3dObject(file);
            break;
        case 0x18005:
            child = LoadMovie(file);
            break;
        }
        file->EndChunk();
        child->fn_80108280(layer);
        layer->FeParent::AddChild(child);
    }
    return layer;
}

// 0x801063C0
FeDrawable* FeProjectChunkHandler::LoadMovie(tChunkFile* file) {
    return 0;
}

// 0x801063C8
// NONMATCHING: only the .rodata name-template label differs (reloc name)
FePage* FeProjectChunkHandler::LoadPage(tChunkFile* file) {
    char name[256] = "";
    int unused[3]; // frame filler
    file->GetPString(name);
    FePage* page = new FePage(name, m_project);
    m_page = page;
    file->GetLong();
    file->GetLong();
    file->GetLong();
    while (file->ChunksRemaining()) {
        switch (file->BeginChunk()) {
        case 0x18003: {
            FeLayer* layer = LoadLayer(file);
            layer->fn_80108280(page);
            page->FeParent::AddChild(layer);
            break;
        }
        case 0x18100: {
            char imageName[256] = "";
            int version;
            char imageFile[256] = "";
            file->GetPString(imageName);
            version = file->GetLong();
            file->GetPString(imageFile);
            m_page->AddImage(imageName, imageFile);
            break;
        }
        case 0x18102: {
            char styleName[256] = "";
            int version;
            char styleFile[256] = "";
            file->GetPString(styleName);
            version = file->GetLong();
            file->GetPString(styleFile);
            m_page->AddTextStyle(styleName, styleFile);
            break;
        }
        case 0x18103: {
            char bibleName[256] = "";
            int version;
            char bibleFile[256] = "";
            file->GetPString(bibleName);
            version = file->GetLong();
            file->GetPString(bibleFile);
            m_page->AddTextBible(bibleName, bibleFile);
            break;
        }
        case 0x18101: {
            char p3dName[256] = "";
            int version;
            char p3dFile[256] = "";
            char inventory[256] = "";
            char camera[256] = "";
            char animation[256] = "";
            file->GetPString(p3dName);
            version = file->GetLong();
            file->GetPString(p3dFile);
            file->GetPString(inventory);
            file->GetPString(camera);
            file->GetPString(animation);
            m_page->AddPure3dFile(p3dName, p3dFile, inventory, animation, camera);
            break;
        }
        }
        file->EndChunk();
    }
    m_page = 0;
    return page;
}

// 0x80106A94
// NONMATCHING: only the .rodata/.sdata2 constant labels differ (reloc names)
FePolygon* FeProjectChunkHandler::LoadPolygon(tChunkFile* file) {
    unsigned int count;
    unsigned int j;
    unsigned int i;
    char name[256] = "";
    int unused; // frame filler
    file->GetPString(name);
    FePolygon* polygon = new FePolygon(name);
    int version = file->GetLong();
    int closed = file->GetLong();
    count = file->GetLong();
    int n = count;
    polygon->SetNumOfVertices(n);
    for (i = 0; i < count; i++) {
        float x = file->GetFloat();
        float y = file->GetFloat();
        float z = file->GetFloat();
        polygon->SetVertexLocationValue(i, x, y);
    }
    for (j = 0; j < count; j++) {
        tColour colour;
        colour.c = file->GetLong();
        polygon->SetVertexColourValue(j, colour.Red(), colour.Green(), colour.Blue());
        float alpha = colour.Alpha() / 255.0f;
        polygon->SetVertexAlphaValue(j, alpha);
    }
    return polygon;
}

// 0x80106CA8
// NONMATCHING: only the .rodata name-template labels differ (reloc names)
FePure3dObject* FeProjectChunkHandler::LoadPure3dObject(tChunkFile* file) {
    char name[256] = "";
    file->GetPString(name);
    int version = file->GetLong();
    int x = file->GetLong();
    int y = file->GetLong();
    FePure3dObject* object = new FePure3dObject(name, x, y);
    int width = file->GetLong();
    int height = file->GetLong();
    object->SetBoundingBoxSize(width, height);
    int hJustify = file->GetLong();
    int vJustify = file->GetLong();
    object->SetVerticalJustification(vJustify);
    object->SetHorizontalJustification(hJustify);
    tColour colour;
    file->GetData(&colour, 4, 1);
    object->fn_80108264(colour);
    int a = file->GetLong();
    int b = file->GetLong();
    char p3dName[256] = "";
    object->AddPure3dFile(m_page->GetPure3dFile(file->GetPString(p3dName)));
    return object;
}

// 0x80106F5C
// NONMATCHING: only the .rodata name-template label differs (reloc name)
FeScreen* FeProjectChunkHandler::LoadScreen(tChunkFile* file) {
    char name[256] = "";
    file->GetPString(name);
    FeScreen* screen = new FeScreen(name, m_project);
    file->GetLong();
    unsigned int count = file->GetLong();
    while (count != 0) {
        file->GetPString(name);
        FePage* p = screen->AddPage(name);
        count--;
    }
    while (file->ChunksRemaining()) {
        switch (file->BeginChunk()) {
        case 0x18002: {
            FePage* page = LoadPage(file);
            page->fn_80108280(screen);
            screen->FeParent::AddChild(page);
            break;
        }
        }
        file->EndChunk();
    }
    return screen;
}

// 0x80107108
// NONMATCHING: only the .rodata name-template labels differ (reloc names)
FeSprite* FeProjectChunkHandler::LoadSprite(tChunkFile* file) {
    char name[256] = "";
    file->GetPString(name);
    int version = file->GetLong();
    int x = file->GetLong();
    int y = file->GetLong();
    FeSprite* sprite = new FeSprite(name, x, y);
    int width = file->GetLong();
    int height = file->GetLong();
    sprite->SetBoundingBoxSize(width, height);
    int hJustify = file->GetLong();
    int vJustify = file->GetLong();
    sprite->SetVerticalJustification(vJustify);
    sprite->SetHorizontalJustification(hJustify);
    tColour colour;
    file->GetData(&colour, 4, 1);
    unsigned int c = colour.c; // frame filler (unused)
    colour.Set(colour.Green(), colour.Red(), colour.Alpha(), colour.Blue());
    sprite->fn_80108264(colour);
    int a = file->GetLong();
    int b = file->GetLong();
    unsigned int count = file->GetLong();
    for (unsigned int i = 0; i < count; i++) {
        char imageName[256] = "";
        file->GetPString(imageName);
        sprite->AddImage(m_page->GetImage(imageName));
    }
    return sprite;
}

// 0x80107404
// NONMATCHING: regalloc r23/r24 swap (name length / y vs. m_page); frame and code otherwise equal
#ifdef PORT
} // namespace Scrooby
extern "C" const char* port_prompt_text(const char* text);
namespace Scrooby {
#endif
FeText* FeProjectChunkHandler::LoadText(tChunkFile* file) {
    char name[256] = "";
    int unused; // frame filler
    file->GetPString(name);
    file->GetLong();
    int x = file->GetLong();
    int y = file->GetLong();
    FeText* text = new FeText(name, x, y);
    int width = file->GetLong();
    int height = file->GetLong();
    text->SetBoundingBoxSize(width, height);
    int hJustify = file->GetLong();
    int vJustify = file->GetLong();
    text->SetVerticalJustification(vJustify);
    text->SetHorizontalJustification(hJustify);
    tColour colour;
    file->GetData(&colour, 4, 1);
    text->fn_80108264(colour);
    int a = file->GetLong();
    int b = file->GetLong();
    char styleName[256] = "";
    file->GetPString(styleName);
    FePage* page = m_page;
    text->SetTextStyle(page->GetTextStyle(styleName));
    while (file->ChunksRemaining()) {
        switch (file->BeginChunk()) {
        case 0x1800B: {
            char bibleName[256];
            char key[256];
            file->GetPString(bibleName);
            file->GetPString(key);
            text->AddTextBibleString(page->GetTextBible(bibleName), key);
            break;
        }
        case 0x1800C: {
            char string[256] = "";
#ifdef PORT
            // PlayStation wording for the GameCube controller text (port/src/sdk/prompts.c)
            text->AddHardCodedString(port_prompt_text(file->GetPString(string)));
#else
            text->AddHardCodedString(file->GetPString(string));
#endif
            break;
        }
        }
        file->EndChunk();
    }
    return text;
}

// 0x80107810
FeProjectChunkHandler::~FeProjectChunkHandler() {
}

} // namespace Scrooby
