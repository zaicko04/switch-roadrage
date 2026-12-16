# Combined world (experimental, PORT_WORLD=1)

Road Rage's six locations were built in one coordinate space: the minimap is a single picture of
all of them, and each location's edges line up with its neighbours'. The engine also keeps a list of
grids (`cGridManager`), so the port can load all six `*rr.p3d` level files into one race. This is a
port-only experiment. Everything is inside `#ifdef PORT` and nothing changes the GameCube build.

No game data is shipped or patched. Every change is a list of names or coordinates in
`port/src/host/world.c`, applied to the player's own disc data at load time.

## What it does

- **Loads every location.** The chosen location loads first. Its start locator, mission and HUD are
  used.
- **Opens the seams.** Each seam is closed by end caps, invisible walls and roadblock props. The caps
  are grid cells, skipped by name (`s_caps`). The props are baked into seam terrain tiles, so their
  prim groups are dropped by geometry and shader name (`s_hide`) and released.
- **Builds a Downtown → Mountains road.** The game has no road there: the two road ends are about
  1,170 units apart and 134 units different in height. `world.c` holds 74 control points following
  the minimap's S-curve. The road surface and grass banks are drawn immediate-mode in
  `SkidMark::Display`, with level shaders `road_2lane_m` and `grass_dark_A_m`.
  `cGridManager::GetHeight` gives the road's height and surface to everything that drives. The
  banks only win where they are above the terrain.
- **Draws the hillside around that road.** Downtown's collision covers the whole slope the road
  climbs, but the level draws nothing there, so off the road the car drove (and cast its shadow) on
  invisible ground. `port_world_terrain` samples that same ground (`GetHeight`, road included) on a
  10-unit grid. It skips cells inside the levels' own terrain tiles (`s_tiles`, their bounding boxes)
  and keeps the terrain just under the road next to it. The edge is carried out flat for six cells,
  so the rim walls end in a straight cliff top. Grass cells use `grass_dark_A_m`; cells steeper
  than ~44° use `N_rocks_grey_dark_m`. About one grass cell in 22 gets a tree: one of four Mountains
  tree drawables, found by name, moved from where the level placed it, then turned and scaled.
  At the end of Downtown's street the landslide mound (`dirt_edge_grey_m`) and boulders
  (`road_4lane_grassStoneTrans2_m`) are hidden like the other roadblocks.
- **Follows the player's location.** Every 16 frames, `cGridManager::GetWorld` at the player's car
  gives the location it is in. When that changes:
  - fog switches to that location's setting (the `cViewDisplay::Init` table: Downtown 2,
    Mountains 1, Power Plant 3, Dam 4, Evergreen and Moe's off);
  - the per-location draw distance is reapplied;
  - `TripManager::ChooseDestination` treats the current location as "here" when it picks
    transition fares;
  - `DataLoadManager` streaming measures "far from the start" from that location's start point;
  - the horizon panorama (`horizonShape1`, drawn around the camera) is that location's own. Each
    level's copy is loaded and kept; with fog on, only Evergreen and Moe's show it.
- **Mounts every location's destination pictures** (`art/dest/dest<n>.rcf`, `<locator id>.1.png`),
  so fares into another location show their picture.

The new road writes depth. Skid marks are drawn without it, and the horizon would paint over the
road where the world has gaps around it.

## Known limits

- Only the first level's `SunLightGroup` and cloud layer are used.
- The generated terrain and trees are drawn every frame (immediate mode, culled per 8×8 cells and
  per tree around the car). They cost about 8k vertices; trees have no collision.
- Testing switches: `PORT_WORLD_NOTERRAIN=1`, `PORT_WORLD_NOTREES=1`,
  `PORT_WORLD_TERRAIN_DUMP=<file>` (heights, valid flags, cell kinds).
- Burns' AI scripts and the start point belong to the chosen location; they only matter at the
  start of a race.
