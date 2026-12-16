// UNIT-NOTE: the DialogQueue TU (DialogLookUp + DialogQueue) is .text 0x80071214-0x80073470,
// .data 0x8020F5E8-0x8020F6C8, .sbss lbl_802A9078.
#include "game/DialogQueue.h"
#include "game/soundInfo.h" // ISoundInfo

extern "C" int rand();

// TODO(header): radcore memory
extern "C" void* fn_801D15B8(radMemoryAllocator allocator, unsigned int size, unsigned int align);
extern "C" void fn_801D1654(radMemoryAllocator allocator, void* p);
// end TODO(header)

#include "game/QueueItem.h"

DialogQueue* DialogQueue::s_instance;

// @rename 0x80073468 @4@fn_slot0__11DialogQueueFv

// 0x80071214
DialogLookUp::DialogLookUp(DialogFile* file, int type) : m_type(type), m_file(file), m_refCount(1) {
    m_base = (unsigned int)file;
    Relocate(file);
    m_events = m_file->m_events;
    m_count = m_file->m_count;
}

// 0x8007128C
DialogLookUp::~DialogLookUp() {
}

// 0x800712D8
void DialogLookUp::AddRef() {
    m_refCount++;
}

// 0x800712E8
void DialogLookUp::Release() {
    m_refCount--;
    if (m_refCount == 0) {
        delete this;
    }
}

