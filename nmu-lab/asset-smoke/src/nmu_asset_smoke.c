/* NMU Asset Smoke Test 0.1.0 (milestone 5.2.3A): an experimental add-on for Ultimate No Mercy 0.87.0 that shows the first
 * original NMU asset (Executive Desk Pilot v0.1, converted by nmu-lab/original-asset-converter) in the stock Locker Room.
 *
 * STATUS: STATIC AND BUILD CHECKS ONLY. NOTHING HERE HAS BEEN SEEN IN THE GAME.
 *
 * What it is not: not the Custom Environment Loader, no new stage, no collision, no animation, no sound, no new Directing
 * feature. It is a default-OFF test object: one add-on file, compiled in three modes (this file is built once per mode):
 *
 *   SMOKE_MODE 0  OFF     builds nothing; only logs that the Locker Room is up and down (proves the hooks run)
 *   SMOKE_MODE 1  SINGLE  builds desk_left_pedestal only (its own texture and palette)
 *   SMOKE_MODE 2  FULL    builds all seven desk parts, in the order of scene_layout.json's part_order
 *
 * and in three rendering variants (SMOKE_VARIANT, only the embedded data differs, never the code):
 *   0 std      WM_LOOK set, vertex bytes 255,255,255 (the converter's defaults)
 *   1 nolook   WM_LOOK cleared (the only change)
 *   2 rgb200   vertex bytes 200,200,200 (the only change)
 *
 * Why it does not use arena_close (the table redirection the main mod uses for arena close-ups): arena_close is a global of
 * the main mod, read by the program's patched copies of build_closeup_scene / free_closeup_scene; the tables behind it hold
 * FILE NUMBERS (meshes, palettes, textures are read from files), and files past 0x4C03 are served only by the main mod
 * (mod/src/files.c ext_file). An add-on can neither set arena_close nor serve a file, and the main mod cannot be rebuilt
 * without the ROM. So this add-on never touches any of the game's tables: it builds its own bones and parts on the game's
 * heap, from the converter's bytes, with the same calls the game's own build_closeup_scene makes for a single-model piece
 * (set_up_bone, load_mesh's steps, set_part_picture's steps, give_bone_draw_object, add_to_draw_list_once), and takes them
 * away again with the main mod's announce.c pattern (heap frees only; a draw object is never freed, it belongs to the
 * scene record pool that start_graphics resets). "Restoring the original pointers" is therefore nothing to restore: no
 * original pointer is ever written. The one thing it does write outside its own memory is the frame draw list (add, and on
 * teardown remove, its own entries).
 *
 * Where it runs (hooks that are compiled in, the same two the Directing add-on uses):
 *   func_8010DD38 entry  build_pending_scene_stage, once per story-scene frame: counts settled frames, builds
 *   func_800012B0        the game's frame: detects the Locker Room going away, hides, removes, frees; follows the
 *                        room's own hidden bit (show_closeup_scene) so the desk is shown and hidden with the room
 *
 * Log: one line per transition, never per frame, through recomp_arcade_heap_note (the program writes and flushes it):
 *     [heap] first region: A KB free (largest B KB); second: C KB in use
 * where C = 52000 + code, and A, B carry the two numbers of that event (a signed number is sent as n + 1000000).
 * tools/decode_log.py turns these lines back into text; docs/IMPLEMENTATION_REPORT.md has the table. */

#ifdef NMU_HOST_TEST
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef signed short s16;
typedef signed int s32;
extern unsigned char* nmu_host_mem;
#define MEM(t, a) (*(volatile t*)(nmu_host_mem + ((u32)(a) - 0x80000000u)))
#define RECOMP_HOOK(f)
#else
#include "modding.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef signed short s16;
typedef signed int s32;
#define MEM(t, a) (*(volatile t*)(u32)(a))
#endif

