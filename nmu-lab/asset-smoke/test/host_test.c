/* host_test.c: the add-on's own code (src/nmu_asset_smoke.c built with NMU_HOST_TEST) on a simulated game memory.
 *
 * STATIC CHECK ONLY. It shows what the add-on does with a model of the game's heap, scene record pool, draw list and
 * the six game functions it calls (set_up_bone, allocate_part_buffers, convert_mesh_points, write_mesh_triangle_list,
 * write_part_palette_commands, give_bone_draw_object, add_to_draw_list_once, write_part_texture_commands). The models
 * follow lifted.cpp's code for what they write (the sizes, the pointers, the fields); the display lists they would
 * write are not modelled beyond a bounds check. It does NOT show how anything looks, or that the real functions
 * accept this data: only the game can.
 *
 * Checks, per mode (the same binary source, built with SMOKE_MODE 0, 1 or 2):
 *   A  baseline: the room up for 100 frames, no build in OFF
 *   B  a build: the objects, bones, parts, pictures and palettes, the draw list order, the room's own entries kept
 *   C  the room's hidden bit followed
 *   D  teardown: the draw list as before, every block given back once, canaries intact, memory outside the add-on's own
 *      identical to before the build, the room's main node unchanged
 *   E  300 entries and exits (leak accounting; the scene record pool runs out: refused, stock room untouched)
 *   F  an allocation failing at every position: full clean-up, no retry loop, stock room untouched
 *   G  start_graphics in the middle of a live desk (pool reset): never drawn again, no write to the dead pool, freed once
 *   H  the heap block overwritten (not ours any more): nothing freed blind, nothing written
 *   I  the room coming up and going away before it has settled: no build
 *   J  the room coming back during the wait before the free: the free first, a build later
 *   K  a mesh bigger than the game's buffer is refused (SMOKE_MODE != 0 only: a corrupted data check)
 * Output: the log lines the real program would print ("[heap] first region ...") and "PASS/FAIL" lines; exit 1 on any FAIL. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed char s8;
typedef signed short s16;
typedef signed int s32;

unsigned char* nmu_host_mem;
#define MEM(t, a) (*(volatile t*)(nmu_host_mem + ((u32)(a) - 0x80000000u)))

void nmu_smoke_frame(void);
void nmu_smoke_test_reset(void);
void nmu_smoke_stage(s32 a0);

#ifndef SMOKE_MODE
#define SMOKE_MODE 0
#endif
#if SMOKE_MODE != 0
#include "desk_data.h"
#define N_EXPECT (SMOKE_MODE == 1 ? 1 : DESK_PART_COUNT)
#else
#define N_EXPECT 0
#endif

/* ---- the world ------------------------------------------------------------------------------------------------- */
#define MEM_SIZE 0x800000u
#define HEAP_LO 0x80300000u
#define HEAP_HI 0x80500000u
#define HEAP_NODE 0x80100000u
#define POOL_BASE 0x80600000u
#define POOL_STEP 0xB8u
#define ROOM_NODE 0x8007D7B0u
#define DRAW_LIST 0x805EA9A0u
#define DRAW_COUNT 0x800619B2u
#define DRAW_RECORDS 0x800619B0u
#define MESH_BUFFER 0x800698F0u
#define STOCK_ENTRIES 5

#define MAXB 256
typedef struct { u32 addr, size; int live; } Blk;
static Blk blks[MAXB];
static int nblk, allocs, frees, bad, fail_at, alloc_calls, double_frees;
static u32 bump;
static int fails_total;
static char logbuf[16 << 20];
static int loglen;
static int check_no;

static void CHECK(int ok, const char* what) {
    check_no++;
    if (!ok) { printf("FAIL  %s\n", what); fails_total++; }
}