// 0x80071338
int DialogLookUp::GetPriority(int id) {
    switch (id) {
    case 8: case 9: case 10:
        return 7;
    case 11: case 13: case 14:
        return 6;
    case 15:
        return 5;
    case 12:
        return 4;
    case 238: case 239: case 240:
        return 3;
    case 1: case 20: case 21: case 22: case 23: case 24: case 25: case 26: case 27: case 29:
    case 30: case 31: case 32: case 33: case 34: case 35: case 36: case 37: case 38: case 41:
    case 42: case 43: case 44: case 45: case 46: case 47: case 48: case 49: case 50: case 52:
    case 53: case 54: case 55: case 56: case 57: case 58: case 59: case 60: case 61: case 62:
    case 63: case 64: case 65: case 66: case 67: case 68: case 69: case 71: case 72: case 73:
    case 74: case 75: case 76: case 77: case 78: case 82: case 83: case 84: case 85: case 86:
    case 87: case 88: case 89: case 90: case 91: case 92: case 93: case 94: case 96: case 97:
    case 98: case 99: case 101: case 102: case 103: case 104: case 105: case 106: case 107:
    case 108: case 109: case 110: case 111: case 112: case 113: case 114: case 117: case 118:
    case 119: case 121: case 122: case 123: case 124: case 126: case 127: case 128: case 129:
    case 130: case 132: case 133: case 134: case 135: case 136: case 137: case 138: case 140:
    case 141: case 142: case 143: case 146: case 147: case 148: case 149: case 150: case 151:
    case 152: case 153: case 154: case 155: case 156: case 158: case 159: case 160: case 161:
    case 162: case 163: case 164: case 166: case 167: case 168: case 169: case 170: case 171:
    case 172: case 173: case 174: case 176: case 177: case 180: case 181: case 182: case 185:
    case 188: case 189: case 190: case 192: case 193: case 194: case 196: case 197: case 198:
    case 201: case 203: case 204: case 205: case 206: case 211: case 212: case 213: case 214:
    case 215: case 216: case 217: case 218: case 219: case 220: case 221: case 222: case 223:
    case 224: case 225: case 226: case 227: case 228: case 229: case 230: case 231: case 232:
    case 233: case 234: case 235: case 236: case 237: case 276: case 277: case 278: case 279:
    case 280: case 281: case 282: case 283: case 284: case 285: case 286: case 287: case 288:
    case 289: case 290: case 291: case 292: case 293: case 294: case 295: case 296: case 297:
    case 298: case 299: case 300: case 301: case 302: case 303: case 304: case 305: case 306:
    case 307: case 308: case 309: case 310: case 311: case 312: case 313: case 314: case 315:
    case 316: case 317: case 318: case 319: case 320: case 321: case 322: case 323: case 324:
    case 325: case 326: case 327: case 328: case 329: case 330: case 331: case 332: case 333:
    case 334: case 335: case 336: case 337: case 338: case 339: case 340: case 341: case 342:
    case 343: case 344: case 345: case 346: case 347: case 348: case 349: case 350: case 351:
    case 352: case 353: case 354: case 355: case 356: case 357: case 358: case 359: case 360:
    case 361: case 362: case 363: case 364: case 365: case 366: case 367: case 368: case 369:
    case 370: case 371: case 372: case 373: case 374: case 375: case 376: case 377: case 378:
    case 379: case 380: case 381: case 382: case 383: case 384: case 385: case 386: case 387:
    case 388: case 389: case 390: case 391: case 392: case 393: case 394: case 395: case 396:
    case 397: case 398: case 399: case 400: case 401: case 402: case 403: case 404: case 405:
    case 406: case 407: case 408: case 409: case 410: case 411: case 412: case 413: case 414:
    case 415: case 416: case 417: case 418: case 419: case 420: case 421: case 422: case 423:
    case 424: case 425: case 426: case 427: case 428: case 429: case 430: case 431: case 432:
    case 433: case 434: case 435: case 436: case 437: case 438: case 439: case 440: case 441:
    case 442: case 443: case 444: case 445: case 446: case 447: case 448: case 449: case 450:
    case 451: case 452: case 453: case 454: case 455: case 456: case 457: case 458: case 459:
    case 460: case 461: case 462: case 463: case 464: case 465: case 466: case 467: case 468:
    case 469: case 470: case 471: case 472: case 473: case 474: case 475: case 476: case 477:
    case 478: case 479: case 480: case 481: case 482: case 483: case 484: case 485: case 486:
    case 487: case 488: case 489: case 490: case 491: case 492: case 493: case 494: case 495:
    case 496: case 497: case 498: case 499: case 500: case 501: case 502: case 503: case 504:
    case 505: case 506: case 507: case 508: case 509: case 510: case 511: case 512: case 513:
    case 514: case 515: case 516: case 517: case 518: case 519: case 520: case 521: case 522:
    case 523: case 524: case 525: case 526: case 527: case 528: case 529: case 530: case 531:
    case 532: case 533: case 534: case 535: case 536: case 537: case 538: case 539: case 540:
    case 541: case 542: case 543: case 544: case 545: case 546: case 547: case 548: case 549:
    case 550: case 551: case 552: case 553: case 554: case 555:
        return 2;
    default:
        return 1;
    }
}

// 0x80071540
bool DialogLookUp::PickLine(int id, unsigned int* file, unsigned int* volume, DialogLine** line) {
    DialogEvent* event = m_events;
    if (event == 0) {
        return false;
    }
    for (unsigned int i = 0; i < m_count; i++) {
        if (event->m_id == id) {
            if (event->m_left == 0) {
                for (unsigned int j = 0; j < event->m_count; j++) {
                    event->m_lines[j].m_used = 0;
                }
                event->m_left = event->m_count;
                event->m_last = -1;
            }
            int index = 0;
            if (event->m_left >= 1) {
                unsigned int tries = 0;
                do {
                    index = rand() % event->m_count;
                    if (++tries > 100) {
                        index = 0;
                        break;
                    }
                } while (index == event->m_last || event->m_lines[index].m_used != 0);
            }
            DialogLine* l = &event->m_lines[index];
            l->m_used = 1;
            *file = l->m_file;
            *volume = l->m_volume;
            *line = l;
            event->m_last = index;
            event->m_left--;
            return true;
        }
        event++;
    }
    return false;
}

