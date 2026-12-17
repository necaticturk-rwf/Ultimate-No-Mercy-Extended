/* NMU Directing 0.3.1 (milestone 3.1): an add-on mod for Ultimate No Mercy 0.87.0 Story Mode.
 *
 * Story JSON stays the game's own format. A directing block is a short run of "raw" steps written right after an
 * ordinary step, and that ordinary step is its fallback:
 *
 *   after an actor step ("who" / "do" / "at" or "mark"):
 *     POS    7E000100  x  y  z  facing         the wrestler at (x, y, z), facing in degrees
 *     FACE   7E000300  facing                  the same place, another facing
 *   after a walk or run step ("do": "walk" / "run" with a "mark"; milestone 2):
 *     WALK   7E0004nn  x y z (nn times)  facing  from where he stands, through nn points (1-8), then facing
 *     TURN   7E000500  facing                  a turn where he stands, with steps
 *   after a camera step ("camera"):
 *     CAM    7E000200  ex ey ez  lx ly lz      a fixed camera at eye (ex, ey, ez) looking at (lx, ly, lz)
 *     CAM, then GLIDE  7E000600  ex ey ez  lx ly lz  frames     from the CAM framing to this one (milestone 2)
 *     ORBIT  7E000700  lx ly lz  radius  ey  from  to  frames   around a point (milestone 2)
 *     FOLLOW 7E000800  wrestler  mode  ex ey ez  ly             with a wrestler (milestone 2)
 *   after any ordinary step that does not wait (milestone 3; the raw step 5B000000, effect 11, does nothing at all):
 *     MUSIC  7E000900  wrestler  fade         0-3: that wrestler's entrance theme starts; -1: the music stops,
 *                                             fading over fade frames (0: at once)
 *     CROWD  7E000A00  cue  level  delay      (milestone 3.1) one of the game's crowd reactions (cue 69-88: its scene
 *                                             waits play 79) delay frames (0-600) later, at level 1-128 (0: the game's)
 *     MIX    7E000B00  music  ambience        (milestone 3.1) the game's song's level 1-256 (128: the bank's own) and the
 *                                             crowd loop's 1-128, from now on; 0: the game's level again; -1: unchanged
 *
 *   a value: 7C00dddd = +dddd, 7D00dddd = -dddd, the four digits read as a decimal number (0 to 9999).
 *   a facing in WALK / TURN: degrees; 1000-1003 toward wrestler 0-3 (the scene's wrestlers in the order its steps
 *   first name them); in WALK, -1 keeps the way he walked.
 *
 * To the game every one of these words is the scene script's op 0x7_ with byte 1 = 0: a choice test that skips no
 * command (run_scene_commands: lifted.cpp:135021-135032; the main mod's story_scene_cond: mod/src/story.c, F & 8 set,
 * so never one of its scene ops). The compilers emit 0x78 and 0x79 only, and 0x70-0x77 for scene ops. Without this
 * add-on, the fallback step plays exactly as written.
 *
 * Where it runs (milestone 1.1). The scene functions of 0.87.0 are converted C++ (lifted.cpp) and call each other
 * directly, so a hook on one of them runs only where it was compiled in: lifted_changed.inc's lift_hook_places. This
 * add-on uses two places that are compiled in, the same ones the other mods hook, so nothing about how they run changes:
 *
 *   func_80106AB0 entry  the scene overlay's frame (aki_quickmatch hooks it): the marks this add-on changed are put back
 *   func_8010DD38 entry  build_pending_scene_stage (the main mod hooks it), called by update_scene_view once a frame,
 *                        before frame_scene_shot takes a new shot and before the frame's wait_scene_command and
 *                        run_scene_commands (play_scene_script: lifted.cpp:138560-138565)
 *
 * Wrestlers: just before the commands run, the add-on writes each directed place into the scene mark its actor command
 * names (0x801259AC: s16 x, y, z, facing), so the game's own put_scene_slot_on_mark copies it; the next frame puts the
 * mark back. Camera: when a camera command has just set a new shot and a CAM block follows it, the main mod's own
 * custom-shot writes (story_cam_cut) take the shot instead, with x mirrored into the camera's coordinates.
 *
 * Walks (milestone 2) are the game's own: walk_scene_actor_to_target (lifted.cpp:177249) moves a wrestler whose scene
 * animation is a walk (10, 34, 40: 4 units a frame; run 22: 12) toward his walk target (place slot 4 + wrestler,
 * 0x8015C890), and once there turns him to the target's facing and sets his walk state (0x80106450) to 2, which ends
 * the walk command's wait (wait_scene_command, lifted.cpp:137185-137205). Each frame, before wait_scene_command, the
 * add-on moves that target along its points and sets his facing, the way the game's walk itself turns him (0x40 a
 * frame), so the game's step always goes the way he faces: its step direction is the plain average of his facing and
 * the target's direction, which points backwards when the two lie either side of 0 (+z). A walk state 2 before the
 * last point and facing is put back to 1. Done, and the script past it, the wrestler stands (scene animation 2). A
 * standing step for him afterwards on the walk's end mark leaves him where he is.
 *
 * Camera moves (milestone 2): each frame the add-on writes the camera again (the same writes as CAM), until the next
 * camera command.
 *
 * Music (milestone 3) is the game's own scene music: play_scene_music (lifted.cpp:138367) plays the song in scene_song
 * (0x80133C88) every frame (func_80017C64(song, 0x20, 0x50); 0 stops it, below 0 leaves the music alone, as after an
 * entrance). MUSIC's wrestler's song is the one his entrance plays: func_8000AAF4(Superstar, costume), which the main mod
 * patches (mod/recomp/hooks_recomp.c: roster_entrance_song, with its music slots and folder themes). A theme file in his
 * folder (theme.mp3 ... theme.bin) plays the way the main mod plays a ring song of his: the program's own player,
 * recomp_arcade_entrance_media(folder, 1, 1), sound only (exe arcade_media.cpp). A stop fades the game's song with
 * func_80017C64(0, frames, 0) (the game's own fades: lifted.cpp:83778) and the player's over the same time. The music
 * goes on through camera cuts and place steps (none of them touches scene_song); a new scene's set-up stops it.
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
/* (milestone 2) */
#define ACTORS     0x80106128u  /* scene_actors: the four scene wrestlers' records, 0x318 bytes each */
#define A_X        0x254u       /*   +0x254 x, +0x258 y, +0x25C z (f32), +0x260 facing (s32, 4096 a turn) */
#define A_FACING   0x260u
#define ONSCREEN   0x80133C48u  /* u16 scene_onscreen_mask: bit n, wrestler n is on screen */
#define ACTOR_ANIM 0x8015CCCCu  /* s16 scene_actor_animations x 4 (show_scene_cast plays them each frame) */
#define ACTOR_MARK 0x80106688u  /* s32 actor_marks x 4: the mark his last actor command named */
#define WALK_STATE 0x80106450u  /* s32 entrance_walk_path x 4: 0 to be placed, 1 placed / walking, 2 there and facing */
#define TARGETS    0x8015C890u  /* scene_actor_walk_targets: place slots 4-7 {f32 x, y, z; s32 facing} */
/* (milestone 3) */
#define SCENE_SONG 0x80133C88u  /* s16 scene_song: play_scene_music plays it each frame; 0 stops the music; below 0 nothing */
#define CAST       0x800BD900u  /* u16 text_cast_names x 4: the scene's wrestlers, Superstar | costume << 12 (story.c SO_TRON) */

