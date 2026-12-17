/* host_test.c: the add-on's own code (src/nmu_directing.c, built with NMU_HOST_TEST) on a simulated memory, driven by a
 * simple model of a story scene's frames (lifted.cpp): the scene overlay's frame (func_80106AB0, the add-on's first
 * hook), update_scene_view (build_pending_scene_stage: its second hook; then frame_scene_shot), then run_scene_commands,
 * whose put_scene_slot_on_mark reads the scene marks. Static check only: it shows what the add-on does with real compiler
 * output, not how the game looks.
 *
 *   host_test COMMANDS_FILE      lines "C <hex word> <flags>" (flags: 1 entrance animation, 2 walk animation), then
 *                                "S <start>" for each scene to play. Prints the trace (see check.py).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define NMU_HOST_TEST 1
#include "../src/nmu_directing.c"

#define PLACES 0x8015C850u      /* scene_places: {f32 x, y, z; s32 facing} x 8; 0-3 the wrestlers, 4-7 their walk targets */

unsigned char* nmu_host_mem;
static int flags_of[65536];

/* The stand-in mark table: mark m at (1000 + m, 2000 + m, 3000 + m), facing m x 8 */
static void stock_marks(void) {
    for (u32 m = 0; m < N_MARKS; m++) {
        MEM(s16, MARKS + 8u * m) = (s16)(1000 + m);
        MEM(s16, MARKS + 8u * m + 2u) = (s16)(2000 + m);
        MEM(s16, MARKS + 8u * m + 4u) = (s16)(3000 + m);
        MEM(u16, MARKS + 8u * m + 6u) = (u16)(m * 8);
    }
}
static int marks_stock(void) {
    for (u32 m = 0; m < N_MARKS; m++)
        if (MEM(s16, MARKS + 8u * m) != (s16)(1000 + m) || MEM(s16, MARKS + 8u * m + 2u) != (s16)(2000 + m) ||
            MEM(s16, MARKS + 8u * m + 4u) != (s16)(3000 + m) || MEM(u16, MARKS + 8u * m + 6u) != (u16)(m * 8)) return 0;
    return 1;
}

/* put_scene_slot_on_mark, the game's: the slot from the mark table as it is now */
static void put(int slot, int mark, s32 at) {
    u32 p = PLACES + 16u * (u32)slot, k = MARKS + 8u * (u32)mark;
    MEM(float, p) = (float)MEM(s16, k);
    MEM(float, p + 4u) = (float)MEM(s16, k + 2u);
    MEM(float, p + 8u) = (float)MEM(s16, k + 4u);
    MEM(s32, p + 12u) = (s32)MEM(u16, k + 6u);
    if (slot < 4)
        printf("PLACE %d actor %d mark %d -> %.0f %.0f %.0f %d\n", at, slot, mark, MEM(float, p), MEM(float, p + 4u),
               MEM(float, p + 8u), MEM(s32, p + 12u));
}

/* The frame's start: the overlay frame hook (the marks must be the game's after it), then update_scene_view */
static void frame_start(s32 pos) {
    nmu_on_overlay_frame();
    if (!marks_stock()) printf("LEAK marks still changed at a frame's start\n");
    MEM(s16, SCRIPT_POS) = (s16)pos;
    u32 before = MEM(u32, SHOT);
    for (u32 k = 0; k < 3; k++) MEM(float, 0x80104490u + 4u * k) = -12345.0f;
    nmu_on_scene_stage(0);
    u32 after = MEM(u32, SHOT);
    if (!(before & 0x100u) && after == 0x100u) {
        float e[3], l[3];
        for (u32 k = 0; k < 3; k++) { e[k] = MEM(float, 0x80104490u + 4u * k) + 0.0f; l[k] = MEM(float, 0x8010449Cu + 4u * k) + 0.0f; }   /* (+ 0: no "-0" in the trace) */
        printf("SHOT %d custom eye %.0f %.0f %.0f dir %.4f %.4f %.4f\n", pos, e[0], e[1], e[2],
               (l[0] - e[0]) / 500.0f, (l[1] - e[1]) / 500.0f, (l[2] - e[2]) / 500.0f);
    } else if (!(after & 0x100u)) {
        printf("SHOT %d fallback %u mask %u\n", pos, MEM(u32, SHOT_ARG), after & 0xFu);
        MEM(u32, SHOT) = after | 0x100u;                 /* frame_scene_shot takes the game's shot */
    }
}

