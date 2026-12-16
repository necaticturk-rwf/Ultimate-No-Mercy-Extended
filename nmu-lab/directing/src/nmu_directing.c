/* NMU Directing, milestone 1: an add-on mod for Ultimate No Mercy 0.87.0 Story Mode.
 *
 * Story JSON stays the game's own format. A directing block is a short run of "raw" steps written right after an
 * ordinary step, and that ordinary step is its fallback:
 *
 *   after an actor step ("who" / "do" / "mark"):
 *     POS   7E000100  x  y  z  facing      the wrestler at (x, y, z), facing in degrees
 *     FACE  7E000300  facing               the step's own mark, another facing
 *   after a camera step ("camera"):
 *     CAM   7E000200  ex ey ez  lx ly lz   a fixed camera at eye (ex, ey, ez) looking at (lx, ly, lz)
 *
 *   a value: 7C00dddd = +dddd, 7D00dddd = -dddd, the four digits read as a decimal number (0 to 9999).
 *
 * To the game every one of these words is the scene script's op 0x7_ with byte 1 = 0: a choice test that skips no
 * command (run_scene_commands: lifted.cpp:135021-135032; the main mod's story_scene_cond: mod/src/story.c, F & 8 set,
 * so never one of its scene ops). The compilers emit 0x78 and 0x79 only, and 0x70-0x77 for scene ops. Without this
 * add-on, the fallback step plays exactly as written.
 *
 * Hooks (ovl_b, functions the main mod does not replace; nmu-lab/RESEARCH_REPORT.md §7.1):
 *   func_8010CE9C put_scene_slot_on_mark(slot, mark)  entry + return: a wrestler's place slot after the game set it
 *   func_8010DE5C update_scene_view()                 entry: once a frame, before frame_scene_shot takes a new shot
 */

#ifdef NMU_HOST_TEST
/* (the host test, nmu-lab/directing/test/host_test.c: the same code on a simulated memory) */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed short s16;
typedef signed int s32;
extern unsigned char* nmu_host_mem;
#define MEM(t, a) (*(volatile t*)(nmu_host_mem + ((u32)(a) - 0x80000000u)))
#define RECOMP_HOOK(f)
#define RECOMP_HOOK_RETURN(f)
#else
#include "modding.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed short s16;
typedef signed int s32;
#define MEM(t, a) (*(volatile t*)(u32)(a))
#endif

/* Game variables (tools/lift/fields.json; lifted.cpp) */
#define SCRIPTS    0x80125CF8u  /* scene_script_commands: the scene scripts, 4-byte commands (the main mod copies a story's here) */
#define SCRIPT_POS 0x80133C40u  /* s16 victory_scene: the script position; during run_scene_commands its start, after it the next one */
#define PLACES     0x8015C850u  /* scene_places: {f32 x, y, z; s32 facing} x 8; 0-3 the wrestlers, 4-7 their walk targets */
#define SHOT       0x80133C68u  /* scene_shot: low nibble the wrestlers to look at, 0x100 = the shot taken */
#define SHOT_ARG   0x80133C60u  /* scene_shot_camera_arg: the shot ID frame_scene_shot takes next */

#define MAX_SCAN 1024           /* commands searched at most (a scene is far shorter) */

enum { B_POS = 1, B_CAM = 2, B_FACE = 3 };
typedef struct { int kind; s32 v[6]; } Block;

static u32 word(s32 i) { return MEM(u32, SCRIPTS + 4u * (u32)i); }
/* END, and the ops the interpreter treats as END (0xB0-0xF0): a script's last command */
static int is_end(u32 w) { u32 op = w >> 28; return op == 0 || op >= 0xB; }

/* The first command of the script holding position pos */
static s32 script_start(s32 pos) {
    s32 i = pos;
    for (int n = 0; i > 0 && n < 4096 && !is_end(word(i - 1)); n++) i--;
    return i;
}

/* A value word: 7C00dddd (+) or 7D00dddd (-), each digit 0-9 */
static int value_of(u32 w, s32* out) {
    u32 b0 = w >> 24;
    if ((b0 != 0x7C && b0 != 0x7D) || ((w >> 16) & 0xFF) != 0) return 0;
    s32 v = 0;
    for (int k = 12; k >= 0; k -= 4) {
        u32 d = (w >> k) & 0xF;
        if (d > 9) return 0;
        v = v * 10 + (s32)d;
    }
    *out = b0 == 0x7D ? -v : v;
    return 1;
}

