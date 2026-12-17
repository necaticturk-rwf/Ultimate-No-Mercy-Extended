/* NMU Directing 0.1.2 (milestone 1.2): an add-on mod for Ultimate No Mercy 0.87.0 Story Mode.
 *
 * Story JSON stays the game's own format. A directing block is a short run of "raw" steps written right after an
 * ordinary step, and that ordinary step is its fallback:
 *
 *   after an actor step ("who" / "do" / "at" or "mark"):
 *     POS   7E000100  x  y  z  facing      the wrestler at (x, y, z), facing in degrees
 *     FACE  7E000300  facing               the same place, another facing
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
 * Where it runs (milestone 1.1). The scene functions of 0.87.0 are converted C++ (lifted.cpp) and call each other
 * directly, so a hook on one of them runs only where it was compiled in: lifted_changed.inc's lift_hook_places. Milestone
 * 1 hooked put_scene_slot_on_mark and update_scene_view, which have no such place: the game loaded the hooks and never
 * called them (the M1 recording: every wrestler on his fallback mark, every shot the game's own). This version uses two
 * places that are compiled in, the same ones the other mods hook, so nothing about how they run changes:
 *
 *   func_80106AB0 entry  the scene overlay's frame (aki_quickmatch hooks it): the marks this add-on changed are put back
 *   func_8010DD38 entry  build_pending_scene_stage (the main mod hooks it), called by update_scene_view once a frame,
 *                        before frame_scene_shot takes a new shot and before the frame's run_scene_commands
 *
 * Wrestlers: just before the commands run, the add-on writes each directed place into the scene mark its actor command
 * names (0x801259AC: s16 x, y, z, facing), so the game's own put_scene_slot_on_mark copies it; the next frame puts the
 * mark back. Camera: when a camera command has just set a new shot and a CAM block follows it, the main mod's own
 * custom-shot writes (story_cam_cut) take the shot instead, with x mirrored into the camera's coordinates.
 *
 * The scene camera's lens (apply_menu_camera, menu_camera_fov 33): 33 degrees high, 4:3, so the picture is 0.59 x the
 * distance high and 0.79 x the distance wide. A standing wrestler is about 180 units tall (floor y 90).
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
#define SCRIPT_POS 0x80133C40u  /* s16 victory_scene: the position the next run_scene_commands starts at */
#define MARKS      0x801259ACu  /* scene_marks: {s16 x, y, z; u16 facing} x 99 */
#define N_MARKS    99
#define ANIM_FLAGS 0x8012588Eu  /* scene_animation_flags: u16 at + 4 x animation; & 0x700 an entrance, & 0x800 a walk */
#define FE_SEQ     0x800A872Cu  /* s32 front_end_sequence: 0x29 a story scene's set-up, 0x2A its commands, 0x2B an entrance in it */
#define SKIPPED    0x80133C46u  /* s16 scene_skipped: nonzero while the player skips the scene (every command then runs at once) */
#define CHOICE     0x80097ED2u  /* u8 scene_choice: the answer a choice test (op 0x7_ with F & 8) compares */
#define SHOT       0x80133C68u  /* scene_shot: low nibble the wrestlers to look at, 0x100 = the shot taken */
#define SHOT_ARG   0x80133C60u  /* scene_shot_camera_arg: the shot ID frame_scene_shot takes next */

#define MAX_SCAN 1024           /* commands searched at most (a scene is far shorter) */
#define MAX_SAVED 16            /* marks changed at once (four wrestlers; a run seldom places one twice) */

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

static int is_actor(u32 w) { return (w >> 28) == 2 && ((w >> 24) & 0xF) <= 3; }
static s32 mark_of(u32 w) { return (s32)((w >> 8) & 0xFF); }
static u32 anim_flags(u32 w) { return MEM(u16, ANIM_FLAGS + 4u * (w & 0xFFu)); }
/* An actor command that puts its wrestler on its mark: not an entrance, not a walk */
static int stands(u32 w) { return (anim_flags(w) & 0xF00u) == 0; }