#ifndef SMOKE_MODE
#define SMOKE_MODE 0                    /* 0 OFF, 1 SINGLE, 2 FULL */
#endif
#ifndef SMOKE_VARIANT
#define SMOKE_VARIANT 0                 /* 0 std, 1 nolook, 2 rgb200 (the data header is the variant's) */
#endif
/* Where the desk's origin (the middle of its footprint, on the floor) stands: the room's own coordinates (mark space: the
 * frame the wrestlers' marks and the camera eyes are in). docs/PLACEMENT.md gives the reasons. */
#ifndef SMOKE_X
#define SMOKE_X 150
#endif
#ifndef SMOKE_Y
#define SMOKE_Y 0
#endif
#ifndef SMOKE_Z
#define SMOKE_Z 60
#endif

#if SMOKE_MODE != 0
#include "desk_data.h"
#define N_PLAN DESK_PART_COUNT
#else
#define N_PLAN 1
#endif

/* ---- the game (tools/lift/fields.json, lifted.cpp) ------------------------------------------------------------------ */
#define CLOSE_BUILT   0x8007D797u   /* s8 close_scene_built */
#define CLOSE_INDEX   0x80083FDEu   /* s16 closeup_scene_index (the Locker Room: 14 = stage 24 - 10) */
#define SCENE_STAGE   0x8015C8E0u   /* s16 scene_stage */
#define STAGE_PENDING 0x8015CCD4u   /* s16 stage_pending */
#define BUILT_STAGE   0x8015CD30u   /* s16 built_stage */
#define ROOM_NODE     0x8007D7B0u   /* the room's main node bone; +0x18 hidden (bit 0x80), +0x1C x, +0x20 y, +0x24 z (f32) */
#define VENUE_MODE    0x80097FD8u   /* u8 venue_mode (build_closeup_scene: single models get kind (venue_mode == 1) * 4) */
#define GREYSCALE     0x80047EB0u   /* u16 greyscale_mode (load_part_picture_files) */
#define PLACES        0x80050690u   /* the scenes' places, 16 bytes each: x, y, z, turn */
#define MESH_BUFFER   0x800698F0u   /* mesh_file_buffer, 0x600 bytes */
#define MESH_BUFFER_SIZE 0x600u
#define HEAP_FREE_LIST 0x800435F0u
#define HEAP_HIGH     0x90000000u
#define DRAW_LIST     0x805EA9A0u   /* frame_draw_list: u32 x 4800 */
#define DRAW_COUNT    0x800619B2u   /* s16 draw_list_count */
#define DRAW_RECORDS  0x800619B0u   /* s16 draw_list_counts: scene records handed out (start_graphics: 0) */
#define DRAW_CAP      4800
#define RECORDS_CAP   3372
#define ACTORS        0x80106128u   /* the four scene wrestlers' records, 0x318 bytes each; +0x254 x, +0x258 y, +0x25C z (f32) */
#define ONSCREEN      0x80133C48u   /* u16 scene_onscreen_mask */
#define ROOM_STAGE    24
#define ROOM_INDEX    14
#define BONE_SIZE     0xDCu
#define PART_SIZE     0x34u
#define PIC_BYTES     0x808u        /* a texture file: 8-byte header + 64 x 64 x 4 bits (the game's own minimum block) */
#define PAL_BYTES     0x20u
#define HIDE          0x80u
#define NEED_HEAP     0x1000u       /* free heap, in 16-byte units: 64 KB at least (the build takes about 24 KB) */
#define NEED_SLACK    16            /* scene records / draw slots kept free besides the build's own */
#define SETTLE_FRAMES 3             /* story-scene frames the room must have stood before a build */
#define FREE_AFTER    6             /* frame-hook calls between hiding and freeing (the graphics thread finishes with it) */
#define BIAS_BITS     0x41A00000u   /* 20.0f: a single model's depth bias in build_closeup_scene */