/* A directing block at position i: its header and every value word must be well formed, or it is ignored */
static int block_at(s32 i, Block* b) {
    u32 h = word(i);
    if ((h >> 16) != 0x7E00 || (h & 0xFF) != 0) return 0;
    int kind = (int)((h >> 8) & 0xFF);
    int n = kind == B_POS ? 4 : kind == B_CAM ? 6 : kind == B_FACE ? 1 : 0;
    if (n == 0) return 0;
    for (int k = 0; k < n; k++)
        if (!value_of(word(i + 1 + k), &b->v[k])) return 0;
    b->kind = kind;
    return 1;
}

/* Degrees (0 = toward +z, 90 = toward +x) to the game's facing (4096 a turn; integer_atan2, lifted.cpp:65227) */
static s32 facing_of(s32 deg) {
    s32 u = (deg * 4096 + (deg >= 0 ? 180 : -180)) / 360;
    return u & 4095;
}

/* ---- Wrestlers: POS and FACE ------------------------------------------------------------------------------------ */

/* A wrestler's directed place. It holds for every later placement on the same fallback mark in the same script (the
 * compilers place the speaker again for each line: storyc.py frame(); and everyone after a narration: restore()). */
typedef struct { int on, has_pos; s32 mark, script; float x, y, z; s32 facing; } Hold;
static Hold hold[4];
static s32 run_at = -1;     /* the script call being matched: its start position */
static s32 next_from[4];    /* per wrestler: where the search for his next actor command starts in that call */
static s32 last_script = -1, last_pos = -1;
static s32 put_slot = -1, put_mark = -1;

/* The actor command for wrestler a and this mark that is running now: the next one in the call, in script order */
static s32 find_actor_cmd(int a, s32 mark) {
    s32 i = next_from[a];
    for (int n = 0; n < MAX_SCAN; n++, i++) {
        u32 w = word(i);
        if (is_end(w)) return -1;
        if ((w >> 24) == (u32)(0x20 | a) && (s32)((w >> 8) & 0xFF) == mark) {
            next_from[a] = i + 1;
            return i;
        }
    }
    return -1;
}

RECOMP_HOOK("func_8010CE9C") void nmu_on_place(s32 slot, s32 mark) {
    put_slot = slot;
    put_mark = mark;
}

RECOMP_HOOK_RETURN("func_8010CE9C") void nmu_on_placed(void) {
    s32 a = put_slot, m = put_mark;
    put_slot = -1;
    if (a < 0 || a > 3) return;                          /* (4-7: walk targets, not in milestone 1) */
    s32 pos = MEM(s16, SCRIPT_POS);
    if (pos < 0) return;
    s32 script = script_start(pos);
    if (script == last_script && pos < last_pos)         /* the same scene again from the start: nothing held */
        for (int k = 0; k < 4; k++) hold[k].on = 0;
    last_script = script;
    last_pos = pos;
    if (pos != run_at) {                                 /* a new call of the script */
        run_at = pos;
        for (int k = 0; k < 4; k++) next_from[k] = pos;
    }
    Hold* h = &hold[a];
    Block b;
    s32 i = find_actor_cmd(a, m);
    if (i >= 0 && block_at(i + 1, &b) && (b.kind == B_POS || b.kind == B_FACE)) {
        /* FACE on the mark of a directed place keeps that place; on any other mark, the mark's own place */
        int keep = b.kind == B_FACE && h->on && h->has_pos && h->mark == m && h->script == script;
        h->on = 1;
        h->mark = m;
        h->script = script;
        if (b.kind == B_POS) {
            h->has_pos = 1;
            h->x = (float)b.v[0]; h->y = (float)b.v[1]; h->z = (float)b.v[2];
            h->facing = facing_of(b.v[3]);
        } else {
            h->has_pos = keep;
            h->facing = facing_of(b.v[0]);
        }
    }
    if (!h->on) return;
    if (h->script != script || h->mark != m) { h->on = 0; return; }   /* another mark or another scene: the game's own */
    u32 p = PLACES + 16u * (u32)a;
    if (h->has_pos) {
        MEM(float, p) = h->x;
        MEM(float, p + 4u) = h->y;
        MEM(float, p + 8u) = h->z;
    }
    MEM(s32, p + 12u) = h->facing;
}