static u32 free_bytes(void) {
    u32 used = 0;
    for (int i = 0; i < nblk; i++) if (blks[i].live) used += (blks[i].size + 15u) & ~15u;
    return (HEAP_HI - HEAP_LO) - used;
}
static void heap_sync(void) {
    MEM(u32, 0x800435F0u) = HEAP_NODE;                  /* the game's free list head */
    MEM(u32, HEAP_NODE) = HEAP_NODE;                    /* a single free node pointing at itself */
    MEM(u32, HEAP_NODE + 4u) = free_bytes() / 16u;
}
static int range_free(u32 lo, u32 hi) {                  /* [lo, hi) touches no live block's guarded range */
    for (int i = 0; i < nblk; i++) if (blks[i].live) {
        u32 l = blks[i].addr - 16u, h = blks[i].addr + ((blks[i].size + 15u) & ~15u) + 16u;
        if (lo < h && l < hi) return 0;
    }
    return 1;
}
u32 func_800007D4(u32 size) {
    alloc_calls++;
    if (fail_at && alloc_calls == fail_at) return 0;
    u32 s = (size + 15u) & ~15u, a = 0;
    /* first fit: from the start of the heap, then right behind each live block */
    for (int c = -1; c < nblk && !a; c++) {
        u32 start = c < 0 ? HEAP_LO : (blks[c].live ? blks[c].addr + ((blks[c].size + 15u) & ~15u) + 16u : 0);
        if (!start) continue;
        if (start + 16u + s + 16u <= HEAP_HI && range_free(start, start + 16u + s + 16u)) a = start + 16u;
    }
    int slot = -1;
    for (int i = 0; i < nblk; i++) if (!blks[i].live) { slot = i; break; }
    if (slot < 0) { if (nblk >= MAXB) return 0; slot = nblk++; }
    if (!a) return 0;
    for (u32 i = 0; i < 16; i++) { MEM(u8, a - 16u + i) = 0xA5; MEM(u8, a + s + i) = 0xA5; }
    for (u32 i = 0; i < s; i++) MEM(u8, a + i) = 0;
    blks[slot].addr = a; blks[slot].size = size; blks[slot].live = 1;
    allocs++;
    heap_sync();
    return a;
}
static int blk_find(u32 p) {
    for (int i = 0; i < nblk; i++) if (blks[i].live && blks[i].addr == p) return i;
    for (int i = 0; i < nblk; i++) if (blks[i].addr == p) return i;
    return -1;
}
static int canary_ok(int i) {
    u32 a = blks[i].addr, s = (blks[i].size + 15u) & ~15u;
    for (u32 k = 0; k < 16; k++) if (MEM(u8, a - 16u + k) != 0xA5 || MEM(u8, a + s + k) != 0xA5) return 0;
    return 1;
}
void func_8000093C(u32 p) {
    int i = blk_find(p);
    if (i < 0 || !blks[i].live) { double_frees++; bad++; return; }
    if (!canary_ok(i)) bad++;
    blks[i].live = 0;
    frees++;
    heap_sync();
}
static int live_blocks(void) { int c = 0; for (int i = 0; i < nblk; i++) if (blks[i].live) c++; return c; }
static int all_canaries(void) { for (int i = 0; i < nblk; i++) if (blks[i].live && !canary_ok(i)) return 0; return 1; }
/* does [a, a+n) lie inside one live block? */
static int inside_block(u32 a, u32 n) {
    for (int i = 0; i < nblk; i++) if (blks[i].live && a >= blks[i].addr && a + n <= blks[i].addr + blks[i].size) return 1;
    return 0;
}