/* The directed place of the standing actor command at i: its own block, or the last one before it for the same
 * wrestler on the same mark in the same script (the compilers place a wrestler again for each line: storyc.py frame();
 * and everyone after a narration: restore()). A FACE keeps the place a POS gave him before it on that mark. Any other
 * mark, a walk or an entrance for him in between ends it: the game's own place again. */
typedef struct { int has_pos, has_face; s32 x, y, z, deg; } Dir;
static int directed(s32 i, s32 start, Dir* d) {
    u32 w0 = word(i);
    u32 who = (w0 >> 24) & 0xF;
    s32 m = mark_of(w0);
    d->has_pos = d->has_face = 0;
    d->x = d->y = d->z = d->deg = 0;
    for (s32 j = i, n = 0; j >= start && n < MAX_SCAN; j--, n++) {
        u32 w = word(j);
        if (!is_actor(w) || ((w >> 24) & 0xF) != who) continue;
        if (mark_of(w) != m || !stands(w)) break;
        Block b;
        if (!block_at(j + 1, &b)) continue;
        if (b.kind == B_FACE && !d->has_face) { d->deg = b.v[0]; d->has_face = 1; }
        if (b.kind == B_POS) {
            if (!d->has_face) { d->deg = b.v[3]; d->has_face = 1; }
            d->x = b.v[0]; d->y = b.v[1]; d->z = b.v[2];
            d->has_pos = 1;
            break;
        }
    }
    return d->has_pos || d->has_face;
}

/* The marks changed for the coming run, with what they held */
typedef struct { s32 mark; s16 v[4]; } Saved;
static Saved saved[MAX_SAVED];
static int n_saved;

static void restore_marks(void) {
    while (n_saved > 0) {
        Saved* s = &saved[--n_saved];
        for (u32 k = 0; k < 4; k++) MEM(s16, MARKS + 8u * (u32)s->mark + 2u * k) = s->v[k];
    }
}

static s16 clamp16(s32 v) { return (s16)(v < -32768 ? -32768 : v > 32767 ? 32767 : v); }

/* The mark the command at i names, set to its directed place (the last one written wins: a wrestler placed twice in a
 * run ends where the second puts him) */
static void direct_mark(s32 i, const Dir* d) {
    s32 m = mark_of(word(i));
    if (m >= N_MARKS) return;
    u32 at = MARKS + 8u * (u32)m;
    int k = 0;
    while (k < n_saved && saved[k].mark != m) k++;
    if (k == n_saved) {
        if (n_saved == MAX_SAVED) return;
        saved[k].mark = m;
        for (u32 c = 0; c < 4; c++) saved[k].v[c] = MEM(s16, at + 2u * c);
        n_saved++;
    }
    const s16* stock = saved[k].v;
    MEM(s16, at) = d->has_pos ? clamp16(d->x) : stock[0];
    MEM(s16, at + 2u) = d->has_pos ? clamp16(d->y) : stock[1];
    MEM(s16, at + 4u) = d->has_pos ? clamp16(d->z) : stock[2];
    MEM(u16, at + 6u) = d->has_face ? (u16)facing_of(d->deg) : (u16)stock[3];
}

/* A condition (op 0x7_) with a skip count: 1 it skips, 0 it doesn't, -1 not known here (the main mod's story tests).
 * The choice test is the game's own (story_scene_cond: F & 8, the answer against the parameter; F & 1 inverts). */
static int cond_skips(u32 w) {
    u32 f = (w >> 24) & 0xF;
    if (!(f & 8)) return -1;
    int hit = MEM(u8, CHOICE) == (w & 0xFFFFu);
    return (f & 1) ? !hit : hit;
}

/* Whether the command stops the run after it (run_scene_commands' block_81: byte 1 nonzero, as each op leaves it).
 * -1: an op this add-on doesn't follow (0x80-0xA0, the save's): it stops looking there. */
