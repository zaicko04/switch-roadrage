// @rename 0x8011DEE0 __nw__17FeAllocatesMemoryFUli

#include "scrooby/FeProjectLoader.h"
#include "scrooby/FeScreen.h"
#include "scrooby/FeScreenResolution.h"
#include "scrooby/FeLayer.h"
#include "scrooby/FeGroup.h"
#include "scrooby/FePolygon.h"
#include "scrooby/FeSprite.h"
#include "scrooby/FeText.h"
#include "scrooby/FeMovie.h"
#include "scrooby/FePure3dObject.h"
#include "scrooby/FeResourceUser.h"

// TODO(header): string constants from a shared Scrooby header (unused here; the same pair is at
// 0x8024A318 in the provisional unit scrooby/FeResourceTextBible.cpp). They start this TU's .data;
// extern only so that they are kept.
extern const char FeProjectLoader_sTextBibleString[] = "textbiblestring";
extern const char FeProjectLoader_sHardCodedString[] = "hardcodedstring";
// end TODO(header)

#include "scrooby/XMLTree.h"

// TODO(header): string helpers next to the string class (game/AsyncFileLoader.cpp)
extern "C" unsigned int strlen(const char* s);
extern "C" void fn_8011DD8C(const char* message);      // debug print (empty)
extern "C" int fn_8011DD98(const char* justification); // "left"/"centre"/... to a justification
// end TODO(header)

#include "scrooby/FePage.h"
#include "scrooby/FeProject.h"

#include "scrooby/FeResourceManager.h"

// TODO(header): FeApp (Scrooby application object)
class FeApp;
extern "C" FeApp* fn_80104A3C();                                         // FeApp::GetInstance
extern "C" FeResourceManager* fn_80105090(FeApp* app);                   // GetResourceManager
extern "C" void fn_801051F4(FeApp* app, Scrooby::Project* project);      // project loaded
// end TODO(header)

#include "pure3d/tFile.h"
#include "pure3d/tPlatform.h"
#include "pure3d/tContext.h"
#include "pure3d/tLoadManager.h"

// TODO(header): pure3d's tColour(r, g, b, a) (no masking)
inline tColour MakeColour(int red, int green, int blue, int alpha) {
    tColour colour;
    colour.c = (alpha << 24) | ((red << 16) | (blue | (green << 8)));
    return colour;
}
// end TODO(header)

// 0x8010DD24
FeProjectLoader::FeProjectLoader()
    : m_isPure3dFile(-1), m_project(0), m_screens(0), m_pages(0), m_callback(0) {
    m_loader = new AsyncFileLoader;
    m_loader->AddRef();
}

// 0x8010DDE8
FeProjectLoader::~FeProjectLoader() {
    m_loader->Release();
    m_loader->Release();
}

// 0x8010DE84
void FeProjectLoader::LoadProjectFile(const char* filename) {
    fn_8011DD8C("FeProjectLoader::LoadProjectFile\n");
    m_project = new (lbl_802A4D4C) FeProject(filename);
    m_state = LOADING_PROJECT;
    int length = strlen(filename);
    FeStringBuffer extension(filename + length - 3);
    extension.ToUpper();
    if (extension == "P3D") {
        m_isPure3dFile = 1;
    } else {
        m_isPure3dFile = 0;
    }
    m_loader->LoadFile(filename, this);
}

// 0x8010DF54
void FeProjectLoader::OnLoadComplete(int size, char* buffer) {
    if (m_callback) {
        m_callback(true);
    }
    switch (m_state) {
    case LOADING_PROJECT:
        OnProjectLoaded(size, buffer);
        break;
    case LOADING_SCREENS:
        OnScreenLoaded(size, buffer);
        break;
    case LOADING_PAGES:
        OnPageLoaded(size, buffer);
        break;
    }
    delete[] buffer;
    if (m_callback) {
        m_callback(false);
    }
}

// 0x8010E01C
void FeProjectLoader::OnResourceLoadComplete() {
    fn_801051F4(fn_80104A3C(), m_project);
    m_project = 0;
}

