// Experimental combined world (PORT_WORLD=1): the six locations were built in one coordinate space
// (the minimap is one picture of all of them) and the engine keeps a list of grids, so a race
// can load every location's level file at once. See docs/merged-world.md.
//
//   PORT_WORLD=1               load all six rr level files (the chosen location first)
//   PORT_WORLD_CAPS=1          keep the end caps and invisible walls that close each seam
//   PORT_WORLD_START=x,y,z,deg start the car there instead of the location's start locator
//   PORT_WORLD_NOROAD=1        leave out the built Downtown -> Mountains road
//   PORT_WORLD_HIDE=geo:shader,...  hide more prim groups (testing)
//   PORT_WORLD_PATH=x,z;x,z... / PORT_WORLD_THROTTLE=1  autopilot (testing)
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "port/platform.h"
#include "port/compat.h"

static int s_world = -1;

int port_world(void) {
    if (s_world < 0) {
        const char* e = getenv("PORT_WORLD");
        s_world = e && *e && *e != '0';
        if (s_world) {
            port_log("[world] combined world enabled\n");
        }
    }
    return s_world;
}

// Objects that close the six seams (names from the level files' grid cells; each group sits
// next to a Transition_* dropoff). Substring match on the cell object's name.
static const char* const s_caps[] = {
    "Ever_PileofDirt",       // Evergreen | Moe's: dirt piles + their collision
    "EverBVEND_",            // Evergreen | Moe's: collision of the piles, broken car
    "EverEND_",              // Evergreen | Moe's: fence
    "_start_End_Ever_",      // Evergreen | Mountains (both files)
    "_MOET_out_",            // Moe's | Dam
    "_DAMT_in_",             // Moe's | Dam
    "_damt_barrier_",        // Dam | Power Plant (both files)
    "_PPT_out_",             // Power Plant | Downtown
    "_DTT_in_",              // Power Plant | Downtown
    "_DTT_out_",             // Downtown | Mountains
    "Mount_landslide",       // Downtown | Mountains
    "MOE_toll_booth",        // Moe's | Evergreen: toll booth with ROAD CLOSED gates
};

// PORT_WORLD_CAPS=1 keeps the seams closed (for comparison).
int port_world_skip_disabled(void) {
    static int s_keep = -1;
    if (s_keep < 0) {
        const char* e = getenv("PORT_WORLD_CAPS");
        s_keep = e && *e && *e != '0';
    }
    return s_keep;
}

int port_world_skip(const char* name) {
    if (!port_world() || port_world_skip_disabled()) {
        return 0;
    }
    for (unsigned i = 0; i < sizeof(s_caps) / sizeof(s_caps[0]); i++) {
        if (strstr(name, s_caps[i])) {
            static int s_count;
            if (++s_count <= 400) {
                port_log("[world] skip %s\n", name);
            }
            return 1;
        }
    }
    return 0;
}

// Roadblock art that is baked into the levels' terrain tiles: drop these (tile, shader) prim
// groups when the tile loads. Found from each tile's shader list and bounding box (the shader is
// only used by the roadblock in that tile).
#define TRUCK "park_truck_m ParkedCubeVan_m chassis_m sed1whl_m sugar_m sugar_TRUCK_m"
static const struct {
    const char* geometry;
    const char* shaders; // space-separated
} s_hide[] = {
    // Mountains | Evergreen: crashed log truck (logs, cab), sawhorses
    {"seh2h_005", "trantruck_a_m redwood01_m rings_m construction_m lambert1"},
    {"seh2h_007", "trantruck_a_m redwood01_m rings_m construction_m lambert1"},
    {"smtrr_123", "construction_alpha_m redwood01_m innertree_m"},
    {"smtrr_137", "construction_alpha_m trantruck_a_m redwood01_m innertree_m lambert1"},
    // Evergreen | Moe's: barricade by the dirt piles
    {"seh2h_106", "construction_alpha_m"},
    // Moe's | Dam, Dam | Power Plant (overturned truck), Power Plant | Downtown (sugar truck):
    // parked and crashed trucks across the road, in both files of each seam
    {"sdrr_148", TRUCK},
    {"sdrr_008", TRUCK},
    {"sppmm_141", TRUCK},
    {"sppmm_142", TRUCK},
    {"sppmm_152", TRUCK},
    {"sppmm_153", TRUCK},
    {"sppmm_130", TRUCK},
    {"static_downtown_mesh_125", TRUCK},
    {"static_downtown_mesh_126", TRUCK},
    // Downtown | Mountains: dirt piles, barricade, mound and boulders at the end of the street,
    // landslide dirt
    {"static_downtown_mesh_014", "dirtpile_m construction_m road_4lane_grassStoneTrans2_m"},
    {"static_downtown_mesh_015", "dirtpile_m dirt_edge_grey_m road_4lane_grassStoneTrans2_m"},
    {"smtrr_009", "dirtpile_m"},
    {"smtrr_016", "dirtpile_m"},
};