// 0x80071690
bool DialogLookUp::GetLine(int id, unsigned int* file, unsigned int* volume, unsigned int index, DialogLine** line) {
    DialogEvent* event = m_events;
    if (event != 0) {
        for (unsigned int i = 0; i < m_count; i++) {
            if (event->m_id == id) {
                DialogLine* l = event->m_lines;
                if (index < event->m_count) {
                    l += index;
                    *file = l->m_file;
                    *volume = l->m_volume;
                    *line = l;
                    return true;
                }
            }
            event++;
        }
    }
    return false;
}

// 0x80071700
bool DialogLookUp::PickLinePair(int id, unsigned int* file1, unsigned int* file2, unsigned int* volume1,
                                unsigned int* volume2, DialogLine** line1, DialogLine** line2) {
    DialogEvent* event = m_events;
    if (event == 0) {
        return false;
    }
    for (unsigned int i = 0; i < m_count; i++) {
        if (event->m_id == id) {
            if (event->m_left == 0) {
                return false;
            }
            int index = 0;
            if (event->m_left >= 2) {
                unsigned int tries = 0;
                do {
                    index = rand() % event->m_count;
                    if (++tries > 100) {
                        index = 0;
                        break;
                    }
                } while ((index & 1) != 0 || index == event->m_last || event->m_lines[index].m_used != 0);
            }
            DialogLine* l = &event->m_lines[index];
            *file1 = l->m_file;
            *volume1 = l->m_volume;
            l->m_used = 1;
            *line1 = l;
            *file2 = l[1].m_file;
            *volume2 = l[1].m_volume;
            l[1].m_used = 1;
            *line2 = &l[1];
            event->m_left -= 2;
            return true;
        }
        event++;
    }
    return false;
}

// 0x80071848
void DialogLookUp::Relocate(DialogFile* file) {
#ifdef PORT
    // The .dlg file is the disc's big-endian image: every field of the header, the events and
    // the lines is a 32-bit word (the line offsets point at bytes), so swap them all first.
    port_swap32_array(file, 2);
    {
        DialogEvent* e = (DialogEvent*)((char*)file + (unsigned int)file->m_events);
        for (unsigned int i = 0; i < file->m_count; i++) {
            port_swap32_array(&e[i], 5);
            port_swap32_array((char*)file + (unsigned int)e[i].m_lines, 3 * e[i].m_count);
        }
    }
#endif
    if (file->m_count == 0) {
        return;
    }
    unsigned int addr = (unsigned int)file->m_events;
    addr += m_base;
    file->m_events = (DialogEvent*)addr;
    DialogEvent* event = file->m_events;
    for (unsigned int i = 0; i < file->m_count; i++, event++) {
        addr = (unsigned int)event->m_lines;
        addr += m_base;
        event->m_lines = (DialogLine*)addr;
        DialogLine* line = event->m_lines;
        for (unsigned int j = 0; j < event->m_count; j++) {
            addr = line->m_file;
            addr += m_base;
            line->m_file = addr;
            line->m_used = 0;
            line++;
        }
    }
}

#pragma dont_inline on
// 0x800718D0
bool DialogLookUp::fn_800718D0(int id, unsigned int* file, int* priority, unsigned int* volume, DialogLine** line) {
    bool found = PickLine(id, file, volume, line);
    if (found) {
        *priority = GetPriority(id);
    }
    return found;
}

// 0x80071944
bool DialogLookUp::fn_80071944(int id, unsigned int* file, int* priority, unsigned int* volume, unsigned int index,
                               DialogLine** line) {
    bool found = GetLine(id, file, volume, index, line);
    if (found) {
        *priority = GetPriority(id);
    }
    return found;
}

// 0x800719BC
bool DialogLookUp::fn_800719BC(int id, unsigned int* file1, unsigned int* file2, int* priority,
                               unsigned int* volume1, unsigned int* volume2, DialogLine** line1,
                               DialogLine** line2) {
    bool found = PickLinePair(id, file1, file2, volume1, volume2, line1, line2);
    if (found) {
        *priority = GetPriority(id);
    }
    return found;
}