/* The game's own functions (names as in syms/dump.toml) */
#ifdef NMU_HOST_TEST
u32 func_800007D4(u32 size);                                                         /* heap_alloc */
void func_8000093C(u32 p);                                                           /* heap_free */
void func_8000C548(u32 bone, u32 part, s32 kind, u32 x, u32 y, u32 z);               /* set_up_bone: init_bone + clear_part */
void func_8000C314(u32 part, s32 points, s32 count_a, s32 count_b);                  /* allocate_part_buffers */
void func_8000C1A8(u32 vertices, u32 mesh);                                          /* convert_mesh_points */
void func_8000BEB0(u32 part, u32 mesh);                                              /* write_mesh_triangle_list */
void func_8000F278(u32 part);                                                        /* write_part_palette_commands */
void func_80001684(u32 bone, s32 value);                                             /* give_bone_draw_object */
void func_8000161C(u32 bone);                                                        /* add_to_draw_list_once */
u32 func_8000E784(u32 part, s32 arg);                                                /* write_part_texture_commands */
void func_8000C674(u32 palette, s32 count);                                          /* palette_to_greyscale */
void recomp_arcade_heap_note(u32 low, u32 high, u32 big);
#else
extern u32 func_800007D4(u32 size);
extern void func_8000093C(u32 p);
extern void func_8000C548(u32 bone, u32 part, s32 kind, u32 x, u32 y, u32 z);
extern void func_8000C314(u32 part, s32 points, s32 count_a, s32 count_b);
extern void func_8000C1A8(u32 vertices, u32 mesh);
extern void func_8000BEB0(u32 part, u32 mesh);
extern void func_8000F278(u32 part);
extern void func_80001684(u32 bone, s32 value);
extern void func_8000161C(u32 bone);
extern u32 func_8000E784(u32 part, s32 arg);
extern void func_8000C674(u32 palette, s32 count);
RECOMP_IMPORT("*", void recomp_arcade_heap_note(u32 low, u32 high, u32 big));
#endif

/* ---- the log ---------------------------------------------------------------------------------------------------- */
enum {
    L_MODE = 1, L_PARAMS = 2, L_SCENE_UP = 3, L_SCENE_DOWN = 4, L_PLACE_XZ = 5, L_PLACE_Y = 6, L_PREFLIGHT = 7, L_COUNTS = 8,
    L_BUILD_BEGIN = 9, L_BUILD_DONE = 10, L_BUILD_TRI = 11, L_AFTER_HEAP = 12, L_AFTER_RECORDS = 13, L_REFUSED = 14,
    L_ALLOC_FAIL = 15, L_FALLBACK = 16, L_HIDDEN_FOLLOW = 17, L_TEARDOWN = 18, L_TEARDOWN_DONE = 19, L_TEARDOWN_HEAP = 20,
    L_LEFTOVER = 21, L_RESTORE = 22, L_ABANDONED = 23, L_ROOM_PLACE = 24, L_ROOM_PLACE_Y = 25, L_PLACE_RAW = 26,
    L_ACTOR_XZ = 30, L_ACTOR_Y = 34, L_PART_OK = 40, L_PART_FAIL = 50, L_BUILDS = 60, L_FREED = 61, L_SETTLED = 62, L_TEXTURES = 63
};
#define SIGNED(n) ((u32)((n) + 1000000))
static void note2(int code, u32 a, u32 b) {
    recomp_arcade_heap_note(a * 64u, 0xFFFFFFu - (u32)(52000 + code) * 64u, b * 64u);
}
static void heap_walk(u32* low, u32* big) {
    u32 p = MEM(u32, HEAP_FREE_LIST), first = p;
    *low = *big = 0;
    for (int n = 0; p >= 0x80000000u && p < 0xA0000000u && n < 4000; n++) {
        u32 u = MEM(u32, p + 4u);
        if (p < HEAP_HIGH) { *low += u; if (u > *big) *big = u; }
        p = MEM(u32, p);
        if (p == first) break;
    }
}
static void log_heap(int code) {
    u32 low, big;
    heap_walk(&low, &big);
    note2(code, low / 64u, big / 64u);
}