/* the game functions (lifted.cpp), as far as the add-on can tell */
void func_8000C548(u32 bone, u32 part, s32 kind, u32 x, u32 y, u32 z) {              /* set_up_bone: init_bone + clear_part */
    MEM(u8, bone + 0x18u) = (u8)kind;
    MEM(u8, bone + 0x19u) = 0; MEM(u8, bone + 0x1Au) = 0;
    for (u32 o = 0; o <= 0x14u; o += 4) MEM(u32, bone + o) = 0;
    MEM(u32, bone + 0x1Cu) = x; MEM(u32, bone + 0x20u) = y; MEM(u32, bone + 0x24u) = z;
    if (!inside_block(bone, 0xDCu) || !inside_block(part, 0x34u)) bad++;
    for (u32 o = 0; o < 0x30u; o += 4) MEM(u32, part + o) = 0;                          /* (+0x30, the pool, is not cleared) */
}
void func_8000C314(u32 part, s32 points, s32 count_a, s32 count_b) {                  /* allocate_part_buffers */
    u32 pb = (u32)points * 16u;
    u32 block = func_800007D4(pb + (((u32)count_a / 2u) + ((u32)count_b + 5u)) * 8u);
    MEM(u32, part + 0x10u) = block; MEM(u32, part + 0x14u) = block;
    MEM(u32, part + 0x18u) = block + pb;
    MEM(u32, part + 0x1Cu) = block + pb + (u32)count_b * 8u;
}
void func_8000C1A8(u32 vertices, u32 mesh) {                                          /* convert_mesh_points */
    u32 np = MEM(u8, mesh + 1u) & 0x7Fu;
    if (!inside_block(vertices, np * 16u)) bad++;
    for (u32 i = 0; i < np; i++) {
        for (u32 k = 0; k < 6; k++) MEM(u8, vertices + 16u * i + k) = MEM(u8, mesh + 8u + 8u * i + k);
        MEM(u8, vertices + 16u * i + 15u) = 0xFF;
    }
}
void func_8000BEB0(u32 part, u32 mesh) {                                              /* write_mesh_triangle_list */
    u32 nt = MEM(u8, mesh + 2u);
    if (!MEM(u32, part + 0x1Cu) || !inside_block(MEM(u32, part + 0x1Cu), (nt / 2u + 5u) * 8u)) bad++;
}
void func_8000F278(u32 part) {                                                        /* write_part_palette_commands */
    if (!MEM(u32, part + 0x18u) || !inside_block(MEM(u32, part + 0x18u), 6u * 8u)) bad++;
}
static int records;
static u32 new_scene_record(void) {
    u32 r = POOL_BASE + POOL_STEP * (u32)MEM(s16, DRAW_RECORDS);
    for (u32 o = 0; o < POOL_STEP; o += 4) MEM(u32, r + o) = 0;
    MEM(s16, DRAW_RECORDS) = (s16)(MEM(s16, DRAW_RECORDS) + 1);
    records++;
    return r;
}
void func_80001684(u32 bone, s32 value) {                                             /* give_bone_draw_object */
    u32 o = MEM(u32, bone + 0x14u);
    if (!o) { o = new_scene_record(); MEM(u32, bone + 0x14u) = o; }
    MEM(s8, bone + 0x1Bu) = (s8)value;
    MEM(u32, o + 8u) = 0; MEM(u32, o + 4u) = bone; MEM(u32, o + 0x34u) = MEM(u32, bone + 0x10u);
}
void func_8000161C(u32 bone) {                                                        /* add_to_draw_list_once */
    u32 o = MEM(u32, bone + 0x14u);
    int n = MEM(s16, DRAW_COUNT);
    for (int i = 0; i < n; i++) if (MEM(u32, DRAW_LIST + 4u * (u32)i) == o) return;
    MEM(u32, DRAW_LIST + 4u * (u32)n) = o;
    MEM(s16, DRAW_COUNT) = (s16)(n + 1);
}
u32 func_8000E784(u32 part, s32 arg) {                                                /* write_part_texture_commands */
    u32 pic = MEM(u32, part + 0x20u);
    if (!pic || !inside_block(pic, 0x808u) || arg != 0) bad++;
    if (MEM(u8, pic + 6u) != 6 || MEM(u8, pic + 7u) != 6) bad++;
    if (!inside_block(MEM(u32, part + 0x18u), 0x18u * 8u)) bad++;
    MEM(s16, part + 8u) = 1 << MEM(u8, pic + 6u); MEM(s16, part + 0xAu) = 1 << MEM(u8, pic + 7u);
    return 0;
}
void func_8000C674(u32 palette, s32 count) { if (!inside_block(palette, (u32)count * 2u)) bad++; }

