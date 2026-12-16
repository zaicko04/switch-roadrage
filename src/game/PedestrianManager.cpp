// The game's global singletons: their definitions, the __sinit that constructs them (0x80018C60)
// and the weak inlines that the __sinit pulls in (0x80019240-0x800197A4).
// UNIT-NOTE: this is the tail of the CGameSettings TU (.text 0x8001757C-0x800197A4): its
// .bss/.sbss/.sdata/.data follow CGameSettings' directly. It is kept as separate provisional units
// (PedestrianManager.cpp, PedestrianManager_2.cpp, CAIMessageRouter.cpp 0x800193DC-0x800197A4)
// until the header consolidation pass can fold it into CGameSettings.cpp (the TODO(header) stand-ins
// below conflict with the real headers). CGameSettings is 0x2F0 bytes, not 0x2FC.
#include "game/VehicleDB.h"

#include "game/Task.h"

#include "game/EventListener.h"
#include "msl/list"

#ifdef PORT
// The singletons below are defined through stand-in classes with the GameCube sizes; GCC's layouts
// of the real classes can be larger (std containers, vtable pointers of other bases), and an
// optimised build packs the objects tightly, so a constructor would overwrite its neighbour.
// (The arrays - Player, AiPlayer, TriggerVolumeTracker - need their exact sizes and get none.)
#define PORT_SLACK unsigned char m_portSlack[0x100];
#else
#define PORT_SLACK
#endif

// TODO(header): GameStateWatcher / CMemoryCard (see include/game/GameStateWatcher.h and
// include/game/CMemoryCard.h; only the constructor, destructor and size matter here)
class GameStateWatcher { public: GameStateWatcher(); ~GameStateWatcher(); unsigned char m_pad[0xC]; PORT_SLACK };
class CMemoryCard { public: CMemoryCard(); ~CMemoryCard(); unsigned char m_pad[0x32B0]; PORT_SLACK };
class DBLoader { public: DBLoader(); ~DBLoader(); unsigned char m_pad[0x128]; PORT_SLACK };
// end TODO(header)

// The small singletons are declared (extern, incomplete type) before their classes are seen, so
// they are placed in .bss rather than .sbss.
class GameLoopInfo;
class LaneManager;
class CAIMessageRouter;
class LanguageSelectControllerWatcher;
extern "C" GameLoopInfo lbl_8026ABB0;
extern "C" LaneManager lbl_8026ABDC;
extern "C" CAIMessageRouter lbl_8026A6D8;
extern "C" LanguageSelectControllerWatcher lbl_8027ADAC;