// 0x8010E068
void FeProjectLoader::OnPageLoaded(int size, char* buffer) {
    XMLTree document;
    document.Parse(buffer, size, "Page");
    FePage* page = dynamic_cast<FePage*>(m_pages->Current());
    LoadResources(&document, page);
    LoadLayers(&document, page);
    FePage* next = dynamic_cast<FePage*>(m_pages->Next());
    if (next == 0) {
        delete m_pages;
        m_pages = 0;
        int unused; // frame filler
        FeStringBuffer filename(m_project->m_dir.c_str());
        filename.Append(m_project->m_resourceFile.c_str());
        fn_80105090(fn_80104A3C())->SetPath(filename.c_str());
        FeProjectLoader::OnResourceLoadComplete();
    } else {
        LoadPage(next);
    }
}

// 0x8010E1C0
// NONMATCHING: 4-byte gaps in the stack frame next to the string locals (unidentified locals)
void FeProjectLoader::LoadResources(XMLTree* node, FePage* page) {
    XMLTree* resources = node->GetChildren("Resources");
    if (resources) {
        XMLTree* images = resources->GetChildren("Images");
        if (images) {
            int i = 0;
            FeStringBuffer name;
            int unused; // stack padding in the original frame
            FeStringBuffer data;
            while (images->Select(i)) {
                images->GetAttribute("name", name);
                images->GetAttribute("data", data);
                page->AddImage(name.c_str(), data.c_str());
                i++;
            }
            delete images;
        }
        XMLTree* textBibles = resources->GetChildren("TextBibles");
        if (textBibles) {
            int i = 0;
            int unused; // stack padding in the original frame
            FeStringBuffer name;
            FeStringBuffer data;
            while (textBibles->Select(i)) {
                textBibles->GetAttribute("name", name);
                textBibles->GetAttribute("data", data);
                page->AddTextBible(name.c_str(), data.c_str());
                i++;
            }
            delete textBibles;
        }
        XMLTree* textStyles = resources->GetChildren("TextStyles");
        if (textStyles) {
            int i = 0;
            FeStringBuffer name;
            int unused; // stack padding in the original frame
            FeStringBuffer data;
            while (textStyles->Select(i)) {
                textStyles->GetAttribute("name", name);
                textStyles->GetAttribute("data", data);
                page->AddTextStyle(name.c_str(), data.c_str());
                i++;
            }
            delete textStyles;
        }
        XMLTree* movieClips = resources->GetChildren("MovieClips");
        if (movieClips) {
            int i = 0;
            FeStringBuffer name;
            FeStringBuffer data;
            int unused; // stack padding in the original frame
            while (movieClips->Select(i)) {
                movieClips->GetAttribute("name", name);
                movieClips->GetAttribute("data", data);
                page->AddMovieClip(name.c_str(), data.c_str());
                i++;
            }
            delete movieClips;
        }
        XMLTree* pure3dFiles = resources->GetChildren("Pure3dFiles");
        if (pure3dFiles) {
            int i = 0;
            FeStringBuffer name;
            int unused; // stack padding in the original frame
            FeStringBuffer data;
            FeStringBuffer inventory;
            FeStringBuffer animation;
            FeStringBuffer camera;
            while (pure3dFiles->Select(i)) {
                pure3dFiles->GetAttribute("name", name);
                pure3dFiles->GetAttribute("data", data);
                pure3dFiles->GetAttribute("Pure3dInventoryName", inventory);
                pure3dFiles->GetAttribute("Pure3dAnimationName", animation);
                pure3dFiles->GetAttribute("Pure3dCameraName", camera);
                page->AddPure3dFile(name.c_str(), data.c_str(), inventory.c_str(),
                                    animation.c_str(), camera.c_str());
                i++;
            }
            delete pure3dFiles;
        }
        delete resources;
    }
}

// 0x8010E680
void FeProjectLoader::LoadLayers(XMLTree* node, FePage* page) {
    FeStringBuffer name;
    int unused; // stack padding in the original frame
    XMLTree* layers = node->GetChildren("Layers");
    int i = 0;
    XMLTree* layer = layers->GetChild(0);
    while (layer) {
        layer->GetAttribute("name", name);
        FeStringBuffer visible;
        layer->GetAttribute("Visible", visible);
        bool isVisible;
        if (visible == "true") {
            isVisible = true;
        } else {
            isVisible = false;
        }
        Scrooby::Layer* layerBase = page->GetLayer(name.c_str());
        FeLayer* feLayer = dynamic_cast<FeLayer*>(layerBase);
        if (feLayer == 0) {
            feLayer = page->AddLayer(name.GetBuffer());
        } else {
            feLayer->fn_80107E04();
        }
        feLayer->SetVisible(isVisible);
        LoadDrawingElements(layer, feLayer);
        delete layer;
        i++;
        layer = layers->GetChild(i);
    }
    delete layers;
}