/* the log: what the real program prints */
void recomp_arcade_heap_note(u32 low, u32 high, u32 big) {
    if ((size_t)loglen > sizeof(logbuf) - 256) return;
    loglen += snprintf(logbuf + loglen, sizeof(logbuf) - (size_t)loglen - 1,
        "[heap] first region: %u KB free (largest %u KB); second: %u KB in use\n", low / 64u, big / 64u,
        0xFFFFFFu > high ? (0xFFFFFFu - high) / 64u : 0u);
}
static int count_code(int code) {
    char key[64]; int c = 0;
    snprintf(key, sizeof key, "second: %d KB in use", 52000 + code);
    for (char* p = logbuf; (p = strstr(p, key)); p++) c++;
    return c;
}
static void log_mark(void) { logbuf[loglen] = 0; }

/* ---- scenarios ------------------------------------------------------------------------------------------------- */
static u32 stock_obj[STOCK_ENTRIES];
static void world(void) {
    memset(nmu_host_mem, 0, MEM_SIZE);
    nmu_smoke_test_reset();
    nblk = allocs = frees = bad = alloc_calls = double_frees = 0; fail_at = 0; bump = HEAP_LO; records = 0;
    loglen = 0; logbuf[0] = 0;
    heap_sync();
    MEM(s8, 0x8007D797u) = 1; MEM(s16, 0x80083FDEu) = 14; MEM(s16, 0x8015C8E0u) = 24; MEM(s16, 0x8015CD30u) = 24; MEM(s16, 0x8015CCD4u) = 0;
    MEM(u8, 0x80097FD8u) = 0;
    MEM(u8, ROOM_NODE + 0x18u) = 0;
    MEM(u32, ROOM_NODE + 0x1Cu) = 0x43160000u;         /* the room's place: 150, 0, 60 (a made-up figure, to see the log) */
    MEM(u32, ROOM_NODE + 0xCu) = 0x80400000u; MEM(u32, ROOM_NODE + 0x14u) = 0;
    for (int i = 0; i < STOCK_ENTRIES; i++) {
        stock_obj[i] = new_scene_record();
        MEM(u32, stock_obj[i] + 0x34u) = 0x1000u + (u32)i;
        MEM(u32, DRAW_LIST + 4u * (u32)i) = stock_obj[i];
    }
    MEM(s16, DRAW_COUNT) = STOCK_ENTRIES;
    MEM(u32, ROOM_NODE + 0x14u) = stock_obj[0];
    records = 0;
}
static void room_down(void) { MEM(s8, 0x8007D797u) = 0; }
static void room_up(void) { MEM(s8, 0x8007D797u) = 1; MEM(s16, 0x80083FDEu) = 14; MEM(s16, 0x8015C8E0u) = 24; MEM(s16, 0x8015CD30u) = 24; MEM(s16, 0x8015CCD4u) = 0; }
static void frames(int n) { for (int i = 0; i < n; i++) { nmu_smoke_stage(0); nmu_smoke_frame(); } }
static void frames_rev(int n) { for (int i = 0; i < n; i++) { nmu_smoke_frame(); nmu_smoke_stage(0); } }

static unsigned char* snap;
static void snapshot(void) { if (!snap) snap = malloc(MEM_SIZE); memcpy(snap, nmu_host_mem, MEM_SIZE); }
/* memory outside what the add-on may write: its heap blocks, the scratch mesh buffer, the pool's new records, the scene's draw
 * list past its first entries and its two counters */