#pragma dont_inline reset

// 0x80071A3C
void DialogLookUp::SetVolume(int id, unsigned int index, unsigned int volume) {
    if (volume > 127) {
        volume = 127;
    }
    DialogEvent* event = m_events;
    if (event == 0) {
        return;
    }
    for (unsigned int i = 0; i < m_count; i++) {
        if (event->m_id == id) {
            DialogLine* l = event->m_lines;
            if (index < event->m_count) {
                l += index;
                l->m_volume = volume;
                return;
            }
        }
        event++;
    }
}

// 0x80071AA0
DialogQueue::DialogQueue(radMemoryAllocator allocator)
    : m_allocator(allocator),
      m_pauseCount(0),
      m_globalSoundReady(false),
      m_duckers(0),
      m_globalSound(0),
      m_pending(0),
      m_active(0),
      m_lastLine(0),
      m_refCount(1) {
    GlobalSound::GetInstance(&m_globalSound, this, m_allocator);
    if (m_globalSoundReady) {
        Init();
    }
}

// 0x80071B50
DialogQueue::~DialogQueue() {
    PauseActive();
    if (m_duckers != 0) {
        for (unsigned int i = 0; i < m_numDuckers; i++) {
            if (m_duckers[i].m_callback != 0 && m_duckers[i].m_count != 0) {
                m_duckers[i].m_callback->UnduckVolume();
            }
        }
        fn_801D1654(0, m_duckers);
        m_duckers = 0;
    }
    fn_80072784();
    if (m_playerManager != 0) {
        m_playerManager->Release();
        m_playerManager = 0;
    }
    m_globalSound->Release();
    m_globalSound = 0;
    s_instance = 0;
}

// 0x80071C84
void DialogQueue::AddRef() {
    m_refCount++;
}

// 0x80071C94
void DialogQueue::Release() {
    m_refCount--;
    if (m_refCount == 0) {
        delete this;
    }
}

// 0x80071CE4
void DialogQueue::Add(IVoiceDialog* owner, int id, unsigned int file, unsigned int priority, unsigned int unk,
                      unsigned int volume, DialogLine* line, unsigned int serial) {
    if (MakeRoom(priority)) {
        QueueItem* item = new QueueItem(owner, id, (const char*)file, priority, unk, volume, m_allocator, (int)line, serial);
        Append(&m_pending, item);
    }
}

// 0x80071D88
void DialogQueue::Append(QueueItem** list, QueueItem* item) {
    QueueItem* last = 0;
    for (QueueItem* p = *list; p != 0; p = (QueueItem*)p->fn_80074D34()) {
        last = p;
    }
    item->fn_8007520C((int)0);
    if (last == 0 && *list != 0) {
        last = *list;
    }
    item->fn_8007527C((int)last);
    if (last != 0) {
        last->fn_8007520C((int)item);
    }
    if (*list == 0) {
        *list = item;
    }
}

// 0x80071E34
void DialogQueue::Stop(IVoiceDialog* owner, int id) {
    QueueItem* item;
    QueueItem* next;
    for (item = m_pending; item != 0; item = next) {
        next = (QueueItem*)item->fn_80074D34();
        if (owner == item->GetDialog() && id == item->GetEvent()) {
            switch (item->GetState()) {
            case 0:
            case 2:
                RemovePending(item);
                item->Release();
                break;
            case 1:
                item->SetState(6);
                break;
            }
        }
    }
    for (item = m_active; item != 0; item = next) {
        next = (QueueItem*)item->fn_80074D34();
        if (owner == item->GetDialog() && id == item->GetEvent()) {
            switch (item->GetState()) {
            case 4:
                item->fn_80075010();
                RemoveActive(item);
                break;
            case 3:
                RemoveActive(item);
                break;
            }
        }
    }
}