// 0x8010E82C
void FeProjectLoader::LoadDrawingElements(XMLTree* node, FeOwner* owner) {
    XMLTree* elements = node->GetChildren("DrawingElements");
    int i = 0;
    if (elements) {
        XMLTree* element = elements->GetChild(0);
        while (element) {
            FeStringBuffer type;
            int unused; // stack padding in the original frame
            element->GetName(type);
            if (fn_8011D7F8(type.c_str(), "Sprite") == 0 ||
                fn_8011D7F8(type.c_str(), "MultiSprite") == 0) {
                LoadSprite(element, owner);
            } else if (fn_8011D7F8(type.c_str(), "Text") == 0 ||
                       fn_8011D7F8(type.c_str(), "MultiText") == 0) {
                LoadText(element, owner);
            } else if (fn_8011D7F8(type.c_str(), "Polygon") == 0) {
                LoadPolygon(element, owner);
            } else if (fn_8011D7F8(type.c_str(), "Group") == 0) {
                LoadGroup(element, owner);
            } else if (fn_8011D7F8(type.c_str(), "Movie") == 0) {
                LoadMovie(element, owner);
            } else if (fn_8011D7F8(type.c_str(), "Pure3dObject") == 0) {
                LoadPure3dObject(element, owner);
            }
            delete element;
            i++;
            element = elements->GetChild(i);
        }
        delete elements;
    }
}

// 0x8010EA3C
void FeProjectLoader::LoadGroup(XMLTree* node, FeOwner* owner) {
    FeStringBuffer name;
    node->GetAttribute("name", name);
    int unused2; // stack padding in the original frame
    FeGroup* group = dynamic_cast<FeGroup*>(owner->GetGroup(name.c_str()));
    if (group == 0) {
        group = owner->AddGroup(name.GetBuffer());
    } else {
        group->fn_80107E04();
    }
    int alpha;
    int unused; // stack padding in the original frame
    node->GetAttribute("Alpha", alpha);
    group->SetAlpha(alpha / 256.0f);
    LoadDrawingElements(node, group);
}

// 0x8010EB4C
void FeProjectLoader::LoadPolygon(XMLTree* node, FeOwner* owner) {
    FeStringBuffer name;
    int unused[2]; // frame filler
    node->GetAttribute("name", name);
    XMLTree* vertexes = node->GetChildren("Vertexes");
    bool existing = false;
    FePolygon* polygon = dynamic_cast<FePolygon*>(owner->GetPolygon(name.c_str()));
    if (polygon == 0) {
        polygon = owner->AddPolygon(name.GetBuffer());
    } else {
        polygon->fn_80107E04();
        existing = true;
    }
    int i = 0;
    XMLTree* vertex = vertexes->GetChild(0);
    while (vertex) {
        vertex->Find("Position");
        int x;
        int y;
        vertex->GetAttribute("x", x);
        vertex->GetAttribute("y", y);
        polygon->SetVertexLocationValue(i, x, y);
        vertex->Find("Colour");
        int red;
        int green;
        int blue;
        vertex->GetAttribute("red", red);
        vertex->GetAttribute("green", green);
        vertex->GetAttribute("blue", blue);
        polygon->SetVertexColourValue(i, red, green, blue);
        int alpha;
        vertex->GetAttribute("alpha", alpha);
        polygon->SetVertexAlphaValue(i, alpha / 255.0f);
        delete vertex;
        i++;
        vertex = vertexes->GetChild(i);
    }
    polygon->SetNumOfVertices(i);
    if (existing) {
        polygon->Refresh();
    }
    delete vertexes;
}

