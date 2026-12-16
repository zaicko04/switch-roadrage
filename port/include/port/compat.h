// Force-included into every decompiled unit when building the port (-include port/compat.h).
// Replaces CodeWarrior/PowerPC-only constructs with portable equivalents. The GameCube build
// never sees this file, so nothing here can affect the matching DOL.
#ifndef PORT_COMPAT_H
#define PORT_COMPAT_H

#ifndef PORT
#define PORT 1
#endif

// The game's main() (game/GameLoopInfo.cpp) becomes RoadRageMain; the port's own entry point
// (port/src/main.cpp) sets up the platform and then calls it.
#define main RoadRageMain

// Object-file symbol names for asm labels: C names get a leading underscore on PE (PC), none on
// ELF (Vita). PORT_SYM("lbl_802A914C") is the string to put in __asm__("..."); PORT_ALIAS makes
// `alias` another global name for `target` (C or mangled names, without the prefix).
#define PORT_STR2(x) #x
#define PORT_STR(x) PORT_STR2(x)
#define PORT_SYM(name) PORT_STR(__USER_LABEL_PREFIX__) name
#define PORT_ALIAS(alias, target) \
    __asm__(".globl " PORT_SYM(alias) "\n\t.set " PORT_SYM(alias) ", " PORT_SYM(target))

// Diagnostics for #ifdef PORT branches (port/platform.h).
#ifdef __cplusplus
extern "C" {
#endif
void port_log(const char* fmt, ...);
void port_fatal(const char* fmt, ...);
// The real Task base of a game object whose start a stand-in cast handed over (port/src/pc/rtti.cpp).
void* port_task_base(void* object);
// Experimental combined world, PORT_WORLD=1 (port/src/host/world.c).
int port_world(void);
int port_world_skip(const char* name);
int port_world_skip_disabled(void);
const char* port_world_hidden_shader(const char* geometry, int index);
int port_world_start(float* pos, float* degrees);
void port_world_car(const float* pos, const float* forward, const float* right);
// The built Downtown -> Mountains road: rows across the road, each with its two surface edges and
// the two bottoms of its banks (index 0 = left of the direction of travel).
typedef struct {
    float edge[2][3];
    float bank[2][3];
    float v; // distance along the road
} PortRoadRow;
typedef struct {
    PortRoadRow rows[512];
    int count;
    float min[2], max[2]; // xz bounds
} PortRoad;
const PortRoad* port_world_road(void);
// The location the player is in: set from the car's position (reset = race start, no log).
void port_world_set_zone(int zone, int reset);
int port_world_zone(void);
// The other levels' horizonShape1 (tInventory keeps them); the one for the player's location, or 0.
void port_world_horizons_reset(void);
void port_world_add_horizon(void* drawable);
void* port_world_horizon(void);
int port_world_road_height(float x, float z, float* y, float* normal, int* surface);
// Terrain drawn around the built road where the levels draw nothing: a grid of heights sampled
// from the ground (port_world_ground, cGridManager.cpp) and per-cell kinds (0 none, 1 grass, 2 rock).
typedef struct {
    float x0, z0, cell;
    int nx, nz;              // cells; heights and normals are (nx + 1) * (nz + 1), row-major in z
    float* height;
    float* normal;
    unsigned char* cells;
} PortTerrain;
const PortTerrain* port_world_terrain(void);
// Trees scattered on the terrain's grass (kinds index a table of Mountains tree drawables).
typedef struct {
    float pos[3];
    float yaw, scale;
    int kind;
} PortTree;
const PortTree* port_world_trees(int* count);
int port_world_ground(float x, float z, float* y);
int port_world_in_tile(float x, float z);
void port_world_car_position(float* pos, float* forward);
#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C++" {
#endif

// --- PowerPC intrinsics ---------------------------------------------------------------------
// lwbrx/lhbrx load byte-reversed. On the big-endian GameCube that reads little-endian data;
// the port runs little-endian, so the same data is read with a plain load.
static inline unsigned int __lwbrx(const void* base, int offset) {
    const unsigned char* p = (const unsigned char*)base + offset;
    return (unsigned int)p[0] | ((unsigned int)p[1] << 8) | ((unsigned int)p[2] << 16) |
           ((unsigned int)p[3] << 24);
}
static inline unsigned short __lhbrx(const void* base, int offset) {
    const unsigned char* p = (const unsigned char*)base + offset;
    return (unsigned short)(p[0] | (p[1] << 8));
}
// --- Byte order --------------------------------------------------------------------------------
// The disc's data is big-endian. Loaders swap what they read in place, in #ifdef PORT branches.
static inline unsigned int port_swap32(unsigned int v) { return __builtin_bswap32(v); }
static inline unsigned short port_swap16(unsigned short v) { return __builtin_bswap16(v); }
static inline void port_swap32_array(void* p, unsigned int count) {
    unsigned int* w = (unsigned int*)p;
    for (unsigned int i = 0; i < count; i++) {
        w[i] = __builtin_bswap32(w[i]);
    }
}

static inline double __fabs(double x) { return __builtin_fabs(x); }
static inline float __fabsf(float x) { return __builtin_fabsf(x); }
// frsqrte is a reciprocal square root estimate; callers refine it with Newton steps, so an
// exact value is fine.
static inline double __frsqrte(double x) { return 1.0 / __builtin_sqrt(x); }

#ifdef __cplusplus
}
#endif

#endif