const char* port_world_hidden_shader(const char* geometry, int index) {
    static char s_name[64];
    if (!port_world() || port_world_skip_disabled()) {
        return 0;
    }
    // PORT_WORLD_HIDE="geometry:shader,..." hides more (for testing)
    const char* extra = getenv("PORT_WORLD_HIDE");
    size_t glen = strlen(geometry);
    for (const char* p = extra; p && *p; p = strchr(p, ',') ? strchr(p, ',') + 1 : 0) {
        const char* colon = strchr(p, ':');
        if (colon && (size_t)(colon - p) == glen && memcmp(p, geometry, glen) == 0 && index-- == 0) {
            size_t len = strcspn(colon + 1, ",");
            if (len < sizeof(s_name)) {
                memcpy(s_name, colon + 1, len);
                s_name[len] = 0;
                return s_name;
            }
        }
    }
    for (unsigned i = 0; i < sizeof(s_hide) / sizeof(s_hide[0]); i++) {
        if (strcmp(s_hide[i].geometry, geometry) != 0) {
            continue;
        }
        for (const char* p = s_hide[i].shaders; *p;) {
            size_t len = strcspn(p, " ");
            if (index-- == 0 && len < sizeof(s_name)) {
                memcpy(s_name, p, len);
                s_name[len] = 0;
                return s_name;
            }
            p += len;
            while (*p == ' ') {
                p++;
            }
        }
    }
    return 0;
}

// The location the player's car is in (from cGridManager::GetWorld, 0 Evergreen .. 5 Mountains).
static int s_zone = -1;
static const char* const s_zoneNames[6] = {"Evergreen Terrace", "Moe's", "Springfield Dam", "Power Plant", "Downtown", "Mountains"};

static int s_startZone = -1;

// Each level file has its own horizonShape1 (a panorama drawn around the camera). The chosen
// location's copy is stored in the inventory; tInventory hands over the other five as they load
// (in SimpleLoad's order: every location but the chosen one, ascending).
static void* s_horizons[5];
static int s_horizonCount;

void port_world_horizons_reset(void) {
    s_horizonCount = 0;
}

void port_world_add_horizon(void* drawable) {
    if (s_horizonCount < 5) {
        s_horizons[s_horizonCount++] = drawable;
        if (s_horizonCount == 5) {
            port_log("[world] kept the other five horizons\n");
        }
    }
}

void* port_world_horizon(void) {
    if (s_zone < 0 || s_startZone < 0 || s_zone == s_startZone || s_horizonCount < 5) {
        return 0; // the chosen location's own
    }
    return s_horizons[s_zone - (s_zone > s_startZone)];
}

void port_world_set_zone(int zone, int reset) {
    if (reset) {
        s_startZone = zone;
    }
    if (zone < 0 || zone > 5 || zone == s_zone) {
        return;
    }
    if (!reset) {
        port_log("[world] entered %s\n", s_zoneNames[zone]);
    }
    s_zone = zone;
}

int port_world_zone(void) {
    return s_zone;
}

int port_world_start(float* pos, float* degrees) {
    const char* e = getenv("PORT_WORLD_START");
    float x, y, z, r = 0.0f;
    if (!e || sscanf(e, "%f,%f,%f,%f", &x, &y, &z, &r) < 3) {
        return 0;
    }
    pos[0] = x;
    pos[1] = y;
    pos[2] = z;
    *degrees = r;
    port_log("[world] car start %.1f %.1f %.1f facing %.1f\n", x, y, z, r);
    return 1;
}

// ---------------------------------------------------------------------------------------------
// Test autopilot: PORT_WORLD_PATH="x,z;x,z;..." drives the player's car along those points
// (holding accelerate, steering with the stick, backing up when stuck) once the race is running.
// The car reports its position each frame through port_world_car.
// ---------------------------------------------------------------------------------------------
#include <math.h>

#include "host.h"

enum { MAX_POINTS = 256 };
static float s_path[MAX_POINTS][2];
static int s_pathCount = -1;
static int s_next;
static float s_car[3], s_fwd[2], s_right[2];
static uint64_t s_carTime;