// 0x8010EDA4
// NONMATCHING: 4-byte gaps in the stack frame next to the string locals (unidentified locals); scheduling around GetChildren("Images")
void FeProjectLoader::LoadSprite(XMLTree* node, FeOwner* owner) {
    FeStringBuffer type;
    node->GetName(type);
    FeStringBuffer name;
    node->GetAttribute("name", name);
    node->Find("Position");
    int x;
    int y;
    node->GetAttribute("x", x);
    node->GetAttribute("y", y);
    FeSprite* sprite = dynamic_cast<FeSprite*>(owner->GetSprite(name.c_str()));
    bool existing = false;
    if (sprite == 0) {
        sprite = owner->AddSprite(name.GetBuffer(), x, y);
    } else {
        sprite->fn_80107E04();
        existing = true;
    }
    node->Find("Colour");
    int red;
    int green;
    int blue;
    int alpha;
    node->GetAttribute("red", red);
    node->GetAttribute("green", green);
    node->GetAttribute("blue", blue);
    node->GetAttribute("alpha", alpha);
    sprite->fn_80108264(MakeColour(red, green, blue, alpha));
    node->Find("Dimension");
    int width;
    int height;
    node->GetAttribute("width", width);
    node->GetAttribute("height", height);
    sprite->SetBoundingBoxSize(width, height);
    node->Find("Justification");
    FeStringBuffer justification;
    node->GetAttribute("vertical", justification);
    sprite->SetVerticalJustification(fn_8011DD98(justification.c_str()));
    node->GetAttribute("horizontal", justification);
    sprite->SetHorizontalJustification(fn_8011DD98(justification.c_str()));
    if (!existing) {
        if (fn_8011D7F8(type.c_str(), "Sprite") == 0) {
            node->Find("Image");
            FeStringBuffer image;
            node->GetAttribute("name", image);
            FePage* page = dynamic_cast<FePage*>(m_pages->Current());
            sprite->AddImage(page->GetImage(image.c_str()));
        } else {
            XMLTree* images = node->GetChildren("Images");
            int i = 0;
            FePage* page = dynamic_cast<FePage*>(m_pages->Current());
            while (images->Select(i)) {
                FeStringBuffer image;
                images->GetAttribute("name", image);
                sprite->AddImage(page->GetImage(image.c_str()));
                i++;
            }
            delete images;
        }
    }
    if (existing) {
        sprite->Refresh();
    }
}

// 0x8010F18C
// NONMATCHING: 4-byte gaps in the stack frame next to the string locals (unidentified locals)
void FeProjectLoader::LoadText(XMLTree* node, FeOwner* owner) {
    FeStringBuffer type;
    node->GetName(type);
    FeStringBuffer name;
    int unused; // stack padding in the original frame
    node->GetAttribute("name", name);
    node->Find("Position");
    int x;
    int y;
    node->GetAttribute("x", x);
    node->GetAttribute("y", y);
    FeText* text = dynamic_cast<FeText*>(owner->GetText(name.c_str()));
    bool existing = false;
    if (text == 0) {
        text = owner->AddText(name.GetBuffer(), x, y);
    } else {
        text->fn_80107E04();
        existing = true;
    }
    node->Find("Dimension");
    int width;
    int height;
    node->GetAttribute("width", width);
    node->GetAttribute("height", height);
    text->SetBoundingBoxSize(width, height);
    node->Find("Justification");
    FeStringBuffer justification;
    node->GetAttribute("vertical", justification);
    text->SetVerticalJustification(fn_8011DD98(justification.c_str()));
    node->GetAttribute("horizontal", justification);
    text->SetHorizontalJustification(fn_8011DD98(justification.c_str()));
    node->Find("TextStyle");
    FeStringBuffer textStyle;
    node->GetAttribute("name", textStyle);
    FePage* page = dynamic_cast<FePage*>(m_pages->Current());
    text->SetTextStyle(page->GetTextStyle(textStyle.c_str()));
    if (existing) {
        text->fn_8010B620();
    }
    if (fn_8011D7F8(type.c_str(), "Text") == 0) {
        node->Find("String");
        FeStringBuffer textBible;
        if (node->GetAttribute("textBible", textBible) == 0) {
            FeStringBuffer string;
            node->GetAttribute("hardCodedString", string);
            text->AddHardCodedString(string.c_str());
        } else {
            FeStringBuffer stringId;
            node->GetAttribute("stringId", stringId);
            int bible = page->GetTextBible(textBible.c_str());
            text->AddTextBibleString(bible, stringId.c_str());
        }
    } else {
        XMLTree* strings = node->GetChildren("Strings");
        int i = 0;
        while (strings->Select(i)) {
            FeStringBuffer textBible;
            if (strings->GetAttribute("textBible", textBible) == 0) {
                FeStringBuffer string;
                strings->GetAttribute("hardCodedString", string);
                text->AddHardCodedString(string.c_str());
            } else {
                FeStringBuffer stringId;
                strings->GetAttribute("stringId", stringId);
                int bible = page->GetTextBible(textBible.c_str());
                text->AddTextBibleString(bible, stringId.c_str());
            }
            i++;
        }
        delete strings;
    }
    if (existing) {
        text->Refresh();
    }
}