#define MAX_SCAN 1024           /* commands searched at most (a scene is far shorter) */
#define MAX_SAVED 16            /* marks changed at once (four wrestlers; a run seldom places one twice) */
#define MAX_POINTS 8            /* a WALK's points */
#define TOWARD 1000             /* a facing 1000-1003: toward wrestler 0-3 */
#define STAND 2                 /* scene animation 2: stand (storyc.py ANIMS) */
#define RUN 22                  /* the run: 12 units a frame (walk_scene_actor_to_target) */

enum { B_POS = 1, B_CAM = 2, B_FACE = 3, B_WALK = 4, B_TURN = 5, B_GLIDE = 6, B_ORBIT = 7, B_FOLLOW = 8, B_MUSIC = 9,
       B_CROWD = 10, B_MIX = 11 };
typedef struct { int kind, n; s32 v[3 * MAX_POINTS + 1]; } Block;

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

/* A directing block at position i: its header (7E 00 kind count) and every value word must be well formed, or it is
 * ignored. The count byte is a WALK's number of points (1-8), 0 for every other block. */
static int block_at(s32 i, Block* b) {
    u32 h = word(i);
    if ((h >> 16) != 0x7E00) return 0;
    int kind = (int)((h >> 8) & 0xFF), cnt = (int)(h & 0xFF), n;
    if (kind == B_WALK) {
        if (cnt < 1 || cnt > MAX_POINTS) return 0;
        n = 3 * cnt + 1;
    } else {
        if (cnt != 0) return 0;
        n = kind == B_POS ? 4 : kind == B_CAM ? 6 : kind == B_FACE ? 1 : kind == B_TURN ? 1 : kind == B_GLIDE ? 7 :
            kind == B_ORBIT ? 8 : kind == B_FOLLOW ? 6 : kind == B_MUSIC ? 2 : kind == B_CROWD ? 3 : kind == B_MIX ? 2 : 0;
        if (n == 0) return 0;
    }
    for (int k = 0; k < n; k++)
        if (!value_of(word(i + 1 + k), &b->v[k])) return 0;
    b->kind = kind;
    b->n = n;
    return 1;
}

/* Degrees (0 = toward +z, 90 = toward +x) to the game's facing (4096 a turn; integer_atan2, lifted.cpp:65227) */
static s32 facing_of(s32 deg) {
    s32 u = (deg * 4096 + (deg >= 0 ? 180 : -180)) / 360;
    return u & 4095;
}

/* ---- Small maths (no library in a mod) -------------------------------------------------------------------------- */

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
/* The game's facing (0-4095) of the way (dx, dz) */
static s32 units_toward(float dx, float dz) {
    float d = cam_atan2_deg(dx, dz);
    s32 u = (s32)(d * (4096.0f / 360.0f) + (d >= 0 ? 0.5f : -0.5f));
    return u & 4095;
}
/* sin and cos of a facing in 4096ths of a turn (a 7th-degree polynomial on a quarter turn: within 0.0002) */
static float sin_units(s32 u) {
    u &= 4095;
    int q = u >> 10;
    float t = (float)(u & 1023) * (1.5707963f / 1024.0f);
    if (q & 1) t = 1.5707963f - t;
    float t2 = t * t, s = t * (1.0f - t2 * (1.0f / 6.0f - t2 * (1.0f / 120.0f - t2 * (1.0f / 5040.0f))));
    return q >= 2 ? -s : s;
}
static float cos_units(s32 u) { return sin_units(u + 1024); }
/* turn_angle_toward_by (lifted.cpp): a toward b by step the short way round, stopping on it */
static s32 turn_toward(s32 a, s32 b, s32 step) {
    if (a != b) {
        if (!((a - b) & 0x800)) { a -= step; if ((a - b) & 0x800) a = b; }
        else { a += step; if (!((a - b) & 0x800)) a = b; }
    }
    return a & 4095;
}
static s32 units_apart(s32 a, s32 b) { s32 d = (a - b) & 4095; return d > 2048 ? 4096 - d : d; }