static void play(s32 start) {
    printf("SCENE %d\n", start);
    MEM(s32, FE_SEQ) = 0x29;
    MEM(s16, SKIPPED) = 0;
    MEM(u32, SHOT) = 0x100u;                             /* (the last scene's shot, taken) */
    s32 pos = start;
    for (int runs = 0; runs < 10000; runs++) {
        frame_start(pos);
        MEM(s32, FE_SEQ) = 0x2A;
        s32 i = pos;
        int ended = 0;
        for (;;) {                                       /* run_scene_commands */
            u32 w = word(i), op = w >> 28, lo = (w >> 24) & 0xF, wt = (w >> 16) & 0xFF, prm = w & 0xFFFF;
            if (op == 0 || op >= 0xB) { printf("END %d\n", i); ended = 1; break; }
            int waits = wt != 0;
            switch (op) {
            case 2:
                if (lo > 3) { printf("BAD actor nibble at %d\n", i); return; }
                if (!(flags_of[i] & 1)) {
                    put((int)lo, (int)(prm >> 8), i);
                    if (flags_of[i] & 2) {
                        u32 nx = word(i + 1);
                        int first = (int)(prm >> 8), last = first + 1;
                        if ((nx >> 24) == (w >> 24) && (nx & 0xFF) == (prm & 0xFF)) { i++; waits = ((nx >> 16) & 0xFF) != 0; }
                        put((int)lo + 4, last, i);
                    }
                }
                break;
            case 4: case 0xA: waits = 1; break;
            case 5: if (lo == 0 || lo == 1 || lo == 2 || lo == 7 || lo == 8) waits = 0; break;
            case 6: MEM(u32, SHOT) = lo; MEM(u32, SHOT_ARG) = prm; break;
            case 7:
                waits = 0;
                if (wt && (lo & 8)) {                    /* a choice test: the game's own (story_scene_cond) */
                    int hit = MEM(u8, CHOICE) == prm, skip = (lo & 1) ? !hit : hit;
                    if (skip) i += (s32)wt;
                } else if (wt) printf("NOTE condition at %d (skip %u) assumed not taken\n", i, wt);
                break;
            case 8: case 9: waits = 0; break;
            default: break;
            }
            if (waits) break;
            i++;
        }
        if (ended) break;
        pos = i + 1;
    }
    nmu_on_overlay_frame();                              /* the frame after the scene */
    if (!marks_stock()) printf("LEAK marks still changed after the scene\n");
}

int main(int argc, char** argv) {
    if (argc != 2) { fprintf(stderr, "usage: host_test COMMANDS_FILE\n"); return 2; }
    nmu_host_mem = calloc(1, 0x800000);
    FILE* f = fopen(argv[1], "r");
    if (!f || !nmu_host_mem) { perror(argv[1]); return 2; }
    stock_marks();
    char kind[4];
    unsigned long a, b;
    s32 n = 0;
    while (fscanf(f, "%3s", kind) == 1) {
        if (kind[0] == 'C' && fscanf(f, "%lx %lu", &a, &b) == 2) {
            MEM(u32, SCRIPTS + 4u * (u32)n) = (u32)a;
            flags_of[n++] = (int)b;
            if ((a >> 28) == 2)                          /* the scene animation table's flags for this command's animation */
                MEM(u16, ANIM_FLAGS + 4u * (u32)(a & 0xFF)) = (u16)((b & 1) ? 0x100 : (b & 2) ? 0x800 : 0);
        }
        else if (kind[0] == 'S' && fscanf(f, "%lu", &a) == 1) play((s32)a);
        else { fprintf(stderr, "bad line\n"); return 2; }
    }
    return 0;
}