/* ---- Camera: CAM ------------------------------------------------------------------------------------------------ */

/* The main mod's own custom shot (mod/src/story.c story_cam_cut: the Titantron and announce-table close-ups), the
 * same writes: the game's camera at eye (ex, ey, ez), turned to look at (lx, ly, lz), the shot taken, no wrestler to
 * follow, so it stays until the next camera command. */
static float cam_sqrt(float v) { if (v <= 0) return 0; float x = v > 1 ? v : 1; for (int i = 0; i < 20; i++) x = 0.5f * (x + v / x); return x; }
static float cam_atan2_deg(float y, float x) {
    float ax = x < 0 ? -x : x, ay = y < 0 ? -y : y;
    if (ax < 1e-6f && ay < 1e-6f) return 0;
    int swap = ay > ax;
    float t = swap ? ax / ay : ay / ax, t2 = t * t;
    float a = t * (0.9998660f + t2 * (-0.3302995f + t2 * (0.1801410f + t2 * (-0.0851330f + t2 * 0.0208351f))));
    if (swap) a = 1.5707963f - a;
    if (x < 0) a = 3.1415927f - a;
    if (y < 0) a = -a;
    return a * 57.29578f;
}
static void cam_cut(float ex, float ey, float ez, float lx, float ly, float lz) {
    float dx = lx - ex, dy = ly - ey, dz = lz - ez, n = cam_sqrt(dx * dx + dy * dy + dz * dz);
    if (n < 1.0f) return;                                /* (eye on the look point: no direction, the game's shot stays) */
    float h = cam_sqrt(dx * dx + dz * dz);
    float v[6], look[3];
    v[0] = ex; v[1] = ey; v[2] = ez; v[3] = cam_atan2_deg(-dy, h); v[4] = cam_atan2_deg(dx, dz); v[5] = 0.0f;
    look[0] = ex + dx / n * 500.0f; look[1] = ey + dy / n * 500.0f; look[2] = ez + dz / n * 500.0f;
    for (u32 k = 0; k < 6; k++) {
        MEM(float, 0x80104478u + 4u * k) = v[k];
        MEM(float, 0x80104540u + 4u * k) = v[k];
        MEM(u32, 0x80104528u + 4u * k) = 0;
    }
    for (u32 k = 0; k < 3; k++) {
        MEM(float, 0x80104490u + 4u * k) = v[k];
        MEM(float, 0x8010449Cu + 4u * k) = look[k];
        MEM(float, 0x801044A8u + 4u * k) = v[k];
    }
    MEM(s32, 0x800F5594u) = -1;
    MEM(u32, SHOT) = 0x100u;
    MEM(s32, 0x80106138u) = 0;
}

RECOMP_HOOK("func_8010DE5C") void nmu_on_scene_view(void) {
    run_at = -1;                                         /* (a script call after this is a new one) */
    u32 shot = MEM(u32, SHOT);
    if (shot & 0x100u) return;                           /* no new shot waiting */
    s32 pos = MEM(s16, SCRIPT_POS);
    u32 want = 0x60000000u | ((shot & 0xFu) << 24), arg = MEM(u32, SHOT_ARG) & 0xFFFFu;
    /* the camera command that set this shot: the last one before the script position with its actors and shot ID */
    s32 i = pos - 1, found = -1;
    for (int n = 0; n < MAX_SCAN && i >= 0; n++, i--) {
        u32 w = word(i);
        if (is_end(w)) break;
        if ((w & 0xFF000000u) == want && (w & 0xFFFFu) == arg) { found = i; break; }
    }
    Block b;
    if (found >= 0 && block_at(found + 1, &b) && b.kind == B_CAM)
        cam_cut((float)b.v[0], (float)b.v[1], (float)b.v[2], (float)b.v[3], (float)b.v[4], (float)b.v[5]);
}