static int stops(u32 w) {
    u32 op = w >> 28, f = (w >> 24) & 0xF, wt = (w >> 16) & 0xFF;
    if (op == 4) return 1;                                   /* a question: always */
    if (op == 5 && (f == 0 || f == 1 || f == 2 || f == 7 || f == 8)) return 0;   /* these effects never wait */
    if (op >= 8) return -1;
    return wt != 0;
}

/* The commands the next run_scene_commands call runs, from pos to the first one that waits: every standing actor
 * command with a directed place gets it in its mark. A condition it can't decide: both ways (the commands it may skip
 * are looked at, and don't end the look). */
static void prepare_run(s32 pos) {
    s32 start = script_start(pos), maybe_to = -1, i = pos;
    for (int n = 0; n < MAX_SCAN; n++) {
        u32 w = word(i);
        if (is_end(w)) return;
        if ((w >> 28) == 7) {
            u32 skip = (w >> 16) & 0xFF;
            int c = skip ? cond_skips(w) : 0;
            if (c == 1) { i += 1 + (s32)skip; continue; }
            if (c < 0 && i + (s32)skip > maybe_to) maybe_to = i + (s32)skip;
            i++;
            continue;
        }
        if (is_actor(w)) {
            Dir d;
            if (stands(w) && directed(i, start, &d)) direct_mark(i, &d);
            if (anim_flags(w) & 0x800u) {                    /* a walk takes the next command too when it is his next point */
                u32 nx = word(i + 1);
                if ((nx >> 24) == (w >> 24) && (nx & 0xFFu) == (w & 0xFFu)) w = nx, i++;
            }
        }
        int s = stops(w);
        if (s < 0) return;
        if (s && i > maybe_to) return;
        i++;
    }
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

/* A new shot waiting (frame_scene_shot takes it this frame): the camera command that set it is the last one before the
 * script position with its wrestlers and shot ID; a CAM block after it takes the shot instead. */
static void take_shot(s32 pos) {
    u32 shot = MEM(u32, SHOT);
    if (shot & 0x100u) return;
    u32 want = 0x60000000u | ((shot & 0xFu) << 24), arg = MEM(u32, SHOT_ARG) & 0xFFFFu;
    s32 i = pos - 1, found = -1;
    for (int n = 0; n < MAX_SCAN && i >= 0; n++, i--) {
        u32 w = word(i);
        if (is_end(w)) break;
        if ((w & 0xFF000000u) == want && (w & 0xFFFFu) == arg) { found = i; break; }
    }
    Block b;
    /* CAM is written in the scene marks' coordinates, like POS. The scene camera's x is the mirror of the marks' x:
     * frame_scene_shot aims the game's own shots at minus each actor's x (lifted.cpp, frame_scene_shot: var_f24 -=
     * scene_look_point's x), and the game's close shots of off-centre marks fit only that way (camera table, snapshot
     * 1). Milestone 1.1 passed x unchanged, so its cameras stood on the wrong side of the ring. */
    if (found >= 0 && block_at(found + 1, &b) && b.kind == B_CAM)
        cam_cut(-(float)b.v[0], (float)b.v[1], (float)b.v[2], -(float)b.v[3], (float)b.v[4], (float)b.v[5]);
}

/* ---- The two hooks ---------------------------------------------------------------------------------------------- */

/* Each frame of the scene overlay, first: the marks are the game's again before anything else reads them (the victory
 * scene's first commands run before any update_scene_view). */
RECOMP_HOOK("func_80106AB0") void nmu_on_overlay_frame(void) {
    restore_marks();
}

/* update_scene_view, once a frame in a story scene, before frame_scene_shot and before the frame's commands run (also
 * play_scene_script's entrance step). */
RECOMP_HOOK("func_8010DD38") void nmu_on_scene_stage(s32 a0) {
    (void)a0;
    restore_marks();
    s32 seq = MEM(s32, FE_SEQ);
    if (seq < 0x29 || seq > 0x2B || MEM(s16, SKIPPED) != 0) return;
    s32 pos = MEM(s16, SCRIPT_POS);
    if (pos < 0) return;
    if (seq != 0x2B) take_shot(pos);
    prepare_run(pos);
}