// 0x80071F80
void DialogQueue::StopAll(IVoiceDialog* owner) {
    QueueItem* item;
    QueueItem* next;
    for (item = m_pending; item != 0; item = next) {
        next = (QueueItem*)item->fn_80074D34();
        if (item->GetDialog() == owner) {
            RemovePending(item);
            item->Release();
        }
    }
    for (item = m_active; item != 0; item = next) {
        next = (QueueItem*)item->fn_80074D34();
        if (item->GetDialog() == owner) {
            item->fn_80075010();
            RemoveActive(item);
        }
    }
}

// 0x80072058
void DialogQueue::Clear() {
    QueueItem* item;
    QueueItem* next;
    for (item = m_pending; item != 0; item = next) {
        next = (QueueItem*)item->fn_80074D34();
        item->Release();
    }
    m_pending = 0;
    for (item = m_active; item != 0; item = next) {
        next = (QueueItem*)item->fn_80074D34();
        if (item->IsPlaying()) {
            item->fn_80075010();
        }
        item->Release();
    }
    m_active = 0;
}

// 0x80072120
void DialogQueue::Pause() {
    m_pauseCount++;
}

// 0x80072130
void DialogQueue::Unpause() {
    if (m_pauseCount != 0) {
        m_pauseCount--;
        if (m_pauseCount == 0) {
            Update();
        }
    }
}

// 0x80072170
void DialogQueue::Service() {
    fn_80072784();
    LoadPending();
    Update();
}

// 0x800721AC
void DialogQueue::DuckVolume() {
    for (unsigned int i = 0; i < m_numDuckers; i++) {
        if (m_duckers[i].m_callback != 0) {
            if (m_duckers[i].m_count == 0) {
                m_duckers[i].m_callback->DuckVolume();
            }
            m_duckers[i].m_count++;
        }
    }
}

// 0x80072248
QueueItem* DialogQueue::FindNext(IVoiceDialog* owner, QueueItem* after) {
    {
        QueueItem* item = m_pending;
        if (after != 0) {
            item = (QueueItem*)after->fn_80074D34();
        }
        while (item != 0) {
            QueueItem* next = (QueueItem*)item->fn_80074D34();
            if (owner == item->GetDialog()) {
                return item;
            }
            item = next;
        }
    }
    {
        QueueItem* item = m_active;
        if (after != 0) {
            item = (QueueItem*)after->fn_80074D34();
        }
        while (item != 0) {
            QueueItem* next = (QueueItem*)item->fn_80074D34();
            if (owner == item->GetDialog()) {
                return item;
            }
            item = next;
        }
    }
    return 0;
}

// 0x80072310
QueueItem* DialogQueue::fn_80072310(unsigned int priority, unsigned int serial) {
    for (unsigned int i = 1; i < 5; i++) {
        QueueItem* item;
        for (item = m_pending; item != 0; item = (QueueItem*)item->fn_80074D34()) {
            if (priority == (unsigned int)item->fn_80074D44()) {
                unsigned int order = item->GetIndex();
                if (order == i) {
                    unsigned int id = item->GetId();
                    if (id == serial) {
                        return 0;
                    }
                }
            }
        }
        for (item = m_active; item != 0; item = (QueueItem*)item->fn_80074D34()) {
            if (priority == (unsigned int)item->fn_80074D44()) {
                unsigned int order = item->GetIndex();
                if (order == i) {
                    unsigned int id = item->GetId();
                    if (id == serial && item->GetState() == 3) {
                        return item;
                    }
                }
            }
        }
    }
    return 0;
}

#pragma dont_inline on
// 0x8007240C
QueueItem* DialogQueue::fn_8007240C(unsigned int priority, unsigned int serial) {
    for (unsigned int i = 1; i < 5; i++) {
        for (QueueItem* item = m_pending; item != 0; item = (QueueItem*)item->fn_80074D34()) {
            if (priority == (unsigned int)item->fn_80074D44()) {
                unsigned int order = item->GetIndex();
                if (order == i) {
                    unsigned int id = item->GetId();
                    if (id == serial) {
                        return item;
                    }
                }
            }
        }
    }
    return 0;
}