// Header-level statics seen in many game TUs (each TU has its own copy). They are copy-initialised
// from temporaries: the temporaries are optimised away but still take __sinit stack space.
// TODO(header): unknown 4-byte type whose constructor sets it to -1
struct UnkHandle {
    UnkHandle() : m_id(-1) {}
    int m_id; // 0x0
};
// end TODO(header)
static rmt::Vector s_unkVector0 = rmt::Vector(0.0f, 1.0f, 0.0f);
static UnkHandle s_unkHandle = UnkHandle();
static rmt::Vector s_unkVector1 = rmt::Vector(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector2 = rmt::Vector(0.0f, 0.0f, 0.0f);
static rmt::Vector s_unkVector3(4.3f, 1.4f, -9.08f);

// TODO(header): IRenderable
#ifndef GAME_IRENDERABLE_TODO_DECLARED
#define GAME_IRENDERABLE_TODO_DECLARED
class IRenderable {
public:
    virtual ~IRenderable() {}
#ifdef PORT
    virtual void Display() = 0; // vtable { dtor, Display } (game/PedestrianManager.h)
#endif
};
#endif
// end TODO(header)

// TODO(header): object owned by the GameLoopInfo TU (ctor 0x800132D8, dtor 0x80013370), size 0x64
class Unk80269D14 {
public:
    Unk80269D14();
    ~Unk80269D14();
    unsigned char m_pad[0x64];
};
// end TODO(header)

class GameLoopInfo : public IRenderable {
public:
    virtual ~GameLoopInfo();
#ifdef PORT
    virtual void Display(); // game/GameLoopInfo.h
#endif
    PORT_SLACK
};

// TODO(header): CGameSettings (include/game/CGameSettings.h declares size 0x2FC, which does not fit
// the .bss layout here)
class CGameSettings {
public:
    CGameSettings();
    virtual ~CGameSettings();
    unsigned char m_pad[0x2EC];
    PORT_SLACK
};
// end TODO(header)

// TODO(header): the remaining global singletons' classes (ctor/dtor live in their own TUs)
class CSoundWrapper { public: CSoundWrapper(); ~CSoundWrapper(); unsigned char m_pad[0x70]; PORT_SLACK };
class CGameControllerSystem { public: CGameControllerSystem(); ~CGameControllerSystem(); unsigned char m_pad[0x48]; PORT_SLACK };
class CPresentationManager { public: CPresentationManager(); ~CPresentationManager(); unsigned char m_pad[0x18]; PORT_SLACK };
class LoadManager { public: LoadManager(); ~LoadManager(); unsigned char m_pad[0x44]; PORT_SLACK };
class CGuiSystem { public: CGuiSystem(); ~CGuiSystem(); unsigned char m_pad[0x6C]; PORT_SLACK };
class CNisManager { public: CNisManager(); ~CNisManager(); double m_pad[0x60 / 8]; PORT_SLACK };
class CNisPlayer { public: CNisPlayer(); ~CNisPlayer(); unsigned char m_pad[0x2C]; PORT_SLACK };
class PhizSim { public: PhizSim(); ~PhizSim(); unsigned char m_pad[0x10C]; PORT_SLACK };
class CGameTimer { public: CGameTimer(); ~CGameTimer(); unsigned char m_pad[0xC]; PORT_SLACK };
class TripManager { public: TripManager(); ~TripManager(); unsigned char m_pad[0x78]; PORT_SLACK };
class CtfManager { public: CtfManager(); ~CtfManager(); unsigned char m_pad[0x70]; PORT_SLACK };
class SimpleLoad { public: SimpleLoad(); ~SimpleLoad(); unsigned char m_pad[0x34]; PORT_SLACK };
class VehicleRender { public: VehicleRender(); ~VehicleRender(); unsigned char m_pad[0xC]; PORT_SLACK };
class cRenderEngine { public: cRenderEngine(); ~cRenderEngine(); unsigned char m_pad[0x220]; PORT_SLACK };
class cGridManager { public: cGridManager(); ~cGridManager(); unsigned char m_pad[0x94]; PORT_SLACK };
class CNavManager { public: CNavManager(); ~CNavManager(); unsigned char m_pad[0x70]; PORT_SLACK };
class Player { public: Player(); ~Player(); unsigned char m_pad[0x30]; };
class cProfiler { public: cProfiler(); ~cProfiler(); unsigned char m_pad[0x28]; PORT_SLACK };
class DebugInfo { public: DebugInfo(); ~DebugInfo(); unsigned char m_pad[0xBC]; PORT_SLACK };
class GeoSorter { public: GeoSorter(); ~GeoSorter(); unsigned char m_pad[0x10]; PORT_SLACK };
class LaneManager { public: LaneManager(); ~LaneManager(); unsigned char m_pad[0x8]; PORT_SLACK };
class TrafficManager { public: TrafficManager(); ~TrafficManager(); unsigned char m_pad[0x124]; PORT_SLACK };
class SFXManager { public: SFXManager(); ~SFXManager(); unsigned char m_pad[0x4C]; PORT_SLACK };
class DialogManager { public: DialogManager(); ~DialogManager(); unsigned char m_pad[0x24]; PORT_SLACK };
class FMVPlayer { public: FMVPlayer(); ~FMVPlayer(); unsigned char m_pad[0x30]; PORT_SLACK };
class AiPlayer { public: AiPlayer(); ~AiPlayer(); unsigned char m_pad[0x38]; };
class TriggerVolumeTracker { public: TriggerVolumeTracker(); ~TriggerVolumeTracker(); unsigned char m_pad[0x158]; };
class DataLoadManager { public: DataLoadManager(); ~DataLoadManager(); unsigned char m_pad[0xBBC0]; PORT_SLACK };
class DynamicEventTriggerMaker { public: DynamicEventTriggerMaker(); ~DynamicEventTriggerMaker(); double m_pad[0x890 / 8]; PORT_SLACK };
class DrawTrigger { public: DrawTrigger(); ~DrawTrigger(); unsigned char m_pad[0x2C]; PORT_SLACK };
class GCNManager { public: GCNManager(); ~GCNManager(); double m_pad[0x68 / 8]; PORT_SLACK };
class BootCheck { public: BootCheck(); ~BootCheck(); unsigned char m_pad[0x34]; PORT_SLACK };
class LanguageSelect { public: LanguageSelect(); ~LanguageSelect(); unsigned char m_pad[0x2C]; PORT_SLACK };
class LanguageSelectControllerWatcher { public: LanguageSelectControllerWatcher(); ~LanguageSelectControllerWatcher(); unsigned char m_pad[0x4]; PORT_SLACK };
// end TODO(header)

// TODO(header): MissionManager (ctor inline; dtor 0x8009DBE4)
class MissionManager : public EventListener, public Task {
public:
    MissionManager() : m_unkC(0), m_unk18(0) {}
    virtual ~MissionManager();
    virtual void HandleEvent(int id, void* data, unsigned int userData);
    virtual void OnUpdate(FlowServer* server, int id, unsigned int x, unsigned int y, unsigned int mask, int userData);
    virtual void OnUpdate2(FlowServer* server, int id, unsigned int x, unsigned int y, unsigned int a, unsigned int b, int userData);
    virtual void OnEnter(FlowServer* server, int id, unsigned int oldState, unsigned int newState, int userData);
    virtual bool OnInput(FlowServer* server, int id, unsigned int oldState, unsigned int newState, int userData);
    virtual void OnLeave(FlowServer* server, int id, unsigned int oldState, unsigned int newState, int userData);

    int m_unkC;      // 0xC
    double m_unk10;  // 0x10
    int m_unk18;  // 0x18
    int m_unk1C;  // 0x1C
};
// end TODO(header)

// TODO(header): CAIMessageRouter
class CAIMessageRouter : public Task {
public:
    virtual ~CAIMessageRouter() {}
    virtual void OnUpdate(FlowServer* server, int id, unsigned int x, unsigned int y, unsigned int mask, int userData);
    virtual void OnUpdate2(FlowServer* server, int id, unsigned int x, unsigned int y, unsigned int a, unsigned int b, int userData);
    virtual void OnEnter(FlowServer* server, int id, unsigned int oldState, unsigned int newState, int userData);
    virtual bool OnInput(FlowServer* server, int id, unsigned int oldState, unsigned int newState, int userData);
    virtual void OnLeave(FlowServer* server, int id, unsigned int oldState, unsigned int newState, int userData);
};
// end TODO(header)

// TODO(header): PedestrianManager
class PedestrianManager : public Task, public IRenderable {
public:
    virtual ~PedestrianManager() {}
    virtual void OnUpdate(FlowServer* server, int id, unsigned int x, unsigned int y, unsigned int mask, int userData);
    virtual void OnUpdate2(FlowServer* server, int id, unsigned int x, unsigned int y, unsigned int a, unsigned int b, int userData);
    virtual void OnEnter(FlowServer* server, int id, unsigned int oldState, unsigned int newState, int userData);
    virtual bool OnInput(FlowServer* server, int id, unsigned int oldState, unsigned int newState, int userData);
    virtual void OnLeave(FlowServer* server, int id, unsigned int oldState, unsigned int newState, int userData);
    virtual const char* GetName();
#ifdef PORT
    // The real class (game/PedestrianManager.h) overrides Display, which adds a slot to the
    // primary vtable; without it this unit's constructor points the IRenderable vptr 4 bytes
    // early into the real vtable (port/tools/vptrcheck.py).
    virtual void Display();
#endif

    unsigned char m_pad8[0x10]; // 0x8
};
// end TODO(header)

// TODO(header): CMemoryCardManager (ctor 0x800C4FA8, rest in its own TU)
class CMemoryCardInitializationCallback {
public:
    virtual void fn_slot0() = 0;
};

// The manager's card and save file records (game/CGuiScreenLoad.h, game/CGameSettings.h); only
// their names and sizes matter here.
struct CMemoryCardSlotInfo {
    unsigned char m_pad[0x110];
};
struct MemCardInfo {
    unsigned char m_pad[0x120];
};

class CMemoryCardManager : public CMemoryCardInitializationCallback {
public:
    CMemoryCardManager();
    virtual void fn_slot0();
    virtual ~CMemoryCardManager() {}

    int m_unk4;                               // 0x4
    int m_unk8;                               // 0x8
    std::list<CMemoryCardSlotInfo> m_cards; // 0xC
    std::list<MemCardInfo> m_files;         // 0x18
    unsigned char m_pad24[0x124];             // 0x24
};
// end TODO(header)

Unk80269D14 lbl_80269D14;
EventManager lbl_80269D84;
CGameSettings lbl_80269DA4;
CSoundWrapper lbl_8026A0A0;
CGameControllerSystem lbl_8026A11C;
CPresentationManager lbl_8026A170;
LoadManager lbl_8026A194;
CGuiSystem lbl_8026A1E4;
CNisManager lbl_8026A260;
CNisPlayer lbl_8026A2CC;
PhizSim lbl_8026A304;
CGameTimer lbl_8026A41C;
TripManager lbl_8026A434;
CtfManager lbl_8026A4B8;
MissionManager lbl_8026A538;
SimpleLoad lbl_8026A564;
DBLoader lbl_8026A5A4;
CAIMessageRouter lbl_8026A6D8;
VehicleRender lbl_8026A6E8;
cRenderEngine lbl_8026A700;
cGridManager lbl_8026A92C;
CNavManager lbl_8026A9CC;
Player lbl_8026AA48[2];
cProfiler lbl_8026AAB4;
DebugInfo lbl_8026AAE8;
GameLoopInfo lbl_8026ABB0;
GeoSorter lbl_8026ABC0;
LaneManager lbl_8026ABDC;
TrafficManager lbl_8026ABF0;
PedestrianManager lbl_8026AD20;
SFXManager lbl_8026AD44;
DialogManager lbl_8026AD9C;
FMVPlayer lbl_8026ADCC;
GameStateWatcher lbl_8026AE08;
AiPlayer lbl_8026AE20[2];
TriggerVolumeTracker lbl_8026AE9C[4];
DataLoadManager lbl_8026B408;
DynamicEventTriggerMaker lbl_80276FD8;
DrawTrigger lbl_80277874;
CMemoryCard lbl_802778AC;
CMemoryCardManager lbl_8027AB68;
GCNManager lbl_8027ACC0;
BootCheck lbl_8027AD34;
LanguageSelect lbl_8027AD74;
LanguageSelectControllerWatcher lbl_8027ADAC;

// @rename 0x80018C60 __sinit_PedestrianManager_cpp