// 0x8010F600
// NONMATCHING: 4-byte gaps in the stack frame next to the string locals (unidentified locals); register allocation differs
void FeProjectLoader::LoadMovie(XMLTree* node, FeOwner* owner) {
    FeStringBuffer name;
    node->GetAttribute("name", name);
    node->Find("Position");
    int x;
    int unused; // stack padding in the original frame
    int y;
    node->GetAttribute("x", x);
    node->GetAttribute("y", y);
    FeMovie* movie = dynamic_cast<FeMovie*>(owner->GetMovie(name.c_str()));
    bool existing = false;
    if (movie == 0) {
        movie = owner->AddMovie(name.GetBuffer(), x, y);
    } else {
        movie->fn_80107E04();
        existing = true;
    }
    node->Find("Dimension");
    int width;
    int height;
    node->GetAttribute("width", width);
    node->GetAttribute("height", height);
    movie->SetBoundingBoxSize(width, height);
    node->Find("Justification");
    FeStringBuffer justification;
    node->GetAttribute("vertical", justification);
    movie->SetVerticalJustification(fn_8011DD98(justification.c_str()));
    node->GetAttribute("horizontal", justification);
    movie->SetHorizontalJustification(fn_8011DD98(justification.c_str()));
    if (!existing) {
        node->Find("MovieClip");
        FeStringBuffer movieClip;
        int unused; // stack padding in the original frame
        node->GetAttribute("name", movieClip);
        FePage* page = dynamic_cast<FePage*>(m_pages->Current());
        movie->fn_80109AEC(page->GetMovieClip(movieClip.c_str()));
    }
    if (existing) {
        movie->Refresh();
    }
}

// 0x8010F85C
// NONMATCHING: 4-byte gaps in the stack frame next to the string locals (unidentified locals); register allocation differs
void FeProjectLoader::LoadPure3dObject(XMLTree* node, FeOwner* owner) {
    FeStringBuffer name;
    node->GetAttribute("name", name);
    node->Find("Position");
    int x;
    int y;
    int unused; // stack padding in the original frame
    node->GetAttribute("x", x);
    node->GetAttribute("y", y);
    FePure3dObject* object = dynamic_cast<FePure3dObject*>(owner->GetPure3dObject(name.c_str()));
    bool existing = false;
    if (object == 0) {
        object = owner->AddPure3dObject(name.GetBuffer(), x, y);
    } else {
        object->fn_80107E04();
        existing = true;
    }
    node->Find("Dimension");
    int width;
    int height;
    node->GetAttribute("width", width);
    node->GetAttribute("height", height);
    object->SetBoundingBoxSize(width, height);
    node->Find("Justification");
    FeStringBuffer justification;
    node->GetAttribute("vertical", justification);
    object->SetVerticalJustification(fn_8011DD98(justification.c_str()));
    node->GetAttribute("horizontal", justification);
    object->SetHorizontalJustification(fn_8011DD98(justification.c_str()));
    if (!existing) {
        node->Find("Pure3dFile");
        FeStringBuffer file;
        int unused; // stack padding in the original frame
        node->GetAttribute("name", file);
        FePage* page = dynamic_cast<FePage*>(m_pages->Current());
        object->AddPure3dFile(page->GetPure3dFile(file.c_str()));
    }
    if (existing) {
        object->Refresh();
    }
}

// 0x8010FAB8
void FeProjectLoader::LoadPage(FePage* page) {
    FeStringBuffer filename(m_project->m_dir.c_str());
    filename.Append(m_project->m_unk44.c_str());
    filename.Append(page->GetFileName());
    m_state = LOADING_PAGES;
    m_loader->LoadFile(filename.c_str(), this);
}

