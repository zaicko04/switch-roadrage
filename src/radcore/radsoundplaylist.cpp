// UNIT-NOTE: radcore/radsoundplaylist.cpp (play list + play list item): .text 0x801EC8EC-0x801ED048,
// .data 0x80266F78-0x80267128.
#include "radcore/radsoundutil.h"
#include "radcore/radstring.h"

extern "C" int fn_800FF94C(); // rand

class radSoundPlayListItem : public IRadSoundPlayListItem, public radRefCount {
public:
    radSoundPlayListItem();
    virtual ~radSoundPlayListItem();

    virtual void AddRef();
    virtual void Release();
    virtual void SetFileName(const char* fileName);
    virtual const char* GetFileName();
    virtual void SetTrim(float trim);
    virtual float GetTrim();

    float m_trim;               // 0x10
    ref<IRadString> m_xFileName; // 0x14
};

class radSoundPlayList : public IRadSoundPlayList, public radRefCount {
public:
    radSoundPlayList();
    virtual ~radSoundPlayList();

    virtual void AddRef();
    virtual void Release();
    virtual void AddFile(const char* fileName, float trim);
    virtual void AddItem(IRadSoundPlayListItem* item);
    virtual void Shuffle();
    virtual IRadSoundPlayListItem* GetNext();

    unsigned int m_index;           // 0x10
    ref<IRadObjectList> m_xItems;   // 0x14
};

// 0x801EC8EC
IRadSoundPlayList* radSoundPlayListCreate(radMemoryAllocator allocator) {
    return new (allocator) radSoundPlayList();
}

// 0x801EC920
radSoundPlayList::radSoundPlayList() : radRefCount(0), m_index(0) {
    IRadObjectList** ppItems = &m_xItems.m_p;
    radObjectListCreate(ppItems, m_thisAllocator);
}

// 0x801EC9B8
IRadSoundPlayListItem* radSoundPlayListItemCreate(radMemoryAllocator allocator) {
    return new (allocator) radSoundPlayListItem();
}

// 0x801EC9EC
radSoundPlayListItem::radSoundPlayListItem() : radRefCount(0), m_trim(1.0f) {
    IRadString** ppFileName = &m_xFileName.m_p;
    fn_801E29A8(ppFileName, m_thisAllocator);
}

// 0x801ECA88
void radSoundPlayListItem::AddRef() {
    radRefCount::AddRef();
}

// 0x801ECA98
void radSoundPlayListItem::Release() {
    radRefCount::Release();
}

// 0x801ECAF4
void radSoundPlayListItem::SetFileName(const char* fileName) {
    m_xFileName->Copy(fileName);
}

// 0x801ECB24
const char* radSoundPlayListItem::GetFileName() {
    return m_xFileName->GetChars();
}

// 0x801ECB54
void radSoundPlayListItem::SetTrim(float trim) {
    m_trim = trim;
}

// 0x801ECB5C
float radSoundPlayListItem::GetTrim() {
    return m_trim;
}

// 0x801ECB64
radSoundPlayListItem::~radSoundPlayListItem() {
}

// 0x801ECC1C
radSoundPlayList::~radSoundPlayList() {
}

// 0x801ECCD4
void radSoundPlayList::AddRef() {
    radRefCount::AddRef();
}

// 0x801ECCE4
void radSoundPlayList::Release() {
    radRefCount::Release();
}

// 0x801ECD40
// NONMATCHING: stack layout only (the item ref sits one slot lower in the original)
void radSoundPlayList::AddFile(const char* fileName, float trim) {
    ref<IRadSoundPlayListItem> xItem(new (m_thisAllocator) radSoundPlayListItem());
    xItem.Get()->SetFileName(fileName);
    xItem.Get()->SetTrim(trim);
    m_xItems.Get()->AddObject(xItem);
}

// 0x801ECE20
void radSoundPlayList::AddItem(IRadSoundPlayListItem* item) {
    m_xItems->AddObject(item);
}

// 0x801ECE50
// NONMATCHING: regalloc only (the picked item is copied to r28 after the argument move)
void radSoundPlayList::Shuffle() {
    ref<IRadObjectList> xShuffled;
    radObjectListCreate(&xShuffled, m_thisAllocator);
    unsigned int count = m_xItems.Get()->GetSize();
    for (unsigned int i = 0; i < count; i++) {
        IRefCount* pItem = m_xItems.Get()->GetAt(fn_800FF94C() % m_xItems->GetSize());
        xShuffled->AddObject(pItem);
        m_xItems->RemoveObject(pItem);
    }
    m_xItems = xShuffled;
}

// 0x801ECFA0
IRadSoundPlayListItem* radSoundPlayList::GetNext() {
    if (m_xItems.Get()->GetSize() != 0) {
        m_index++;
        if (m_index >= m_xItems->GetSize()) {
            m_index = 0;
        }
        return (IRadSoundPlayListItem*)m_xItems->GetAt(m_index);
    }
    return 0;
}

// @rename 0x801ED038 @4@__dt__16radSoundPlayListFv
// @rename 0x801ED040 @4@__dt__20radSoundPlayListItemFv
