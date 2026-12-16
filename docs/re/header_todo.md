# Header consolidation backlog

Changes reported by workers for headers owned by finished units. Apply in a dedicated
cleanup pass, re-running match.py on every unit that includes the header.

- CUserInputButton.h: m_unk20 is `ref<IRadControllerInputPoint>` (init `m_input(0)`); add
  Init(input,min), Reset(), GetInputPoint(), IsAnalog(), IsPressed(), bool Update() (0x80008EEC).
  The class is currently redefined inside src/game/CUserController.cpp.
- CMappable.h: drop the CUserController stand-in, include game/CUserController.h. Vtable slot
  0x44 = AddMapping(const char*, int, IButtonMapper*); LoadMappings at 0x28.
- CMapper.h: inline ctor `CMapper() : m_enabled(false), m_next(0) { Reset(); }`; bool at 0x1A4,
  mask 0x1A8, m_next 0x1AC; fn_80007194 / fn_800071C4 take (int, int).
- CGameControllerSystem.h: use the real CUserController header; EventListener::HandleEvent takes
  a third int; guard the vector/ref/IRadController blocks (TODO_HEADER_RADCORE_REF,
  TODO_HEADER_RADCONTROLLER, TODO_HEADER_EVENTLISTENER, TODO_HEADER_STD_VECTOR).
- DBLoader.h: include game/CharacterDB.h instead of its own CharacterDB block; char_* callbacks
  are C++ (`fn_8000A244__Fi` etc.); fn_8000B52C = GetCharacterDBPtr, fn_8000B580 =
  SetCurrentCharacterDBPosition, m_currentCharacter at 0x124.
- Unnamed library functions: operator new[] 0x800F8F80, operator delete[] 0x800F8F28,
  strcmp 0x80100CD8. EventListener ctor/dtor 0x80010B6C / 0x80010B84.
- include/sr/CArray.h and include/game/CGuiManager.h both define `sr::CArray`; merge into
  include/sr/CArray.h (Insert calls inline `Resize(m_count + 1)`, size not a named local).
- Scrooby: Text, Group, BoundedDrawable are `: virtual Drawable`; Layer/Page `: virtual Drawable`.
  CGuiMenuScroll::Refresh shows two virtual-base hops for BoundedDrawable arrows, so the real
  hierarchy has an extra level somewhere.
- Unit split still to do: CGuiEntity is its own TU at 0x8001BF0C-0x8001BF74 (inside the
  provisional CGuiHudCtf unit); CGuiManager is its own TU at 0x8001F5A8-0x8001F9A8 (inside
  CGuiManagerFrontEnd). The CGameSettings TU tail (PedestrianManager*.cpp, CAIMessageRouter.cpp)
  must be folded into CGameSettings.cpp.
- CGameControllerSystem.h: fn_80006464 takes (int, bool); fn_800064B8 returns bool. It cannot be
  included alongside the GUI headers (EventListener redefined) - switch it to game/EventListener.h.
- CGuiOverlay.h CGuiSequencer stand-in: it is a CGuiEntity with a virtual dtor and HandleMessage at
  vtable +0xC (see src/game/CGuiPauseMenu.cpp). PlayList singleton getter is fn_8006B910(PlayList**, int).
- msl/list (added by the Credits worker): needs list::const_iterator (target calls end() out of
  line at 0x800396E0 and an iterator(node*) ctor at 0x800396EC); the list ctor (0x80039838, 47%)
  and insert (0x8003976C, 90%) are not faithful yet; the dtor tests the member address twice.
- CGuiScreenCredits/GameLength/HighScores define local stand-ins: tFileStream, CGuiSpinningDigits,
  CNameEntry (0x8004B278..), CreditsDrawable/CreditsBoundedDrawable (Drawable +0x10/+0x48,
  BoundedDrawable +0x14) - fold into the Scrooby/pure3d headers when those exist.
- CGameSettings.h declares fn_800184B8 as a CGameSettings member; it is really an empty accessor on
  the save block that returns `this`.
- CGuiScreenOptions TU .rodata really starts at 0x801FC910 (header statics "EFGUDNISRJ", char[256],
  "Backgrnd", "spt_Cloud_%d", "LogoGlow"); current split starts it at 0x801FCA44. Defines lbl_802A1298.
- CGameSettings::fn_80017AFC returns bool. CGuiMenuScroll needs GetSelection/GetTop accessors.
- EventListener: CGameControllerSystem.h and CUserController.h now use game/EventListener.h (done).
  Remaining clashes between them: CGameControllerSystem.h's own IRefCount/ref<T> (no
  TODO_HEADER_RADCORE_REF guard), IRadController, Task and a CUserController stand-in.
- Real headers now exist for CGuiSequencerAction (stand-ins call it CGuiSequencerStep; header has a
  typedef), CGuiSpinningDigits and CGuiSprite. Switch the stand-ins in CGuiOverlay.h,
  CGuiOverlayCtfDestination.h (own CGuiSprite) and CGuiScreenGameLength.h over to them; they must be
  included before CGuiScreen.h/CGuiOverlay.h (shared guards) until the guards are untangled.
- sbss check: the 8-byte UnkHandle header static may not match .sbss layout (CGuiSprite s_x at
  0x802A8F3C sits 4 bytes after the handle at 0x802A8F38) - verify when data splits are made exact.