/* ---- The scene's wrestlers (milestone 2) ------------------------------------------------------------------------ */

static u32 actor_rec(int a) {
    u32 base = MEM(u32, ACTORS);
    if (base < 0x80000000u || base >= 0x80800000u) return 0;
    return base + 0x318u * (u32)a;
}
static int on_screen(int a) { return (MEM(u16, ONSCREEN) >> a) & 1; }
/* His place now: x, y, z and facing (0-4095), or 0 when he isn't on screen */
static int live(int a, float* x, float* y, float* z, s32* f) {
    u32 r;
    if (a < 0 || a > 3 || !on_screen(a) || !(r = actor_rec(a))) return 0;
    *x = MEM(float, r + A_X); *y = MEM(float, r + A_X + 4u); *z = MEM(float, r + A_X + 8u);
    *f = MEM(s32, r + A_FACING) & 4095;
    return 1;
}
/* A facing value of WALK / TURN for wrestler a: degrees, or toward wrestler 0-3 (1000-1003). 0: none (toward someone
 * not on screen, or himself) */
static int goal_of(int a, s32 v, s32* out) {
    if (v >= TOWARD && v <= TOWARD + 3) {
        float x, y, z, bx, by, bz;
        s32 f, bf;
        int b = (int)(v - TOWARD);
        if (b == a || !live(a, &x, &y, &z, &f) || !live(b, &bx, &by, &bz, &bf)) return 0;
        if ((bx - x) * (bx - x) + (bz - z) * (bz - z) < 1.0f) return 0;
        *out = units_toward(bx - x, bz - z);
        return 1;
    }
    *out = facing_of(v);
    return 1;
}

/* ---- Wrestlers: POS and FACE, and where a directed walk left him ------------------------------------------------- */

static int is_actor(u32 w) { return (w >> 28) == 2 && ((w >> 24) & 0xF) <= 3; }
static s32 mark_of(u32 w) { return (s32)((w >> 8) & 0xFF); }
static u32 anim_flags(u32 w) { return MEM(u16, ANIM_FLAGS + 4u * (w & 0xFFu)); }
/* An actor command that puts its wrestler on its mark: not an entrance, not a walk */
static int stands(u32 w) { return (anim_flags(w) & 0xF00u) == 0; }
static int walks(u32 w) { return is_actor(w) && (anim_flags(w) & 0x700u) == 0 && (anim_flags(w) & 0x800u) != 0; }
/* A walk command at i with a WALK or TURN block after it (it ends on its mark + 1: one command, the block after it) */
static int directed_walk(s32 i, Block* b) {
    return walks(word(i)) && block_at(i + 1, b) && (b->kind == B_WALK || b->kind == B_TURN);
}

/* The directed place of the standing actor command at i: its own block, or the last one before it for the same
 * wrestler on the same mark in the same script (the compilers place a wrestler again for each line: storyc.py frame();
 * and everyone after a narration: restore()). A FACE keeps the place a POS gave him before it on that mark. Milestone
 * 2: a directed walk (WALK, TURN) that ended on this mark leaves him where he is now (live). Any other mark, any other
 * walk or an entrance for him in between ends it: the game's own place again. */