/* ---- the state -------------------------------------------------------------------------------------------------- */
enum { S_IDLE, S_LIVE, S_HIDDEN };
static struct {
    int state, wait, settle, up_noted, latched, builds, n, hidden_now, mode_noted;
    u32 kind;
    u32 bones, parts, records_at;
    u32 obj[N_PLAN], blk[N_PLAN], pic[N_PLAN], pal[N_PLAN];
    u32 fp[6];
    u32 tri, vtx;
} S;

#ifdef NMU_HOST_TEST
void nmu_smoke_test_reset(void) { char* p = (char*)&S; for (u32 i = 0; i < sizeof S; i++) p[i] = 0; }   /* (the host test's new world) */
#endif
static u32 f2u(float f) { union { float f; u32 u; } x; x.f = f; return x.u; }
static s32 f2i(u32 bits) { union { float f; u32 u; } x; x.u = bits; return (s32)x.f; }

static int scene_up(void) {
    return MEM(s8, CLOSE_BUILT) != 0 && MEM(s16, CLOSE_INDEX) == ROOM_INDEX && MEM(s16, SCENE_STAGE) == ROOM_STAGE;
}
static int scene_ready(void) {
    return scene_up() && MEM(s16, STAGE_PENDING) == 0 && MEM(s16, BUILT_STAGE) == ROOM_STAGE;
}
static u32 bone_of(int k) { return S.bones + (u32)k * BONE_SIZE; }
static u32 part_of(int k) { return S.parts + (u32)k * PART_SIZE; }

static void room_fingerprint(u32* w) {
    for (u32 i = 0; i < 6; i++) w[i] = MEM(u32, ROOM_NODE + 4u * i);     /* parent, child, next, vertices, display_list, draw_object */
}

/* which of the desk's parts this mode builds (indices into desk_parts) */
#if SMOKE_MODE != 0
static int plan_count(void) { return SMOKE_MODE == 1 ? 1 : DESK_PART_COUNT; }
static int plan_part(int k) { return SMOKE_MODE == 2 ? k : DESK_IDX_DESK_LEFT_PEDESTAL; }
#endif

/* distinct textures (one per desk_tex_ array) among the parts this mode builds */
#if SMOKE_MODE != 0
static u32 textures_used(int n) {
    u32 c = 0;
    for (int k = 0; k < n; k++) {
        int seen = 0;
        for (int j = 0; j < k; j++) if (desk_tex_id(plan_part(j)) == desk_tex_id(plan_part(k))) seen = 1;
        if (!seen) c++;
    }
    return c;
}
#endif

/* the draw list without this build's objects (their count returned) */
static int draw_list_remove_ours(void) {
    int n = MEM(s16, DRAW_COUNT), j = 0, gone = 0;
    if (n < 0 || n > DRAW_CAP) return -1;
    for (int i = 0; i < n; i++) {
        u32 e = MEM(u32, DRAW_LIST + 4u * (u32)i);
        int ours = 0;
        for (int k = 0; k < S.n; k++) if (S.obj[k] && e == S.obj[k]) ours = 1;
        if (ours) { gone++; continue; }
        if (j != i) MEM(u32, DRAW_LIST + 4u * (u32)j) = e;
        j++;
    }
    MEM(s16, DRAW_COUNT) = (s16)j;
    return gone;
}
static int draw_list_has_ours(void) {
    int n = MEM(s16, DRAW_COUNT), c = 0;
    if (n < 0 || n > DRAW_CAP) return -1;
    for (int i = 0; i < n; i++) {
        u32 e = MEM(u32, DRAW_LIST + 4u * (u32)i);
        for (int k = 0; k < S.n; k++) if (S.obj[k] && e == S.obj[k]) c++;
    }
    return c;
}