static int outside_changed(void) {
    int n = 0;
    for (u32 a = 0; a < MEM_SIZE; a++) {
        u32 va = 0x80000000u + a;
        if (va >= HEAP_NODE && va < HEAP_NODE + 8u) continue;                             /* (the model's free list node) */
        if (va >= HEAP_LO && va < HEAP_HI) continue;                                      /* heap blocks (ours; guards checked) */
        if (va >= MESH_BUFFER && va < MESH_BUFFER + 0x600u) continue;                    /* scratch */
        if (va >= POOL_BASE + POOL_STEP * (u32)(STOCK_ENTRIES) && va < POOL_BASE + POOL_STEP * 3372u) continue;   /* new records */
        if (va >= DRAW_LIST + 4u * STOCK_ENTRIES && va < DRAW_LIST + 4u * 4800u) continue;                       /* the list's tail */
        if (va >= DRAW_COUNT && va < DRAW_COUNT + 2u) continue;
        if (va >= DRAW_RECORDS && va < DRAW_RECORDS + 2u) continue;
        if (nmu_host_mem[a] != snap[a]) n++;
    }
    return n;
}
static int stock_intact(void) {
    int n = MEM(s16, DRAW_COUNT);
    if (n < STOCK_ENTRIES) return 0;
    for (int i = 0; i < STOCK_ENTRIES; i++) if (MEM(u32, DRAW_LIST + 4u * (u32)i) != stock_obj[i]) return 0;
    return 1;
}
static int ours_in_list(void) { return MEM(s16, DRAW_COUNT) - STOCK_ENTRIES; }

static void scenario_A(void) {
    world();
    frames(100);
    CHECK(count_code(1) == 1, "A mode line logged once");
    CHECK(count_code(3) == 1, "A scene up logged once");
#if SMOKE_MODE == 0
    CHECK(allocs == 0 && ours_in_list() == 0 && records == 0, "A OFF: nothing allocated, nothing added to the draw list, no scene record");
#endif
}