typedef struct { int has_pos, has_face, live; s32 x, y, z, deg; } Dir;
static int directed(s32 i, s32 start, Dir* d) {
    u32 w0 = word(i);
    u32 who = (w0 >> 24) & 0xF;
    s32 m = mark_of(w0);
    d->has_pos = d->has_face = d->live = 0;
    d->x = d->y = d->z = d->deg = 0;
    for (s32 j = i, n = 0; j >= start && n < MAX_SCAN; j--, n++) {
        u32 w = word(j);
        if (!is_actor(w) || ((w >> 24) & 0xF) != who) continue;
        Block b;
        if (j != i && directed_walk(j, &b) && mark_of(w) + 1 == m) { d->live = 1; break; }
        if (mark_of(w) != m || !stands(w)) break;
        if (!block_at(j + 1, &b)) continue;
        if (b.kind == B_FACE && !d->has_face) { d->deg = b.v[0]; d->has_face = 1; }
        if (b.kind == B_POS) {
            if (!d->has_face) { d->deg = b.v[3]; d->has_face = 1; }
            d->x = b.v[0]; d->y = b.v[1]; d->z = b.v[2];
            d->has_pos = 1;
            break;
        }
    }
    return d->has_pos || d->has_face || d->live;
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
static s32 round_f(float v) { return (s32)(v + (v >= 0 ? 0.5f : -0.5f)); }

/* Mark m set to a place (the last one written wins: a wrestler placed twice in a run ends where the second puts him).
 * has_pos / has_face 0: that part stays the game's own. */
static void set_mark(s32 m, int has_pos, s32 x, s32 y, s32 z, int has_face, s32 f) {
    if (m < 0 || m >= N_MARKS) return;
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
    MEM(s16, at) = has_pos ? clamp16(x) : stock[0];
    MEM(s16, at + 2u) = has_pos ? clamp16(y) : stock[1];
    MEM(s16, at + 4u) = has_pos ? clamp16(z) : stock[2];
    MEM(u16, at + 6u) = has_face ? (u16)(f & 4095) : (u16)stock[3];
}

/* The mark the standing command at i names, set to its directed place */
static void direct_mark(s32 i, const Dir* d) {
    u32 w = word(i);
    if (d->live) {
        float x, y, z;
        s32 f;
        if (!live((int)((w >> 24) & 0xF), &x, &y, &z, &f)) return;   /* (not on screen: the game's own mark) */
        set_mark(mark_of(w), 1, round_f(x), round_f(y), round_f(z), 1, d->has_face ? facing_of(d->deg) : f);
        return;
    }
    set_mark(mark_of(w), d->has_pos, d->x, d->y, d->z, d->has_face, facing_of(d->deg));
}

/* A directed walk about to start: he sets off from where he stands (its mark), toward its first target (mark + 1).
 * Not on screen yet: he comes in from the walk's own mark. */
static void direct_walk(s32 i, const Block* b) {
    u32 w = word(i);
    int a = (int)((w >> 24) & 0xF);
    s32 m = mark_of(w), f, g;
    float x, y, z;
    if (!live(a, &x, &y, &z, &f)) return;
    set_mark(m, 1, round_f(x), round_f(y), round_f(z), 1, f);
    if (b->kind == B_WALK)
        set_mark(m + 1, 1, b->v[0], b->v[1], b->v[2], 1, units_toward((float)b->v[0] - x, (float)b->v[2] - z));
    else
        set_mark(m + 1, 1, round_f(x), round_f(y), round_f(z), 1, goal_of(a, b->v[0], &g) ? turn_toward(f, g, 0x30) : f);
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
 * command with a directed place gets it in its mark, and every directed walk its start and first target. A condition
 * it can't decide: both ways (the commands it may skip are looked at, and don't end the look). */
static void prepare_run(s32 pos, s32 start) {
    s32 maybe_to = -1, i = pos;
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
            Block b;
            if (stands(w) && directed(i, start, &d)) direct_mark(i, &d);
            else if (directed_walk(i, &b)) direct_walk(i, &b);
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

/* ---- Walks and turns (milestone 2) ------------------------------------------------------------------------------ */

#define TURN_STEP   0x30        /* a turn on the spot: 4.2 degrees a frame (90 degrees in about a third of a second) */
#define WALK_TURN   0x40        /* turning while walking: the game's own walk (walk_scene_actor_to_target) */
#define SET_OFF     0x200       /* more than 45 degrees off the way to go: he turns on the spot first */
#define SHARP       0x400       /* a corner sharper than 90 degrees: he stops and turns there */
#define LAST_LEG    0x100       /* he walks onto the last point only when facing it within 22.5 degrees */
#define CARROT      256.0f      /* how far ahead his target is put while he walks */

typedef struct { s32 cmd; int leg, phase; s32 hold; } Walker;   /* phase 0 turn to set off, 1 walk, 2 the last point, 3 done */
static Walker walkers[4];

static void set_target(int a, float x, float y, float z, s32 f) {
    u32 t = TARGETS + 16u * (u32)a;
    MEM(float, t) = x; MEM(float, t + 4u) = y; MEM(float, t + 8u) = z; MEM(s32, t + 12u) = f & 4095;
}

/* The last actor command for wrestler a that has run (before pos) */
static s32 last_actor_cmd(int a, s32 pos, s32 start) {
    for (s32 j = pos - 1, n = 0; j >= start && n < MAX_SCAN; j--, n++) {
        u32 w = word(j);
        if (is_actor(w) && (int)((w >> 24) & 0xF) == a) return j;
    }
    return -1;
}

/* One frame of wrestler a's directed walk or turn (the command at W->cmd, its block b). Returns 1 while it isn't done. */
static int steer(int a, Walker* W, const Block* b, s32 anim) {
    float x, y, z;
    s32 f, g;
    if (!live(a, &x, &y, &z, &f)) return 0;
    if (b->kind == B_TURN) {
        if (!goal_of(a, b->v[0], &g)) g = f;
        set_target(a, x, y, z, turn_toward(f, g, TURN_STEP));      /* (where he stands: the game only turns him) */
        return f != g;
    }
    int n = (b->n - 1) / 3;
    float speed = anim == RUN ? 12.0f : 4.0f;
    for (int guard = 0; guard < 2 * MAX_POINTS + 4; guard++) {
        const s32* p = &b->v[3 * W->leg];
        float px = (float)p[0], py = (float)p[1], pz = (float)p[2], dx = px - x, dz = pz - z;
        float d = cam_sqrt(dx * dx + dz * dz);
        s32 h = d >= 1.0f ? units_toward(dx, dz) : f;
        int last = W->leg == n - 1;
        if (W->phase == 0) {                                     /* turn on the spot toward the point */
            if (d < 1.0f) { if (last) { W->phase = 2; W->hold = f; continue; } W->leg++; continue; }
            if (units_apart(f, h) <= (last && d < speed * 10.0f ? LAST_LEG : SET_OFF)) {
                W->phase = last && d < speed * 10.0f ? 2 : 1;
                W->hold = h;
                continue;
            }
            set_target(a, x, y, z, turn_toward(f, h, TURN_STEP));
            return 1;
        }
        if (W->phase == 1) {
            if (!last && d < speed * 6.0f) {                     /* a corner: on to the next point */
                W->leg++;
                const s32* q = &b->v[3 * W->leg];
                float qx = (float)q[0] - x, qz = (float)q[2] - z;
                if (qx * qx + qz * qz >= 1.0f && units_apart(f, units_toward(qx, qz)) > SHARP) W->phase = 0;
                continue;
            }
            if (last && d < speed * 10.0f) { W->phase = units_apart(f, h) <= LAST_LEG ? 2 : 0; W->hold = h; continue; }
            s32 f2 = turn_toward(f, h, WALK_TURN);
            u32 r = actor_rec(a);
            if (r) MEM(s32, r + A_FACING) = f2;
            float k = d > speed ? speed / d : 1.0f;              /* (a height between points: a little each frame) */
            set_target(a, x + CARROT * sin_units(f2), y + (py - y) * k, z + CARROT * cos_units(f2), f2);
            return 1;
        }
        /* phase 2: onto the last point; there, turn to the facing asked for. Within one step of it he is put on it
         * (the game's own last step, aimed between the way to go and his facing, can stop a unit short for good). */
        if (d < speed) {
            u32 r = actor_rec(a);
            if (r) { MEM(float, r + A_X) = px; MEM(float, r + A_X + 8u) = pz; }
            x = px; z = pz; d = 0.0f;
        }
        if (b->v[b->n - 1] == -1) g = W->hold;
        else if (!goal_of(a, b->v[b->n - 1], &g)) g = W->hold;
        set_target(a, px, py, pz, turn_toward(f, g, TURN_STEP));
        if (d >= 1.0f) W->hold = h;
        return !(d < 1.0f && f == g);
    }
    return 0;
}

/* Each frame: the directed walks and turns under way. A walk state 2 (there and facing) before the add-on's last point
 * and facing goes back to 1, so the walk command's wait goes on; once done, and the script past the walk command, he
 * stands. */
static void steer_walks(s32 pos, s32 start) {
    for (int a = 0; a < 4; a++) {
        Walker* W = &walkers[a];
        s32 anim = MEM(s16, ACTOR_ANIM + 2u * (u32)a);
        Block b;
        s32 j = -1;
        if (on_screen(a) && anim >= 0 && anim < 61 && (MEM(u16, ANIM_FLAGS + 4u * (u32)anim) & 0x800u))
            j = last_actor_cmd(a, pos, start);
        if (j < 0 || (s32)(word(j) & 0xFFu) != anim || mark_of(word(j)) != MEM(s32, ACTOR_MARK + 4u * (u32)a) ||
            !directed_walk(j, &b)) {
            W->cmd = -1;
            continue;
        }
        if (W->cmd != j) { W->cmd = j; W->leg = 0; W->phase = 0; W->hold = 0; }
        u32 st = WALK_STATE + 4u * (u32)a;
        if (MEM(s32, st) == 0) continue;                         /* (he is put on his start place this frame) */
        if (W->phase == 3) {
            if (MEM(s32, st) == 2 && pos - 1 != j) { MEM(s16, ACTOR_ANIM + 2u * (u32)a) = STAND; W->cmd = -1; }
            continue;
        }
        if (steer(a, W, &b, anim)) { if (MEM(s32, st) == 2) MEM(s32, st) = 1; }
        else W->phase = 3;
    }
}

/* ---- Camera: CAM, and the moves (milestone 2) ------------------------------------------------------------------- */

/* The main mod's own custom shot (mod/src/story.c story_cam_cut: the Titantron and announce-table close-ups), the
 * same writes: the game's camera at eye (ex, ey, ez), turned to look at (lx, ly, lz), the shot taken, no wrestler to
 * follow, so it stays until the next camera command. */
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
/* CAM is written in the scene marks' coordinates, like POS. The scene camera's x is the mirror of the marks' x:
 * frame_scene_shot aims the game's own shots at minus each actor's x (lifted.cpp, frame_scene_shot: var_f24 -=
 * scene_look_point's x), and the game's close shots of off-centre marks fit only that way (camera table, snapshot 1). */
static void cam_marks(const float* e, const float* l) { cam_cut(-e[0], e[1], e[2], -l[0], l[1], l[2]); }

typedef struct { int kind; s32 t, frames; float a[6], b[6]; int who, mode; float s[3]; int primed; } CamMove;
static CamMove move;

static float ease(s32 t, s32 n) {                         /* smoothstep: starts and ends gently */
    if (n <= 0 || t >= n) return 1.0f;
    float u = (float)t / (float)n;
    return u * u * (3.0f - 2.0f * u);
}

/* One frame of the camera move under way (the shot is ours as long as no camera command has run since; first: the
 * frame it starts, the shot not yet taken) */
static void move_camera(int first) {
    if (!move.kind) return;
    if (!first && MEM(u32, SHOT) != 0x100u) { move.kind = 0; return; }
    float e[3], l[3];
    if (move.kind == B_GLIDE) {
        float s = ease(move.t, move.frames);
        for (int k = 0; k < 3; k++) {
            e[k] = move.a[k] + (move.b[k] - move.a[k]) * s;
            l[k] = move.a[3 + k] + (move.b[3 + k] - move.a[3 + k]) * s;
        }
    } else if (move.kind == B_ORBIT) {                   /* a: look x y z, radius, eye y; b: from, to (degrees) */
        float s = ease(move.t, move.frames), deg = move.b[0] + (move.b[1] - move.b[0]) * s;
        s32 u = (s32)(deg * (4096.0f / 360.0f) + (deg >= 0 ? 0.5f : -0.5f));
        e[0] = move.a[0] + move.a[3] * sin_units(u); e[1] = move.a[4]; e[2] = move.a[2] + move.a[3] * cos_units(u);
        l[0] = move.a[0]; l[1] = move.a[1]; l[2] = move.a[2];
    } else {                                             /* FOLLOW: a: eye x y z, look y */
        float x, y, z;
        s32 f;
        if (live(move.who, &x, &y, &z, &f)) {
            if (!move.primed) { move.s[0] = x; move.s[2] = z; move.primed = 1; }
            move.s[0] += (x - move.s[0]) * 0.15f;
            move.s[2] += (z - move.s[2]) * 0.15f;
        }
        if (!move.primed) { move.kind = 0; return; }   /* (not on screen: the fallback shot) */
        l[0] = move.s[0]; l[1] = move.a[3]; l[2] = move.s[2];
        if (move.mode == 1) { e[0] = move.s[0] + move.a[0]; e[1] = move.a[1]; e[2] = move.s[2] + move.a[2]; }
        else { e[0] = move.a[0]; e[1] = move.a[1]; e[2] = move.a[2]; }
    }
    cam_marks(e, l);
    if (move.kind != B_FOLLOW && ++move.t > move.frames) move.kind = 0;   /* (there: the camera stays) */
}

/* A new shot waiting (frame_scene_shot takes it this frame): the camera command that set it is the last one before the
 * script position with its wrestlers and shot ID; a CAM block after it takes the shot instead, and a move after the CAM
 * (or in its place) starts, its first frame now. Any move under way ends here. Returns 1 when there was a new shot. */
static int take_shot(s32 pos) {
    u32 shot = MEM(u32, SHOT);
    if (shot & 0x100u) return 0;
    move.kind = 0;
    u32 want = 0x60000000u | ((shot & 0xFu) << 24), arg = MEM(u32, SHOT_ARG) & 0xFFFFu;
    s32 i = pos - 1, found = -1;
    for (int n = 0; n < MAX_SCAN && i >= 0; n++, i--) {
        u32 w = word(i);
        if (is_end(w)) break;
        if ((w & 0xFF000000u) == want && (w & 0xFFFFu) == arg) { found = i; break; }
    }
    Block b, m;
    if (found < 0 || !block_at(found + 1, &b)) return 1;
    if (b.kind == B_CAM) {
        float e[3] = { (float)b.v[0], (float)b.v[1], (float)b.v[2] }, l[3] = { (float)b.v[3], (float)b.v[4], (float)b.v[5] };
        cam_marks(e, l);
        if (block_at(found + 8, &m) && m.kind == B_GLIDE && m.v[6] > 0) {
            move.kind = B_GLIDE; move.t = 0; move.frames = m.v[6];
            for (int k = 0; k < 6; k++) { move.a[k] = (float)b.v[k]; move.b[k] = (float)m.v[k]; }
        }
    } else if (b.kind == B_ORBIT && b.v[7] > 0) {
        move.kind = B_ORBIT; move.t = 0; move.frames = b.v[7];
        for (int k = 0; k < 5; k++) move.a[k] = (float)b.v[k];
        move.b[0] = (float)b.v[5]; move.b[1] = (float)b.v[6];
    } else if (b.kind == B_FOLLOW && b.v[0] >= 0 && b.v[0] <= 3) {
        move.kind = B_FOLLOW; move.who = (int)b.v[0]; move.mode = b.v[1] == 1; move.primed = 0;
        for (int k = 0; k < 3; k++) move.a[k] = (float)b.v[2 + k];
        move.a[3] = (float)b.v[5];
    }
    move_camera(1);
    return 1;
}

/* ---- The two hooks ---------------------------------------------------------------------------------------------- */

/* Each frame of the scene overlay, first: the marks are the game's again before anything else reads them (the victory
 * scene's first commands run before any update_scene_view). */
/* ---- Music (milestone 3) ---------------------------------------------------------------------------------------- */

#ifdef NMU_HOST_TEST
s32 func_8000AAF4(u32 id, s32 costume);
s32 func_80017C64(s32 song, s32 fade, s32 level);
int recomp_arcade_entrance_media(u32 id, u32 variant, int on);
#else
extern s32 func_8000AAF4(u32 id, s32 costume);           /* a Superstar's entrance song (the main mod's patch) */
extern s32 func_80017C64(s32 song, s32 fade, s32 level); /* play_music_song: a song, or 0: the music stops over fade */
RECOMP_IMPORT("*", int recomp_arcade_entrance_media(u32 id, u32 variant, int on));
#endif
#define NATIVE_THEME 1          /* recomp_arcade_entrance_media's answer: a theme file of his plays */
#define ID_BENOIT 0x201u        /* Benoit's box, or Big Show's while No Mercy Plus is in (the main mod's roster_folder_number):
                                   which folder is his isn't known here, so only the game's song plays for him */

static s32 music_seen = -1;     /* the script position up to which MUSIC blocks were acted on */
static int own_theme;           /* a theme file this add-on started is playing */
static s32 theme_next = -1;     /* a folder (Superstar ID) whose theme starts next frame */

/* The program's player stops (its theme, whoever started it: the main mod's entrance or this add-on; nothing playing:
 * nothing happens -- exe arcade_media.cpp entrance_media, on = 0) */
static void stop_player(s32 frames) {
    theme_next = -1;
    own_theme = 0;
    recomp_arcade_entrance_media((u32)frames, 0, 0);
}

static void music_start(int a) {
    u32 w = MEM(u16, CAST + 2u * (u32)a), id = w & 0xFFFu;
    if (!id) return;
    if (id != ID_BENOIT && (recomp_arcade_entrance_media(id, 1, 2) & NATIVE_THEME)) {   /* (only asked) */
        MEM(s16, SCENE_SONG) = 0;               /* the game's song and the player stop this frame (the main mod's own */
        theme_next = (s32)id;                   /* music_off with it), his theme file starts the next */
        return;
    }
    stop_player(0);
    s32 song = func_8000AAF4(id, (s32)((w >> 12) & 3u));
    if (song > 0) MEM(s16, SCENE_SONG) = (s16)song;
}

static void music_stop(s32 frames) {
    if (frames > 0) { func_80017C64(0, frames, 0); MEM(s16, SCENE_SONG) = -1; }
    else MEM(s16, SCENE_SONG) = 0;
    stop_player(frames);
}

/* ---- Crowd and mix (milestone 3.1) ----------------------------------------------------------------------------- */

/* Every scene wait ({"wait": n}, effect 3) plays crowd cue 0x4F each frame while it waits (wait_scene_command:
 * lifted.cpp:137305; play_crowd_cue restarts it whenever it has ended), at the level for the area (0x80 / 0x70 / 0x50 by
 * camera_area 0x800A8968). A wrestler step's own wait ({"who": .., "do": "stand", "wait": n}) plays nothing. CROWD plays
 * one cue (play_crowd_cue, func_80017568: the sound crowd_cue_sounds[cue], 0x80048238; its handle at 0x80076280 + 4 x
 * sound, sound 0x46 round the three at 0x80076558) and sets its level (set_sound_volume, func_80027884: the channels'
 * volume, +0x9E). MIX sets the level of the game's song (its handle at 0x80043620: start_music for a streamed song, the
 * main mod's media_play_sound for one of the music bank, mod/src/media.c) and of the crowd's loop (sound 0x57, handle
 * 0x800484E4: keep_ambient_sound_playing, which gives it the area's level again only when that level changes,
 * 0x800484F2). Each is set once on each new handle: a fade (a stop, a song's change) is never overridden. The program's
 * own player (a theme file in his folder) has no level to set. */
#ifdef NMU_HOST_TEST
void func_80017568(s32 cue);
s32 func_80027884(s32 handle, s32 volume);
#else
extern void func_80017568(s32 cue);                      /* play_crowd_cue */
extern s32 func_80027884(s32 handle, s32 volume);        /* set_sound_volume: every channel of that sound */
#endif
#define CUE_SOUNDS     0x80048238u  /* s16 crowd_cue_sounds[cue]: the sound a cue plays */
#define CUE_HANDLES    0x80076280u  /* s32 sound_handles[sound] */
#define CUE_ROTATING   0x80076558u  /* s32 crowd_cue_rotating_handles x 3: sound 0x46's */
#define CUE_TURN       0x800484F4u  /* s16 crowd_cue_handle_turn: the one sound 0x46 takes next */
#define MUSIC_HANDLE   0x80043620u  /* s32: the game's song */
#define AMBIENT_HANDLE 0x800484E4u  /* s32 ambient_sound_handle: the crowd's loop */
#define AMBIENT_LEVEL  0x800484F2u  /* s16 ambient_sound_level: the level the game gave it */
#define CHANNELS       0x8008D28Cu  /* sound_channels: 0x13C bytes each (+0x4 its script: 0 free, +0x44 handle, +0x9E volume) */
#define N_CHANNELS     0x8008D284u  /* s32 sound_channel_count */
#define CUE_FIRST 69
#define CUE_LAST  88                /* the cues the wrestlers' sounds 0x145-0x158 play (play_wrestler_sound) */
#define MAX_PENDING 4

typedef struct { s32 cue, level, left; } Pending;
static Pending pending[MAX_PENDING];
static s32 mus_want = -1, mus_handle, mus_orig = -1;   /* MIX's song level, the handle it is on and that handle's own */
static s32 amb_want = -1, amb_handle, amb_game = -1;   /* MIX's loop level, the handle and the game's level it replaced */

/* A playing sound's level (its first channel), -1 if none plays it */
static s32 channel_volume(s32 h) {
    s32 n = MEM(s32, N_CHANNELS);
    u32 ch = MEM(u32, CHANNELS);
    if (h == 0 || ch == 0 || n <= 0 || n > 64) return -1;
    for (s32 i = 0; i < n; i++, ch += 0x13Cu)
        if (MEM(s32, ch + 0x44u) == h && MEM(s32, ch + 0x4u) != 0) return MEM(s16, ch + 0x9Eu);
    return -1;
}

static void crowd_now(s32 cue, s32 level) {
    s32 sound = MEM(s16, CUE_SOUNDS + 2u * (u32)cue);
    if (sound < 0) return;
    func_80017568(cue);
    if (level <= 0) return;
    s32 h = sound == 0x46 ? MEM(s32, CUE_ROTATING + 4u * (u32)((MEM(s16, CUE_TURN) + 2) % 3))
                          : MEM(s32, CUE_HANDLES + 4u * (u32)sound);
    if (channel_volume(h) >= 0) func_80027884(h, level);
}

static void crowd(s32 cue, s32 level, s32 delay) {
    if (cue < CUE_FIRST || cue > CUE_LAST || level < 0 || level > 128 || delay < 0 || delay > 600) return;
    if (delay == 0) { crowd_now(cue, level); return; }
    for (int k = 0; k < MAX_PENDING; k++)
        if (pending[k].left <= 0) { pending[k].cue = cue; pending[k].level = level; pending[k].left = delay; return; }
}

static void tick_crowd(void) {
    for (int k = 0; k < MAX_PENDING; k++)
        if (pending[k].left > 0 && --pending[k].left == 0) crowd_now(pending[k].cue, pending[k].level);
}

/* MIX's levels on the handles playing now, each new one once */
static void keep_mix(void) {
    if (mus_want > 0) {
        s32 h = MEM(s32, MUSIC_HANDLE), v = h != mus_handle ? channel_volume(h) : -1;
        if (v >= 0) { mus_handle = h; mus_orig = v; func_80027884(h, mus_want); }
    }
    if (amb_want > 0) {
        s32 h = MEM(s32, AMBIENT_HANDLE), g = MEM(s16, AMBIENT_LEVEL);
        if ((h != amb_handle || g != amb_game) && channel_volume(h) >= 0) {
            amb_handle = h; amb_game = g; func_80027884(h, amb_want);
        }
    }
}

/* MIX's song level ends; put_back: the song playing gets its own level again */
static void music_level_off(int put_back) {
    if (put_back && mus_handle != 0 && mus_handle == MEM(s32, MUSIC_HANDLE) && channel_volume(mus_handle) >= 0)
        func_80027884(mus_handle, mus_orig);
    mus_want = -1; mus_handle = 0; mus_orig = -1;
}

static void ambience_level_off(void) {
    s32 h = MEM(s32, AMBIENT_HANDLE);
    if (amb_handle != 0 && amb_handle == h && channel_volume(h) >= 0) func_80027884(h, MEM(s16, AMBIENT_LEVEL));
    amb_want = -1; amb_handle = 0; amb_game = -1;
}

static void mix(s32 music, s32 ambience) {
    if (music == 0) music_level_off(1);
    else if (music > 0 && music <= 256) {
        mus_want = music;
        if (mus_handle != 0 && mus_handle == MEM(s32, MUSIC_HANDLE) && channel_volume(mus_handle) >= 0)
            func_80027884(mus_handle, mus_want);
        else mus_handle = 0;
    }
    if (ambience == 0) ambience_level_off();
    else if (ambience > 0 && ambience <= 128) { amb_want = ambience; amb_handle = 0; }
    keep_mix();
}

/* A scene's end or a new scene: nothing waits, the loop gets the game's level, the song's level is forgotten (it may be
 * fading out) */
static void sound_reset(void) {
    for (int k = 0; k < MAX_PENDING; k++) pending[k].left = 0;
    music_level_off(0);
    if (amb_want > 0) ambience_level_off();
}

/* The MUSIC, CROWD and MIX blocks whose step ran since the last frame (before pos), each once, in order */
static void play_music(s32 pos) {
    if (theme_next >= 0) {
        own_theme = (recomp_arcade_entrance_media((u32)theme_next, 1, 1) & NATIVE_THEME) != 0;   /* sound only */
        theme_next = -1;
        MEM(s16, SCENE_SONG) = -1;
    }
    if (music_seen < 0 || music_seen > pos) music_seen = pos;
    for (s32 i = music_seen; i < pos; i++) {
        Block b;
        if (is_end(word(i)) || (word(i) >> 28) == 7 || !block_at(i + 1, &b)) continue;
        if (b.kind == B_CROWD) { crowd(b.v[0], b.v[1], b.v[2]); continue; }
        if (b.kind == B_MIX) { mix(b.v[0], b.v[1]); continue; }
        if (b.kind != B_MUSIC) continue;
        if (b.v[0] >= 0 && b.v[0] <= 3) music_start((int)b.v[0]);
        else if (b.v[0] == -1) { music_level_off(0); music_stop(b.v[1] > 0 ? b.v[1] : 0); }
    }
    music_seen = pos;
}

RECOMP_HOOK("func_80106AB0") void nmu_on_overlay_frame(void) {
    restore_marks();
    s32 seq = MEM(s32, FE_SEQ);
    if ((seq == 0x2E || seq == 0x29) && (own_theme || theme_next >= 0))
        stop_player(seq == 0x2E ? 30 : 0);      /* the scene fades out, or a new one: a theme this add-on started stops */
    if (seq == 0x2E || seq == 0x29) sound_reset();
}

/* update_scene_view, once a frame in a story scene, before frame_scene_shot and before the frame's wait_scene_command
 * and commands (also play_scene_script's entrance step). */
RECOMP_HOOK("func_8010DD38") void nmu_on_scene_stage(s32 a0) {
    (void)a0;
    restore_marks();
    s32 seq = MEM(s32, FE_SEQ);
    if (seq < 0x29 || seq > 0x2B || MEM(s16, SKIPPED) != 0) return;
    if (seq == 0x29) {                                   /* a scene's set-up: nothing under way from the last one */
        move.kind = 0;
        for (int a = 0; a < 4; a++) walkers[a].cmd = -1;
        music_seen = -1;
    }
    tick_crowd();
    keep_mix();
    s32 pos = MEM(s16, SCRIPT_POS);
    if (pos < 0) return;
    s32 start = script_start(pos);
    if (seq != 0x2B) {
        if (!take_shot(pos)) move_camera(0);
        steer_walks(pos, start);
        play_music(seq == 0x29 ? start : pos);
    }
    prepare_run(pos, start);
}