/* what the game would free for a part (func_8000D3F8 without the draw object; mod/src/announce.c free_part) */
static int free_part_memory(int k) {
    int freed = 0;
    u32 part = part_of(k);
    if (S.blk[k]) { func_8000093C(S.blk[k]); freed++; S.blk[k] = 0; }
    if (S.pic[k]) { func_8000093C(S.pic[k]); freed++; S.pic[k] = 0; }
    if (S.pal[k]) { func_8000093C(S.pal[k]); freed++; S.pal[k] = 0; }
    (void)part;
    return freed;
}
static void release_blocks(void) {
    int freed = 0;
    for (int k = 0; k < S.n; k++) freed += free_part_memory(k);
    if (S.bones) { func_8000093C(S.bones); freed++; }
    if (S.parts) { func_8000093C(S.parts); freed++; }
    S.bones = S.parts = 0;
    for (int k = 0; k < N_PLAN; k++) S.obj[k] = S.blk[k] = S.pic[k] = S.pal[k] = 0;
    note2(L_FREED, (u32)freed, (u32)S.n);
    S.n = 0;
}

/* Our memory is still what we built (nothing reset or reused the heap or the scene record pool since) */
static int data_intact(void) {
    if (!S.bones || !S.parts) return 0;
    for (int k = 0; k < S.n; k++) {
        if (MEM(u32, bone_of(k) + 0x14u) != S.obj[k]) return 0;
        if (MEM(u8, part_of(k)) != 1 || MEM(u32, part_of(k) + 0x10u) != S.blk[k]) return 0;
        if (MEM(u32, part_of(k) + 0x20u) != S.pic[k] || MEM(u32, part_of(k) + 0x24u) != S.pal[k]) return 0;
    }
    return 1;
}
static int pool_intact(void) { return MEM(s16, DRAW_RECORDS) >= (s16)S.records_at; }

/* ---- the build ---------------------------------------------------------------------------------------------------- */
#if SMOKE_MODE != 0
/* load_mesh (lifted.cpp:27491) on a mesh in memory instead of a file; set_up_bone_part's tail; set_part_picture's steps.
 * Returns 0 on success, else the step that failed (1 size, 2 bone/part, 3 buffers, 4 convert, 5 picture). */