#pragma dont_inline reset

// 0x800724A4
void DialogQueue::Init() {
    PlayerManager::fn_8006785C(&m_playerManager, m_allocator);
    ISoundInfo* info = 0;
    m_globalSound->FindObject((IRefCount**)&info, "SoundInfo");
    m_numDuckers = info->fn_8006C6C0();
    info->Release();
    m_duckers = (DuckEntry*)fn_801D15B8(0, m_numDuckers * sizeof(DuckEntry), 0x80);
    for (unsigned int i = 0; i < m_numDuckers; i++) {
        m_duckers[i].m_callback = 0;
        m_duckers[i].m_count = 0;
    }
}

// 0x80072574
QueueItem* DialogQueue::Find(IVoiceDialog* owner) {
    QueueItem* item = FindIn(m_pending, owner);
    if (item != 0) {
        return item;
    }
    return FindIn(m_active, owner);
}

// 0x800725D0
QueueItem* DialogQueue::FindIn(QueueItem* list, IVoiceDialog* owner) {
    for (QueueItem* item = list; item != 0; item = (QueueItem*)item->fn_80074D34()) {
        if (item->GetDialog() == owner) {
            return item;
        }
    }
    return 0;
}

inline bool DialogQueue::HasActive(IVoiceDialog* owner) {
    for (QueueItem* item = m_active; item != 0; item = (QueueItem*)item->fn_80074D34()) {
        if (item->GetDialog() == owner && item->GetState() != 6) {
            return true;
        }
    }
    return false;
}

inline bool DialogQueue::IsLoading(IVoiceDialog* owner) {
    for (QueueItem* item = m_pending; item != 0; item = (QueueItem*)item->fn_80074D34()) {
        if (item->GetDialog() == owner && item->GetState() == 1) {
            return true;
        }
    }
    return false;
}

// 0x80072638
void DialogQueue::LoadPending() {
    if (m_pending == 0) {
        return;
    }
    for (unsigned int priority = 1; priority <= 7; priority++) {
        for (QueueItem* item = m_pending; item != 0; item = (QueueItem*)item->fn_80074D34()) {
            if (item->GetState() == 0) {
                IVoiceDialog* owner = item->GetDialog();
                if (!HasActive(owner) && !IsLoading(owner)) {
                    if (fn_8007240C(priority, item->GetId()) == item) {
                        item->Prepare();
                        if (priority > 2) {
                            return;
                        }
                    }
                }
            }
        }
    }
}

// 0x80072784
void DialogQueue::fn_80072784() {
    QueueItem* item;
    QueueItem* next;
    for (item = m_active; item != 0; item = next) {
        next = (QueueItem*)item->fn_80074D34();
        if (item->GetState() == 6) {
            RemoveActive(item);
        }
    }
    for (item = m_pending; item != 0; item = next) {
        next = (QueueItem*)item->fn_80074D34();
        IVoiceDialog* owner = item->GetDialog();
        if (FindIn(m_active, owner) == 0 && FindIn(m_pending, owner) == item) {
            switch (item->GetState()) {
            case 0:
                item->Prepare();
                break;
            case 2:
                OnLoaded(owner, item->GetEvent());
                break;
            case 6:
                Remove(&m_pending, item);
                item->Release();
                break;
            }
        }
    }
    Update();
}

#pragma dont_inline on
// 0x8007290C
void DialogQueue::fn_slot0() {
    m_globalSoundReady = true;
    if (m_globalSound != 0) {
        Init();
    }
}

#pragma dont_inline reset

// 0x80072940
void DialogQueue::PauseActive() {
    for (QueueItem* item = m_active; item != 0; item = (QueueItem*)item->fn_80074D34()) {
        if (item->IsPlaying()) {
            item->SetState(5);
            item->Stop();
        }
    }
}