- CGuiScreenLoad.h: CGuiSaveLoadCallback::OnSaveLoadUnk1 takes (const char* name) (CGuiScreenSave.h
  patches it with a #define). CMemoryCard::GetSaveFileName is a non-static member. CGameSettings
  fn_80018A70/fn_80018A74/fn_800184B8 return the object (called on stack objects).
- CGuiScreenLoad/Save list iterators: the target keeps MSL std::list iterators in memory (stack
  slots); the global list<> stand-in keeps them in registers -> several NONMATCHING in Load/Save.
- CMappable.h: fn_80006E88/fn_80006E8C take (int controllerId) (CGuiUserInputHandler overrides use r4);
  CGuiUserInputHandler.h declares (int) versions as NEW virtuals as a workaround - wrong vtable layout
  until CMappable.h and the CGameControllerWatcher TU definitions take the int.
- CGuiUserInputHandler.h now names OnLeft/OnRight/.../OnTriggerR, AreTriggersHeld,
  ResetControllerState and the per-controller static arrays; CGuiUserInputHandler.cpp and
  CGameControllerSystem.cpp still use extern "C" fn_/lbl_ stand-ins for them.
- game/CNameEntry.cpp (0x8004B278-0x8004B7BC) has no source yet; its functions are named via
  @renames in CGuiScreenHighScores.cpp. __sinit is unk_8004B7BC.cpp.
- A shared, verified Pure3D find/load header (p3dFind, tSafeEntityCaster, tName) would fix stack-layout
  mismatches in several units (CGuiSystem, CGuiHudTimer ctor, ...).
- std::list unification DONE (all units use include/msl/list). Type aliases to merge in the header pass
  (the linker dedupes their weak list instances): MemCardInfo (CGameSettings.h) == CMemoryCardEntry
  (CGuiSaveLoad.h, 0x120); CMemoryCardSlotInfo (Load/Save) == CMemoryCardInfo (CGuiSaveLoad.h, 0x110,
  has user ctors -> memberwise copy in list insert). CGuiSaveLoad/CGuiSaveLoadCallback are declared
  differently in CGuiSaveLoad.h and CGuiScreenLoad.h - consolidate.
- src/game/CNis.cpp holds TWO TUs: CGuiWindow (0x8004BFA8-0x8004C6C4, .data 0x8020B348-0x8020B3B0, no
  __sinit) and CNis (0x8004C6C4-0x8004CD18). Split into game/CGuiWindow.cpp before linking from source.
- src/game/DrawTraffic.cpp holds TWO TUs: DrawPassenger (0x80052A8C-0x80053090, __sinit 0x80052FCC,
  weak MSL sqrtf) and DrawTraffic (0x80053090-0x800538F0, __sinit 0x80053858 not reproduced). Split.
- DrawTrigger TU ends with 3 weak TriggerLocator inlines (0x800545F8/600/604); reproduce once
  TriggerLocator is decompiled. cGridCell range is probably the start of the cGridLoader TU.
- LoadManager TU contains the weak tSprite bounding-box inline at 0x80050E00 (from pure3d tSprite.h);
  add its @rename once tSprite is declared.
- Task is declared differently across headers; CGuiSystem.h declares IRadCementLibrary without an
  include guard (clashes with SimpleLoad.h). Consolidate.
- CNameEntry::SetName is 0x8004B770; CGuiSaveLoad still calls it as extern "C" fn_8004B770 -> switch to
  game/CNameEntry.h. cGridLoader unit now owns 0x80059A68-0x80059F20 (its map template tail).
- cRenderEngine/SimpsonGeometry compile an extra weak ~tChunkHandler and emit weak inlines before the
  __sinit (target: after); matters only for full-TU linking.
- GlobalSound/LevelSound are now separate TUs: the `#pragma dont_inline` region around
  fn_80064098/fn_80064130 and GlobalSound::GetInstanceNoInline were cross-TU workarounds; retest
  without them. CGameSettings.m_sound is GlobalSound/LevelSound; CGameSettings.h's GlobalSoundCallback
  and CNisPlayer.h's DynaStreamCallback are unguarded. CNisPlayer.h `DynaStream` == LevelSound
  (fn_80065F20 QueueStream, fn_80066408 PlayDialog, vt+0x3C Release). PlayerManager.cpp externs
  fn_80065210/fn_80063F70/fn_8006408C are GlobalSound members.
- msl/deque does not fit `deque<T*>` (CSoundWrapper's SoundLoadRequest queue): the target destroys
  the block map with a separate dtor (0x8006D104, called with -1, double null check) instead of the
  shared __cdeque dtor. Probably a pointer specialisation over an implementation class.
- msl/list: `std::list<T*>` iterators are built by an out-of-line ctor (0x800396EC, shared by
  cGridLoader, DriverAi, Gas, Locator, CGuiScreenCredits); cGridManager uses a local
  cGridPtrIterator stand-in. Frames still ~0x30 short.
- GlobalSound.h declares a partial IMasterVolumeKnob that clashes with game/masterVolumeKnob.h;
  soundInfo.cpp uses a TODO(header) stub for GlobalSound. Make GlobalSound.h include masterVolumeKnob.h.
- GlobalSound::ClearMusicCallback really takes a MusicCallback*; fn_800644CC takes the song name
  (char*), not IRefCount*. GlobalSound.h leaves IRadSoundStreamPlayer untyped.
- ParticleEffects.h has an unguarded `struct tWorldObject`; pddi.h's SetClearColour needs pddiColour.
- cGridLoader.cpp is partial: the weak std::string / std::map<u64,string> tail 0x80057D1C-0x8005879C
  and the `lbl_8027CDD0[dataUID] = dataName;` line in cGridCellLoader::Load need an msl <string>
  (refcounted rep {size, capacity, refs, data}). The TU really starts at 0x8005479C (game/cGridCell.cpp
  is its head): merge cGridCell.cpp into it. Next TU game/tIntersectMesh.cpp (0x8005879C-0x80059F20) is
  unstarted and has the same string/map tail. cGroundCache ctor/dtor (0x8005927C/0x800592D8) are in it.

## IVoiceDialog / voiceDialogManager (2026-12-01)
- `class IVoiceDialog` is declared in both include/game/IVoiceDialog.h and
  include/game/voiceDialogManager.h; keep IVoiceDialog.h and have voiceDialogManager.h include it.
- IVoiceDialog.h's `GAME_VOICEDIALOGMANAGER_TODO_DECLARED` block and QueueItem.cpp call
  voiceDialogManager/DialogQueue methods through `fn_` externs; now that those units are named,
  replace them with the real members (restores `matched` on the dialog units).
- DialogCallback: Passenger's code shows slot 0 is an empty function, no virtual destructor, and
  the 0x20 slot (ClearCallback) takes the callback as an argument. Fix IVoiceDialog.h.

## Car sound batch (2026-12-01)
- game/fCarPlayer.cpp holds two TUs: ClipInfo (.text 0x80078EF0-0x80079714, .data
  0x80210558-0x802105A0) and fCarPlayer (0x80079714-0x8007B550); each has its own IRefCount RTTI.
  Split into game/ClipInfo.cpp + fCarPlayer.cpp.
- LevelSound.h declares a DialogQueue stand-in that clashes with DialogQueue.h; DBLoader.h and
  CSoundWrapper.h both define Task; CGameControllerSystem.h clashes with CUserController.
  CMappable::fn_80006E84 needs an int parameter.
- classes.txt gives fCarPlayer's @4 base as SoundClassCallback, but it is also passed as a
  LevelSoundCallback.

## Dialog / physics batch (2026-12-01)
- IVoiceDialog::vf10 returns bool. passengerDialog.h vf5C/vf64 and pedestrianDialog.h vf3C/vf44
  take (float, float, float).
- Passenger.h: StartDialog (slot 0xA8) takes `int event`; OnDialogEvent is (int, void*, unsigned);
  m_dialog is a PassengerVoice*.
- tMoveableObject.h: tWorldObject slot 0x14 takes a Matrix by value; slot 0x28 is SetPhysics(PhObj*).
- AccessCounter, PhCollSolver, PhCollisionList need a shared physics header (duplicated in PhizSim,
  Passenger_2, PhBasicObjParam, PhizAICollSolver). Several Task stand-ins (cRenderEngine.h,
  DialogManager.h, DBLoader.h, CSoundWrapper.h) have incompatible guards: make one Task header.
- game/PedestrianManager.cpp/_2 are the CGameSettings tail; replace their stand-in class with
  include/game/PedestrianManager.h.
- Traffic.h: Traffic::Activate returns bool (Lane.cpp uses an extern "C" workaround). Lane.h must
  be included before Traffic.h (GAME_LANE_TRAFFIC_TODO); fold Traffic.h's Lane block into Lane.h.
- A shared pure3d inventory header (tInventory Find/Store, section helpers fn_80150090..754, the
  iterator, tSafeEntityCaster, MakeUID fn_80146F38) is duplicated in LaneManager, cGridManager,
  cGridLoader. LaneManager .data emits an extra tSafeEntityCasterBase vtable (0x160 vs 0x158).
- DestructiveTripMission.h holds TODO copies of Mission/TripMission/DestructionMission/ScriptReader;
  reconcile with the TripMission header. SimpleLoad.h's tScriptLoader lacks its virtual slots.
- DrawPassenger.h needs an inline `DrawPassenger(Passenger*)` ctor (blocks TripManager
  AddPassenger/ReplacePassenger and CtfManager LoadPassengers).
- Mission.h (guard GAME_MISSION_TODO_MM) is the real Mission/Trip/TripMission/DestructionMission
  header; DestructiveTripMission.h should include it and drop its stand-in.
- Player.h: fn_8009FB44 takes (rmt::Vector*, float). tMoveableObject.h's old tWorldObject stand-in
  conflicts with tWorldObject.h; make it include the real header.
- msl/vector: generic vector<T> now has out-of-line __free/clear/reserve/push_back; push_back has an
  r30/r31 (old/newCap) swap at 99.4%.

## Round 5 follow-ups (SuperCam, locators, trigger volumes)
- msl/list: target callers of the std::list ctor build two std::allocator temporaries (default + copy; out of line as fn_800A7B30/fn_800A7B2C); ours builds one. Blocks the CarStartLocator/AmbSoundLocator/EventLocator ctors, ~TriggerLocator, TimedTriggerLocator ctor, and likely NavSolver/cGridManager/cGridLoader/CGuiScreenCredits. Fix once in include/msl/list and re-score all list users.
- Player.h declares its own SuperCam stub; switch it to include game/SuperCam.h. Passenger.h defines its own Locator; switch to game/Locator.h.
- CutCamEventLocator::FindCamera takes rmt::Vector by value in the target (Locator.h says pointer).
- LocatorPool/LocatorPoolEntry (Locator_2.cpp) == UnkLoadHelper in SimpleLoad.cpp: unify. SplineCVLocator TODO copy in DirectionalSpline.h behind GAME_SPLINECVLOCATOR_TODO: merge.
- DBLoader.h vs cRenderEngine.h declare different Task stand-ins (GAME_TASK_TODO_DECLARED vs GAME_TASK_RENDERENGINE_TODO); one shared Task header needed.
- unk_800A3618.cpp / SuperCam_2.cpp / SuperCamDefLoader.cpp still use TODO(header) blocks instead of SuperCam.h (note: SuperCam.h names 0x9C m_mode, 0xA8 m_locator).
- game/unk_800A35F8.cpp is the second SuperCam TU (0x800A2E60-0x800A3618); give it a real name with tools/rename_unit.py once known.
- docs/re/classes.txt: the 85-slot SuperCam vtable is wrong (real __vt__8SuperCam has 2 slots; the rest is HandleEvent's jump table).
- CW helpers unnamed: fn_800F9528 __construct_new_array, fn_800F927C __destroy_new_array, fn_800FF94C rand.
- match.py: ignores @renames outside the unit range (secondary files had to repeat them); a failed compile prints no diff lines, which looks like a match (check for "Error").

## Round 6 follow-ups (Vehicle, DriverScript, driver AIs, script loaders, CameraChain)
- msl/deque differs from the original: pop_back must inline `__cdeque::operator[]`, `back()` must index with lwzx, ctor/dtor null checks and temp layout differ. Blocks DriverAi ctor/dtor/NextAction/Update, `deque<DriverScript*>::pop_back`, and CSoundWrapper-style users. Fix once in include/msl/deque and re-score all deque users.
- msl/list: the target calls `list::iterator(node*)` out of line (0x800396EC) for `end()`; ours inlines it. Also hits cGridLoader, CGuiScreenCredits, DriverAi. `~list()` in the DriverScript dtor tests the member twice in the target.
- Pending split: game/CPrimGroupShadow.cpp holds two TUs, 0x800BC38C-0x800BE7D0 (ScriptReader tokenizer + CShadowGenerator + CPrimGroupShadow + shadow renderer, __sinit 0x800BE794) and 0x800BE7D0-0x800BF0DC (Normalize, AnimatingTex, AnimatingObject; __sinit = game/unk_800BF0A0.cpp). The tokenizer may be its own TU.
- MissionManager.cpp / DestructiveTripMission.h call ScriptReader through extern "C" fn_800BC4C0/690/710; switch to game/ScriptReader.h once the CPrimGroupShadow unit is done and names are synced.
- game/unk_800AE3EC.cpp is the Vehicle handling-forces TU (no strings); give it a real name when one is found.
- DriverAi.h: DriverAi+0x8 is the car engine/controls object, not AiPlayer*. Its Action/DriverScript/AiPlayer/DialogCallback stand-ins are behind guards (GAME_ACTION_TODO, GAME_DRIVERSCRIPT_TODO, GAME_DIALOGCALLBACK_TODO_DECLARED); AiPlayer.h defines DialogCallback unguarded. Unify.
- Passenger.h: its Locator stand-in clashes with game/Locator.h; its tFrameController is declared as a plain tRefCounted.
- tScriptLoader/tChunkHandler/tDriverScriptLoader stand-ins in MissionManager.h and SimpleLoad.h conflict with include/pure3d/tScriptLoader.h and tDriverScriptLoader.h; switch them to the real headers. The tChunkHandler guard reused is PURE3D_TCHUNKHANDLER_GRID_TODO (CameraChainLoader.h); a real include/pure3d/tChunkHandler.h is needed.
- Player.h: vf24 takes (unsigned flags), vf28 takes (unsigned flags, float dt).
- DialogManager::LoadDriverDialog takes (player, driver); DialogManager.h declares 1 argument.
- Task stand-in clashes again (SFXManager.h vs TripManager.h/DialogManager.h, TriggerVolumeTracker.h/cGridManager.h/SFXManager.h with DBLoader.h): one Task header still needed.
- Vehicle.h's Matrix guard checks RMT_MATRIX_TODO and RMT_MATRIX_CTOR_TODO (TireSFX.h); fn_801A1F58 (Matrix::Identity) is declared in TireSFX.h with void*. A shared radmath header for Matrix would remove these.
- Codegen: inline accessors that return by value or have a named local add one 8-byte frame slot per call; most remaining NONMATCHINGs this round are frame-size only. CW's inline depth limit is 3-4 levels. CW evaluates the right operand of `!=` first.
- Tooling: a variant-trial script (swap source variants, rerun match.py) would help workers; `match.py -v` with no symbol should print all diffs; match.py counts `// 0xADDR` inside comment prose as annotations.

## Round 7 (header-fix round) results and follow-ups
Done: include/game/Task.h (only Task; slots OnUpdate/OnUpdate2/OnEnter/OnInput/OnLeave),
include/radmath/{vector,matrix,radmath}.hpp, msl/list `__list_imp` + `list<T*>` specialisation,
msl/deque `__deque_map` member + `deque<T*>` over `__deque_imp<const void*>`.
- radmath: `Vector(const Vector&)` (RMT_VECTOR_COPY_CTOR) and `operator=` (RMT_VECTOR_ASSIGN) are opt-in
  macros; the real class has the copy ctor (weak copy 0x800BF484). Enabling it everywhere needs the
  by-value Vector stand-ins (cGridManager::Move/Add, tMoveableObject::Update ...) re-tuned. DebugInfo.h
  and Horizon.cpp keep stand-ins. Unnamed: 0x801A3C6C (euler from matrix), 0x801A2E08 (quat identity),
  0x801A3F00 (isqrt), 0x801A3618/0x801A3688 (random); fn_801A1FE4/fn_801A3BC4 callers not converted.
- msl/deque: deque members call the __cdeque iterator ctor/copy/-- out of line (0x80014F34,
  0x80014DE4/0x80014E00, 0x80014EF4) while __cdeque members inline them (tear_down, destroy,
  grow_buf_back, copy ctor, make_iterator). ptr grow_buf_back calls an assign helper 0x8006E76C not
  yet reconstructed. deque<Ui> push_back/pop_back/max_size, __cdeque resize/insert/do_assign <100%.
- msl/list: end() temporaries in stack slots (Credits Clear/FadeIn/FadeOut, ~TriggerLocator,
  ~TimedTriggerLocator fn_800A51C8, DriverScript dtor, NavSolver Build/Clear, cGridLoader LoadObject).
  Stand-in iterators remain: cGridPtrIterator, AiPtrIterator (DriverAi.h), NavPtrIterator (NavSolver.h),
  LocatorPtrIterator, DriverListIterator. CGuiScreenLoad/Save untouched. list<int> ctor 0x8005C718.
- Task: OnUpdate's 4th arg may be bool. FMVPlayer OnEnter/OnInput one stack slot short.
- Other clashes: IRefCount (CGameControllerSystem.h vs CSoundWrapper.h chain), tRefCounted
  (tMoveableObject.h vs CNisManager.h chain).

## Round 8 follow-ups (DataLoadManager .. TextBible, tAIMoveableObject, collision sound)
- After round 8's sync_names, 16 older units lost a few `matched` (code_ok unchanged): target-side
  reloc names differ (e.g. AvoidObstacles' Pursuit ctor: target lbl_802127F0 vs ours __vt__9Behaviour).
  Add @data names for such shared vtables/constants in the cleanup round.
- New shared headers: include/msl/string (partial refcounted basic_string; weak copies ctor
  0x80057FA4, substr ctor 0x80057E30, dtor 0x80057D80, c_str 0x800583C4) unblocks cGridLoader's tail
  and game/tIntersectMesh.cpp; include/msl/map gained operator[] (tree insert 0x800585B8).
- msl/vector needs: copy ctor (cap = x.size), (n, value) ctor with out-of-line __init, out-of-line
  pop_back, back() as *(data_+size_-1). tAIMoveableObject.h carries a tAIStack stand-in for them.
- msl/tree: ~map at 0x800C3AC4 loads the root twice in the target.
- tMoveableObject.h should include game/tWorldObject.h and add inline vf3C (true), Get/SetTypeUID
  (u64 at 0x88), vf5C. PhObj inlines: GetType (short 0x3A, slot 0x30), slot 0x18 = &m_position,
  slot 0x14 GetCentre (PhRgdBody returns this+0xD8). PhObj is 0x40 bytes. tEntity's UID is two
  unsigned ints, not a u64 (8-byte alignment pads derived classes otherwise).
- cGridManager.h lacks inline Move(CellObject*, Vector); cGridManager and CAIMessageRouter globals
  need their real sizes (else sda21 addressing). Passenger.h should include pure3d/tAIMoveableObject.h.
- CMemoryCard.h: FindCard returns bool; CMemoryCardManager.cpp uses a local stand-in.
  list<CMemoryCardSlotInfo>/<MemCardInfo> vs <CMemoryCardInfo>/<CMemoryCardEntry> are the same
  instances under two names in symbols.txt.
- CSoundWrapper.h vs CMemoryCard.h IRefCount clash (GCNManager uses a local CSoundWrapper stand-in).
  CSoundWrapper.h's CollisionSoundPlayer stand-in should switch to game/tWorldObjectCollisionSound.h;
  drop the extern "C" fn_8006F7C0/FA04/FAD0/FF48/FC60 in CSoundWrapper.cpp / tWorldObject.cpp.
- CGuiHudCtf / CGuiOverlayCtfDestination call TextBible::GetString / GetDestinationName as
  extern "C" fn_800C91C0 / fn_800C9288.
- pure3d/tSafeEntityCaster_tTypeFace_.cpp (0x800527D0-0x80052A8C) is DebugInfo's weak tail
  (gcPrimStream::Next, rmt::Vector::Set, tSafeEntityCaster<tTypeFace>::Cast); merge into
  game/DebugInfo.cpp once DebugInfo instantiates them (needs `#pragma inline_depth(0)` near the end).
- game/tAITarget.cpp was split out of tAIMoveableObject: Init fell from 95.8% to 79% after the split
  (constant pool order), Update 67%.
- GCNErrorScreen (0x800C78CC-0x800C8298) addresses its embedded PNG/TTF .data through lbl_80217F20;
  the target uses a data-base register, so allocation shifts. Never put the assets in the repo.
- Codegen: `extern "C" unsigned long __OSBusClock : 0x800000F8;` (address-bound variable) and
  `volatile PPCWGPipe GXWGFifo : 0xCC008000;` give the SDK codegen; cast-pointer macros do not.

## Round 9 follow-ups (Scrooby front end, tIntersectMesh)
- Flags: every scrooby TU (and pure3d/tDrawable.cpp, the Pure2D::Poly TU) uses `#pragma optimize_for_size on`
  (stmw/lmw prologues, no unrolling); several also need fp_contract off. Cleanup round: give the scrooby
  area its own cflags (-O4,s, -fp_contract off) in configure.py, drop the pragmas, rescore (no regressions).
- FeAllocatesMemory.h: `operator new(size_t, int heap)` (0x8011DEE0) must be declared out of line, not an
  inline wrapper; unblocks FeOwner Add* (6), FePage::AddLayer, FeResourceUser Add* (5),
  FePure3dObject::AddPure3dFile, FeProjectLoader::LoadProjectFile; FeResourceManager uses per-class
  stand-ins for it.
- Two different string classes: the 8-byte FeString (include/scrooby/FeString.h, 0x8011D2F0..) and a
  16-byte grow string (0x8011C720.., copy ctor 0x8011C850, operator= 0x8011C8B4, replace-all 0x8011D0F4)
  that FeScreen.h/FeResourceManager.h declare as the TODO stand-in FeStringBuffer
  (FeResourceManager.h must be included before FeScreen.h). Give the 16-byte one a real header.
- Pending TU splits (code for several TUs in one file): scrooby/FePolygon.cpp = FeParent
  0x8010B50C-0x8010C164 + FePolygon 0x8010C164-0x8010CE20; scrooby/FeGroup.cpp = FeEntity
  0x80108AB0-0x80108C48 + FeGroup; scrooby/FeResourceTextBible.cpp = FeResourceTextBible+lPath
  0x801142A0-0x8011492C, tLinearTable 0x8011492C-0x8011513C, FeTextBibleTable 0x8011513C-0x80115628,
  Pure2D::Core 0x80115628-0x80117114.
- FeProjectLoader.cpp has 16 `int unused; // stack padding` locals found by a sweep: replace them with
  the real inline helpers in the final pass. FeResourceManager OnLoadComplete/LoadNext use unused
  char[0x60] padding too.
- Header fixes: Project.h GotoScreenCallback needs inline ctor zeroing m_screen; FeParent.h
  tLinearTableIterator is 0x10 bytes, fn_8010B5FC is ReplaceChild(old,new), fn_8010B620 takes no args;
  FeDrawable.h fn_80107B40 non-static, fn_80107BE0 returns bool, slot +0x10 is DrawDirect(tColour);
  FeMovie.h fn_80109AEC takes an int; FeProject.h SetString74/SetString44/LoadResourceFile =
  SetScreenPath/SetPagePath/SetResourcePath; FeResourceTextBible.h ctor 0x801142A0 takes a name string.
  FeDrawableTodo.h is still included by FeMovie.h/FeOwner.h/FePolygon.h: switch to FeDrawable.h, delete it.
  tColour packs without masks: `(a<<24)|((r<<16)|(b|(g<<8)))`. FeOwner vtable compiles to 0x100 vs 0x17C.
- game/ headers with Scrooby stand-ins to switch to include/scrooby (Drawable, BoundedDrawable, Group,
  Layer, Text, Sprite, Page, Project, Screen, Polygon, Movie): CGuiOverlay.h, CGuiOverlayCtfDestination.h,
  CGuiScreen.h, CGuiScreenMenu.h, CGuiScreenChooseCharacter.h, CGuiMenu.h, CGuiManager.h, CGuiSystem.h,
  CGuiPauseMenu.h, CGuiSequencerAction.h, CGuiSpinningDigits.h, cGridManager.h, DriverAi.h,
  DriverScript.h, Locator.h, NavSolver.h; local copies in CGuiHudCtf.cpp, CGuiScreenOptions.cpp,
  CGuiSequencerAction.cpp. Text slots: +08 GetColour, +0C SetColour(tColour), +10 RestoreDefaultColour,
  +14 GetIndex, +18 SetIndex, +1C GetNumOfStrings, +20 GetString(int), +24 GetString(), +28
  SetString(int,const char*), +2C SetColour(int,int,int). Sprite: +8 SetIndex, +C GetIndex, +10
  GetNumOfImages.
- tIntersectMesh: RTTI names the cache class tIntersectCache (cGridManager.h/symbols call it
  cGroundCache, ctor 0x8005927C, dtor 0x800592D8). Its weak tail is std::map<void*, Entry>, not string.
  msl/tree: CW compiles `clear` before `destroy`, so destroy is not inlined (33.9%); also hits
  CGuiScreenChooseCharacter.
- radmath: add an in-place Vector add member (FePolygon uses a local VectorAdd stand-in).
- Codegen: `#pragma auto_inline off/reset` around a definition stops it inlining into later callers;
  functions defined earlier in a TU auto-inline into later callers (unless they loop); virtual bases
  laid out in declaration order (declare the interface base first); thunks emitted at TU end in reverse
  slot order; `v[i].f` via an inline operator[] gives addi+lwzx, `m_data[i].f` gives add+lwz.

## Round 10 follow-ups (Scrooby utilities, XML, Console, physics)
- Compiler: the physics library (.text 0x80122020-0x80140F64: Ph*, VoidPList, TList_PhUnits,
  pure3d tExportInfo/Loader) is built with GC/1.2.5n (epilogue `mr r3` before `lwz r0`, `addi r1`
  before `mtlr`). configure.py PHYSICS_TEXT applies it by address. Non-physics units regress under
  1.2.5n (BlackMagicLoader, CMapper, Locator_2, CGameControllerWatcher). Console::ObjectScripter
  (0x8011FC64-0x8012167C) is GC/1.2.5 with optimize_for_size. VoidPList shows both epilogue styles:
  check per function when it is decompiled. auto_03_800C9730_text also has the 1.2.5n pattern.
- tools/match.py: add a per-unit compiler note (it already reads mw_version from build.ninja) and
  read @rename/@data lines from included .cpp files too (workers duplicate them in each unit).
- Pending TU splits: game/AsyncFileLoader.cpp = FeTextStyle 0x8011C350, Scrooby::App 0x8011C50C,
  UnicodeChar 0x8011C5D0, FeStringBuffer 0x8011C720, FeString+stricmp 0x8011D2F0, AsyncFileLoader
  0x8011D890, debug stubs 0x8011DD8C, justification names 0x8011DD98, FeAllocatesMemory allocators
  0x8011DE4C-0x8011DF58 (several belong in scrooby/). game/XMLNode.cpp = XML parser 0x8011DF58-
  0x8011EC3C + XMLTree 0x8011EC3C-0x8011F438. game/PhOneDOFData.cpp = PhCollSolver 0x8012BA5C,
  PhComposite 0x8012C930, PhDOFData/One/Three 0x8012D808-0x8012FD3C. game/PhCyl.cpp is the TU
  probably named PhCollEl.cpp (PhCollEl, PhSphere, PhCyl, PhOBBox, PhWall, PhBBox).
- New Scrooby headers to adopt (stand-ins to replace): scrooby/FeStringBuffer.h (FeScreen.h,
  FeResourceManager.h, FePage.h, FeProject.h, FeResourceUser.cpp, FeResourceTextBible.cpp,
  Scrooby_FeProjectChunkHandler.cpp), FeTextStyle.h (FeResourceManager, FeText), App.h
  (CGuiSystem.h), XMLTree.h (FeProjectLoader XmlNode/XmlDocument), AsyncFileLoader.h
  (FeProjectLoader, FeResourceManager), rVector.h (FeResourceManager.h duplicates it with no
  guard), Console_tFunction.h (replace include/game/Console_ObjectScripterTodo.h).
  FeAllocatesMemory.h has opt-in FEALLOCATESMEMORY_OUT_OF_LINE_NEW: make it the default in cleanup.
- Physics stand-in clashes: PhCollEl.h and PhCollData.h define different VoidPList stand-ins under
  GAME_VOIDPLIST_TODO; PhCollData.h and PhizAICollSolver.h define different PhCollisionList under
  one guard (the real one derives from VoidPList). PhizAICollSolver's "PhObj" is PhCollEl (m_type at
  0x3C), its PhContact stand-in is include/game/PhContact.h; PhizAICollSolver.cpp's extern "C"
  fn_8012C874/fn_8012C030/fn_8012C850/fn_8012C108 are PhCollSolver members, fn_80122810/fn_801228D0
  are PhContact::GetPoint0/1. PhCollDetectSub.h m_unk4 is PhPairElList*, m_pad30 a float distance.
  PhBasicObj (0x58 bytes, full layout in PhOneDOFData.cpp) and PhSymMat need a shared header.
- radmath: add rmt::Sqr, Min (a<b?a:b), Max (a<b?b:a), in-place/component-wise Vector::Add/Sub and a
  ScaleAdd(out,a,s,b); physics code matches only with component-wise writes (operator+ temporaries
  cost frame and scheduling).
- Physics frames are 8-0x40 bytes bigger in the target almost everywhere (unresolved; probably inline
  helpers the original used).
- Codegen: switch case bodies emitted in source order; `!p ? 0 : p->x` gives bne/b; `**p = x; (*p)++`
  for float streams; `x / 2.0f` vs `x * 0.5f` differ; class-body inline virtuals emitted at TU end in
  vtable order; `#pragma auto_inline off` applies at definitions, `dont_inline on` at call sites.

## Round 11 (physics library tail, 0x8012FD3C-0x80140F64)

Priority for round 12: unify the Ph* class family. PhRgdBody.h (unguarded), PhSubSTreeObj.h, PhLRgdBody.h and PhBasicObj.h/PhObj.h/PhMovObj.h/PhParticle.h each define PhBasicObj etc. differently; PhUnits.h vs PhRgdBody.h iPhTime; VoidPList stand-ins in PhCollEl.h/PhCollData.h vs the real VoidPList.h. Pending TU splits: PhParticle.cpp (PhMovObj / PhBasicObj+PhObj / PhParticle), PhSTreeObj.cpp (PhSTreeObj / PhSymMat / PhWorld / PhCollEl debug draw). Worker notes follow verbatim.

### W2 PhParticle: 41/83 matched, 74/83 code_ok (9 = PhLRgdBody tail 0x80132234-0x8013263C, given to W1)
Real TUs: PhMovObj 0x8013263C-0x80132E98; PhBasicObj+PhObj 0x80132E98-0x80133F54; PhParticle 0x80133F54-0x801348B8 (file orders PhParticle before PhBasicObj to stop cross-TU inlining). Suggest split.
Header todo: PhSymMat layout in PhOneDOFData wrong (xx,xy,xz,yy,yz,zz); PhBasicObj 0x38=class id, 0x3A=type; PhRgdBody.h stand-in duplicates PhBasicObj/PhObj/PhParticle -> use new include/game/Ph*.h; state sizes PhBasicObjState 0xC, PhObjState 0x5C, PhMovObjState 0xAC, PhParticleState 0x70; symbols GetMass__5PhObj 0x80122808 is PhBasicObj::GetInvMass, GetGroup__6PhBody 0x80090D0C is GetParent; PhVector vs rmt::Vector in hooks; PhUnits has no data (PhizSim m_unk4 wrong); TODO blocks to promote: tRefCounted/tEntity, PhSymMat, PhUnits/iPhLength/iPhTime, iPhBasicObjParam/iPhDynObjParam, tColour, rmt::Sqr + vector scale helper.
Callees: 0x8013F6A4 iPhLength(float), 0x8013F764 iPhTime(float), 0x8013F230 iPhBasicObjParam ctor, 0x8013F40C iPhDynObjParam(float), 0x801A3E64 rmt::Vector::CrossProduct, 0x801A24CC FillTranslate, 0x801A3D30 Matrix::Mult, 0x80100E74 strncpy, 0x801A2BE0 orthonormalise.
### W3 PhRgdBody 10/31 cok 28/31 99.5; PhRgdBodyState 1/1; PhWorldState 1/2 cok 2/2
PhRgdBody TU .text 0x801348B8-0x80136414 (PhRgdBodyState = weak dtor at end -> merge into PhRgdBody). PhWorldState own TU.
NONMATCHING: PhRgdBody ctor (stack slot), vf50 (sched), Integrate (reg/stack).
Header: PhSymMat order conflict (PhContact.h + PhOneDOFData wrong; xx,xy,xz,yy,yz,zz right); PhBasicObj/PhObj stand-ins in tMoveableObject.h, PhBasicObjParam.cpp, PhCyl.cpp, PhOneDOFData.cpp conflict; W3 put stand-ins in include/game/PhRgdBody.h + PhRgdBodyState.h TODO blocks -> should switch to W2's PhBasicObj.h/PhObj.h/PhMovObj.h/PhParticle.h; PhUnits stand-in in Passenger_2.cpp has 3 virtuals, real = 2 (dtor, vf0C); GetType__5PhObj returns short at 0x3A; Quaternion/tEntity/iPhTime stand-ins in PhRgdBody.h.
Handbook: Git Bash rewrites "//..." args -> MSYS_NO_PATHCONV=1.
### W1 PhGenericObj 12/20 cok15/20; tExportInfo 1/1; tExportInfoLoader 1/1; PhOldLoader 1/1; tSafeEntityCaster_PhObj_ 0/4 cok4/4; PhLRgdBody 3/7 cok 7/7 (+9 tail funcs ok)
TUs: PhLoader TU 0x8012FD3C-0x80131B9C (PhGenericObj+tExportInfo+tExportInfoLoader+PhOldLoader+tSafeEntityCaster_PhObj_; code in PhGenericObj.cpp) -> merge, maybe rename to game/PhLoader.cpp. PhLRgdBody 0x80131B9C-0x8013263C (move PhParticle start; drop PhParticle's @renames for 0x801325C8/0x801325D0).
NONMATCHING: CreateObj regalloc, PhLoader::LoadObject frame, ReadCollEl frame, ReadLink offsets, tExportInfoLoader::LoadObject (char[128] hack!).
Header: PhRgdBody.h unguarded stand-ins incompatible with PhBasicObj.h (PhLRgdBody.h duplicates under GAME_PHRGDBODY_LRGD_TODO; PhSTreeObj stand-in local); no shared pure3d header for tChunkHandler/tSimpleChunkHandler/tFile/tChunkFile/tEntityStore/tSafeEntityCaster (PhLoader.h guarded copies); PhVector vs rmt::Vector; PhBasicObj missing GetCollEl(); fn_80131530 = PhFindObject(int,tEntityStore*,u64) called extern "C" elsewhere; PhizSim PhizLoaderA/B fn_80130024/fn_801300AC = PhLoader/PhOldLoader; fn_8013FFB8 stream operator<<(const char*); lbl_802A9878 unnamed bool.
### W6 0x8013E678-0x80140F64: all code_ok except iPhEnv 19/23, VoidPList 24/38 (1.2.5n) -> 30/38 under 1.2.5
TUs: [Scenegraph_Drawable+tSafeEntityCaster_ParticleSystemOnGeom2D_+unk_8013E758] 0x8013E678-0x8013E794; [AccessCounter+unk_8013ED94] 0x8013E794-0x8013EDD0; [PhUnits+TList_PhUnits___+iPhEnv+iPhBasicObjParam+iPhDynObjParam] 0x8013EDD0-0x8013F83C (code in PhUnits.cpp); VoidPList.cpp = 4 TUs: VoidPList 0x8013F83C-0x8013FCD0 (1.2.5n), DebugStream 0x8013FCD0-0x801400C0, tPlatform 0x801400C0-0x8014057C, tBillboardQuad(+Loader) 0x8014057C-0x80140F64 (these 3 are GC/1.2.5!).
ACTION: PHYSICS_TEXT end -> 0x8013FCD0; split VoidPList unit at 0x8013FCD0 (and ideally 0x801400C0, 0x8014057C).
NONMATCHING: iPhSpeed/Length/Time ctors frame+8, DebugStream op<<(int) frame, tBillboardQuad::Display stack, tBillboardQuadLoader::LoadObject stack.
Header: new include/game/VoidPList.h (defines GAME_VOIDPLIST_TODO) - stand-ins in PhCollEl.h, PhCollData.h, PhOneDOFData.cpp should switch; PhCollisionList defined 3 ways (PhCollData.h, PhizAICollSolver.h, PhOneDOFData.cpp); new AccessCounter.h, PhUnits.h (PhUnits, PhUnitsManager, iPhSpeed/Length/Time), iPhEnv.h, iPhBasicObjParam.h, iPhDynObjParam.h -> duplicates in PhizSim.cpp, Passenger_2.cpp, PhBasicObjParam.cpp, PhOneDOFData.cpp, PhCollDetect.cpp migrate; PhUnits slot 0xC = UpdateUnits; PhBasicObjParam.cpp setter offsets wrong (0x8013F3DC sets 0x1C/0x14, 0x8013F3EC sets 0xC, 0x8013F3F4 sets 0x20+0x18); fn_8013EF54 = PhUnitsManager::SetUnits(length,mass,time); p3d::context 0x801402F0 returns tPlatform*; need shared pure3d header (pddi/tContext/tPlatform/tEntity/chunk loaders).
Tool: match.py lacks compiler override flag.
### W5 PhSTreeObj 29/92 cok 52/92 97.7% (40 NONMATCHING, mostly regalloc / frame size from missing inline layers)
TUs: PhSTreeObj 0x80139708-0x8013BE24; PhSymMat 0x8013BE24-0x8013C65C; PhWorld 0x8013C65C-0x8013DBD4; PhCollEl debug draw 0x8013DBD4-0x8013E678 (has __sinit 0x8013E63C). New headers PhSTreeObj.h, PhSymMat.h (defines GAME_PHSYMMAT_TODO), PhWorld.h.
Header: two VoidPList stand-ins (PhCollEl.h m_data vs PhCollData.h PhCollisionList m_items); 3-4 incompatible PhBasicObj defs (PhRgdBody.h unguarded, PhSubSTreeObj.h GAME_PHBASICOBJ_TODO, PhLRgdBody.h GAME_PHBASICOBJ_FAMILY_TODO, PhBasicObj.h m_class 0x38) -> unify; PhBasicObjState ctor (short) vs (PhBasicObj*); PhRgdBody.h slot sigs wrong (0x28 SetMatrix(Matrix*), 0x2C(short), 0x4C(bool)); PhUnits.h unguarded + inline iPh* with value at 0x8 clash with PhRgdBody.h (binary: out-of-line ctors, value at 0x4 per W5 — conflicts with W2 note "value at 0x4 internal, raw at 0x8": reconcile); iPhEnv stand-in in PhWorld.h; AccessCounter.h lacks GAME_ACCESSCOUNTER_TODO define; PhGenericObj.cpp PhSTreeObj ctor arg order should be (PhSubSTreeObj*,int,float,float); PhSubSTreeObj 0x58 is tree depth; PhPairElList::GetPair should be by-ref accessor.
Handbook: // 0xADDR must be alone on line; python open(p,'w').write(expr) truncates first.
Codegen: typed list accessors T*& operator[] + GetNum() in loops; switch jump tables need full case range; a=b=c=0 stores c first.
### W4 PhSubSTreeObj 17/40 cok 31/40 99.7%; _2 3/3 (weak tail -> merge). TU 0x80136414-0x80139624.
Header: PhCollEl.h VoidPList stand-in (GAME_VOIDPLIST_TODO) should include VoidPList.h; PhCollEl.h needs inline GetChildren/GetOwner/GetType/GetExtents; PhOneDOFData.h PhDOFLink stand-in = PhSubSTreeObj; PhVector vs rmt::Vector; PhDOFData slots 0x58/0x5C names maybe swapped; PhBasicObjState vtable 0x18 bytes (null slots?); PhSTreeObj inlines needed (GetScale, GetRoot, GetObj(i), GetParams, GetDt...); VoidPListLock ctor takes PhCollisionList*.
Codegen: inline accessor called through pointer adds a stack slot (not on this); unused named pointer local adds slot; Max if-form; RMT_VECTOR_ASSIGN for by-value vectors.
Tool: workers should use per-worker scratchpad subdirs; match.py -v needs mangled name.

## Round 12 (header cleanup + TU splits) results and follow-ups
Done: scrooby/ area flags (-O4,s, fp_contract off) in configure.py, pragmas dropped; splits CGuiWindow/CNis,
DrawPassenger/DrawTraffic, ClipInfo/fCarPlayer, CPrimGroupShadow/AnimatingObject (+unk_800BF0A0 merged),
FeEntity/FeGroup, FeParent/FePolygon, FeResourceTextBible/tLinearTable/FeTextBibleTable/Pure2D_Core,
AsyncFileLoader -> 8 scrooby TUs, XMLNode/XMLTree, PhCollSolver/PhComposite/PhOneDOFData,
PhMovObj/PhBasicObj/PhParticle, PhSTreeObj/PhSymMat/PhWorld/PhCollElDraw; PhCyl.cpp renamed PhCollEl.cpp.
One VoidPList, PhCollisionList (PhCollData.h), PhCollSolver.h, unified Ph object headers, PhUnits (value 0x4,
user value 0x8), iPhBasicObjParam (0xC restitution, 0x14 friction, 0x18 margin), radmath Sqr/Min/Max/Add/
Scale/ScaleAdd, radcore/IRefCount.h, pure3d/tRefCounted.h, pure3d/tEntity.h (UID as two words), msl/vector
(n,value ctor, copy ctor, out-of-line pop_back, erase), msl/tree (__root() ref, clear inlines destroy 2 levels),
FeAllocatesMemory out-of-line new by default, scrooby/tLinearTable.h, FeDrawableTodo.h deleted.
Left:
- tEntity UID: tWorldObject.h and PURE3D_TENTITY_PE_TODO copies use u64 m_uid (DriverScript, DynamicDataObj
  read it as u64); needs a GetUID() accessor before switching to pure3d/tEntity.h. Other old tRefCounted/
  tEntity copies to switch. CUserController.h/CUserInputButton.h -> radcore/IRefCount.h.
- CGameSettings.h unguarded LevelSound stand-in blocks GCNManager from including CSoundWrapper.h.
- CGuiOverlay.h GAME_GLOBALS_OVERLAY_TODO_GUI2: include TextBible.h; CGuiOverlayCtfGameOver,
  CGuiOverlayDestination, CGuiScreenLoad/Save/Progress/HighScores, GameLoopInfo, PedestrianManager call
  fn_800C91C0/fn_800C9288 instead of lbl_8027ADAC.GetString/GetDestinationName (TextBible declared extern
  before the class body on purpose: complete type switches to sda21 addressing).
- CCarEngineSoundRender: fn_8006FAD0 -> m_collisionSounds->PlayPrimary; then drop the extern in CSoundWrapper.h.
- VehicleAIRenderData (fn_800BCD6C), cRenderEngine (fn_800BCD88), DrawPassenger/DrawTraffic -> CPrimGroupShadow.h;
  cGridLoader -> AnimatingObject.h. ScriptReader tokenizer (0x800BC38C-0x800BCAA8) may be its own TU (no data
  evidence). AnimatingObject Normalize frame 0x18 vs 0x10.
- msl: vector copy ctor frame 0x38 vs 0x30; tAIMoveableObject __sinit frame 0x70 vs 0x20; cdeque iterators
  need user copy ctors (target calls them out of line) but that cost GameLoopInfo 91->81; assign helper
  0x8006E76C; cdeque max_size via std::max on temporaries; list FadeIn/FadeOut need by-value end() (0x800396E0)
  + const_iterator copy ctor (0x8003924C); list<int> ctor 0x8005C718; msl/string weak bodies in cGridLoader.s
  0x80057D1C-0x8005879C (refcounted rep {size,cap,refs,data}, cap multiple of 4). tIntersectMesh.cpp ~line 532
  NONMATCHING comment for clear is stale.
- scrooby: rVector (FeResourceManager.h unguarded inline copy vs scrooby/rVector.h out-of-line); prune the
  copied preludes in the files split from AsyncFileLoader (FeTextStyle.cpp/App.cpp should include their headers);
  FeResourceTextBible.cpp FeNameString stand-in + extern fn_80118408 calls; FeProjectLoader fn_8010B620 extern;
  Pure2D_Core local Poly; FeResourceManager tInventory/tLoadManager/FeApp/FeMovieClip stand-ins; XMLNode needs a
  @stripped XMLNode_UseVectors stand-in. Round 9 items not done: Project.h GotoScreenCallback ctor, FeDrawable.h
  signatures, FeMovie.h fn_80109AEC(int), FeProject.h method names, tColour packing, FeOwner vtable size,
  Console_tFunction.h. Names: 0x8011DF1C operator new[] on a heap; RTTI $addr suffix / __dynamic_cast reloc noise.
- physics: PhComposite.cpp local PhBasicObj/PhSubSTreeObj/PhSTreeObj/PhCollObjLite(=PhCollEl)/pure3d stand-ins
  (m_coll->m_collEl, GetUnk58/64->GetGroup/GetParent, m_massValid->m_hasColl, m_center->m_localCenter,
  fn_8012AC50/801295DC/8012913C/801286D0 = PhCollEl ctor/SetGroup/AddChild/Clone); PhVector stand-in in
  PhOneDOFData.h/.cpp (-> rmt::Vector, then drop PhDOFLink typedef); PhCollSolver.cpp m_unkC -> m_restitution;
  PhizAICollSolver.h int at 0x60 (PhizSim sets 2); PhizSim's PhObj is PhCollEl (coordinate with PhizAICollSolver
  casts); PhBasicObjParam.cpp game-side stand-ins; PhLoader.h pure3d stand-ins; tPose stand-in in PhSTreeObj.h;
  VoidPListLock should take VoidPList*; AccessCounter fn_8013EA0C 3rd param const rmt::Vector&.
  Game-side PhObj stand-ins: tMoveableObject.h, tWorldObject.h, Vehicle, VehicleWheel, SuperCam,
  tAIMoveableObject, DynamicDataObj, cGridLoader, CameraChain, CPrimGroupShadow (unguarded pddiColour),
  CCarEngineSoundRender, AiPlayer, Player, unk_800AE3EC, tWorldObject; PhUnits/iPhDynObjParam stand-ins in
  Passenger_2, TrafficManager, Vehicle, VehicleWheel.
- symbols.txt mislabels: GetMass__9PhRgdBodyFv 0x800B0D1C / AddForce__9PhRgdBody 0x800B0D24 are PhParticle's;
  GetMass__5PhObj 0x80122808 = GetInvMass; GetGroup__6PhBody 0x80090D0C = GetParent; 0x80057944 = SetType;
  0x800786E8 = PhObj::GetTransform; 0x8010B5FC = FeParent::ReplaceChild(old,new); 0x8010B620 takes no args.

## Round 13 (pure3d 0x80140F64-0x80153368: camera, chunk file, context, entity/file, fonts, images, lights, load manager)
- New shared pure3d headers (tRefCounted, tEntity, tChunkHandler, tFile, tChunkFile, tEntityStore, tContext,
  tMatrixStack, tImage, tImageHandler, tGeometry, tLoadManager, ...). Older guarded stand-ins of the same
  classes in game/ headers (CameraChainLoader.h, SplineLoader.h, SimpsonGeometry.h, cGridLoader.h, NAVLoader.h,
  LocatorLoader.h, TriggerVolumeLoader.h, SuperCamDefLoader.h, MissionManager.h, ...) should be replaced by
  includes; tChunkFile.h still keeps fn_80142984/A00/C04/C8C inline wrappers for those users.
- Unguarded stand-ins that clash: tIPUHandler.h and SimpleLoad.h (tFileHandler/tImageHandler with vf0C/vf10 names;
  should include tImageHandler.h / tLoadManager.h; real slots CheckExtension 0x8014EB80, Load 0x8014EC14),
  tBMPHandler.h (tFileHandler), pure3d/tPlatform.h (tRefCounted/tContext; forces local tPlatform copies;
  its tThread is RTTI tTask; add Yield/StartThread/StopThread; 0x801524F8 = load manager Service).
- tEntityStore.h: tInventory is 0x458 bytes (0x8 count, 0xC current, 0x10 bool, 0x14 int stack[16], 0x54 top,
  0x58 tEntityTable* tables[256]) -> fixes tContext ctor; name fn_80150778 / fn_801505F4; the target calls
  tSafeEntityCasterBase's ctor out of line; Find<T>(const char*) adds a stack slot vs the original.
- tImage.h: `static void* operator new(size_t, int alloc = 0)` and tImage8 size 0x438 (4-byte field after the
  palette) would fix ImageBuilder::BeginImage, tImageConverter SurfaceToImage/LockToImage (drop `new (0)`);
  tImageLoaderBuilder stand-in is really tImageFactory (tImageHandler.h). tFile: add GetName(); 0x14 = swap flag.
- tChunkFile.h: add fn_80142C9C (chunk data size) and fn_80142CA4.
- Symbol __ct__11tFileStreamFPCcb is tFileFTT's ctor (RTTI/vtable say tFileFTT); ~15 game files declare a
  tFileStream stand-in. Rename the symbol and the stand-ins together.
- Needed shared headers: radcore IRadFile/IRadFileCompletionCallback (5 conflicting stand-ins: CarSound.h,
  CMemoryCard.h, voiceDialogManager.h, scrooby/AsyncFileLoader.h, tFileFTT.h; slots 0x10 ReadAsync, 0x18
  SetPositionAsync, 0x20 GetSizeAsync, 0x24 GetSize, 0x2C AddCompletionCallback, 0x34 WaitForCompletion);
  pddi (pddiRenderContext / pddiDisplay / gcPrimStream slots listed in A2's round-13 notes); tDrawable
  (vtable 0x8024E124); tPrimGroup (SetShader 0x80155DB8, m_shader 0x8); tShader (m_pddiShader 0x10, ctor
  0x8015A510); tVectorCamera (ctor 0x80163530); tEntityTable (ctor 0x801472E4, size 0x30) + iterators;
  tColour (shared P3D_TCOLOUR_TODO; c = b | g<<8 | r<<16 | a<<24).
- msl: <typeinfo> (std::type_info), <stdarg.h> va_list (8-byte aligned); names for tanf/atanf/sinf/cosf
  (fn_8010328C/80102C34/801034A4/80103310); radmath SphericalToCartesian fn_801A3A50.
- tGeometryLoader / tGameAttrLoader vtables are each followed by 0x14 zero bytes in .data (origin unknown).

## Round 14 (pure3d 0x80153368-0x8016443C: locator, matrix stacks, PNG/Targa/raw handlers, prim groups, shaders, sprites, textures, fonts, typeface, vector camera, vertex list)
- tMatrixStack.h: real interface is under `#ifdef PURE3D_TMATRIXSTACK_REAL`; tContext.cpp still has its own
  TODO tPddiMatrixStack (vf20..vf50). Switch tContext.cpp to the real header, make the tMatrixStack dtor an
  @rename (0x80142E98, it is inline), then delete the legacy `#else` block.
- tContext.h: +0xF4 is the pddi hardware-skinning extension, not GetDefaultShader (slots 0x18 NewPrimBuffer,
  0x28 SetMatrix, 0x2C DrawPrimBuffer); add GetDevice() for +0xE8.
- Shared pddi header needed (TODO blocks in tPrimGroup, tShader, tSpotLight, tSprite, tTypeFace, tVertexList,
  tBasicMatrixStack): pddiPrimBuffer/pddiPrimBufferStream/pddiDevice/gcPrimStream/pddiPrimStream (0x08-0x34),
  pddiShader SetTexture 0x1C / SetInt 0x20, pddiTexture GetWidth 0x24 / GetHeight 0x28, pddiRenderContext
  IdentityMatrix 0x3C, LoadMatrix 0x40, PushMatrix 0x44, PopMatrix 0x48, MultMatrix 0x4C, GetMatrix 0x50,
  BeginPrims 0x74, EndPrims 0x78, 0x7C, GetMaxTextureSize 0x160.
- Shared tColour header (P3D_TCOLOUR_TODO in tPNGHandler, tSprite, tTargaHandler): out-of-line default ctor
  __ct__7tColourFv 0x8010C29C, Set(r,g,b,a), SetAlpha, channel accessors.
- tImageConverter.h: ImageToTexture(tImage*, bool/int) takes a 2nd argument (sprite passes m_noTiling, others 0).
  tImage8::SetIndex (slot 0x44) takes an int. (tImage8 size 0x438 done this round.)
- tImageHandler::Builder slots 0x18 / 0x1C return the image data buffer / palette buffer.
- tChunkFile.h: fn_80142CA4 takes the tFile* returned by GetFile(); fn_80142C9C = chunk data size.
- tFileHandler defined 3x (unguarded in tImageHandler.h and tIPUHandler.h, PURE3D_TFILEHANDLER_TODO in
  tLoadManager.h) with different slot-0x10 names (LoadObject vs Load). Unify.
- tEntityStore.h Find<T>: original calls MakeUID__5tNameFPCc, ours fn_80146F38.
- tRefCounted.h: Release compares the count unsigned; add a release-and-clear template (PURE3D_RELEASEREF_TODO).
- tGeometry.h / SimpsonGeometry.h: TODO tPrimGroup under PURE3D_TGEOMETRY_SGEO_TODO -> include tPrimGroup.h;
  tGeometry.h should include tDrawable.h.
- tCamera.cpp: TODO tVectorCamera + extern fn_801635FC/80163620/80163644 -> tVectorCamera.h SetDirection/SetVUp/SetPosition.
- GCNErrorScreen, GCNManager_3, Pure2D_Core, CGuiSystem: extern fn_801624E8/801628FC/801629E8/80163438 -> tTypeFace names.
- game/Console_ObjectScripter*: `Pool` stand-in is pure3d tMemHeap (tMemHeap.h).
- radmath: fn_801A23BC rotate-XYZ fill (Matrix*, x, y, z). Shared libpng 1.0.3 header (entry points listed in
  tPNGHandler.cpp TODO block; png_info pixel_depth 0x1E). DebugStream fn_8013FE4C(int)/operator<<(const char*).
- tLight.h: full tSpotLight layout (direction 0x20, position 0x2C, attenuation 0x38, range 0x44, cone 0x48).
- tFont: ~tFont inline (PURE3D_TFONT_INLINE_DTOR); tBitmapGlyphRetriever (0x10 widths, 0x14 glyph array) and
  tGlyphPacker need a shared header.
- tVertexList: value-returning inline accessors for format/count (tPrimGroup uses ::GetVertexFormat TODO helpers).
- Multiply-add: pure3d has no fmadds anywhere; workers used per-file `#pragma fp_contract off` or named temps.
  Candidate: build pure3d with `-fp_contract off` (rescore all pure3d units first).
- Stand-in extern "C" fn_ declarations clash across headers (fn_801634D8 int vs size_t): keep each in one header.

## Round 15 (pure3d 0x8016443C-0x80172EBC: view, frame controllers, camera animation, channels, compound mesh, composite drawable, drawable pose, events, expressions, light animation, multi-controller, poly skin, pose, pose animation)
- tChunkFile.h: new GetString(char*) (GetPString with a nested inline level, one more stack slot). Different TUs
  need different shapes; changing GetPString itself regressed 6 units. Loaders still short of frame slots
  (tExpression*, tLightAnimation, tEntityChannel::Load) may match with GetString.
- Systemic "frame too small by 0x8-0x28": each nested value-returning inline accessor adds a slot. Workers used
  accessor inlines where found, otherwise `float pad[N]` fillers (tFrameController.cpp). Revisit fillers in the
  final NONMATCHING pass.
- Shared DebugStream header (operator<<(const char*), operator<<(int), fn_8013FE4C(int)): TODO blocks in
  tCompoundMesh, tPoseAnimation, tPNGHandler, tImageConverter.
- radmath quaternion/euler helpers fn_801A23BC/fn_801A2F74/fn_801A3084/fn_801A3134/fn_801A3430 (TODO in tPoseAnimation).
- pddi hardware skinning extension (tContext +0xF4): Begin 0x20 / End 0x24 (TODO in tPolySkin).
- tRefCounted.h: ReleaseRef / tRefRelease(T*&) release-and-null template still behind PURE3D_RELEASEREF_TODO
  or private copies; ref-assign matched via a `tRefCounted*` local (tDrawablePose/tCompositeDrawable SetPose).
- tChannel.h: tVectorChannelLoader/tRotationChannelLoader m_version is really the joint index set by Load.
- tDrawablePose.h: tCompoundMesh has an unknown word at 0x1C right after tDrawablePose (size 0x1C); maybe tDrawablePose's.
- tEvent.h: game-side tEventRecipient TODOs (Passenger_2, BurnsAi, Pedestrian) declare HandleEvent(tEvent*); the
  real slot 0xC takes (tEvent*, void* userData) -> names.txt HandleEvent__...FP6tEvent may need `Pv`.
  Passenger_2's tEvent TODO -> include tEvent.h (fn_8016CB88 = tGenericEvent::GetType, fn_8016CB98 = GetData).
- Misnamed symbol: GetUID__Q218tCompositeDrawable15DrawableElementFv 0x8012D400 (from game/PhComposite.cpp) is
  DrawablePropElement::GetUID.
- Round-16 owners: fn_80178C84(tSkeleton*) creates a tPose (extern TODO in tDrawablePose.cpp, tAIMoveableObject.cpp);
  tEffect (slots 0x20-0x2C, SetVisible 0x30) TODO in tCompositeDrawable; tDrawList entry RTTI name is
  DisplayListDrawable (symbols say tDrawListEntry); tFrameController.cpp TODO blocks for tEffect, tTextureAnimation
  (m_material 0x24), tVisibilityAnimation (GetSceneGraphUID 0x8017B180), Scenegraph, and controller ctors
  0x8017B218 / 0x8017B618 / 0x8017944C / 0x8017E4A8 (+ SetMaterial 0x801795C8, SetEffect 0x8017E654).
- tExpression.h: tPoseExpressionMixer (ctor 0x80172EBC) / tVertexOffsetExpressionMixer (ctor 0x8017A03C) TODO in tExpression.cpp.
- Splitter: tTimeIndex::FindIndex's dead trailing blr was split off as fn_80167A54.
- Codegen notes from workers: `new T[n]` for POD-with-ctor types emits __construct_new_array; the original used
  `(T*)new char[n*sizeof(T)]` / `delete[] (char*)p`. CW evaluates inline-call arguments right to left. CW stops
  inlining at 4 nested levels. `!(a<b)` instead of `a>=b` avoids cror. Weak tSafeEntityCaster<T>::Cast
  instantiations are emitted in reverse order of first use.

## Round 16 (pure3d 0x80172EBC-0x80180530: pose expression mixer, sequencer, skeleton, texture / vertex-offset / visibility animation, optic effects (corona, lens flare), effect controller, particle arrays, generators)
- tFrameController.cpp TODO blocks: switch to the new headers (tEffect.h, tTextureAnimation.h, tVisibilityAnimation.h);
  the real class names are tVisibilityAnimationController / tCompDrawVisibilityAnimationController; texture m_material 0x24.
  tCompositeDrawable.cpp tEffect TODO -> tEffect.h. tExpression.cpp tVertexOffsetExpressionMixer TODO -> tVertexOffsetExpression.h.
  tDrawablePose.cpp / tAIMoveableObject.cpp extern fn_80178C84 -> tSkeleton::NewPose (tSkeleton.h).
- tEvent.h: tEventAnimation is 0x30 bytes (ParseEventAnim news 0x30); tGenericEvent::GetType returns unsigned int.
- tSequencer.h: SkipToCloseBrace / CopyToken could become tSEQTokenizer inlines (declared before GetToken);
  tEventOriginSequencer::vf08 and ~tSEQFileHandler are weak inlines. Sequencer .seq parser functions are 82-95%:
  every inlined GetToken keeps an unfolded `buf != 0` test (addic. r0,r1,X) and frames are 8-0x18 bigger.
- tPolySkin.h: add GetPrimGroup(int) / GetNumPrimGroups() (local stand-in in tVertexOffsetExpression.cpp).
- tShader.h: pddiShader TODO block and inline tShader::SetTexture (in tTextureAnimation.cpp).
- Scenegraph headers: Scenegraph::Node, Visibility (m_visible 0x28), Scenegraph (m_root 0x10), fn_80190A10 find
  node by UID (TODO in tVisibilityAnimation.cpp; round 17+ Scenegraph units).
- Shared pddi render-context / prim-stream header: BeginPrims 0x74, EndPrims 0x78, SetZWrite 0x148 / GetZWrite 0x14C,
  slots E0/E4/F0/F4. Copies in tSprite, tBillboardQuad, tOpticEffect, tCorona, tLensFlare.
- fn_801634D8 / fn_80163500 temp-heap alloc/free: tImage.h and tChannel.h declare fn_801634D8 with size_t vs int.
- radmath: fn_801A3A50 spherical->cartesian; fn_801A35A8/35D8/3688 8-byte random generator ctor/dtor/GetFloat;
  fn_80188520(centre, spread) random value (tParticle utility, round 17); Matrix in-place Mult out of line at
  0x8017FA14 (file-local MultMatrix in tGenerator.cpp). qsort = fn_800FF7DC.
- tEmitterInstance : tParticle with rmt::Matrix fields at 0x64/0xA4/0xE4 (world = E4*A4*64), for round 17.
- Codegen notes: auto-inlined small members defined earlier in the TU need `#pragma auto_inline off` when the
  original kept them out of line (CountTokens); an inline defined before a callee's out-of-line definition keeps
  that call out of line; member inline accessors add a stack slot, free inlines don't; `switch(x)` gives cmpw
  where `if (x == K)` gives cmplw; bool from comparison via if/else assignment avoids mfcr; `GetLong() ? true : false`
  for bool stores; locals get registers in declaration order.
- Tool: match.py ignores annotations inside #included .cpp files; cmp.py lists unrescored units as "REGRESS None".

## Round 17 (pure3d 0x80180530-0x8018FC1C: particle system loaders, tParticleSystem, tParticle, forces, particle utilities, emitters + emitter instances, particle collision)
- radmath/matrix.hpp: `Matrix::Mult(const Matrix&, const Matrix&)` should return `Matrix&` (*this): callers copy from r3.
  Tested locally: tParticlePlaneForce UpdateBounded 90->99.2%, Update 84->99.6%; also helps tParticlePlaneCollision
  Update/UpdateBounded (extern "C" stand-in in tParticleCollision.cpp). Rescore all radmath users.
- radmath: rmt::Randomizer class (0x801A35A8 ctor, 0x801A35D8 dtor, 0x801A363C Int, 0x801A36F0 FloatSigned): TODO block
  in tParticleUtil.cpp. tParticleUtil.cpp still calls extern fn_801A3BC4 = Vector::Transform(const Matrix&).
- tChunkFile/tFile::GetUWord returns short; should be unsigned short (loader casts).
- tParticle.h tPointParticle::m_colour (0x64) is really a tColour, but changing the type regressed tParticle ctors
  (init-list form reloads the static) - tEmitter.cpp casts `*(tColour*)&p->m_colour`.
- tContext: fn_80143544 = WorldToView(const rmt::Vector&, rmt::Vector*) member (extern stand-in in tEmitter.cpp).
- Shared tPlatform header (static Get(), Yield(), inline GetContext() returning m_context): tEntityStore.h stand-in
  clashes; tEmitter.cpp uses PURE3D_TPLATFORM_A_TODO / PURE3D_TPLATFORM_GET_TODO guards.
- Shared gcPrimStream / pddiRenderContext header (stride 0x3C: pos 0, normal 0xC, uv 0x18, colour 0x38; m_current 0x14,
  m_verts 0x18; BeginPrims 0x74 / EndPrims 0x78): copies in tEmitter.cpp, tCorona.cpp (see Round 16 bullet).
- game callers: ParticleEffects.cpp / VehicleAIRenderData.cpp declare a local tParticleSystemInstance and extern
  fn_80185558 (= SetParameter(int, float)) / fn_801855E8 (= GetNumParticles()): switch to pure3d/tParticleSystem.h.
- Codegen notes: pure3d has no RMT_VECTOR_COPY_CTOR (bitwise Vector copies); tPlane copies need RMT_VECTOR_ASSIGN
  (float-wise); `Vector n(p.x, p.y, p.z)` beats `n(p)`; CW inlines 3 nested levels, deeper calls become weak
  out-of-line copies (tPlatform::GetContext 0x8018CC58); `#pragma inline_depth(N)` is TU-wide (decided at TU end),
  restore with inline_depth(smart); `#pragma dont_inline` doesn't affect in-class inlines; an unused named local
  (`int version = file->GetLong();`) keeps its stack slot; a matrix passed by value to an inline setter leaves a dead
  0x40 slot; `case 1: ... case 0: default:` gives `cmpwi 1; beq; bge def; b def`.
- Tool: match.py counts a `// 0xADDR` line placed before an @rename line as an annotation; "N annotations but N+1
  functions" warning is harmless when the extra one is an @rename'd __sinit.

## Round 18 (header cleanup) results and follow-ups
Done: radmath Matrix::Mult returns Matrix&; radmath/random.hpp (rmt::Randomizer), radmath/quaternion.hpp (rmt::Quaternion,
all RMT_QUATERNION_TODO stand-ins gone), Vector::Transform/Rotate/ExtractEulerYZX, Matrix::FillRotateYZX, rmt::SphericalToCartesian
(all fn_ callers switched); include/pddi/ (pddiTypes, RenderContext, Shader, Texture, Device, PrimBuffer, PrimStream); tShader inline
setters; tSpotLight layout + setters; tVertexList accessors; tPlatform.h real class (Get/Create/Yield/StartThread/StopThread/GetContext);
tInventory 0x458 layout + SelectSection/GetCurrentSectionUID; Find<T> uses tName::MakeUID; tRefCounted::Release(T*&) (free copies gone);
tMatrixStack real interface only; tContext +0xF4 = pddiExtHardwareSkinning, GetDevice; tFileHandler.h (shared, slot 0x10 Load);
tColour.h; tImage operator new(size_t, int = 0); ImageToTexture(tImage*, int); tChunkFile::EndInset; tChunkHandler vtable is
{dtor, Load, CheckChunkID} (ReleaseObject is tSimpleChunkHandler's); game loaders use real tChunkHandler/tChunkFile; tFrameController/
tCompositeDrawable/tExpression on round-16 headers; game particle callers on tParticleSystem.h; tEvent.h in Passenger_2/BurnsAi/Pedestrian
(HandleEvent now FP6tEventPv); tEventAnimation 0x30; tPolySkin GetPrimGroup/GetNumPrimGroups; stale done.txt entry game/unk_800826A8.cpp removed.
Left:
- tEntity u64-UID stand-ins in tMoveableObject.h (21 users) / tWorldObject.h block real pure3d headers in VehicleAIRenderData,
  tAIMoveableObject, Lane, LaneManager, other Passenger.h users (need GetUID(); CtfManager u64 conversion). Passenger.h tFrameController
  include also clashes with tChunkHandler stand-ins in PedestrianManager_3, TripMission, TripManager, BurnsDriverAi.
- tAIMoveableObject local tPose is really tPoseAnimationController (ctor 0x80172134, SetPose 0x801722B4); m_pose 0xB8, pose at 0xC0.
- tVertexOffsetExpression::SetTarget keeps a free GetPrimGroup inline (member inline costs 99.77 -> 99.59).
- GetUWord still short: switch PhLoader's 3 GetUWord calls to GetWord, then make it unsigned and drop tParticleSystemLoader casts.
- TriggerVolumeLoader keeps a GetFloat stand-in (real one-level inline shrinks Load's frame 0x18); NAVGraph.h PURE3D_TENTITY_NAV_TODO
  blocks NAVLoader.h; SimpsonGeometryLoader.h SGEO stand-ins block SimpsonGeometry.h -> tGeometry.h; tDrawable.h SGEO guard mostly dead.
- tSprite: include tColour.h, ImageToTexture(image, m_noTiling), EndInset, `new tImageN`, shared pddiTexture (blocked by tImageConverter.h's
  unguarded pddiTexture/pddiSurface/pddiDisplay/pddiLockInfo/pddiRect -> should include pddi/pddiTexture.h). tTexture.cpp EndInset;
  tTextureFont: drop ImageToTexture + pddiShader stand-ins (then tShader.h can include pddiShader.h directly).
- tTypeFace: tTypeFaceHandler::LoadObject -> Load (slot 0x10); drop tImage8T stand-in. GCNErrorScreen (local tFont = tTypeFace) and
  Pure2D_Core (tFontBuilder = tTypeFace, tFontTexture = tFileMem ctor 0x80147D18, fn_80147BD0 = tFile::SetFilename) need a stand-in purge
  before they can include tTypeFace.h. 0x80163438 (utility.cpp) = open-file helper returning new tFileFTT(name, sync), unnamed.
- fn_801634D8/fn_80163500: one home (pure3d/utility.h); copies in tChannel.h (int), tDrawList, tDXTNHandler, tFile.cpp, tGenerator,
  tPrimGroup, tShader, tTypeFace, tParticleSystemLoader. tDXTNHandler has no header.
- extern fn_80152A20 (= tLoadManager::GetHandler) + local tFileHandler stand-ins: tDXTNHandler, cRenderEngine, LanguageSelect, LoadManager,
  FeResourceManager, CGuiOverlayCtfDestination.h. tLoadManager.cpp / tFileFTT.cpp local tPlatform stand-ins -> tPlatform.h (tTask*).
- pddi copies still outside include/pddi: tContext, tEmitter, tParticleSystem, tPolySkin, tTextureFont, tTexture.h, tView, tCamera,
  tDirectionalLight, tDrawable_2, tPlatform.cpp, Pure2DPoly.h, ~25 game files (CPrimGroupShadow, DebugInfo, Draw*, cRenderEngine, SkidMark.h...).
  Slot names: 0xE0/E4 EnableZBuffer/IsZBufferEnabled, 0xF0/F4 SetZWrite/GetZWrite, 0x148/14C EnableFog/IsFogEnabled, 0x160
  GetMaxTextureDimension, 0x90 EnableLight. tParticleSystem m_unk70/71 = zbuffer/zwrite, its "m_zWrite" is fog.
- tColour guards: tView.h PURE3D_TCOLOUR_TODO vs tColour.h P3D_TCOLOUR_TODO clash; SkidMark.h own copy. tPointParticle::m_colour -> tColour.
- tContext: GetDefaultShader (0x8014358C) is the skinning-extension accessor (rename with tPolySkin/tPrimGroup); fn_80143544 member needs a
  name (WorldToView taken by 0x801433C4); tEmitterInstance stand-in uses the old Fv name. tPlatform StartThread/StopThread now FP5tTask.
- tRefCounted::Release is still fn_8015A4C0 with weak Release__11tRefCountedFv copies. tFont/tDrawList/tDrawable_2/tDirectionalLight local
  tDrawable/tInventory/pddi stand-ins. tSequencer.h tSequencerLoader::ReleaseObject unneeded.
- radmath: radmath.hpp could include quaternion.hpp/random.hpp (rescore all); 0x801A2194 probably Matrix::FillRotate(axis, angle);
  fn_80188520/fn_80188598 tParticleUtil random helpers unnamed (C++ in tEmitter.h vs extern "C" in tGenerator.cpp).
  Quaternion arrays need `new char[]` / `delete[] (char*)` (real Quaternion has a ctor).
- tSkeleton LoadObject frame 0x190 vs 0x198 (pre-existing).

## Round 19 (pure3d Scenegraph + GC PDDI backend 0x8018FC1C-0x8019E300)
New: include/pure3d/scenegraph.h, scenegraphLoader.h; include/pddi/gc/ (gcContext, gcPrimBuffer, gcDevice, gcDisplay, gcSurface,
gcSkinBuffer, gcMISkinBuffer, gcTexture, gcExtBufferCopy, gcShader); pddiBaseContext.h, pddiBaseShader.h, pddiDisplay.h;
include/sdk/ (types, os, gx, vi: real SDK names declared on the fn_ addresses). First CW `asm` functions (paired-single skinning loops).
Follow-ups:
- Switch scenegraph stand-ins to pure3d/scenegraph.h: CGuiSystem.h, DrawTrigger.h, CNisManager.h (fn_80192324 = Scenegraph::Loader),
  cRenderEngine.cpp (L_80192324/L_801922A0 = Loader/Loader16, fn_801901F8 = TransformAnimationLoader ctor), CGuiHudScore/Timer,
  tVisibilityAnimation (fn_80190A10 = Scenegraph::FindSubNode; Visibility::m_visible 0x28), Scenegraph_Drawable.cpp (0x8013E680 =
  Drawable::GetDrawable; agree on one name). These four lost a reloc-name match after sync_names (CNisManager, DrawTrigger,
  tPlatform, tSafeEntityCaster_tTypeFace_) for the same reason.
- scenegraph.h keeps a tDrawList stand-in (PURE3D_TDRAWLIST_TODO) -> real tDrawList.h; s_identity uses an IdentityMatrix stand-in
  (radmath Matrix(16 floats) ctor 0x801A1EEC missing).
- pddi stand-ins to switch: tImageConverter.h, FMVPlayer.cpp (fn_80196D68 = gcDisplay member, blank video), tContext.cpp, tPlatform.cpp,
  tTexture.cpp -> pddiDisplay.h/pddiDevice.h/gc/gcDisplay.h; tSafeEntityCaster_tTypeFace_.cpp -> gcPrimStream::Flush; AccessCounter.cpp,
  tBillboardQuad.cpp own gcPrimStream copies; CPrimGroupShadow.h own pddiColour (clashes with pddiTypes.h).
- sdk/types.h u32 = unsigned long: local game externs using unsigned int (tPrimGroup DCFlushRange) clash once they include sdk/os.h.
- pddiShader vtable (0x8025A7E8) is 0x38 bytes: SetPass/SetupShader/EndShader/GetPasses belong to pddiBaseShader; callers
  (gcContext.cpp, CPrimGroupShadow.cpp) need pddiBaseShader* first.
- pddiObject header: aligned alloc fn_801A1E68 / free fn_801A1EC8 still local externs (pddiObject TU 0x801A0E38..).
- pddiRenderState (0x8019E218, local class in pddiRenderState.cpp) is the head of the pddi state TU continuing at pddiViewState
  0x8019E300: extend/merge next round. gcSurface .data precedes gcDisplay's: gcSurface may be part of the gcDisplay TU.
- Not at the GC bar yet: gcTexture Swizzle32/Swizzle8/Swizzle4 (address reassociation), TransformAnimationController::UpdateBlended 92%.
- Many +8 frame gaps: inline accessors that copy into a local before returning (GetFlags, p3dStack, pddiColour Red()) tune frame size.

## Round 20 (pddi state/context/tail, radmath, all of radcore 0x8019E218-0x801FC300; third-party 0x801A3F00-0x801D03E4 stays asm)
- One shared radcore object header: radObject/radRefCount/radMemoryAllocator still come from the game/duckInfo.h TODO block;
  ref<T> is copied ~5x behind different guards (TODO_HEADER_RADCORE_REF etc.) -> radcore/radobject.hpp + ref.hpp
  (operator=(const ref&) compares m_p != r.m_p and loads m_p first; out-of-line weak copies exist, e.g. 0x801F1508, 0x801F5988).
  Also radKey/radMakeKey, radMemory externs, IRefCount vtable lbl_80205F64 (`__vt__9IRefCount`).
- One real radSound HAL header: radsoundclip.h, radsoundutil.h, radsoundbuffergcn.h, radsoundvoicegcn.h, radsoundstreamplayer.h
  each hold partial HAL copies (IRadSoundHalVoice/Buffer/MemoryRegion/LoadQueueCallback, radSoundHeaderData,
  IRadSoundHalSystemTimers; guards RADSOUND_GCN_OBJECT_TODO_DECLARED, RADSOUND_STREAMPLAYER_TODO_DECLARED,
  RADSOUND_HAL_STREAM_TODO_DECLARED). fn_801F799C returns IRadSoundHalSystem* (radsoundutil.h says Timers*).
  IRadSoundPlayer vf30 = float GetVolume(), vf94 = unsigned play position (ms). radsoundutil.h's IRadSoundStreamPlayer copy ->
  radsoundstreamplayer.h; MovieAudioBuffer's IRadSoundStreamPlayerMovie stand-in -> same.
- Game-side copies to switch to the real radcore headers: GlobalSound.h (fader -> IRadSoundFade, HAL listener ->
  radsoundhallistener.h, namespace GetInstance slot 0x20, load-queue callback), ClipInfo/fCarPlayer/soundPlayer/PlayerManager/
  tWorldObjectCollisionSound clip copies -> radsoundclip.h, CMemoryCard.h -> radfile.h (OnDriveError 4 args),
  CGameControllerSystem.h -> radcontroller.h, ragePlayList.h IRadString -> radstring.h, FMVPlayer.h -> radmovie.h
  (real callback OnMovieEvent(IRadMoviePlayer*, int) at slot 0x8), radcontrollergcn.h timer copy -> radtimer.h,
  radtypeinfo.h file interface copy -> radfile.h, radnamespace.h IRadTypeInfo* block -> radtypeinfo.h.
- radfile.h: slot 0x20 GetSizeAsync(unsigned*), slot 0x34 WaitForCompletion; radFileOpen fn_801DA96C declaration.
- SDK: sdk/dvd.h (TODO block in radgcndvddrive.cpp), os.h DCStoreRange fn_800CDF2C (now in movieplayer.h), AI/AR/OS sound-mode
  fns in radsoundhalsystemgcn.cpp (ARFree takes u32*), ARQRequest + ARQPostRequest in radsoundvoicegcn.cpp.
- radmath: fn_801A3830 = rmt::CartesianToPolar (BurnsDriverAi, BusDriverAi, DriverScript, Passenger_2 externs); MSL math
  fn_801034A4 sinf, 80103310 cosf, 80102C34 atanf, 80102E28 asinf, 80102EF4 acosf, 80102F38 atan2f; scenegraph's
  IdentityMatrix stand-in -> Matrix(16 floats) ctor 0x801A1EEC.
- pddiDebugFont (8 bytes) is local to pddiDebugFont.cpp -> shared header (pddiBaseContext holds one at +0xFC).
- C++-declared fn_801D7F08/801D9260/801D0420/801D16B0 -> extern "C" or real names; fn_801D038C debug print, fn_801D03B4 fatal.
- Stale comments: ~17 files still say code lives in game/pddiObject.cpp (gcContext, gcDevice, gcDisplay, gcSkinBuffer, tChannel,
  radmath/*.hpp, pddiTypes.h, pddiBaseContext.h); movie*/radsoundbuffergcn/radsoundstreamplayer headers name provisional paths.
- Not at the GC bar / portable NONMATCHING worth a polish pass: radsoundvoicegcn UpdateMix/SetAuxEffect, reverb ctor (target
  calls weak SetParameter 0x801F9BD4), radgcnmemcarddrive (14), radscript (5), remotecommandtarget (8), radmath quaternion (4).

## Round 21 (shared-header cleanup) follow-ups

### radcore core (worker A)
- ref<T> keeps an `Address()` stand-in for typeinfo ctor sites that must not take operator&'s stack slot; real construct unknown.
- Inline bodies in widely included radcore headers shift `@N` labels: keep `radMakeKey` out of radobject.hpp (it lives in radtypeinfo.h).
- fn_801D0420 / fn_801D16B0 (radDispatchCreate? radMemoryCreatePool?): real names need a symbols.txt rename plus @rename in raddrive.cpp / radtimer.cpp.
- Remaining typeinfo / radscript / remotecommandserver+target FRAME-PADs and "extra slot" NONMATCHINGs are not explained by ref operator& / operator->.
- scrooby/AsyncFileLoader.h still has a TODO copy of IRadFile / IRadFileCompletionCallback -> radcore/radfile.h.
- ref.hpp still sets the old guards (RADCORE_REF_DEFINED, TODO_HEADER_RADCORE_REF, RADCORE_REF_ONLY_TODO_DECLARED); drop once no copies remain.

### files / sdk / radmath (worker C)
- radFileOpen (fn_801DA96C) decl in radfile.h keeps all-int params; ~13 local all-int copies remain (AsyncFileLoader, CarSound, voiceDialogManager, tFileFTT, Console_ObjectScripterTodo.h, scrooby App/FeDebug/FeJustification/FeString/FeStringBuffer/FeTextStyle/UnicodeChar). Switch them, then give the decl real bool/unsigned types and drop RADCORE_RADFILE_NO_C_API in raddrive.cpp.
- OS_BUS_CLOCK: os.h declares `__OSBusClock : 0x800000F8` but the macro reads through a pointer (gcDisplay SwapBuffers 99.7 vs 99.5); GCNManager #undefs it for the hoisted form. The two TUs disagree.
- radstring.h's inline GetThisAllocator belongs on radObject in radobject.hpp.
- radfile.cpp declares the open-file limit lbl_802A9A48 locally.
- raddrive.cpp keeps local externs for the DVD/memcard drive create functions (fn_801DEBF0 / fn_801DF484).
- IRadFile slot 0x44 still named vf44 (GetFileHandle).

### tEntity / game objects (worker D)
- Real pure3d tEntity looks 8-byte aligned (u64 tUID) but pure3d/tEntity.h stores the UID as two words. Evidence: DynamicEventTriggerMaker locator at +8 after a bool; CameraChainLoader new 0x38 (two words gives 0x34); PhObj 0xA0; many derived classes carry explicit tail pads (m_unk1C/m_unk3C/m_unk54 in tLight, tSpotLight, tPointLight, tCameraAnimation, SimpsonGeometryLoader, Locator subclasses). CW never reuses base tail padding. Fix = u64 UID AND remove those pads together (UID alone regressed ~20 pure3d units). Until then Locator.h, CameraSpline.h, PhBasicObj.h keep u64 tEntity stand-ins.
- tMoveableObject.h still has its own tWorldObject/PhObj stand-ins: game/tWorldObject.h lacks fn_8008BE5C / fn_8008ACA4 (member names), Pedestrian needs void*->rmt::Vector*, tWorldObjectEvent duplicated in Traffic.cpp.
- VehicleAIRenderData.cpp: local tCamera/tDrawable/tInventory stand-ins block real tPoseAnimation.h / tAnimation.h.
- tAIMoveableObject.cpp: local tSkeleton, tDrawablePose, tAnimPlayer stand-ins + fn_801745D8..fn_80174B3C player externs.
- NAVLoader.cpp / TriggerVolumeLoader.cpp: tInventory PushSection/PopSection still externs (fn_80150674 / fn_80150754).

### pddi / pure3d / scenegraph (worker E)
- tColour default ctor disagreement: tView/tLight/tTextString/tCorona/tLensFlare/tTextureFont/tTypeFace need inline `tColour() {}`; switching tCorona/tFont/tLight/tTextString/tView.h to tColour.h (out-of-line ctor, weak 0x8010C29C) regressed 8 units (tView 99.9 -> 84.8). Needs a knob or explanation before the five copies go.
- p3dContext two forms (pure3d returns directly, game keeps a local): many game .cpp still carry their own copy over fn_801402F0 -> switch to tEntityStore.h + PURE3D_P3DCONTEXT_GAME_FORM. New knob PURE3D_SAFECASTER_CTOR_OUTOFLINE (game TUs call tSafeEntityCasterBase ctor out of line).
- radmath lacks rmt::Vector4 (local copy in CPrimGroupShadow.cpp, + fn_801A3E64 CrossProduct extern) and rmt::Sphere (local in DrawTrigger.cpp).
- tCamera.cpp keeps local Tan/ATan/Sin/Cos/SinCos wrappers (probably radmath's).
- CNis.h NIS_PURE3D_TODO, CNisManager.h and cRenderEngine L_xxxx loader stand-ins remain (become abstract vs real tChunkHandler; must derive tSimpleChunkHandler). tIPUHandler.h/tImageHandler.h/tBMPHandler.h carry unguarded tFileHandler stand-ins that clash. D's prepared SGEO switch (SimpsonGeometryLoader.h/SimpsonGeometry.h/.cpp, LoadObject 99.66->99.70) waits on cRenderEngine; copies in the ffb47248 scratchpad R21D\new.
- tLoadManager::GetHandler (fn_80152A20) stand-ins in LanguageSelect, LoadManager, FeResourceManager, CGuiOverlayCtfDestination.h.
- tSafeEntityCaster_tTypeFace_, AccessCounter, tBillboardQuad pddi stand-ins; tSprite/tTypeFace local blocks; SkidMark.h/DebugInfo.h tColour.
- CGuiSystem.cpp externs for inventory section fns fn_80150090/80150674/80150754/801503B8/80150154.

### radSound / movie / game sound (worker B)
- radSoundVector user copy ctor (loads z,y,x stores x,y,z) needed by game TUs: in radsoundhal.h under `#ifdef RADSOUND_VECTOR_GAME_COPY` (GlobalSound.h defines it); unconditional costs radSoundHalListener::CalculatePositionalInfo 0.08%.
- radsoundbuffergcn.h radSoundBufferGcnGetEncoding (result-local) vs radsoundheader.h early-return GetEncoding: two inline copies of one function, the TU groups need different frames.
- GlobalSound::fn_800644CC keeps an IRefCount* param (symbols.txt mangling ...FP9IRefCount).
- RAD_CEMENT_LIBRARY_TODO IRadCementLibrary copy shared by GlobalSound.h, CGuiSystem.h, CNisPlayer.h, GameStateWatcher.h -> radcementlibrary.h everywhere at once.
- GlobalSound.h MusicCallback (vf08/0C/10) + radSoundEventFn/radSoundCallbackFn typedefs still game TODOs; ragePlayList.h IRagePlayListVolume.
- Local externs left: radsoundmath log10f (fn_80103010) / pow (fn_80102C0C) (add to msl/math.h), fn_801EA770/fn_801EA80C (no radsoundmath header), rand fn_800FF94C in radsoundplaylist.cpp.
- ClipInfo.cpp / fCarPlayer.cpp keep a LevelSound stand-in (LevelSound.h clashes with DialogQueue.h); LevelSound.h IRadSoundObject stand-in takes radSoundVector by value.
- IRadMovieScreenPlayer slot 0x54 still vf54.
- Stale "provisional unit" TU-range comments in radsound/movie headers (radsoundbuffergcn.h, radsoundhallistener.h, radsoundheader.h, radsoundmemoryregion.h, radsoundstreamplayer.h, radsoundutileventsequencer.h, radsoundeffectgcn.h, ragePlayList.h, GlobalSound.h).
- TriggerVolume.cpp: SphereTriggerVolume ctor lost "matched" to a literal-pool label renumber (@65 vs lbl_802AAB30), code identical; noise.

## Round 22 (polish) follow-ups
- One shared pure3d ref-assign template `template<class T> void Assign(T*& dst, T* const& src)` (tRefCounted.h): copies in tSequencer.h p3dAssign, scenegraph.h tRefAssign, local TODO copies in tPrimGroup, tTypeFace, tExpression, tWorldObject.cpp.
- msl/stack: top() must return a reference (Container::reference) for vector containers; then tAIMoveableObject m_states (0x9C) / m_anims (0xC8) become std::stack<T, std::vector<T> > (ctor/dtor -> 100%).
- msl/map/tree: EventManager::RemoveAll inlines leftmost() via map::begin() (we call it out of line); AddListener/RemoveListener frame diffs inside inlined tree code.
- msl/list: CGuiScreenCredits FadeIn/FadeOut need list const_iterator; end() out of line (0x800396E0) + weak converting copy (0x8003924C).
- msl/cdeque + deque<Ui> (GameLoopInfo): grow_buf_back, copy ctor, push_back, insert, resize need map-iterator ctor/copy ctor out of line on spare.begin()/end(). deque<T*> begin() local hurts CSoundWrapper; generic deque uses __deque_map::lbegin().
- msl/string: pair<const u64,string> copy ctor needs out-of-line rep ctors, rep::data, allocator<__rep>::allocate (4 weak fns missing in cGridLoader); __init register order; copy ctor out-of-line empty allocator copy.
- tWorldObject stand-in: OnCollision(tCollision*, const rmt::Vector*, float) (not void*).
- PhBasicObjParam.cpp local stand-ins -> real headers: PhWorld::Remove/EnablePair (fn_8013CB04/fn_8013CD4C), PhRgdBody::SetAngularVelocity (fn_80135BB4), DynamicDataObj::GetState.
- tChunkFile::GetLong with a named local fixes tParticleSystemLoader frame but grows other loaders: needs per-call-site variant.
- Frame-filler comments from round 22 use two styles (`// frame filler`, `// TODO: frame space of the original`); unify later.

## Round 23 (final shared-header cleanup) follow-ups
New shared headers: game/PtrListIterator.h (one std::list<T*> iterator for DriverAi/cGridManager/DriverScript/Locator),
radmath/geometry.hpp (rmt::Vector4/Sphere/Box3D), radcore/radsoundmath.h. CGuiEntity::HandleMessage is
(int, unsigned int, unsigned int) everywhere; tInventory slot 0x14 = Remove(tEntity*).

### GUI / overlays
- CGuiHudCtf/HudScore/HudTimer/HudMissionCounter.cpp keep own CGuiEntity/CGuiWindow copies (different Scrooby layout) and call fn_8004C288.
- CGuiOverlay.h still holds Scrooby, sequencer, TripManager and game-timer stand-ins; CGuiOverlayDestination.h fn_8009A188 = TripManager::GetDestinationId; CGuiOverlayCtfDestination.h fn_8005EA30/EAAC = cViewDisplay::Add/Remove.
- CGuiManagerInGame.cpp builds windows from an InGameWindow<Size> template copy (real HUD ctors differ, CGuiHudCtf takes Project*).
- CGuiManager.h local Scrooby::GotoScreenCallback / Project / CGuiManagerUnk24 copies -> scrooby/Project.h.
- Header-level statics (UnkHandle/UnkColour, rmt::Vector statics) repeated in every GUI TU; CMemoryCardManager.cpp client-callback and radcore banner/icon copies.
- pddiRenderContext slot vf17C unnamed; LanguageSelect/LoadManager pddi slot names partly guessed (0x16C/0x170 Push/PopState, 0xE0 EnableZBuffer, 0x54 SetProjectionMode, 0x138 SetAlphaRef).

### pure3d inventory / loaders
- tInventory section functions are still extern "C" fn_80150090/154/290/3B8/674/754 in tInventory.cpp with inline forwarders in tEntityStore.h (a forwarder adds a stack slot for non-constant args; DataLoadManager/TriggerVolumeLoader still call fn_). Make them real members and switch the ~25 users at once (CameraChainLoader, CameraSplineLoader, cGridLoader, cGridManager, CSoundWrapper, CtfManager, DynamicDataObj, LaneManager, LocatorLoader, NavSolver, SimpleLoad, SplineLoader, SuperCam, TripManager, tWorldObject, tWorldObjectCollisionSound, FeResourceManager, CNisManager.h), then sync_names.
- fn_80150410 (free N bytes of a section) and fn_80150470 (SelectSection by name) unnamed.
- pure3d/Pure2DPoly.h tEntity(u64)/tDrawable/tShader/gcPrimStream/pddiRenderContext/tContext stand-ins block FeResourceManager.cpp from real pure3d headers.

### scrooby
- XMLNode dtor: inlined rVector member dtors test `this` twice, +8 frame; rVector.h keeps SCROOBY_RVECTOR_XML_FORM knob for the two shapes.
- radcementlibrary.h lacks radLoadCementLibrary (fn_801DA9AC); 8 scrooby/AsyncFileLoader units keep a local extern.
- radfile.h radFileOpen still all-int (copies left in CarSound, voiceDialogManager, tFileFTT, Console_ObjectScripterTodo.h).

### AI / player / objects
- 0x800396EC (std::__list_imp<const void*>::iterator(node_base*)) has no C++ name: PtrListIterator callers get reloc-name diffs, Locator.cpp keeps fn_800396EC, NavSolver.h has its own iterator.
- SuperCam.h not includable in DriverAi/BurnsDriverAi (CameraSpline.h tEntity stand-in clash); static-init order says SuperCam.h came after the common-statics header.
- Vehicle copies: AiVehicle.h (GAME_VEHICLE_AI_TODO), Vehicle.h, stand-ins in Player.cpp/AiPlayer.cpp/VehicleWheel.cpp/CameraChain.cpp (+ ChainPlayer/ChainAiPlayer).
- DriverAi.h Action/DriverScript stand-ins; DriverScript.cpp DriverAi copy.
- ~TriggerLocator inline in Locator.h needs msl/list out-of-line helpers at the original depths (0x800A51C8/0x800396E0/0x8003924C).
- PhBasicObjParam.cpp / tMoveableObject.h physics + tWorldObject stand-ins until PhBasicObj.h drops its own tRefCounted/tEntity.

### sound / dialog / geometry
- DialogCallback guarded stand-in (GAME_DIALOGCALLBACK_TODO_DECLARED) in IVoiceDialog.h, DriverAi.h, Passenger.h, Player.h, VehicleAIRenderData.h; slot 0 disputed. voiceDialogManager::OnFileStep last param is the DialogCallback (passed as IRefCount*); ReleaseDialog takes IRefCount** (casts in the dialogs).
- QueueItem.h QueueItemStreamPlayer duplicates IRadSoundStreamPlayer; CNisPlayer.h fn_8006E384 (CSoundWrapper::GetLevelSound) + lbl_8026A0A0.
- tBox3D/tSphere/::Sphere copies (SimpsonGeometry.h, AvoidObstacles, VehicleAIRenderData, scrooby Fe*, pure3d drawables) -> radmath/geometry.hpp.
- SkidMark.h tColour/pddiVector2 (P3D_TCOLOUR_TODO), PhBasicObj.h pddiColour.
- SimpsonGeometry fn_8005BC60 returns Matrix; CPrimGroupShadow's extern uses an out-pointer.
- CGuiSpinningDigits_2.cpp / DataLoadManager.cpp local pow (fn_80102C0C) extern -> msl/math.h.
- CAIMessageRouter_2.cpp / CSoundWrapper.cpp / CPresentationManager.cpp keep local CGuiSystem-like stand-ins.
