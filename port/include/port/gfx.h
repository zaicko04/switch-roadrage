// The port's internal render API: what the PDDI backend (port/src/pddi) draws with. One
// implementation per target: OpenGL 3.3 on PC (port/src/pc/gfx_gl.c), libgxm on the Vita.
//
// The model is the GameCube's: GX lighting channels evaluated per vertex, up to three TEV
// combiner stages, GX blend / alpha-test / depth / fog state. Values use the GX enum numbering
// (GX_CC_*, GX_CA_*, GX_BL_*, ...) so the game's own shader tables carry over unchanged. Backends
// build one GPU program per distinct combiner setup (GfxTevKey) and cache it; the game only uses
// a handful.
//
// Conventions:
//   - Matrices are GX-style: row-major, column vectors. The modelview is 3x4, the projection 4x4
//     with GX clip depth (z/w in [-1, 0], near = -1).
//   - Coordinates for the viewport and scissor are in the game's 640x528 frame (GFX_FRAME_*),
//     origin top-left; backends scale them to the real target.
//   - Plain C, pointers and scalars only (see port/platform.h on ABIs).
#ifndef PORT_GFX_H
#define PORT_GFX_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define GFX_FRAME_WIDTH 640
#define GFX_FRAME_HEIGHT 528

// --- Resources ---------------------------------------------------------------------------------
typedef struct GfxTexture GfxTexture;
typedef struct GfxMesh GfxMesh;

enum { GFX_FORMAT_RGBA8 = 0 }; // bytes R, G, B, A in memory

GfxTexture* gfx_texture_create(int width, int height, int levels, int format);
// Uploads one mip level (rows top to bottom; the first row is t = 0).
void gfx_texture_upload(GfxTexture* tex, int level, const void* pixels);
// Rows y .. y + rows - 1 of a level (tightly packed RGBA8); a level is uploaded whole, in order.
void gfx_texture_upload_rows(GfxTexture* tex, int level, int y, int rows, const void* pixels);
void gfx_texture_destroy(GfxTexture* tex);
// GPU memory left for textures and meshes (bytes); the PC returns a large value.
unsigned gfx_free_bytes(void);

// One vertex as every draw takes it. colour is RGBA bytes in memory order.
typedef struct GfxVertex {
    float pos[3];
    float nrm[3];
    uint8_t colour[4];
    float uv[2][2];
} GfxVertex;

enum { GFX_PRIM_TRIANGLES = 0, GFX_PRIM_LINES = 1, GFX_PRIM_POINTS = 2 };

// Static geometry kept on the GPU. indices may be null (draws the vertices in order).
GfxMesh* gfx_mesh_create(int prim, const GfxVertex* verts, int numVerts, const uint16_t* indices,
                         int numIndices);
void gfx_mesh_destroy(GfxMesh* mesh);
// Geometry the game rewrites often (CPU-skinned models): the mesh's vertices (as many as it was
// created with, current contents) to change in place before the next draw of the mesh; the
// indices stay. The backend keeps them in CPU memory from then on and copies them to the GPU when
// drawn, instead of the mesh being rebuilt. NULL if the mesh has no vertices.
GfxVertex* gfx_mesh_vertices(GfxMesh* mesh);
// The cheaper form for geometry re-skinned before every draw: room for the mesh's positions (3
// floats per vertex) or positions and normals (6 floats per vertex), for as many vertices as it
// has. Write all of it before the mesh's next draw (write-only: it may be GPU memory); the draws
// of the mesh this frame take those attributes from it, everything else from the mesh. NULL if
// not available.
float* gfx_mesh_stream(GfxMesh* mesh, int withNormals);
int gfx_mesh_vertex_count(const GfxMesh* mesh);
// Work that only the draws recorded after it need (writing a gfx_mesh_stream): room for `size`
// bytes of data to fill now; fn(data) runs before those draws are submitted, maybe later and on
// another thread (the Vita's submission thread), so the data must hold everything it reads that
// the game may change. Its first field is a key pointer for gfx_deferred_flush. NULL when the
// backend defers nothing: the caller does the work itself.
void* gfx_defer(void (*fn)(void* data), int size);
// Before freeing what deferred work reads: runs now the not yet run work whose key is `key` and
// waits for any already handed to another thread.
void gfx_deferred_flush(const void* key);
// Room for numVerts vertices that last for this frame, for work deferred with gfx_defer to fill
// (write-only: it may be GPU memory; every field of every vertex must be written), drawn with
// gfx_draw_frame_vertices (triangles, in order) after that work was deferred. NULL when the
// backend defers nothing or has no room: the caller draws with gfx_draw.
GfxVertex* gfx_frame_vertices(int numVerts);