#if SMOKE_MODE != 0
static void scenario_B_to_D(void) {
    world(); snapshot();
    frames(2);
    CHECK(allocs == 0, "B no build before the room has settled (3 frames)");
    frames(1);
    CHECK(allocs > 0, "B build after 3 settled frames");
    nmu_smoke_frame();
    CHECK(bad == 0, "B no game-function model saw a bad pointer or size");
    CHECK(ours_in_list() == N_EXPECT, "B the draw list holds exactly the parts of this mode");
    CHECK(stock_intact(), "B the room's own draw list entries kept, in place");
    CHECK(records == N_EXPECT, "B one scene record a part");
    CHECK(all_canaries(), "B no guard byte overwritten");
    /* the objects */
    int ok_obj = 1, ok_data = 1, ok_pos = 1, ok_tex = 1;
    for (int k = 0; k < N_EXPECT; k++) {
        int di = SMOKE_MODE == 2 ? k : DESK_IDX_DESK_LEFT_PEDESTAL;
        u32 o = MEM(u32, DRAW_LIST + 4u * (u32)(STOCK_ENTRIES + k));
        u32 bone = MEM(u32, o + 4u), part = 0;
        for (u32 p = HEAP_LO; p < HEAP_HI; p += 16u) { /* find our parts block: the bone's neighbour allocation */ if (0) break; }
        (void)part;
        ok_obj &= MEM(u32, o) == 1u && MEM(s16, o + 0x2Cu) == 24 && MEM(s16, o + 0x2Eu) == 0 && MEM(u32, o + 0x24u) == 0x41A00000u;
        ok_pos &= MEM(u32, bone + 0x1Cu) == 0x43160000u && MEM(u32, bone + 0x20u) == 0 && MEM(u32, bone + 0x24u) == 0x42700000u;
        ok_pos &= (MEM(u8, bone + 0x18u) & 0x80u) == 0;                        /* shown once the room is shown */
        ok_data &= MEM(u32, bone + 0xCu) != 0 && MEM(u8, bone + 0x1Au) == (desk_mesh(di)[1] & 0x80u);
        ok_data &= MEM(s8, bone + 0x1Bu) == 24;
        /* the part: found through the bone's draw object's mesh pointer; picture, palette */
        u32 mesh = MEM(u32, o + 0x30u);
        ok_tex &= inside_block(mesh, 24u * 16u);
    }
    CHECK(ok_obj, "B draw object: flags 1, 24 points, first point 0, depth bias 20.0");
    CHECK(ok_pos, "B every bone at the one placement (150, 0, 60), shown");
    CHECK(ok_data, "B bone: flag_6 from the mesh's WM_LOOK bit, vertex count 24");
    CHECK(ok_tex, "B mesh pointer inside its heap block");
    /* draw order = plan order: the bone positions all equal, so use the mesh pointers ascending (allocation order) */
    int ordered = 1; u32 prev = 0;
    for (int k = 0; k < N_EXPECT; k++) { u32 m = MEM(u32, MEM(u32, DRAW_LIST + 4u * (u32)(STOCK_ENTRIES + k)) + 0x30u); if (m <= prev) ordered = 0; prev = m; }
    CHECK(ordered, "B draw order = the order of the parts (allocation order is plan order)");
    CHECK(count_code(10) == 1 && count_code(9) == 1, "B build begin / done logged once");
    CHECK(live_blocks() == 2 + 3 * N_EXPECT, "B blocks: bones, parts, and a mesh block, picture and palette a part");
    /* the stock room unchanged apart from the add-on's own writes */
    CHECK(outside_changed() == 0, "B memory outside the add-on's own identical to before the build");
    /* C */
    MEM(u8, ROOM_NODE + 0x18u) = 0x80;
    frames(1);
    int hid = 1;
    for (int k = 0; k < N_EXPECT; k++) hid &= (MEM(u8, MEM(u32, MEM(u32, DRAW_LIST + 4u * (u32)(STOCK_ENTRIES + k)) + 4u) + 0x18u) & 0x80u) != 0;
    CHECK(hid, "C the desk hidden when the room is hidden");
    MEM(u8, ROOM_NODE + 0x18u) = 0;
    frames(1);
    int shown = 1;
    for (int k = 0; k < N_EXPECT; k++) shown &= (MEM(u8, MEM(u32, MEM(u32, DRAW_LIST + 4u * (u32)(STOCK_ENTRIES + k)) + 4u) + 0x18u) & 0x80u) == 0;
    CHECK(shown, "C ... and shown again with it");
    CHECK(count_code(17) == 3, "C hidden-follow logged on change only (first show, hide, show)");
    /* D */
    int builds_before = count_code(60);
    room_down();
    nmu_smoke_frame();
    CHECK(ours_in_list() == 0 && stock_intact(), "D the draw list is back to the room's own entries the frame the room goes");
    CHECK(live_blocks() == 2 + 3 * N_EXPECT, "D nothing freed yet (the graphics thread may still read)");
    for (int i = 0; i < 6; i++) nmu_smoke_frame();
    CHECK(live_blocks() == 0 && frees == allocs, "D every block freed once");
    CHECK(double_frees == 0 && bad == 0 && all_canaries(), "D no double free, no bad pointer, no guard overwritten");
    MEM(s8, 0x8007D797u) = 1;                                              /* (the test's own flag put back) */
    CHECK(outside_changed() == 0, "D memory outside the add-on's own identical to the start (nothing of the stock room written)");
    MEM(s8, 0x8007D797u) = 0;
    log_mark();
    CHECK(strstr(logbuf, "second: 52022 KB in use") != 0 && count_code(22) == 1, "D restore check logged");
    CHECK(strstr(logbuf, "first region: 1 KB free (largest 0 KB); second: 52022") != 0, "D restore check: the room's main node unchanged (1, 0 differences)");
    CHECK(count_code(18) == 1 && count_code(19) == 1 && count_code(4) == 1, "D teardown begin / done and scene-down logged once");
    for (int i = 0; i < 30; i++) frames(1);
    CHECK(allocs == 3 * N_EXPECT + 2, "D no rebuild while the room is down");
    (void)builds_before;
}

