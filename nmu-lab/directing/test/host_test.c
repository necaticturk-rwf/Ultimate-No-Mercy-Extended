/* host_test.c: the add-on's own code (src/nmu_directing.c, built with NMU_HOST_TEST) on a simulated memory, driven by a
 * simple model of the scene interpreter (run_scene_commands / wait_scene_command / update_scene_view, lifted.cpp), over
 * the commands a story compiles to. Static check only: it shows what the add-on does with real compiler output, not how
 * the game looks.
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

unsigned char* nmu_host_mem;
static int flags_of[65536];

static void put(int slot, int mark, s32 at) {
    nmu_on_place(slot, mark);
    u32 p = PLACES + 16u * (u32)slot;                /* the game's body: the slot from a stand-in mark table */
    MEM(float, p) = 1000.0f + mark;
    MEM(float, p + 4u) = 2000.0f + mark;
    MEM(float, p + 8u) = 3000.0f + mark;
    MEM(s32, p + 12u) = mark * 8;
    nmu_on_placed();
    if (slot < 4)
        printf("PLACE %d actor %d mark %d -> %.0f %.0f %.0f %d\n", at, slot, mark, MEM(float, p), MEM(float, p + 4u),
               MEM(float, p + 8u), MEM(s32, p + 12u));
}

static void next_frame(s32 pos) {                    /* update_scene_view: the add-on's hook, then frame_scene_shot */
    u32 before = MEM(u32, SHOT);
    for (u32 k = 0; k < 3; k++) MEM(float, 0x80104490u + 4u * k) = -12345.0f;
    nmu_on_scene_view();
    u32 after = MEM(u32, SHOT);
    if (!(before & 0x100u) && after == 0x100u) {
        float e[3], l[3];
        for (u32 k = 0; k < 3; k++) { e[k] = MEM(float, 0x80104490u + 4u * k); l[k] = MEM(float, 0x8010449Cu + 4u * k); }
        printf("SHOT %d custom eye %.0f %.0f %.0f dir %.4f %.4f %.4f\n", pos, e[0], e[1], e[2],
               (l[0] - e[0]) / 500.0f, (l[1] - e[1]) / 500.0f, (l[2] - e[2]) / 500.0f);
    } else if (!(after & 0x100u)) {
        printf("SHOT %d fallback %u mask %u\n", pos, MEM(u32, SHOT_ARG), after & 0xFu);
        MEM(u32, SHOT) = after | 0x100u;
    }
}

static void play(s32 start) {
    printf("SCENE %d\n", start);
    s32 pos = start;
    for (int runs = 0; runs < 10000; runs++) {
        MEM(s16, SCRIPT_POS) = (s16)pos;
        s32 i = pos;
        for (;;) {
            u32 w = word(i), op = w >> 28, lo = (w >> 24) & 0xF, wt = (w >> 16) & 0xFF, prm = w & 0xFFFF;
            if (op == 0 || op >= 0xB) { printf("END %d\n", i); return; }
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
            case 7: waits = 0; if (wt) printf("NOTE condition at %d (skip %u) assumed not taken\n", i, wt); break;
            case 8: case 9: waits = 0; break;
            default: break;
            }
            if (waits) break;
            i++;
        }
        pos = i + 1;
        MEM(s16, SCRIPT_POS) = (s16)pos;
        next_frame(pos);
    }
}

int main(int argc, char** argv) {
    if (argc != 2) { fprintf(stderr, "usage: host_test COMMANDS_FILE\n"); return 2; }
    nmu_host_mem = calloc(1, 0x800000);
    FILE* f = fopen(argv[1], "r");
    if (!f || !nmu_host_mem) { perror(argv[1]); return 2; }
    char kind[4];
    unsigned long a, b;
    s32 n = 0;
    while (fscanf(f, "%3s", kind) == 1) {
        if (kind[0] == 'C' && fscanf(f, "%lx %lu", &a, &b) == 2) { MEM(u32, SCRIPTS + 4u * (u32)n) = (u32)a; flags_of[n++] = (int)b; }
        else if (kind[0] == 'S' && fscanf(f, "%lu", &a) == 1) play((s32)a);
        else { fprintf(stderr, "bad line\n"); return 2; }
    }
    return 0;
}