void port_world_car(const float* pos, const float* forward, const float* right) {
    s_car[0] = pos[0];
    s_car[1] = pos[1];
    s_car[2] = pos[2];
    s_fwd[0] = forward[0];
    s_fwd[1] = forward[2];
    s_right[0] = right[0];
    s_right[1] = right[2];
    s_carTime = port_time_us();
}

static void LoadPath(void) {
    s_pathCount = 0;
    const char* p = getenv("PORT_WORLD_PATH");
    while (p && *p && s_pathCount < MAX_POINTS) {
        float x, z;
        if (sscanf(p, "%f,%f", &x, &z) != 2) {
            break;
        }
        s_path[s_pathCount][0] = x;
        s_path[s_pathCount][1] = z;
        s_pathCount++;
        p = strchr(p, ';');
        if (p) {
            p++;
        }
    }
    if (s_pathCount) {
        port_log("[world] autopilot path of %d points\n", s_pathCount);
    }
}

void port_world_autopilot(PortPad* pad) {
    if (s_pathCount < 0) {
        LoadPath();
    }
    uint64_t now = port_time_us();
    // Only while the car is being updated (the race is running) and the path is not done.
    if (s_pathCount == 0 || s_carTime == 0 || now - s_carTime > 200000 || s_next >= s_pathCount) {
        return;
    }
    while (s_next < s_pathCount) {
        float dx = s_path[s_next][0] - s_car[0], dz = s_path[s_next][1] - s_car[2];
        if (dx * dx + dz * dz > 10.0f * 10.0f) {
            break;
        }
        port_log("[world] autopilot reached point %d (%.0f %.0f %.0f)\n", s_next, s_car[0], s_car[1], s_car[2]);
        s_next++;
    }
    if (s_next >= s_pathCount) {
        port_log("[world] autopilot finished the path\n");
        return;
    }
    // Stuck detection: under 3 units of progress in 2 s -> reverse with opposite lock for 1.2 s.
    static uint64_t s_checkTime, s_reverseUntil;
    static float s_checkPos[2];
    if (s_checkTime == 0 || now - s_checkTime > 2000000) {
        float mx = s_car[0] - s_checkPos[0], mz = s_car[2] - s_checkPos[1];
        if (s_checkTime != 0 && mx * mx + mz * mz < 9.0f && now > s_reverseUntil) {
            s_reverseUntil = now + 1200000;
            port_log("[world] autopilot stuck at %.0f %.0f %.0f, backing up\n", s_car[0], s_car[1], s_car[2]);
        }
        s_checkTime = now;
        s_checkPos[0] = s_car[0];
        s_checkPos[1] = s_car[2];
    }
    float dx = s_path[s_next][0] - s_car[0], dz = s_path[s_next][1] - s_car[2];
    float angle = atan2f(dx * s_right[0] + dz * s_right[1], dx * s_fwd[0] + dz * s_fwd[1]);
    float steer = angle * 2.5f * 127.0f;
    steer = steer < -127.0f ? -127.0f : steer > 127.0f ? 127.0f : steer;
    if (now < s_reverseUntil) {
        pad->stick_x = (int8_t)-steer;
        pad->buttons |= PAD_BUTTON_B;
    } else {
        pad->stick_x = (int8_t)steer;
        // Ease off in corners: coast while the target is more than ~17 degrees off the nose.
        // PORT_WORLD_THROTTLE=1: never ease off (steep climbs).
        static int s_full = -1;
        if (s_full < 0) {
            const char* e = getenv("PORT_WORLD_THROTTLE");
            s_full = e && *e == '1';
        }
        if (s_full || fabsf(angle) < 0.3f || (now / 100000) % 3 == 0) {
            pad->buttons |= PAD_BUTTON_A;
        }
    }
}