inline bool DialogQueue::CanPlay(QueueItem* item) {
    if (m_pauseCount != 0 && item->GetEvent() == 8) {
        return false;
    }
    return true;
}

inline bool DialogQueue::IsPlayingPriority2() {
    for (QueueItem* item = m_active; item != 0; item = (QueueItem*)item->fn_80074D34()) {
        if ((unsigned int)item->fn_80074D44() == 2 && item->GetState() == 4) {
            return true;
        }
    }
    return false;
}

inline void DialogQueue::RemoveIfActive(QueueItem* item) {
    for (QueueItem* p = m_active; p != 0; p = (QueueItem*)p->fn_80074D34()) {
        if (p == item) {
            RemoveActive(p);
            return;
        }
    }
}

// 0x800729A4
void DialogQueue::Update() {
    if (m_active == 0) {
        return;
    }
    for (unsigned int priority = 1; priority <= 7; priority++) {
        QueueItem* next;
        for (QueueItem* item = m_active; item != 0; item = next) {
            next = (QueueItem*)item->fn_80074D34();
            switch (item->GetState()) {
            case 4:
                return;
            case 3:
                unsigned int itemPriority = (unsigned int)item->fn_80074D44();
                if (itemPriority == priority && CanPlay(item)) {
                    if (priority == 2) {
                        if (IsPlayingPriority2()) {
                            return;
                        }
                        QueueItem* first = fn_80072310(2, item->GetId());
                        if (first != 0 && first == item) {
                            if ((DialogLine*)item->fn_80074D54() == m_lastLine) {
                                RemoveIfActive(item);
                            } else {
                                m_lastLine = (DialogLine*)item->fn_80074D54();
                                item->Play();
                            }
                        }
                    } else {
                        if ((DialogLine*)item->fn_80074D54() == m_lastLine) {
                            RemoveIfActive(item);
                        } else {
                            m_lastLine = (DialogLine*)item->fn_80074D54();
                            item->Play();
                            return;
                        }
                    }
                }
                break;
            }
        }
    }
    unsigned int count = 0;
    for (QueueItem* item = m_active; item != 0; item = (QueueItem*)item->fn_80074D34()) {
        if (item->GetState() == 3) {
            count++;
        }
    }
    if (count != 0) {
        ISoundInfo* info = 0;
        m_globalSound->FindObject((IRefCount**)&info, "SoundInfo");
        unsigned int max = info->fn_8006C6A8();
        info->Release();
        if (count >= max) {
            Clear();
        }
    }
}

// 0x80072C40
void DialogQueue::AddDuckCallback(DuckVolumeCallback* callback) {
    for (unsigned int i = 0; i < m_numDuckers; i++) {
        if (m_duckers[i].m_callback == 0) {
            m_duckers[i].m_callback = callback;
            return;
        }
    }
}

// 0x80072C84
void DialogQueue::RemovePending(QueueItem* item) {
    Remove(&m_pending, item);
}

// 0x80072CAC
void DialogQueue::RemoveActive(QueueItem* item) {
    Remove(&m_active, item);
    item->Release();
}

// 0x80072CF4
void DialogQueue::Remove(QueueItem** list, QueueItem* item) {
    QueueItem* p = *list;
    while (p != 0) {
        QueueItem* cur = p;
        p = (QueueItem*)p->fn_80074D34();
        if (cur == item) {
            QueueItem* prev = (QueueItem*)item->fn_80074D3C();
            if (prev != 0) {
                prev->fn_8007520C((int)p);
            }
            if (p != 0) {
                p->fn_8007527C((int)prev);
            }
            if (*list == item) {
                *list = p;
            }
            return;
        }
    }
}

// 0x80072DA0
void DialogQueue::UnduckVolume() {
    for (unsigned int i = 0; i < m_numDuckers; i++) {
        if (m_duckers[i].m_callback != 0) {
            m_duckers[i].m_count--;
            if (m_duckers[i].m_count == 0) {
                m_duckers[i].m_callback->UnduckVolume();
            }
        }
    }
}

