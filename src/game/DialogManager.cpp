// The DialogManager TU: .text 0x8008DB0C-0x8008F350, .data 0x80212840-0x8021311F.
// UNIT-NOTE: game/DialogManager_2.cpp (0x8008F1CC-0x8008F350) holds this TU's weak functions
// (the Task thunks, the inline dialog destination table setup and the inline Task methods); it
// #includes this file.
#include "game/DialogManager.h"
#include "game/CGameSettings.h"
#include "game/Pedestrian.h"
#include "game/VehicleDB.h"
#include "game/CharacterDB.h"

extern "C" int sprintf(char* buf, const char* fmt, ...);

#include "game/passengerDialog.h"  // IPassengerDialog, IVoiceDialog
#include "game/pedestrianDialog.h" // IPedestrianDialog
inline void SetPosition(IPassengerDialog* dialog, const rmt::Vector& pos) {
    dialog->vf5C(pos.x, pos.y, pos.z);
}
inline void SetPosition(IPedestrianDialog* dialog, const rmt::Vector& pos) {
    dialog->vf3C(pos.x, pos.y, pos.z);
}

#include "game/voiceDialogManager.h"

// TODO(header): Passenger (game/Passenger.h). Its slot 0xA8 (StartDialog) is declared without
// the event the DialogManager passes, OnDialogEvent without the event data / user data, and
// m_dialog (0x148) as PassengerVoice.
// Passenger.h declares StartDialog() without its event argument (slot 0xA8); this view
// carries the real signature.
class PassengerVTableView {
public:
    virtual void vf08() = 0;
#ifdef PORT
    virtual void port_dtor_slot_vf08() = 0; // GCC's second destructor slot
#endif
    virtual void vf0C() = 0;
    virtual void vf10() = 0;
    virtual void vf14() = 0;
    virtual void vf18() = 0;
    virtual void vf1C() = 0;
    virtual void vf20() = 0;
    virtual void vf24() = 0;
    virtual void vf28() = 0;
    virtual void vf2C() = 0;
    virtual void vf30() = 0;
    virtual void vf34() = 0;
    virtual void vf38() = 0;
    virtual void vf3C() = 0;
    virtual void vf40() = 0;
    virtual void vf44() = 0;
    virtual void vf48() = 0;
    virtual void vf4C() = 0;
    virtual void vf50() = 0;
    virtual void vf54() = 0;
    virtual void vf58() = 0;
    virtual void vf5C() = 0;
    virtual void vf60() = 0;
    virtual void vf64() = 0;
    virtual void vf68() = 0;
    virtual void vf6C() = 0;
    virtual void vf70() = 0;
    virtual void vf74() = 0;
    virtual void vf78() = 0;
    virtual void vf7C() = 0;
    virtual void vf80() = 0;
    virtual void vf84() = 0;
    virtual void vf88() = 0;
    virtual void vf8C() = 0;
    virtual void vf90() = 0;
    virtual void vf94() = 0;
    virtual void vf98() = 0;
    virtual void vf9C() = 0;
    virtual void vfA0() = 0;
    virtual void vfA4() = 0;
    virtual void StartDialog(int event) = 0; // 0xA8
};
inline void CallStartDialog(Passenger* passenger, int event) {
    ((PassengerVTableView*)passenger)->StartDialog(event);
}
extern "C" void OnDialogEvent__9PassengerFi(Passenger* passenger, int id, void* data,
                                            unsigned int userData);
inline IPassengerDialog* GetDialog(Passenger* passenger) {
    return (IPassengerDialog*)passenger->m_dialog;
}
// end TODO(header)

// TODO(header): Mission / DestructionMission (game missions; RTTI only)
class Mission : public tEntity, public EventListener {};
class DestructionMission : public Mission {};
// end TODO(header)