static int build_part(int k, int di, u32 base_kind) {
    u32 bone = bone_of(k), part = part_of(k);
    if (desk_mesh_len(di) > MESH_BUFFER_SIZE || desk_mesh_len(di) < 8u) return 1;
    for (u32 q = 0; q < BONE_SIZE; q += 4) MEM(u32, bone + q) = 0;
    for (u32 q = 0; q < PART_SIZE; q += 4) MEM(u32, part + q) = 0;
    func_8000C548(bone, part, (s32)(s8)(base_kind | HIDE), f2u((float)SMOKE_X), f2u((float)SMOKE_Y), f2u((float)SMOKE_Z));
    MEM(u32, part + 0x30u) = 0;                                    /* no mesh pool: allocate_part_buffers' single block */
    for (u32 i = 0; i < desk_mesh_len(di); i++) MEM(u8, MESH_BUFFER + i) = desk_mesh(di)[i];
    {
        u8 b1 = MEM(u8, MESH_BUFFER + 1u), b2 = MEM(u8, MESH_BUFFER + 2u), b3 = MEM(u8, MESH_BUFFER + 3u);
        MEM(u8, part + 6u) = (u8)(b1 & 0x80u);                      /* flag_6: WM_LOOK */
        MEM(u8, MESH_BUFFER + 1u) = (u8)(b1 & 0x7Fu);
        MEM(u8, part) = 1;                                          /* loaded */
        MEM(u8, part + 2u) = (u8)(b1 & 0x7Fu);                      /* point_count */
        MEM(u8, part + 1u) = b2;                                    /* triangle_count */
        MEM(u8, part + 4u) = (u8)(b3 >> 4);                         /* first_group_size */
        MEM(u8, part + 5u) = (u8)(b3 & 0xFu);                       /* second_group_size */
    }
    s32 np = (s8)MEM(u8, part + 2u), nt = (s8)MEM(u8, part + 1u);
    if (np <= 0 || nt <= 0 || (u32)np != desk_vertices(di) || (u32)nt != desk_triangles(di)) return 3;
    func_8000C314(part, np, nt, 0x18);                              /* one heap block: points, commands, triangle commands */
    S.blk[k] = MEM(u32, part + 0x10u);
    if (!S.blk[k]) return 3;
    func_8000C1A8(MEM(u32, part + 0x14u), MESH_BUFFER);             /* convert_mesh_points */
    func_8000BEB0(part, MESH_BUFFER);                               /* write_mesh_triangle_list */
    func_8000F278(part);                                            /* write_part_palette_commands */
    /* set_up_bone_part's tail */
    MEM(u8, bone + 0x1Au) = MEM(u8, part + 6u);
    MEM(u32, bone + 0xCu) = MEM(u32, part + 0x14u);
    func_80001684(bone, (s32)MEM(u8, part + 2u));                   /* give_bone_draw_object: a record from the scene pool */
    u32 obj = MEM(u32, bone + 0x14u);
    if (!obj) return 2;
    S.obj[k] = obj;
    MEM(u32, obj) = 1;                                              /* flags */
    MEM(u32, obj + 0x30u) = MEM(u32, part + 0x14u);                 /* mesh */
    MEM(s16, obj + 0x2Cu) = (s16)(s8)MEM(u8, part + 2u);
    MEM(s16, obj + 0x2Eu) = (s16)(s8)MEM(u8, part + 3u);
    MEM(u32, obj + 0x34u) = MEM(u32, part + 0x18u) ? MEM(u32, part + 0x18u) : MEM(u32, part + 0x1Cu);
    MEM(u32, obj + 0x24u) = BIAS_BITS;                              /* depth bias 20.0, like the game's single models */
    func_8000161C(bone);                                            /* add_to_draw_list_once */
    /* the picture and the palette, each a heap block of its own (so a teardown frees them like the game's own) */
    S.pic[k] = func_800007D4(PIC_BYTES);
    S.pal[k] = func_800007D4(PAL_BYTES);
    if (!S.pic[k] || !S.pal[k]) return 5;
    for (u32 i = 0; i < PIC_BYTES; i++) MEM(u8, S.pic[k] + i) = desk_tex(di)[i];
    for (u32 i = 0; i < PAL_BYTES; i++) MEM(u8, S.pal[k] + i) = desk_pal(di)[i];
    MEM(u32, part + 0x20u) = S.pic[k];
    MEM(u32, part + 0x24u) = S.pal[k];
    MEM(s32, part + 0xCu) = (s32)PIC_BYTES;
    if (MEM(u16, GREYSCALE) == 1) func_8000C674(S.pal[k], PAL_BYTES / 2u);
    func_8000E784(part, 0);                                         /* write_part_texture_commands */
    S.vtx += (u32)np; S.tri += (u32)nt;
    return 0;
}
#endif

static void log_room(void) {
    u32 x = MEM(u32, ROOM_NODE + 0x1Cu), y = MEM(u32, ROOM_NODE + 0x20u), z = MEM(u32, ROOM_NODE + 0x24u);
    note2(L_ROOM_PLACE, SIGNED(f2i(x)), SIGNED(f2i(z)));
    note2(L_ROOM_PLACE_Y, SIGNED(f2i(y)), (u32)MEM(u8, ROOM_NODE + 0x18u));
    for (u32 i = 0; i < 4; i++) {
        u32 w = MEM(u32, PLACES + 16u * ROOM_INDEX + 4u * i);
        note2(L_PLACE_RAW + (int)i, w >> 16, w & 0xFFFFu);                /* raw words of the room's place record */
    }
    u16 mask = MEM(u16, ONSCREEN);
    for (int a = 0; a < 4; a++) {
        if (!(mask & (1u << a))) continue;
        u32 r = ACTORS + 0x318u * (u32)a;
        note2(L_ACTOR_XZ + a, SIGNED(f2i(MEM(u32, r + 0x254u))), SIGNED(f2i(MEM(u32, r + 0x25Cu))));
        note2(L_ACTOR_Y + a, SIGNED(f2i(MEM(u32, r + 0x258u))), 0);
    }
}