// 0x80072E40
void DialogQueue::fn_80072E40(IVoiceDialog* owner, float x, float y, float z) {
    QueueItem* item = 0;
    do {
        item = FindNext(owner, item);
        if (item != 0) {
            item->SetPosition(x, y, z);
        }
    } while (item != 0);
}

// 0x80072ED8
void DialogQueue::fn_80072ED8(IVoiceDialog* owner, float x, float y, float z) {
    QueueItem* item = 0;
    do {
        item = FindNext(owner, item);
        if (item != 0) {
            item->SetVelocity(x, y, z);
        }
    } while (item != 0);
}

// 0x80072F70
void DialogQueue::fn_80072F70(IVoiceDialog* owner, float x, float y, float z) {
    QueueItem* item = 0;
    do {
        item = FindNext(owner, item);
        if (item != 0) {
            item->SetOrientation(x, y, z);
        }
    } while (item != 0);
}

// 0x80073008
void DialogQueue::fn_80073008(IVoiceDialog* owner, float x, float y, float z) {
    QueueItem* item = 0;
    do {
        item = FindNext(owner, item);
        if (item != 0) {
            item->SetUp(x, y, z);
        }
    } while (item != 0);
}

// 0x800730A0
bool DialogQueue::MakeRoom(unsigned int priority) {
    if (priority <= 2) {
        return true;
    }
    if (m_pending == 0 && m_active == 0) {
        return true;
    }
    QueueItem* item;
    for (item = m_pending; item != 0; item = (QueueItem*)item->fn_80074D34()) {
        if (priority < (unsigned int)item->fn_80074D44()) {
            StopAll(item->GetDialog());
            return true;
        }
    }
    for (item = m_active; item != 0; item = (QueueItem*)item->fn_80074D34()) {
        if (priority < (unsigned int)item->fn_80074D44() && item->GetState() == 3) {
            RemoveActive(item);
            return true;
        }
    }
    return false;
}

// 0x800731C0
void DialogQueue::ResumeActive() {
    for (QueueItem* item = m_active; item != 0; item = (QueueItem*)item->fn_80074D34()) {
        if (item->GetState() == 5 && CanPlay(item)) {
            item->Play();
        }
    }
}

// 0x80073254
void DialogQueue::RemoveDuckCallback(DuckVolumeCallback* callback) {
    for (unsigned int i = 0; i < m_numDuckers; i++) {
        if (callback == m_duckers[i].m_callback) {
            m_duckers[i].m_callback = 0;
            return;
        }
    }
}

// 0x8007329C
void DialogQueue::OnLoaded(IVoiceDialog* owner, int id) {
    QueueItem* next;
    for (QueueItem* item = m_pending; item != 0; item = next) {
        next = (QueueItem*)item->fn_80074D34();
        if (owner == item->GetDialog() && id == item->GetEvent()) {
            switch (item->GetState()) {
            case 0:
            case 1:
                item->fn_80075150();
                break;
            case 2:
                RemovePending(item);
                Append(&m_active, item);
                item->SetState(3);
                break;
            }
        }
    }
    Update();
}

// 0x8007336C
bool DialogQueue::GetStreamPlayer(IRadSoundStreamPlayer** out) {
    *out = 0;
    m_playerManager->fn_8006744C(out, 1);
    bool ok = true;
    if (*out == 0) {
        ok = false;
    }
    return ok;
}

// 0x800733BC
void DialogQueue::ReleaseStreamPlayer(IRadSoundStreamPlayer* player) {
    m_playerManager->fn_800670B0(player);
}

// 0x800733E0
void DialogQueue::GetInstance(DialogQueue** out, radMemoryAllocator allocator) {
    if (s_instance == 0) {
        s_instance = new DialogQueue(allocator);
    } else {
        s_instance->AddRef();
    }
    *out = s_instance;
}