// TODO(header): TripManager (lbl_8026A434), CTF manager (lbl_8026A4B8)
struct TripManager {
    unsigned char m_pad0[0x28];
    int m_unk28; // 0x28
    unsigned char m_pad2C[0x58];
};
extern "C" TripManager lbl_8026A434;
extern "C" Passenger* fn_8009A1BC(TripManager* self); // the current passenger
extern "C" int fn_8009A264(TripManager* self);        // the player carrying it
struct CtfManager {
    unsigned char m_pad0[0x40];
    int m_unk40; // 0x40 the player holding the passenger
    unsigned char m_pad44[0x3C];
};
extern "C" CtfManager lbl_8026A4B8;
extern "C" Passenger* fn_8009B1A0(CtfManager* self);
// end TODO(header)

// TODO(header): the players (lbl_8026AA48, stride 0x30) and their vehicles' sound objects
struct DialogVehicleSound;
extern "C" void fn_800AE2E4(DialogVehicleSound* self, IVoiceDialog* dialog, int event);
extern "C" void fn_800AE2E8(DialogVehicleSound* self, IVoiceDialog* dialog);
struct DialogVehicle {
    unsigned char m_pad0[0x120];
    DialogVehicleSound* m_sound; // 0x120
    DialogVehicleSound* GetSound() { return m_sound; }
};
struct DialogPlayer {
    unsigned char m_pad0[0xC];
    DialogVehicle* m_vehicle; // 0xC
    unsigned char m_pad10[0x20];
    DialogVehicle* GetVehicle() { return m_vehicle; }
};
extern "C" DialogPlayer lbl_8026AA48[2];
// end TODO(header)

// TODO(header): event 43's data (0x114: a player index)
struct DialogEvent43 {
    unsigned char m_pad0[0x114];
    int m_player; // 0x114
};
// end TODO(header)

// TODO(header): DBLoader (game/DBLoader.h; its Task block clashes with the one used here)
class DBLoader {
public:
    VehicleDB* GetVehiclePtr(int pos);
    CharacterDB* GetCharacterDBPtr(int pos);

    unsigned char m_pad0[0x128];
};
extern "C" DBLoader lbl_8026A5A4;
// end TODO(header)

extern "C" EventManager lbl_80269D84;
extern "C" bool lbl_802A8D06; // dialog disabled