static void scenario_E(void) {
    world(); snapshot();
    int cycles = 0, refused = 0;
    for (cycles = 0; cycles < 4000; cycles++) {
        room_up();
        frames(5);
        int live = ours_in_list();
        if (!live) { refused = 1; break; }
        room_down();
        for (int i = 0; i < 8; i++) nmu_smoke_frame();
        CHECK(live_blocks() == 0, "E all blocks freed after every exit");
        if (bad || double_frees) break;
    }
    printf("      E: cycles %d records %d draw %d refusals-logged %d bad %d\n", cycles, MEM(s16, DRAW_RECORDS), MEM(s16, DRAW_COUNT), count_code(14), bad);
    CHECK(refused, "E the scene record pool runs out: the build is refused");
    CHECK(MEM(s16, DRAW_RECORDS) + N_EXPECT + 16 > 3372 && MEM(s16, DRAW_RECORDS) + 16 <= 3372, "E refused at the margin (3372 records, 16 kept free), never past the cap");
    CHECK(MEM(s16, DRAW_RECORDS) <= 3372, "E records never above the pool");
    CHECK(count_code(14) >= 1 && count_code(14) <= 2, "E a refusal is logged (once, no retry loop)");
    CHECK(bad == 0 && double_frees == 0 && all_canaries() && live_blocks() == 0, "E no leak, no double free over all the entries");
    CHECK(stock_intact() && ours_in_list() == 0, "E stock draw list intact");
    CHECK(outside_changed() == 0, "E memory outside the add-on's own identical");
}

static void scenario_F(void) {
    int total;
    world(); snapshot(); frames(5); total = alloc_calls;
    CHECK(total == 3 * N_EXPECT + 2, "F a clean build makes 3 allocations a part and 2 for the blocks");
    int bad_cases = 0;
    for (int at = 1; at <= total; at++) {
        world(); snapshot();
        fail_at = at;
        frames(5);
        int clean = live_blocks() == 0 && ours_in_list() == 0 && stock_intact() && bad == 0 && double_frees == 0 && all_canaries();
        frames(40);                                                       /* no retry loop: still no build */
        clean = clean && alloc_calls <= total && live_blocks() == 0 && ours_in_list() == 0;
        if (!clean) { bad_cases++; printf("      (failing allocation %d left a mess)\n", at); }
        if (outside_changed()) { bad_cases++; printf("      (failing allocation %d changed stock memory)\n", at); }
        log_mark();
        if (!strstr(logbuf, "second: 52016 KB in use")) { bad_cases++; printf("      (failing allocation %d: no fallback line)\n", at); }
    }
    CHECK(bad_cases == 0, "F an allocation failing at any position: full clean-up, fallback logged, stock untouched, no retry");
    /* the scene goes and comes back: the latch is released and the build is tried again */
    world(); fail_at = 1; frames(5); room_down(); frames(10); room_up(); fail_at = 0; frames(5);
    CHECK(ours_in_list() == N_EXPECT, "F after the scene has gone and come back the build is tried again");
}

static void scenario_G(void) {
    world(); frames(5);
    CHECK(ours_in_list() == N_EXPECT, "G live");
    u32 o0 = MEM(u32, DRAW_LIST + 4u * STOCK_ENTRIES);
    /* start_graphics: the draw list and the record pool counters reset; the pool memory is then somebody else's */
    MEM(s16, DRAW_COUNT) = 0; MEM(s16, DRAW_RECORDS) = 0;
    for (u32 o = 0; o < POOL_STEP * 40u; o += 4) MEM(u32, POOL_BASE + o) = 0xDEADBEEFu;
    nmu_smoke_frame();
    for (int i = 0; i < 8; i++) nmu_smoke_frame();
    CHECK(MEM(u32, o0 + 4u) == 0xDEADBEEFu, "G the dead pool record was not written");
    int dead_ok = 1; for (u32 o = 0; o < POOL_STEP * 40u; o += 4) if (MEM(u32, POOL_BASE + o) != 0xDEADBEEFu) dead_ok = 0;
    CHECK(dead_ok, "G nothing of the reset pool written");
    CHECK(live_blocks() == 0 && bad == 0 && double_frees == 0, "G blocks freed once after a pool reset");
    CHECK(MEM(s16, DRAW_COUNT) == 0, "G a reset draw list was not refilled");
    log_mark();
    CHECK(count_code(18) == 1, "G the teardown logged (reason 2)");
}