// ---------------------------------------------------------------------------------------------
// Downtown -> Mountains road. Downtown's street stops at x 1310 and the Mountains road starts at
// x 1445, about 800 units north, with only Downtown's backdrop hillside between them; the minimap
// draws a road there. This builds one at runtime: a centre line (the minimap's S-curve, heights
// fitted over the hillside with grades under ~20%), a 2-lane surface textured with Downtown's
// 2-lane road shader from the player's own level file, and grass banks down each side. The surface is
// ground for cGridManager::GetHeight (checked before the terrain) and is drawn with the skid marks.
// ---------------------------------------------------------------------------------------------
static const float s_roadCtrl[][3] = {
    {1306.0f, -126.2f, -3513.0f}, {1330.0f, -126.2f, -3513.0f}, {1343.5f, -123.1f, -3512.8f}, {1359.5f, -120.1f, -3512.5f},
    {1376.9f, -117.4f, -3512.1f}, {1394.8f, -115.0f, -3511.5f}, {1412.0f, -112.3f, -3510.6f}, {1428.5f, -109.8f, -3509.3f},
    {1445.4f, -107.7f, -3507.7f}, {1461.9f, -106.0f, -3505.8f}, {1477.8f, -105.2f, -3503.4f}, {1492.9f, -105.2f, -3500.1f},
    {1508.1f, -105.1f, -3495.3f}, {1523.7f, -104.9f, -3488.9f}, {1538.1f, -105.5f, -3481.5f}, {1551.2f, -106.6f, -3473.0f},
    {1563.1f, -108.0f, -3463.2f}, {1574.3f, -109.4f, -3450.6f}, {1583.7f, -110.8f, -3436.6f}, {1591.1f, -112.3f, -3422.1f},
    {1596.6f, -113.5f, -3406.7f}, {1599.7f, -114.2f, -3389.6f}, {1600.4f, -114.5f, -3372.4f}, {1599.7f, -114.1f, -3355.6f},
    {1597.3f, -113.9f, -3338.5f}, {1592.9f, -113.7f, -3322.0f}, {1586.2f, -112.7f, -3306.5f}, {1577.8f, -111.3f, -3293.9f},
    {1567.5f, -109.1f, -3281.3f}, {1555.0f, -107.0f, -3266.0f}, {1546.5f, -105.4f, -3254.9f}, {1537.3f, -103.5f, -3242.8f},
    {1527.3f, -101.2f, -3229.7f}, {1516.7f, -98.4f, -3216.1f}, {1505.6f, -95.1f, -3202.1f}, {1495.3f, -91.8f, -3189.1f},
    {1485.3f, -88.6f, -3176.9f}, {1474.7f, -85.3f, -3164.1f}, {1464.0f, -82.0f, -3151.1f}, {1453.1f, -78.7f, -3138.1f},
    {1442.6f, -75.5f, -3125.3f}, {1432.4f, -73.0f, -3113.0f}, {1421.9f, -70.4f, -3100.1f}, {1411.3f, -68.9f, -3087.4f},
    {1401.0f, -67.9f, -3075.0f}, {1391.0f, -66.4f, -3062.7f}, {1381.3f, -64.1f, -3050.5f}, {1372.2f, -61.1f, -3038.1f},
    {1362.6f, -57.8f, -3024.2f}, {1353.1f, -54.4f, -3009.8f}, {1344.2f, -51.0f, -2995.4f}, {1336.0f, -47.7f, -2981.1f},
    {1328.4f, -44.5f, -2966.9f}, {1321.2f, -41.1f, -2952.0f}, {1314.1f, -37.8f, -2936.3f}, {1308.0f, -34.5f, -2920.8f},
    {1303.2f, -31.2f, -2905.5f}, {1300.0f, -27.9f, -2890.0f}, {1298.5f, -24.6f, -2873.1f}, {1298.6f, -21.2f, -2855.9f},
    {1300.4f, -17.9f, -2839.1f}, {1303.9f, -14.6f, -2823.6f}, {1309.8f, -11.3f, -2808.3f}, {1318.5f, -8.0f, -2793.8f},
    {1328.8f, -4.7f, -2780.9f}, {1340.0f, -2.4f, -2770.0f}, {1354.1f, -0.1f, -2760.3f}, {1369.7f, 2.2f, -2753.2f},
    {1385.9f, 3.7f, -2748.0f}, {1402.9f, 5.1f, -2744.9f}, {1421.0f, 6.1f, -2744.0f}, {1437.9f, 6.8f, -2744.1f},
    {1445.0f, 7.6f, -2744.0f}, {1452.0f, 7.8f, -2744.0f},
};

enum { ROAD_SUB = 4, ROAD_MAX = 512 };
#define ROAD_HALF 13.0f  // half width of the surface
#define ROAD_BANK 26.0f  // horizontal reach of the banks (they drop 1.2 per unit)

static PortRoad s_road;
static int s_roadBuilt;