// Header-level statics seen in many game TUs (each TU has its own copy).
// TODO(header): unknown 8-byte type whose constructor sets its first word to -1
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id;     // 0x0
    int m_unk4;   // 0x4
};
// end TODO(header)
static rmt::Vector s_unkVector0(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle;
static rmt::Vector s_unkVector1(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector2(0.0f, 0.0f, 0.0f);

// The DialogDestinationLookupTable: the dialog event said when a passenger is dropped off at
// a destination.
struct DialogDestination {
    int m_dropoff; // 0x0
    int m_event;   // 0x4
};

static DialogDestination s_dialogDestinations[] = {
    { 1, 170 }, { 2, 73 }, { 3, 164 }, { 4, 205 }, { 5, 109 }, { 6, 50 },
    { 7, 74 }, { 8, 42 }, { 9, 162 }, { 11, 157 }, { 12, 118 }, { 13, 121 },
    { 14, 135 }, { 15, 28 }, { 16, 65 }, { 17, 32 }, { 18, 105 }, { 19, 34 },
    { 20, 173 }, { 21, 204 }, { 22, 107 }, { 23, 79 }, { 24, 88 }, { 25, 126 },
    { 26, 123 }, { 101, 123 }, { 102, 103 }, { 103, 129 }, { 104, 110 }, { 105, 31 },
    { 106, 37 }, { 107, 70 }, { 108, 83 }, { 109, 163 }, { 110, 139 }, { 111, 182 },
    { 112, 138 }, { 113, 107 }, { 115, 124 }, { 116, 119 }, { 117, 84 }, { 118, 131 },
    { 119, 193 }, { 120, 46 }, { 121, 86 }, { 123, 137 }, { 124, 51 }, { 125, 114 },
    { 126, 122 }, { 127, 69 }, { 128, 165 }, { 129, 67 }, { 130, 76 }, { 132, 200 },
    { 133, 38 }, { 134, 78 }, { 136, 92 }, { 137, 190 }, { 138, 32 }, { 201, 181 },
    { 202, 40 }, { 203, 198 }, { 204, 62 }, { 205, 93 }, { 206, 104 }, { 207, 100 },
    { 208, 159 }, { 209, 99 }, { 210, 190 }, { 211, 120 }, { 212, 138 }, { 213, 110 },
    { 301, 151 }, { 302, 155 }, { 303, 147 }, { 304, 153 }, { 305, 35 }, { 306, 56 },
    { 307, 146 }, { 308, 166 }, { 310, 81 }, { 311, 110 }, { 312, 149 }, { 313, 156 },
    { 314, 150 }, { 315, 148 }, { 316, 152 }, { 317, 168 }, { 318, 154 }, { 319, 167 },
    { 320, 142 }, { 321, 159 }, { 401, 112 }, { 402, 94 }, { 403, 142 }, { 404, 166 },
    { 405, 133 }, { 406, 201 }, { 407, 57 }, { 408, 55 }, { 409, 59 }, { 410, 111 },
    { 411, 127 }, { 412, 43 }, { 413, 188 }, { 414, 54 }, { 415, 130 }, { 416, 75 },
    { 417, 58 }, { 418, 72 }, { 419, 53 }, { 420, 106 }, { 421, 171 }, { 422, 192 },
    { 423, 91 }, { 424, 169 }, { 425, 49 }, { 426, 97 }, { 427, 143 }, { 428, 140 },
    { 429, 185 }, { 430, 27 }, { 431, 203 }, { 432, 128 }, { 433, 174 }, { 434, 194 },
    { 435, 63 }, { 437, 60 }, { 438, 127 }, { 439, 52 }, { 440, 134 }, { 441, 132 },
    { 442, 41 }, { 443, 26 }, { 444, 36 }, { 445, 29 }, { 446, 45 }, { 447, 175 },
    { 448, 187 }, { 449, 197 }, { 501, 44 }, { 502, 96 }, { 503, 101 }, { 504, 48 },
    { 505, 183 }, { 506, 197 }, { 507, 80 }, { 508, 85 }, { 509, 199 }, { 510, 170 },
    { 511, 143 }, { -1, -1 },
};
static int s_numDialogDestinations = -1;
static const char s_designer[] = "Joe McGinn";

inline bool InitDialogDestinations();

inline int GetDialogEvent(unsigned int dropoff) {
    if (s_numDialogDestinations == -1) {
        InitDialogDestinations();
    }
    int i;
    int event = -1;
    for (i = 0; i < s_numDialogDestinations; i++) {
        if (dropoff == s_dialogDestinations[i].m_dropoff) {
            event = s_dialogDestinations[i].m_event;
            break;
        }
    }
    return event;
}

// 0x8008DB0C
// NONMATCHING: the target's frame is 8 bytes larger (0x20 vs 0x18); code otherwise identical
DialogManager::DialogManager() {
    m_manager = 0;
    m_lastTime = 0;
    m_drivers[0] = 0;
    m_drivers[1] = 0;
    m_drivers[2] = 0;
    m_drivers[3] = 0;
    InitDialogDestinations();
}

// (0x8008F204, emitted in DialogManager_2.cpp's range)
// NONMATCHING: the data-section base and `other` swap registers (r27/r30)
inline bool InitDialogDestinations() {
    int ids[500];
    int numIds;
    char err[256];
    char msg[256];

    s_numDialogDestinations = 0;
    for (DialogDestination* d = s_dialogDestinations; d->m_dropoff != -1; d++) {
        s_numDialogDestinations++;
    }

    DialogDestination* entry;
    int* id;
    int* other;
    int* idsStart;
    int count;
    int line;
    entry = s_dialogDestinations;
    idsStart = ids;
    id = idsStart;
    count = 0;
    line = 0;
    while (entry->m_dropoff != -1) {
        numIds = 0;
        other = idsStart;
        for (int i = 0; i < numIds; i++) {
            if (entry->m_dropoff == *other) {
                sprintf(err,
                        " Non-Fatal Error in DialogDestinationLookupTable.\nDropoffId %d appears at "
                        "Line %d and %d.\nInform designer in charge: %s\n",
                        entry->m_dropoff, count, i, s_designer);
            }
            other++;
        }
        if (count >= s_numDialogDestinations) {
            sprintf(err,
                    "Table initialized %d past allocated space of %d.  Possible memory trouncing "
                    "badness.\nInform designer in charge: %s",
                    line, s_numDialogDestinations, s_designer);
        } else {
            sprintf(msg, "Dropoff id %d assigned to DialogEvent %d.\n", entry->m_dropoff,
                    entry->m_event);
            *id = entry->m_dropoff;
            entry++;
            count++;
            id++;
        }
        line++;
    }
    return count == line;
}

// 0x8008DB84
DialogManager::~DialogManager() {
    Shutdown();
}

// 0x8008DC0C
void DialogManager::Shutdown() {
    if (m_manager) {
        m_manager->ClearDialog();
        m_manager->Release();
        m_manager = 0;
    }
    lbl_80269D84.RemoveAll(this);
}

// 0x8008DC7C
// NONMATCHING: frame 0xb8 vs 0x60 (inline temporaries not reproduced); register swaps in the
// first GetDialogEvent inline (event/i) and in case 73 (player r26 vs r25)
void DialogManager::HandleEvent(int id, void* data, unsigned int userData) {
    if (!lbl_802A8D06) {
        Passenger* passenger;
        if (lbl_80269DA4.m_unk4 == 4) {
            passenger = fn_8009B1A0(&lbl_8026A4B8);
        } else {
            passenger = fn_8009A1BC(&lbl_8026A434);
        }
        if (passenger) {
            OnDialogEvent__9PassengerFi(passenger, id, data, userData);
        }

        switch (id) {
        case 24:
        case 41: {
            Passenger* p = 0;
            if (id == 24) {
                p = fn_8009A1BC(&lbl_8026A434);
            } else if (id == 41) {
                p = fn_8009B1A0(&lbl_8026A4B8);
            }
            if (p->m_dialog) {
                int event = p->GetDestination()->m_unk10;
                event = GetDialogEvent(event);
                if (event > -1) {
                    StartPassengerDialog(p, event);
                    IVoiceDialog* driver = m_drivers[fn_8009A264(&lbl_8026A434)];
                    if (lbl_80269DA4.m_unk4 == 5) {
                        GetDialog(p)->vf38(lbl_80269DA4.fn_800183D0(), (IDriverDialog*)driver);
                        GetDialog(p)->vf40();
                    } else {
                        m_manager->StopDialog(GetDialog(p), 0xf);
                        GetDialog(p)->vf3C((IDriverDialog*)driver, event);
                        GetDialog(p)->vf44();
                    }
                }
            } else {
                StopPassengerDialog(p);
            }
            break;
        }
        case 31: {
            Passenger* p = *(Passenger**)data;
            if (p->m_dialog) {
                GetDialog(p)->vf48();
                GetDialog(p)->vf4C();
                StartPassengerDialog(p, 0xb);
            }
            break;
        }
        case 39: {
            if (lbl_80269DA4.m_unk4 == 5 && lbl_80269DA4.fn_800183D0() == 6) {
                break;
            }
            Pedestrian* ped = dynamic_cast<Pedestrian*>(*(tAIMoveableObject**)data);
            if (lbl_80269DA4.fn_8001825C() != 1 || (unsigned int)fn_80018A7C() % 3 != 0) {
                if (ped) {
                    if (Play((IVoiceDialog*)ped->m_voice, 0xc)) {
                        rmt::Vector pos = *ped->GetPosition();
                        SetPosition((IPedestrianDialog*)ped->m_voice, pos);
                        ((IPedestrianDialog*)ped->m_voice)->vf44(0.0f, 0.0f, 0.0f);
                        Queue((IVoiceDialog*)ped->m_voice, 0xc);
                    }
                }
            } else if (lbl_80269DA4.fn_8001825C() == 1) {
                if (Play(m_drivers[0], 0xc)) {
                    Queue(m_drivers[0], 0xc);
                }
            }
            break;
        }
        case 38: {
            Pedestrian* ped = *(Pedestrian**)data;
            if (Play((IVoiceDialog*)ped->m_voice, 0xc)) {
                Queue((IVoiceDialog*)ped->m_voice, 0xc);
            }
            break;
        }
        case 42: {
            int player = lbl_8026A4B8.m_unk40;
            StartDriverDialog(player, 0x13);
            if (Play(m_drivers[player], 0x13)) {
                Queue(m_drivers[player], 0x13);
            } else {
                StopDriverDialog(player);
            }
            break;
        }
        case 28: {
            if (lbl_80269DA4.m_unk4 == 5) {
                break;
            }
            Passenger* p = *(Passenger**)data;
            unsigned int rating = Passenger::GetRating();
            int numTrips = lbl_8026A434.m_unk28;
            if (rating == 2 && (unsigned int)(numTrips - 1) <= 1) {
                rating = 1;
            }
            int event = 0x17;
            if (rating == 0) {
                event = 0x15;
            } else if (rating == 1) {
                event = 0x16;
            }
            if (p->m_dialog) {
                if (GetDialogEvent(p->GetDestination()->m_unk10) > -1) {
                    GetDialog(p)->vf50(event);
                    GetDialog(p)->vf54();
                    StartPassengerDialog(p, 0x14);
                }
            }
            break;
        }
        case 33: {
            Passenger* p = *(Passenger**)data;
            StartPassengerDialog(p, 0xe);
            if (Play(GetDialog(p), 0xe)) {
                Queue(GetDialog(p), 0xe);
            } else {
                StopPassengerDialog(p);
            }
            break;
        }
        case 34: {
            Passenger* p = *(Passenger**)data;
            StartPassengerDialog(p, 0xf);
            if (Play(GetDialog(p), 0xf)) {
                rmt::Vector pos = *p->GetPosition();
                SetPosition(GetDialog(p), pos);
                GetDialog(p)->vf64(0.0f, 0.0f, 0.0f);
                Queue(GetDialog(p), 0xf);
            } else {
                StopPassengerDialog(p);
            }
            break;
        }
        case 35:
        case 36:
        case 37: {
            if (m_lastTime - fn_80018A7C() < 2500) {
                break;
            }
            m_lastTime = fn_80018A7C();
            bool usePassenger = false;
            IVoiceDialog* dialog = m_drivers[*(int*)data];
            Passenger* p = fn_8009A1BC(&lbl_8026A434);
            if (p) {
                int carrier = fn_8009A264(&lbl_8026A434);
                if (carrier == *(int*)data && (fn_80018A7C() & 3)) {
                    dialog = GetDialog(p);
                    usePassenger = true;
                }
            }
            switch (id) {
            case 35:
                if (usePassenger) {
                    StartPassengerDialog(p, 8);
                } else {
                    StartDriverDialog(*(int*)data, 8);
                }
                if (Play(dialog, 8)) {
                    Queue(dialog, 8);
                } else if (usePassenger) {
                    StopPassengerDialog(p);
                } else {
                    StopDriverDialog(*(int*)data);
                }
                break;
            case 36:
                if (usePassenger) {
                    StartPassengerDialog(p, 0xa);
                } else {
                    StartDriverDialog(*(int*)data, 0xa);
                }
                if (Play(dialog, 0xa)) {
                    Queue(dialog, 0xa);
                } else if (usePassenger) {
                    StopPassengerDialog(p);
                } else {
                    StopDriverDialog(*(int*)data);
                }
                break;
            case 37:
                if (usePassenger) {
                    StartPassengerDialog(p, 9);
                } else {
                    StartDriverDialog(*(int*)data, 9);
                }
                if (Play(dialog, 9)) {
                    Queue(dialog, 9);
                } else if (usePassenger) {
                    StopPassengerDialog(p);
                } else {
                    StopDriverDialog(*(int*)data);
                }
                break;
            }
            break;
        }
        case 43: {
            int other = ((DialogEvent43*)data)->m_player;
            int player = lbl_8026A4B8.m_unk40;
            if (fn_80018A7C() & 1) {
                StartDriverDialog(player, 4);
                if (Play(m_drivers[player], 0x11)) {
                    Queue(m_drivers[player], 0x11);
                } else {
                    StopDriverDialog(player);
                }
            } else {
                StartDriverDialog(other, 4);
                if (Play(m_drivers[other], 0x12)) {
                    Queue(m_drivers[other], 0x12);
                } else {
                    StopDriverDialog(other);
                }
            }
            break;
        }
        case 79: {
            if (dynamic_cast<DestructionMission*>(*(Mission**)data)) {
                int event = lbl_80269DA4.fn_800183D0() + 0x236;
                StartDriverDialog(0, event);
                if (Play(m_drivers[0], event)) {
                    Queue(m_drivers[0], event);
                } else {
                    StopDriverDialog(0);
                }
            }
            break;
        }
        case 80: {
            int event = lbl_80269DA4.fn_800183D0() + 0x10a;
            IVoiceDialog* dialog = m_drivers[0];
            StartDriverDialog(0, event);
            if (Play(dialog, event)) {
                Queue(dialog, event);
            } else {
                StopDriverDialog(0);
            }
            break;
        }
        case 81: {
            int event = lbl_80269DA4.fn_800183D0() + 0x100;
            IVoiceDialog* dialog = m_drivers[0];
            StartDriverDialog(0, event);
            if (Play(dialog, event)) {
                Queue(dialog, event);
            } else {
                StopDriverDialog(0);
            }
            break;
        }
        case 45:
            StartDriverDialog(*(int*)data, 4);
            if (Play(m_drivers[*(int*)data], 4)) {
                Queue(m_drivers[*(int*)data], 4);
            } else {
                StopDriverDialog(*(int*)data);
            }
            break;
        case 46:
            StartDriverDialog(*(int*)data, 5);
            if (Play(m_drivers[*(int*)data], 5)) {
                Queue(m_drivers[*(int*)data], 5);
            } else {
                StopDriverDialog(*(int*)data);
            }
            break;
        case 44: {
            int player = lbl_8026A4B8.m_unk40;
            StartDriverDialog(player, 5);
            if (Play(m_drivers[player], 7)) {
                Queue(m_drivers[player], 7);
            } else {
                StopDriverDialog(player);
            }
            break;
        }
        case 74:
            Play(m_drivers[*(int*)data], 0xd2);
            Queue(m_drivers[*(int*)data], 0xd2);
            break;
        case 73: {
            int player;
            if (fn_80018A7C() & 1) {
                player = *(int*)data;
            } else {
                player = 0;
            }
            if (lbl_80269DA4.m_unk4 == 5) {
                int event = lbl_80269DA4.fn_800183D0() + 0x22c;
                Play(m_drivers[player], event);
                Queue(m_drivers[player], event);
            } else {
                Play(m_drivers[*(int*)data], 0xd1);
                Queue(m_drivers[*(int*)data], 0xd1);
            }
            break;
        }
        case 71:
            Play(m_drivers[*(int*)data], 0xcf);
            Queue(m_drivers[*(int*)data], 0xcf);
            break;
        case 69:
            Play(m_drivers[*(int*)data], 0xd0);
            Queue(m_drivers[*(int*)data], 0xd0);
            break;
        case 1: {
            unsigned int* state = (unsigned int*)data;
            if (!(state[0] & 0x40) && (state[1] & 0x40)) {
                m_manager->ClearDialog();
            } else if (state[1] & 0x480c) {
                m_manager->ClearDialog();
            }
            break;
        }
        }
    }
}

// 0x8008E9C8
void DialogManager::Init() {
    lbl_80269D84.AddListener(this, 1, 0);
    lbl_80269D84.AddListener(this, 0x18, 0);
    lbl_80269D84.AddListener(this, 0x1c, 0);
    lbl_80269D84.AddListener(this, 0x39, 0);
    lbl_80269D84.AddListener(this, 0x1f, 0);
    lbl_80269D84.AddListener(this, 0x21, 0);
    lbl_80269D84.AddListener(this, 0x22, 0);
    lbl_80269D84.AddListener(this, 0x23, 0);
    lbl_80269D84.AddListener(this, 0x24, 0);
    lbl_80269D84.AddListener(this, 0x25, 0);
    lbl_80269D84.AddListener(this, 0x26, 0);
    lbl_80269D84.AddListener(this, 0x27, 0);
    lbl_80269D84.AddListener(this, 0x2b, 0);
    lbl_80269D84.AddListener(this, 0x2a, 0);
    lbl_80269D84.AddListener(this, 0x29, 0);
    lbl_80269D84.AddListener(this, 0x2d, 0);
    lbl_80269D84.AddListener(this, 0x2e, 0);
    lbl_80269D84.AddListener(this, 0x2c, 0);
    lbl_80269D84.AddListener(this, 0x48, 0);
    lbl_80269D84.AddListener(this, 0x4a, 0);
    lbl_80269D84.AddListener(this, 0x49, 0);
    lbl_80269D84.AddListener(this, 0x47, 0);
    lbl_80269D84.AddListener(this, 0x4b, 0);
    lbl_80269D84.AddListener(this, 0x45, 0);
    lbl_80269D84.AddListener(this, 0x4f, 0);
    lbl_80269D84.AddListener(this, 0x50, 0);
    lbl_80269D84.AddListener(this, 0x51, 0);
    m_manager = voiceDialogManager::GetInstance(0);
    m_manager->AddRef();
}

inline void DialogManager::GetDriverDialog(const char* name, IVoiceDialog** out) {
    if (!lbl_802A8D06 && m_manager) {
        m_manager->GetDriverDialog(name, out, 0);
    }
}

// 0x8008EC3C
void DialogManager::LoadDriverDialog(unsigned int player) {
    if (!lbl_802A8D06) {
        VehicleDB* vehicle = lbl_8026A5A4.GetVehiclePtr(player);
        CharacterDB* character = lbl_8026A5A4.GetCharacterDBPtr(vehicle->GetDriverID());
        const char* name = character->GetMesh(3);
        if (player == 2) {
            GetDriverDialog("burns", &m_drivers[player]);
        } else {
            GetDriverDialog(name, &m_drivers[player]);
        }
    }
}

// 0x8008ED34
void DialogManager::StartDriverDialog(int player, int event) {
    if (player < lbl_80269DA4.fn_8001825C()) {
        DialogVehicle* vehicle = lbl_8026AA48[player].GetVehicle();
        if (vehicle) {
            DialogVehicleSound* sound = vehicle->GetSound();
            if (sound) {
                fn_800AE2E4(sound, m_drivers[player], event);
            }
        }
    }
}

// 0x8008EDCC
void DialogManager::StopDriverDialog(int player) {
    if (player < lbl_80269DA4.fn_8001825C()) {
        DialogVehicle* vehicle = lbl_8026AA48[player].GetVehicle();
        if (vehicle) {
            DialogVehicleSound* sound = vehicle->GetSound();
            if (sound) {
                fn_800AE2E8(sound, m_drivers[player]);
            }
        }
    }
}

// 0x8008EE54
void DialogManager::StartPassengerDialog(Passenger* passenger, int event) {
    if (passenger) {
        CallStartDialog(passenger, event);
    }
}

// 0x8008EE90
void DialogManager::StopPassengerDialog(Passenger* passenger) {
    if (passenger) {
        passenger->StopDialog();
    }
}

// 0x8008EEC8
bool DialogManager::Play(IVoiceDialog* dialog, int event) {
    if (dialog) {
        return dialog->vf10(event);
    }
    return false;
}

// 0x8008EF0C
bool DialogManager::Queue(IVoiceDialog* dialog, int event) {
    if (dialog) {
        dialog->vf14(event);
        return true;
    }
    return false;
}

// 0x8008EF54
void DialogManager::GetPassengerDialog(const char* name, IVoiceDialog** out) {
    if (!lbl_802A8D06 && m_manager) {
        m_manager->GetPassengerDialog(name, out, 0);
    }
}

// 0x8008EF9C
void DialogManager::GetPedestrianDialog(const char* name, IVoiceDialog** out) {
    if (!lbl_802A8D06 && m_manager) {
        m_manager->GetPedestrianDialog(name, out, 0);
    }
}

// 0x8008EFE4
void DialogManager::OnEnter(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                            int userData) {}

// 0x8008EFE8
void DialogManager::OnLeave(FlowServer* server, int id, unsigned int oldState, unsigned int newState,
                            int userData) {
    if ((oldState & 0x13f0) && !(newState & 0x13f0)) {
        for (int i = 0; i < 2; i++) {
            if (m_drivers[i]) {
                m_drivers[i]->Release();
                m_drivers[i] = 0;
            }
        }
    }
}

// 0x8008F068
void DialogManager::fn_8008F068(int base) {
    IVoiceDialog* dialog;
    int event = base + 0xf6;
    if (lbl_80269DA4.fn_800183D0() == 1 || lbl_80269DA4.fn_800183D0() == 6) {
        dialog = GetDialog(fn_8009A1BC(&lbl_8026A434));
        StartPassengerDialog(fn_8009A1BC(&lbl_8026A434), event);
    } else {
        dialog = m_drivers[0];
        StartDriverDialog(0, event);
    }
    Play(dialog, event);
    Queue(dialog, event);
}

// 0x8008F190
// @rename 0x8008F190 __sinit_DialogManager_cpp

// (merged from game/DialogManager_2.cpp)
// @rename 0x8008F1CC @8@GetName__13DialogManagerFv
// @rename 0x8008F1D4 @8@OnLeave__13DialogManagerFP10FlowServeriUiUii
// @rename 0x8008F1DC @8@OnInput__13DialogManagerFP10FlowServeriUiUii
// @rename 0x8008F1E4 @8@OnEnter__13DialogManagerFP10FlowServeriUiUii
// @rename 0x8008F1EC @8@OnUpdate2__13DialogManagerFP10FlowServeriUiUiUiUii
// @rename 0x8008F1F4 @8@OnUpdate__13DialogManagerFP10FlowServeriUiUiUii
// @rename 0x8008F1FC @8@__dt__13DialogManagerFv
// @rename 0x8008F204 InitDialogDestinations__Fv
// @rename 0x8008F334 GetName__13DialogManagerFv
// @rename 0x8008F340 OnInput__13DialogManagerFP10FlowServeriUiUii
// @rename 0x8008F348 OnUpdate2__13DialogManagerFP10FlowServeriUiUiUiUii
// @rename 0x8008F34C OnUpdate__13DialogManagerFP10FlowServeriUiUiUii