static void latch_off(int why) { S.latched = why; }

static void build(void) {
#if SMOKE_MODE != 0
    int n = plan_count();
    u32 low, big;
    note2(L_BUILD_BEGIN, (u32)n, (u32)SMOKE_MODE);
    heap_walk(&low, &big);
    note2(L_PREFLIGHT, low / 64u, big / 64u);
    note2(L_COUNTS, (u32)(s32)MEM(s16, DRAW_RECORDS), (u32)(s32)MEM(s16, DRAW_COUNT));
    if (low < NEED_HEAP) { note2(L_REFUSED, 1, low / 64u); latch_off(1); return; }
    if (MEM(s16, DRAW_RECORDS) + n + NEED_SLACK > RECORDS_CAP) { note2(L_REFUSED, 2, (u32)MEM(s16, DRAW_RECORDS)); latch_off(2); return; }
    if (MEM(s16, DRAW_COUNT) + n + NEED_SLACK > DRAW_CAP) { note2(L_REFUSED, 3, (u32)MEM(s16, DRAW_COUNT)); latch_off(3); return; }
    for (int k = 0; k < n; k++) {
        int di = plan_part(k);
        if (di < 0 || desk_mesh_len(di) > MESH_BUFFER_SIZE) { note2(L_REFUSED, 4, (u32)k); latch_off(4); return; }
    }
    room_fingerprint(S.fp);
    log_room();
    S.bones = func_800007D4((u32)n * BONE_SIZE);
    S.parts = func_800007D4((u32)n * PART_SIZE);
    if (!S.bones || !S.parts) {
        note2(L_ALLOC_FAIL, 0, 0);
        if (S.bones) func_8000093C(S.bones);
        if (S.parts) func_8000093C(S.parts);
        S.bones = S.parts = 0;
        note2(L_FALLBACK, 1, 0); latch_off(5); return;
    }
    S.n = 0; S.tri = S.vtx = 0;
    u32 kind = MEM(u8, VENUE_MODE) == 1 ? 4u : 0u;
    S.kind = kind;
    for (int k = 0; k < n; k++) {
        S.n = k + 1;                                                     /* (teardown covers the part being built) */
        int bad = build_part(k, plan_part(k), kind);
        if (bad) {
            note2(L_PART_FAIL + k, (u32)bad, 0);
            draw_list_remove_ours();
            release_blocks();
            S.tri = S.vtx = 0;
            note2(L_FALLBACK, 2, (u32)k); latch_off(6); return;
        }
        note2(L_PART_OK + k, desk_vertices(plan_part(k)), desk_triangles(plan_part(k)));
    }
    S.records_at = (u32)(s32)MEM(s16, DRAW_RECORDS);
    S.hidden_now = -1;
    S.state = S.n ? S_LIVE : S_IDLE;
    S.builds++;
    note2(L_BUILD_DONE, (u32)S.n, S.vtx);
    note2(L_BUILD_TRI, S.tri, textures_used(n));
    log_heap(L_AFTER_HEAP);
    note2(L_AFTER_RECORDS, (u32)(s32)MEM(s16, DRAW_RECORDS), (u32)(s32)MEM(s16, DRAW_COUNT));
    note2(L_BUILDS, (u32)S.builds, 0);
#endif
}