// --- State -------------------------------------------------------------------------------------
// One GX lighting channel (GXSetChanCtrl + amb/mat colours). Sources: 0 = register, 1 = vertex.
typedef struct GfxChannel {
    uint8_t enable;     // lighting on
    uint8_t ambSrc;
    uint8_t matSrc;
    uint8_t attnFn;     // GX_AF_SPEC 0, GX_AF_SPOT 1, GX_AF_NONE 2
    uint8_t lightMask;  // bit i = GX light i (0-3 diffuse, 4-7 specular twins)
    uint8_t pad[3];
    uint8_t amb[4];     // RGBA
    uint8_t mat[4];
} GfxChannel;

// One GX light (GXLightObj), already in view space.
typedef struct GfxLight {
    float pos[3];
    float dir[3];
    float a[3];         // angle attenuation (or the specular half-angle setup)
    float k[3];         // distance attenuation
    uint8_t colour[4];
} GfxLight;

// One TEV stage (GXSetTevOrder + colour/alpha in/op).
typedef struct GfxTevStage {
    uint8_t texCoord;   // 0xFF none
    uint8_t texMap;     // 0xFF none
    uint8_t channel;    // GX_COLOR0A0 4, GX_COLOR1A1 5, 0xFF none
    uint8_t colorIn[4]; // GX_CC_*
    uint8_t colorOp;    // GX_TEV_ADD 0, GX_TEV_SUB 1
    uint8_t colorScale; // GX_CS_SCALE_1 0, _2 1, _4 2, DIVIDE_2 3
    uint8_t alphaIn[4]; // GX_CA_*
    uint8_t alphaOp;
    uint8_t alphaScale;
} GfxTevStage;

// Everything that selects a GPU program.
typedef struct GfxTevKey {
    uint8_t numStages;  // 1-3
    uint8_t numTexGens; // texcoord i comes from texGenSrc[i]
    uint8_t texGenSrc[2]; // UV set index
    uint8_t numChans;   // 1 or 2
    uint8_t alphaTest;  // GX alpha compare in use
    uint8_t fog;
    uint8_t pad;
    GfxTevStage stages[3];
} GfxTevKey;

// Stencil operations (GfxState.stencilPass / stencilZFail). INCR and DECR saturate at 0 / 255.
// The port uses the stencil buffer for the GameCube's destination-alpha plane (the car shadows,
// see port/src/pddi/gx_state.cpp); it starts each frame at 0.
enum { GFX_STENCIL_KEEP = 0, GFX_STENCIL_REPLACE = 1, GFX_STENCIL_INCR = 2, GFX_STENCIL_DECR = 3 };