static void RoadBuild(void) {
    int n = (int)(sizeof(s_roadCtrl) / sizeof(s_roadCtrl[0]));
    float c[ROAD_MAX][3];
    int count = 0;
    for (int i = 0; i + 1 < n; i++) {
        const float* p0 = s_roadCtrl[i > 0 ? i - 1 : 0];
        const float* p1 = s_roadCtrl[i];
        const float* p2 = s_roadCtrl[i + 1];
        const float* p3 = s_roadCtrl[i + 2 < n ? i + 2 : n - 1];
        for (int j = 0; j < ROAD_SUB && count < ROAD_MAX - 1; j++) {
            float t = (float)j / ROAD_SUB, t2 = t * t, t3 = t2 * t;
            for (int k = 0; k < 3; k++) {
                c[count][k] = 0.5f * (2.0f * p1[k] + (-p0[k] + p2[k]) * t + (2.0f * p0[k] - 5.0f * p1[k] + 4.0f * p2[k] - p3[k]) * t2 +
                                      (-p0[k] + 3.0f * p1[k] - 3.0f * p2[k] + p3[k]) * t3);
            }
            count++;
        }
    }
    memcpy(c[count++], s_roadCtrl[n - 1], sizeof(c[0]));

    float v = 0.0f;
    s_road.min[0] = s_road.min[1] = 1e9f;
    s_road.max[0] = s_road.max[1] = -1e9f;
    for (int i = 0; i < count; i++) {
        const float* a = c[i > 0 ? i - 1 : 0];
        const float* b = c[i + 1 < count ? i + 1 : count - 1];
        float dx = b[0] - a[0], dz = b[2] - a[2];
        float len = sqrtf(dx * dx + dz * dz);
        float nx = -dz / len, nz = dx / len; // left of the direction of travel
        PortRoadRow* r = &s_road.rows[i];
        if (i > 0) {
            float ex = c[i][0] - c[i - 1][0], ey = c[i][1] - c[i - 1][1], ez = c[i][2] - c[i - 1][2];
            v += sqrtf(ex * ex + ey * ey + ez * ez);
        }
        r->v = v;
        for (int side = 0; side < 2; side++) {
            float s = side ? -1.0f : 1.0f;
            float* edge = r->edge[side];
            float* bank = r->bank[side];
            edge[0] = c[i][0] + s * nx * ROAD_HALF;
            edge[1] = c[i][1];
            edge[2] = c[i][2] + s * nz * ROAD_HALF;
            bank[0] = c[i][0] + s * nx * (ROAD_HALF + ROAD_BANK);
            bank[1] = c[i][1] - ROAD_BANK * 1.2f;
            bank[2] = c[i][2] + s * nz * (ROAD_HALF + ROAD_BANK);
            for (int k = 0; k < 3; k += 2) {
                int m = k / 2;
                if (bank[k] < s_road.min[m]) s_road.min[m] = bank[k];
                if (bank[k] > s_road.max[m]) s_road.max[m] = bank[k];
            }
        }
    }
    s_road.count = count;
    port_log("[world] road: %d rows, %.0f units\n", count, v);
}

const PortRoad* port_world_road(void) {
    if (!port_world() || port_world_skip_disabled() || getenv("PORT_WORLD_NOROAD")) {
        return 0;
    }
    if (!s_roadBuilt) {
        RoadBuild();
        s_roadBuilt = 1;
    }
    return &s_road;
}