/* hide, take out of the draw list, and give the memory back FREE_AFTER frames later */
static void begin_teardown(int reason) {
    int gone = draw_list_remove_ours();
    if (data_intact()) for (int k = 0; k < S.n; k++) MEM(u8, bone_of(k) + 0x18u) = (u8)(S.kind | HIDE);   /* (only memory that is still ours) */
    note2(L_TEARDOWN, (u32)(gone < 0 ? 0 : gone), (u32)reason);
    S.state = S_HIDDEN;
    S.wait = FREE_AFTER;
}
static void finish_teardown(void) {
    u32 now[6];
    int left = draw_list_has_ours();
    note2(L_LEFTOVER, (u32)(left < 0 ? 0 : left), 0);
    if (data_intact()) release_blocks();
    else {                                                              /* not ours any more: leaked, never freed blind */
        note2(L_ABANDONED, 1, (u32)S.n);
        S.bones = S.parts = 0; S.n = 0;
        for (int k = 0; k < N_PLAN; k++) S.obj[k] = S.blk[k] = S.pic[k] = S.pal[k] = 0;
    }
    room_fingerprint(now);
    int diff = 0;
    for (int i = 0; i < 6; i++) if (now[i] != S.fp[i]) diff++;
    note2(L_RESTORE, diff == 0 ? 1u : 0u, (u32)diff);                    /* the room's main node as at the build: 1 = unchanged */
    log_heap(L_TEARDOWN_HEAP);
    note2(L_TEARDOWN_DONE, (u32)(s32)MEM(s16, DRAW_RECORDS), (u32)(s32)MEM(s16, DRAW_COUNT));
    S.state = S_IDLE;
}

static void observe(void) {
    int up = scene_up();
    if (!S.mode_noted) {
        S.mode_noted = 1;
        note2(L_MODE, (u32)SMOKE_MODE, (u32)SMOKE_VARIANT);
#if SMOKE_MODE != 0
        note2(L_PARAMS, (u32)DESK_ENC_SCALE * 10u + (u32)DESK_ENC_LOOK, (u32)DESK_ENC_RGB_R);
        note2(L_PLACE_XZ, SIGNED(SMOKE_X), SIGNED(SMOKE_Z));
        note2(L_PLACE_Y, SIGNED(SMOKE_Y), 0);
#endif
    }
    if (up && !S.up_noted) { S.up_noted = 1; note2(L_SCENE_UP, (u32)(s32)MEM(s16, SCENE_STAGE), (u32)(s32)MEM(s16, CLOSE_INDEX)); }
    if (!up && S.up_noted) {
        S.up_noted = 0; S.settle = 0; S.latched = 0;
        note2(L_SCENE_DOWN, (u32)(s32)MEM(s16, SCENE_STAGE), (u32)(s32)MEM(s8, CLOSE_BUILT));
    }
}

RECOMP_HOOK("func_800012B0") void nmu_smoke_frame(void) {
    observe();
    if (S.state == S_LIVE) {
        if (!scene_up()) { begin_teardown(1); return; }
        if (!data_intact() || !pool_intact()) { begin_teardown(2); return; }   /* start_graphics or the heap moved on: never draw it */
        int want = (MEM(u8, ROOM_NODE + 0x18u) & HIDE) ? 1 : 0;
        if (want != S.hidden_now) {                                       /* the desk follows the room's own show / hide */
            for (int k = 0; k < S.n; k++) MEM(u8, bone_of(k) + 0x18u) = (u8)(S.kind | (want ? HIDE : 0u));
            S.hidden_now = want;
            note2(L_HIDDEN_FOLLOW, (u32)want, 0);
        }
    } else if (S.state == S_HIDDEN) {
        if (--S.wait <= 0) finish_teardown();
    }
}

RECOMP_HOOK("func_8010DD38") void nmu_smoke_stage(s32 a0) {
    (void)a0;
    if (SMOKE_MODE == 0 || S.state != S_IDLE || S.latched) return;
    if (!scene_ready()) { S.settle = 0; return; }
    if (++S.settle < SETTLE_FRAMES) return;
    note2(L_SETTLED, (u32)S.settle, 0);
    build();
}