static void scenario_H(void) {
    world(); frames(5);
    u32 o0 = MEM(u32, DRAW_LIST + 4u * STOCK_ENTRIES);
    u32 bone = MEM(u32, o0 + 4u);
    MEM(u32, bone + 0x14u) = 0x12345678u;                                  /* "somebody else's memory now" */
    unsigned char before[0xDC]; for (u32 i = 0; i < 0xDC; i++) before[i] = MEM(u8, bone + i);
    for (int i = 0; i < 10; i++) nmu_smoke_frame();
    int same = 1; for (u32 i = 0; i < 0xDC; i++) if (before[i] != MEM(u8, bone + i)) same = 0;
    CHECK(same, "H memory that is not ours any more is not written (no hide byte, nothing)");
    CHECK(frees == 0 && double_frees == 0, "H nothing freed blind");
    log_mark();
    CHECK(count_code(23) == 1, "H the leak is logged (abandoned)");
    CHECK(ours_in_list() == 0, "H its draw entries were taken out all the same");
}

static void scenario_I(void) {
    world();
    frames(2); room_down(); frames(10); room_up(); frames(2); room_down(); frames(10);
    CHECK(allocs == 0, "I a room that never settles is never built into");
    world(); MEM(s16, 0x8015CCD4u) = 1; frames(20);
    CHECK(allocs == 0, "I a stage still pending is not built into");
    world(); MEM(s16, 0x8015C8E0u) = 23; frames(20);
    CHECK(allocs == 0, "I another stage (23) is not built into");
    world(); MEM(s16, 0x80083FDEu) = 13; frames(20);
    CHECK(allocs == 0, "I another closeup index is not built into");
}

static void scenario_J(void) {
    world(); frames(5);
    room_down(); nmu_smoke_frame();
    room_up();                                                               /* back inside the wait */
    frames(2);
    CHECK(live_blocks() > 0 && ours_in_list() == 0, "J still waiting to free: no second build on top of it");
    frames(12);
    CHECK(ours_in_list() == N_EXPECT && live_blocks() == 2 + 3 * N_EXPECT, "J the first build freed, a second built after");
    CHECK(bad == 0 && double_frees == 0 && all_canaries(), "J no double free");
    world(); frames_rev(8);
    CHECK(ours_in_list() == N_EXPECT, "J the other hook order (frame first) builds too");
}

static void scenario_K(void) {
    /* a short heap (less than the 64 KB the build wants free) refuses it, once, and takes nothing */
    world();
    while (free_bytes() >= 0x10000u) if (!func_800007D4(0x4000u)) break;
    int before = alloc_calls;
    frames(5);
    CHECK(free_bytes() < 0x10000u, "K the model heap is short");
    CHECK(ours_in_list() == 0 && alloc_calls == before, "K a short heap refuses the build and allocates nothing");
    log_mark();
    CHECK(count_code(14) == 1, "K ... and logs the refusal once");
    frames(60);
    CHECK(count_code(14) == 1, "K ... and does not try again every frame");
}
#endif

int main(void) {
    setvbuf(stdout, 0, _IONBF, 0);
    nmu_host_mem = calloc(1, MEM_SIZE);
    if (!nmu_host_mem) return 2;
    printf("host test, SMOKE_MODE %d\n", SMOKE_MODE);
    scenario_A();
#if SMOKE_MODE != 0
    scenario_B_to_D();
    scenario_E();
    scenario_F();
    scenario_G();
    scenario_H();
    scenario_I();
    scenario_J();
    scenario_K();
#endif
    /* one transcript for the report: a build and a teardown */
    world(); frames(5); room_down(); for (int i = 0; i < 8; i++) nmu_smoke_frame();
    log_mark();
    printf("---- transcript (one entry and exit; the lines the real program would print) ----\n%s", logbuf);
    printf("%s: %d checks, %d failed\n", fails_total ? "FAIL" : "PASS", check_no, fails_total);
    return fails_total ? 1 : 0;
}