// Height of the plane through a, b, c at (x, z) if (x, z) is inside the triangle (xz plane).
static int TriHeight(const float* a, const float* b, const float* c, float x, float z, float* y, float* normal) {
    float d = (b[2] - c[2]) * (a[0] - c[0]) + (c[0] - b[0]) * (a[2] - c[2]);
    if (fabsf(d) < 1e-6f) {
        return 0;
    }
    float l1 = ((b[2] - c[2]) * (x - c[0]) + (c[0] - b[0]) * (z - c[2])) / d;
    float l2 = ((c[2] - a[2]) * (x - c[0]) + (a[0] - c[0]) * (z - c[2])) / d;
    float l3 = 1.0f - l1 - l2;
    if (l1 < -1e-4f || l2 < -1e-4f || l3 < -1e-4f) {
        return 0;
    }
    *y = l1 * a[1] + l2 * b[1] + l3 * c[1];
    float e1[3] = {b[0] - a[0], b[1] - a[1], b[2] - a[2]};
    float e2[3] = {c[0] - a[0], c[1] - a[1], c[2] - a[2]};
    float n[3] = {e1[1] * e2[2] - e1[2] * e2[1], e1[2] * e2[0] - e1[0] * e2[2], e1[0] * e2[1] - e1[1] * e2[0]};
    float len = sqrtf(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
    if (n[1] < 0.0f) {
        len = -len;
    }
    normal[0] = n[0] / len;
    normal[1] = n[1] / len;
    normal[2] = n[2] / len;
    return 1;
}

// Ground on the built road at (x, z): 1 = road surface (surface type 0, paved), 2 = a bank (type
// 1, grass; the caller keeps the terrain if that is higher), 0 = not over the road.
int port_world_road_height(float x, float z, float* y, float* normal, int* surface) {
    const PortRoad* road = port_world_road();
    if (!road || x < road->min[0] || x > road->max[0] || z < road->min[1] || z > road->max[1]) {
        return 0;
    }
    int found = 0;
    for (int i = 0; i + 1 < road->count; i++) {
        const PortRoadRow* a = &road->rows[i];
        const PortRoadRow* b = &road->rows[i + 1];
        float lo = a->bank[0][0], hi = lo;
#define ROAD_SPAN(p, k) (lo = (p)[k] < lo ? (p)[k] : lo, hi = (p)[k] > hi ? (p)[k] : hi)
        ROAD_SPAN(a->bank[1], 0); ROAD_SPAN(b->bank[0], 0); ROAD_SPAN(b->bank[1], 0);
        if (x < lo || x > hi) continue;
        lo = hi = a->bank[0][2];
        ROAD_SPAN(a->bank[1], 2); ROAD_SPAN(b->bank[0], 2); ROAD_SPAN(b->bank[1], 2);
        if (z < lo || z > hi) continue;
#undef ROAD_SPAN
        float h, n[3];
        if (TriHeight(a->edge[0], a->edge[1], b->edge[1], x, z, &h, n) || TriHeight(a->edge[0], b->edge[1], b->edge[0], x, z, &h, n)) {
            *y = h;
            memcpy(normal, n, sizeof(n));
            *surface = 0;
            return 1;
        }
        for (int side = 0; side < 2; side++) {
            if (TriHeight(a->edge[side], a->bank[side], b->bank[side], x, z, &h, n) ||
                TriHeight(a->edge[side], b->bank[side], b->edge[side], x, z, &h, n)) {
                if (!found || h > *y) {
                    *y = h;
                    memcpy(normal, n, sizeof(n));
                    *surface = 1;
                    found = 2;
                }
            }
        }
    }
    return found;
}

// ---------------------------------------------------------------------------------------------
// Terrain around the built road. Downtown's collision covers the whole hillside the road climbs,
// but the level draws nothing there (the player could never get there), so off the road the car
// drove on invisible ground and its shadow fell on it. This samples the same ground the car uses
// (cGridManager::GetHeight, road included) on a 10-unit grid and draws it with Mountains' grass
// and rock shaders: steep cells are rock. Only cells outside the levels' own terrain tiles (the
// list below: each tile's bounding box) and with ground under them are drawn. Next to the road the
// terrain is kept just under the surface, so a hillside above the road reads as a cutting.
// ---------------------------------------------------------------------------------------------
// (static_downtown_mesh_015 is cut back to its buildings: the mound hidden above was also its
// ground past the end of the street.)
static const short s_tiles[][4] = {
    {1615, -3067, 1687, -2943}, {1687, -3103, 1847, -2943}, {1382, -2911, 1527, -2783}, {1527, -2943, 1687, -2783},
    {1687, -2943, 1847, -2783}, {1847, -2943, 1956, -2783}, {1329, -2713, 1367, -2623}, {1367, -2783, 1527, -2623},
    {1527, -2783, 1687, -2623}, {1687, -2783, 1847, -2623}, {1847, -2783, 2007, -2623}, {1249, -2623, 1367, -2463},
    {1367, -2623, 1527, -2463}, {1527, -2623, 1687, -2463}, {1687, -2623, 1847, -2463}, {1847, -2623, 2007, -2463},
    {955, -3750, 1115, -3590},  {1115, -3750, 1275, -3590}, {1275, -3653, 1310, -3590}, {955, -3590, 1115, -3430},
    {1115, -3590, 1275, -3430}, {1275, -3590, 1312, -3430}, {955, -3430, 1115, -3270},  {1115, -3430, 1275, -3270},
    {1275, -3430, 1376, -3270}, {955, -3270, 1115, -3110},  {1115, -3270, 1275, -3110}, {1275, -3270, 1375, -3167},
    {955, -3110, 1115, -2950},  {1115, -3110, 1243, -2950}, {955, -2950, 1115, -2790},  {1115, -2950, 1209, -2790},
    {955, -2790, 1115, -2630},  {1115, -2790, 1273, -2630}, {955, -2630, 1115, -2470},  {1115, -2630, 1253, -2492},
};

int port_world_in_tile(float x, float z) {
    for (unsigned i = 0; i < sizeof(s_tiles) / sizeof(s_tiles[0]); i++) {
        if (x >= s_tiles[i][0] && x <= s_tiles[i][2] && z >= s_tiles[i][1] && z <= s_tiles[i][3]) {
            return 1;
        }
    }
    return 0;
}

// Distance from (x, z) to the road's centre line and the road's height there.
static float RoadNearest(const PortRoad* road, float x, float z, float* height) {
    float best = 1e18f;
    for (int i = 0; i < road->count; i++) {
        const PortRoadRow* r = &road->rows[i];
        float cx = 0.5f * (r->edge[0][0] + r->edge[1][0]), cz = 0.5f * (r->edge[0][2] + r->edge[1][2]);
        float d = (x - cx) * (x - cx) + (z - cz) * (z - cz);
        if (d < best) {
            best = d;
            *height = r->edge[0][1];
        }
    }
    return sqrtf(best);
}

#define TER_CELL 10.0f
#define TER_REACH 250.0f // farthest a drawn cell is from the road
static PortTerrain s_terrain;
static int s_terrainBuilt;
enum { TREE_MAX = 400 };
static PortTree s_trees[TREE_MAX];
static int s_treeCount;

// A tree on about one grass cell in 22, clear of the road and its banks.
static void PlaceTrees(const PortRoad* road, const PortTerrain* t) {
    int vx = t->nx + 1;
    for (int j = 0; j < t->nz && s_treeCount < TREE_MAX; j++) {
        for (int i = 0; i < t->nx && s_treeCount < TREE_MAX; i++) {
            if (t->cells[j * t->nx + i] != 1) continue;
            unsigned h = (unsigned)i * 73856093u ^ (unsigned)j * 19349663u;
            h *= 2654435761u;
            h ^= h >> 15;
            if (h % 22 != 0) continue;
            float fx = ((h >> 8) & 255) / 255.0f, fz = ((h >> 16) & 255) / 255.0f;
            float x = t->x0 + (i + fx) * t->cell, z = t->z0 + (j + fz) * t->cell, roadY;
            if (RoadNearest(road, x, z, &roadY) < ROAD_HALF + 22.0f) continue;
            const float* hp = &t->height[j * vx + i];
            float top = hp[0] + (hp[1] - hp[0]) * fx, bottom = hp[vx] + (hp[vx + 1] - hp[vx]) * fx;
            PortTree* tree = &s_trees[s_treeCount++];
            tree->pos[0] = x;
            tree->pos[1] = top + (bottom - top) * fz - 0.5f;
            tree->pos[2] = z;
            tree->yaw = ((h >> 4) & 63) * (6.2831853f / 64.0f);
            tree->scale = 1.4f + ((h >> 24) & 15) * (0.8f / 15.0f);
            tree->kind = (int)((h >> 28) & 3);
        }
    }
}

const PortTree* port_world_trees(int* count) {
    *count = port_world_terrain() && !getenv("PORT_WORLD_NOTREES") ? s_treeCount : 0;
    return s_trees;
}

const PortTerrain* port_world_terrain(void) {
    const PortRoad* road = port_world_road();
    if (!road || getenv("PORT_WORLD_NOTERRAIN")) {
        return 0;
    }
    if (s_terrainBuilt) {
        return s_terrain.cells ? &s_terrain : 0;
    }
    s_terrainBuilt = 1;
    PortTerrain* t = &s_terrain;
    t->cell = TER_CELL;
    t->x0 = floorf((road->min[0] - TER_REACH) / TER_CELL) * TER_CELL;
    t->z0 = floorf((road->min[1] - TER_REACH) / TER_CELL) * TER_CELL;
    t->nx = (int)((road->max[0] + TER_REACH - t->x0) / TER_CELL) + 1;
    t->nz = (int)((road->max[1] + TER_REACH - t->z0) / TER_CELL) + 1;
    int vx = t->nx + 1, vz = t->nz + 1;
    t->height = (float*)malloc(sizeof(float) * vx * vz);
    t->normal = (float*)malloc(sizeof(float) * 3 * vx * vz);
    t->cells = (unsigned char*)calloc(t->nx * t->nz, 1);
    unsigned char* valid = (unsigned char*)calloc(vx * vz, 1);
    unsigned char* under = (unsigned char*)calloc(vx * vz, 1);
    uint64_t start = port_time_us();
    for (int j = 0; j < vz; j++) {
        for (int i = 0; i < vx; i++) {
            float x = t->x0 + i * TER_CELL, z = t->z0 + j * TER_CELL, y, roadY;
            float d = RoadNearest(road, x, z, &roadY);
            if (d > TER_REACH + 2.0f * TER_CELL || !port_world_ground(x, z, &y)) {
                continue;
            }
            // Keep the road's surface and its edge clear of the terrain.
            if (d < ROAD_HALF + TER_CELL && y > roadY - 0.5f) {
                y = roadY - 0.5f;
            }
            t->height[j * vx + i] = y;
            valid[j * vx + i] = 1;
            under[j * vx + i] = d < ROAD_HALF - 1.0f;
        }
    }
    // Where the ground ends (mostly the top of the rim walls around Downtown's hillside), carry the
    // edge out flat for a few cells: seen from the road the cliff then ends in a straight top
    // instead of the grid's staircase.
    unsigned char* grow = (unsigned char*)malloc(vx * vz);
    for (int pass = 0; pass < 6; pass++) {
        memcpy(grow, valid, vx * vz);
        for (int j = 0; j < vz; j++) {
            for (int i = 0; i < vx; i++) {
                int k = j * vx + i;
                if (valid[k]) continue;
                float top = -1e9f;
                for (int dj = -1; dj <= 1; dj++) {
                    for (int di = -1; di <= 1; di++) {
                        int ii = i + di, jj = j + dj;
                        if (ii < 0 || jj < 0 || ii >= vx || jj >= vz || !valid[jj * vx + ii]) continue;
                        if (t->height[jj * vx + ii] > top) top = t->height[jj * vx + ii];
                    }
                }
                if (top > -1e8f) {
                    t->height[k] = top;
                    grow[k] = 1;
                }
            }
        }
        memcpy(valid, grow, vx * vz);
    }
    free(grow);
    for (int j = 0; j < vz; j++) {
        for (int i = 0; i < vx; i++) {
            int k = j * vx + i;
            if (!valid[k]) continue;
            int il = i > 0 && valid[k - 1] ? k - 1 : k, ir = i + 1 < vx && valid[k + 1] ? k + 1 : k;
            int jd = j > 0 && valid[k - vx] ? k - vx : k, ju = j + 1 < vz && valid[k + vx] ? k + vx : k;
            float sx = il == ir ? 0.0f : (t->height[ir] - t->height[il]) / (TER_CELL * ((ir - il)));
            float sz = jd == ju ? 0.0f : (t->height[ju] - t->height[jd]) / (TER_CELL * ((ju - jd) / vx));
            float len = sqrtf(sx * sx + 1.0f + sz * sz);
            t->normal[3 * k + 0] = -sx / len;
            t->normal[3 * k + 1] = 1.0f / len;
            t->normal[3 * k + 2] = -sz / len;
        }
    }
    int drawn = 0, rock = 0;
    for (int j = 0; j < t->nz; j++) {
        for (int i = 0; i < t->nx; i++) {
            int k = j * vx + i;
            if (!valid[k] || !valid[k + 1] || !valid[k + vx] || !valid[k + vx + 1]) continue;
            if (under[k] && under[k + 1] && under[k + vx] && under[k + vx + 1]) continue;
            float cx = t->x0 + (i + 0.5f) * TER_CELL, cz = t->z0 + (j + 0.5f) * TER_CELL, roadY;
            if (port_world_in_tile(cx, cz) || RoadNearest(road, cx, cz, &roadY) > TER_REACH) continue;
            float ny = 0.25f * (t->normal[3 * k + 1] + t->normal[3 * (k + 1) + 1] + t->normal[3 * (k + vx) + 1] +
                                t->normal[3 * (k + vx + 1) + 1]);
            t->cells[j * t->nx + i] = ny < 0.72f ? 2 : 1;
            drawn++;
            rock += ny < 0.72f;
        }
    }
    int nvalid = 0;
    for (int k = 0; k < vx * vz; k++) nvalid += valid[k];
    const char* dump = getenv("PORT_WORLD_TERRAIN_DUMP");
    if (dump) {
        FILE* f = fopen(dump, "wb");
        if (f) {
            fwrite(t->height, sizeof(float), vx * vz, f);
            fwrite(valid, 1, vx * vz, f);
            fwrite(t->cells, 1, t->nx * t->nz, f);
            fclose(f);
        }
    }
    free(valid);
    free(under);
    port_log("[world] terrain: %dx%d cells from %.0f,%.0f, %d of %d heights found\n", t->nx, t->nz, t->x0, t->z0, nvalid, vx * vz);
    if (!drawn) {
        free(t->height);
        free(t->normal);
        free(t->cells);
        t->cells = 0;
        return 0;
    }
    PlaceTrees(road, t);
    port_log("[world] terrain: %d cells (%d rock), %d trees in %.1f ms\n", drawn, rock, s_treeCount, (port_time_us() - start) / 1000.0);
    return t;
}

void port_world_car_position(float* pos, float* forward) {
    memcpy(pos, s_car, sizeof(s_car));
    memcpy(forward, s_fwd, sizeof(s_fwd));
}