// Field order: what a material (a pddi shader's setup) sets comes first, what the scene around it
// sets (view, depth, fog: "the surroundings") is one block from `projection` to the end - the
// material cache in port/src/pddi/gx_state.cpp compares that block as a whole.
typedef struct GfxState {
    GfxTevKey tev;
    float modelview[12];  // 3x4 (also the normal matrix, as GX uses it)
    float texMtx[2][8];   // 2x4 per texgen (identity = pass-through)
    GfxTexture* textures[2];
    uint8_t wrapS[2], wrapT[2]; // GX_CLAMP 0, GX_REPEAT 1, GX_MIRROR 2
    uint8_t linear[2];          // bilinear filtering
    GfxChannel chans[4];  // COLOR0, COLOR1, ALPHA0, ALPHA1
    GfxLight lights[8];
    uint8_t blendType;    // GX_BM_NONE 0, BLEND 1, LOGIC 2, SUBTRACT 3
    uint8_t blendSrc, blendDst; // GX_BL_*
    uint8_t alphaFunc;    // GX_NEVER 0 ... GX_ALWAYS 7
    uint8_t alphaRef;
    uint8_t cull;         // GX_CULL_NONE 0, FRONT 1, BACK 2
    // Stencil test "stencilRef <stencilFunc> stored value" (GX compare numbering, as alphaFunc),
    // then stencilPass where it and the depth test pass, stencilZFail where depth fails (the
    // stencil-fail op is always keep). Off when ALWAYS with both ops KEEP.
    uint8_t stencilFunc, stencilRef, stencilPass, stencilZFail;
    // --- the surroundings ---
    float projection[16]; // 4x4
    uint8_t tevColour[4][4]; // GX_TEVPREV, GX_TEVREG0-2 (C0-C2/A0-A2), RGBA
    uint8_t zEnable, zFunc, zWrite;
    uint8_t colourWrite, alphaWrite;
    uint8_t fogColour[4];
    float fogStart, fogEnd, fogNear, fogFar;
    float viewport[4];    // x, y, w, h in frame pixels
    int scissor[4];       // x, y, w, h in frame pixels
} GfxState;

// --- Frames ------------------------------------------------------------------------------------
int gfx_init(void); // creates the window; 0 on failure
void gfx_begin_frame(void);
void gfx_clear(int colour, int depth, const uint8_t rgba[4], float z); // whole frame
void gfx_draw(const GfxState* state, int prim, const GfxVertex* verts, int numVerts,
              const uint16_t* indices, int numIndices);
void gfx_draw_mesh(const GfxState* state, GfxMesh* mesh);
// As gfx_draw_mesh with a state the caller keeps (the material cache): `shared` is not copied and
// must stay unchanged until two more frames have been presented. Its modelview and cull fields
// are not read, nor its lights' positions and directions (they move with the camera): the draw
// uses the ones given here. lights: pos[3], dir[3] for each of the 8 lights (copied when
// lightsSerial differs from the previous call's: the serial changes whenever the values do).
void gfx_draw_mesh_shared(const GfxState* shared, const float* lights, unsigned lightsSerial,
                          const float* modelview, int cull, GfxMesh* mesh);
void gfx_draw_frame_vertices(const GfxState* state, const GfxVertex* verts, int numVerts); // see gfx_frame_vertices
// Where to build the next draw's state: gfx_draw / gfx_draw_mesh take it from there without a
// copy (any other GfxState works too). Valid until that draw.
GfxState* gfx_state_slot(void);
void gfx_present(void);
// Widescreen: how many frame pixels fit beside the 4:3 picture on each side of the output
// (0 when none; at most a 16:9 output's worth). gfx_set_frame_extent(e) before a frame's
// gfx_clear: that frame shows and clears x in [-e, GFX_FRAME_WIDTH + e] (0: the 4:3 picture with
// black bars). Draws are clipped by their scissor, which the caller keeps inside that range.
float gfx_wide_extent(void);
void gfx_set_frame_extent(float extent);
// Draw calls and vertices submitted since the last call (the frame-time log).
void gfx_take_stats(int* draws, int* verts);
// Backend timing over the last `frames` frames as one log fragment ("" when the backend keeps
// none); resets the counters.
const char* gfx_take_timing(int frames);
// Shows a YUY2 external framebuffer the game wrote itself (movies) and presents it.
void gfx_present_xfb(const uint32_t* xfb, int width, int height, int strideWords);
// Shows a planar YUV 4:2:0 movie frame (Y, then U, then V at half size, as the HVQM4 decoder
// writes them; BT.601 video range) and presents it. Returns 0 when the backend has no such path
// (the caller then packs the frame into the YUY2 framebuffer for gfx_present_xfb).
int gfx_present_yuv420(const uint8_t* yuv, int width, int height);

#ifdef __cplusplus
}
#endif

#endif