// 0x8010FB5C
// NONMATCHING: 4-byte gaps in the stack frame next to the string locals (unidentified locals)
void FeProjectLoader::OnScreenLoaded(int size, char* buffer) {
    XMLTree document;
    document.Parse(buffer, size, "Screen");
    FeStringBuffer file;
    XMLTree* pages = document.GetChildren("Pages");
    int i = 0;
    while (pages->Select(i)) {
        pages->GetAttribute("File", file);
        bool exported;
        if (pages->GetAttribute("export", exported) && exported) {
            FeScreen* screen = dynamic_cast<FeScreen*>(m_screens->Current());
            if (screen) {
                screen->AddPage(file.GetBuffer());
            }
        }
        i++;
    }
    delete pages;
    FeScreen* next = dynamic_cast<FeScreen*>(m_screens->Next());
    if (next == 0) {
        delete m_screens;
        m_screens = 0;
        m_pages = new (lbl_802A4D4C) tLinearTableIterator(m_project->m_pages);
        FePage* page = dynamic_cast<FePage*>(m_pages->First());
        if (page) {
            LoadPage(page);
        }
    } else {
        LoadScreen(next);
    }
}

// 0x8010FD8C
void FeProjectLoader::LoadScreen(FeScreen* screen) {
    FeStringBuffer filename(m_project->m_dir.c_str());
    filename.Append(m_project->m_unk74.c_str());
    filename.Append(screen->GetFileName());
    m_state = LOADING_SCREENS;
    m_loader->LoadFile(filename.c_str(), this);
}

// 0x8010FE30
// NONMATCHING: 4-byte gaps in the stack frame next to the string locals (unidentified locals)
void FeProjectLoader::LoadProject(char* buffer, int size) {
    XMLTree document;
    document.Parse(buffer, size, "Project");
    FeStringBuffer value;
    if (document.Find("ResourcePath") && document.GetAttribute("value", value)) {
        m_project->LoadResourceFile(value.GetBuffer());
    }
    if (document.Find("ScreenPath") && document.GetAttribute("value", value)) {
        m_project->SetString74(value.GetBuffer());
    }
    if (document.Find("PagePath") && document.GetAttribute("value", value)) {
        m_project->SetString44(value.GetBuffer());
    }
    int width;
    int height;
    if (document.Find("Resolution") && document.GetAttribute("width", width) &&
        document.GetAttribute("height", height)) {
        Singleton<FeScreenResolution>::s_instance->SetResolution(width, height);
    }
    XMLTree* screens = document.GetChildren("Screens");
    int i = 0;
    FeStringBuffer file;
    while (screens->Select(i)) {
        screens->GetAttribute("File", file);
        m_project->AddScreen(file.GetBuffer());
        i++;
    }
    delete screens;
}

// 0x80110040
// NONMATCHING: 4-byte gaps in the stack frame next to the string locals (unidentified locals); SetFilename uses the other copy of the file pointer
void FeProjectLoader::OnProjectLoaded(int size, char* buffer) {
    if (m_isPure3dFile == 0) {
        LoadProject(buffer, size);
        m_screens = new (lbl_802A4D4C) tLinearTableIterator(m_project->m_children);
        LoadScreen(dynamic_cast<FeScreen*>(m_screens->First()));
    } else {
        tFileMem* file = new tFileMem(buffer, size, false);
        file->AddRef();
        file->SetFilename(m_project->m_fullPath.c_str());
        tPlatform::Get()->GetContext()->GetLoadManager()->Load(file, 0);
        fn_8015A4C0(file);
        delete m_project;
        m_project = 0;
    }
}

// 0x801101E0
void FeProjectLoader::OnGotoScreenComplete() {
    OnResourceLoadComplete();
}

// 0x8011020C
void FeProjectLoader::SetCallback(void (*callback)(bool loading)) {
    m_callback = callback;
}

// Adjustor thunks.
// @rename 0x80110214 @4@OnResourceLoadComplete__15FeProjectLoaderFv
// @rename 0x8011021C @4@__dt__15FeProjectLoaderFv
// @rename 0x80110224 @8@OnGotoScreenComplete__15FeProjectLoaderFv
