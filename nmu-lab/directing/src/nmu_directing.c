/* NMU Directing 0.7.0 (milestone 4.6): an add-on mod for Ultimate No Mercy 0.87.0 Story Mode.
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
 *                                             (M4.5 revision 3) cue 0: the arena's crowd loop starts (the game's own,
 *                                             as in a match); level 1-128 its level (MIX's), 0 the game's
 *     MIX    7E000B00  music  ambience        (milestone 3.1) the game's song's level 1-256 (128: the bank's own) and the
 *                                             crowd loop's 1-128, from now on; 0: the game's level again; -1: unchanged
 *     ANIM   7E000C00  wrestler  anim  end  delay   (milestone 4) the wrestler (0-3) plays animation file 10000 + anim
 *                                             (anim 1737-9458: files 0x2DD9-0x4C02), or -9 the one the game plays after
 *                                             his last animation's end pose, delay frames (0-600) later; end 1 holds its
 *                                             last frame, 0 loops it; anim 0: the scene's own animation again. His body
 *                                             stays where his last animation of this add-on left it.
 *                                             (M4 revision 2) anim 1-60: the scene's own animation n played this way
 *                                             (18-21 his taunts 1-4, 24 his winner's taunt: his own files); end 2-9:
 *                                             played that many times, then held; end -1 to -9: played 1-9 times, then
 *                                             the scene's own animation again by itself; delay -1: once the animation
 *                                             this add-on plays on him has played out (at once when there is none)
 *     MOVE   7E000D00  attacker  receiver  anim  anim  end   (milestone 4) a two-man move: both files (10000 + anim)
 *                                             start together, the receiver where the pair's files put him
 *     BELT   7E000E00  wrestler  belt        (milestone 4) the game's own carried belt 0-8 on him; -1 none
 *                                             (M4 revision 2: also in the game's own entrance of his that follows)
 *     BELT   7E000E00  wrestler  belt  title  (milestone 4.6) the same, and the name caption of his own entrance in
 *                                             this scene shows the game's title line over his name: title 0-6 (0 World
 *                                             Heavyweight, 1 Tag Team, 2 Intercontinental, 3 European, 4 Hardcore,
 *                                             5 Light Heavyweight, 6 Women's: texts 0xF11B-0xF121); -1 none again.
 *                                             Without the third value his caption is the game's own as before.
 *     EXTRA  7E000F00  wrestler  superstar  costume  x  y  z  facing   (milestone 4.5) wrestler 4-7, a fifth to eighth
 *                                             on screen that no scene step names: Superstar ID 1-4095 (the roster's
 *                                             number) in costume 0-3 at (x, y, z), facing in degrees (or 1000-1007:
 *                                             toward wrestler 0-7); -1: the one there already, moved (a POS / FACE);
 *                                             0: he goes (his model hidden, freed 2 frames later); a place step hides
 *                                             him too (an EXTRA right after it, -1 or the same one, brings him back);
 *                                             the scene's fade-out takes him (his model freed before the scene ends)
 *                                             (M4.5 revision 1: built a step a frame once the scene's own four are
 *                                             loaded, about 8 frames after the EXTRA; experimental, not verified in
 *                                             the game)
 *     XWALK  7E0010nn  wrestler  run  x y z (nn times)  facing   (milestone 4.5) wrestler 4-7 walks (run 0) or runs
 *                                             (run 1) from where he stands through nn points (0-8; 0: a turn on the
 *                                             spot), then turns to the facing (-1: the way he went)
 *     DIAG   7E001100  level                 (M4.5 revision 1, a diagnostic) the EXTRAs after it in this scene stop
 *                                             at a step: 1 checked only, 2 built but never shown, 0 all (the default)
 *   (M4.5) ANIM, MOVE, FOLLOW, MUSIC and a facing 1004-1007 take wrestlers 4-7 too; BELT doesn't (0-3 only), nor do
 *   the game's own steps (an actor step, "camera" with "on", "say" with "who": 0-3 only).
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
 * Moves, holds and belts (milestone 4): see that section below. While an ANIM or MOVE plays on a wrestler, no actor step
 * may name him until "ANIM wrestler 0" gives him back (an actor command restarts the animation he plays).
 *
 * Extra wrestlers (milestone 4.5): see that section below.
 *
 * The scene camera's lens (apply_menu_camera, menu_camera_fov 33): 33 degrees high, 4:3, so the picture is 0.59 x the
 * distance high and 0.79 x the distance wide. A standing wrestler is about 180 units tall (floor y 90).
 */

#ifdef NMU_HOST_TEST
/* (the host test, nmu-lab/directing/test/host_test.c: the same code on a simulated memory) */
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
#define CAST       0x800BD900u  /* u16 text_cast_names x 8: the scene's cast, Superstar | costume << 12 (story.c SO_TRON):
                                   0-3 the wrestlers on screen, 4-7 anyone else its text names (fill_cast_names) */
/* (milestone 4 revision 2, M4.5 fix) */
#define SCENE_ANIMS 0x8012588Cu /* scene_animation_values: {u16 value, u16 flags} x 61: show_scene_cast gives a wrestler
                                   the value of his scene animation (lifted.cpp, show_scene_cast) */
/* (milestone 4.5) */
#define N_ACTORS   8            /* wrestlers 0-3 the scene's own, 4-7 this add-on's extra ones */
#define FIRST_EXTRA 4
#define N_EXTRA    4

#define MAX_SCAN 1024           /* commands searched at most (a scene is far shorter) */
#define MAX_SAVED 16            /* marks changed at once (four wrestlers; a run seldom places one twice) */
#define MAX_POINTS 8            /* a WALK's points */
#define TOWARD 1000             /* a facing 1000-1007: toward wrestler 0-7 */
#define STAND 2                 /* scene animation 2: stand (storyc.py ANIMS) */
#define RUN 22                  /* the run: 12 units a frame (walk_scene_actor_to_target) */

enum { B_POS = 1, B_CAM = 2, B_FACE = 3, B_WALK = 4, B_TURN = 5, B_GLIDE = 6, B_ORBIT = 7, B_FOLLOW = 8, B_MUSIC = 9,
       B_CROWD = 10, B_MIX = 11, B_ANIM = 12, B_MOVE = 13, B_BELT = 14, B_EXTRA = 15, B_XWALK = 16, B_DIAG = 17 };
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
 * ignored. The count byte is a WALK's number of points (1-8), an XWALK's (0-8), 0 for every other block. */
static int block_at(s32 i, Block* b) {
    u32 h = word(i);
    if ((h >> 16) != 0x7E00) return 0;
    int kind = (int)((h >> 8) & 0xFF), cnt = (int)(h & 0xFF), n;
    if (kind == B_WALK) {
        if (cnt < 1 || cnt > MAX_POINTS) return 0;
        n = 3 * cnt + 1;
    } else if (kind == B_XWALK) {                        /* (M4.5) wrestler, run, the points, the facing */
        if (cnt > MAX_POINTS) return 0;
        n = 3 * cnt + 3;
    } else {
        if (cnt != 0) return 0;
        n = kind == B_POS ? 4 : kind == B_CAM ? 6 : kind == B_FACE ? 1 : kind == B_TURN ? 1 : kind == B_GLIDE ? 7 :
            kind == B_ORBIT ? 8 : kind == B_FOLLOW ? 6 : kind == B_MUSIC ? 2 : kind == B_CROWD ? 3 : kind == B_MIX ? 2 :
            kind == B_ANIM ? 4 : kind == B_MOVE ? 5 : kind == B_BELT ? 2 : kind == B_EXTRA ? 7 : kind == B_DIAG ? 1 : 0;
        if (n == 0) return 0;
    }
    for (int k = 0; k < n; k++)
        if (!value_of(word(i + 1 + k), &b->v[k])) return 0;
    if (kind == B_BELT && value_of(word(i + 1 + n), &b->v[n])) n++;   /* (M4.6) BELT's title, when it is there */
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

static u32 extra_rec(int a);
static u32 actor_rec(int a) {
    if (a >= FIRST_EXTRA) return extra_rec(a);           /* (M4.5: an extra wrestler's own record, while he's there) */
    u32 base = MEM(u32, ACTORS);
    if (base < 0x80000000u || base >= 0x80800000u) return 0;
    return base + 0x318u * (u32)a;
}
static int on_screen(int a) { return a >= FIRST_EXTRA ? extra_rec(a) != 0 : (MEM(u16, ONSCREEN) >> a) & 1; }
/* His place now: x, y, z and facing (0-4095), or 0 when he isn't on screen */
static int live(int a, float* x, float* y, float* z, s32* f) {
    u32 r;
    if (a < 0 || a >= N_ACTORS || !on_screen(a) || !(r = actor_rec(a))) return 0;
    *x = MEM(float, r + A_X); *y = MEM(float, r + A_X + 4u); *z = MEM(float, r + A_X + 8u);
    *f = MEM(s32, r + A_FACING) & 4095;
    return 1;
}
/* A facing value of WALK / TURN for wrestler a: degrees, or toward wrestler 0-7 (1000-1007). 0: none (toward someone
 * not on screen, or himself) */
static int goal_of(int a, s32 v, s32* out) {
    if (v >= TOWARD && v < TOWARD + N_ACTORS) {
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
 * walk or an entrance for him in between ends it: the game's own place again. Milestone 4: likewise an ANIM or MOVE for
 * him since then (the step that holds it, an ordinary one, comes before the block). */
typedef struct { int has_pos, has_face, live; s32 x, y, z, deg; } Dir;
/* (milestone 4) An ANIM or MOVE block that plays an animation on wrestler a, or gives him the scene's own back: after it
 * he stays where the animation left him */
static int moved_by(const Block* b, s32 a) {
    return (b->kind == B_ANIM && b->v[0] == a) || (b->kind == B_MOVE && (b->v[0] == a || b->v[1] == a));
}
static int directed(s32 i, s32 start, Dir* d) {
    u32 w0 = word(i);
    u32 who = (w0 >> 24) & 0xF;
    s32 m = mark_of(w0);
    d->has_pos = d->has_face = d->live = 0;
    d->x = d->y = d->z = d->deg = 0;
    for (s32 j = i, n = 0; j >= start && n < MAX_SCAN; j--, n++) {
        u32 w = word(j);
        Block b;
        if (j != i && !is_actor(w) && (w >> 28) != 7 && block_at(j + 1, &b) && moved_by(&b, (s32)who)) { d->live = 1; break; }
        if (!is_actor(w) || ((w >> 24) & 0xF) != who) continue;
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
    } else if (b.kind == B_FOLLOW && b.v[0] >= 0 && b.v[0] < N_ACTORS) {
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

static u32 extra_word(int a);
static void music_start(int a) {
    u32 w = a >= FIRST_EXTRA && extra_word(a) ? extra_word(a) : MEM(u16, CAST + 2u * (u32)a), id = w & 0xFFFu;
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

static void keep_mix(void);

/* (M4.5 revision 3) The arena's crowd loop. play_crowd_cue(0) is the game's keep_ambient_sound_playing (lifted.cpp:33466):
 * the looping sound 0x57 at the area's level, started when none plays. The game calls it in a match (update_rumble), at an
 * entrance (reset_entrance_sequence) and after a match (set_up_after_match_screen), never in a story scene of its own: a
 * scene with neither has no crowd under it at all (the M4.5 dynamic demo's recording: digital silence between the
 * cues). A level 1-128 is MIX's loop level from now on (0: the game's). The scene's end takes nothing more than before
 * (sound_reset: the game's level back); a match after it keeps the loop going itself. */
static void ambience_now(s32 level) {
    func_80017568(0);
    if (level > 0) { amb_want = level; amb_handle = 0; }
    keep_mix();
}

static void crowd_now(s32 cue, s32 level) {
    if (cue == 0) { ambience_now(level); return; }
    s32 sound = MEM(s16, CUE_SOUNDS + 2u * (u32)cue);
    if (sound < 0) return;
    func_80017568(cue);
    if (level <= 0) return;
    s32 h = sound == 0x46 ? MEM(s32, CUE_ROTATING + 4u * (u32)((MEM(s16, CUE_TURN) + 2) % 3))
                          : MEM(s32, CUE_HANDLES + 4u * (u32)sound);
    if (channel_volume(h) >= 0) func_80027884(h, level);
}

static void crowd(s32 cue, s32 level, s32 delay) {
    if ((cue != 0 && (cue < CUE_FIRST || cue > CUE_LAST)) || level < 0 || level > 128 || delay < 0 || delay > 600) return;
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

/* ---- Moves, holds and belts (milestone 4) ------------------------------------------------------------------------
 *
 * A scene wrestler's animation is chosen again every frame: update_story_scene_actor -> start_actor_animation takes
 * scene_cast_values[a] (0x80104CD8), which show_scene_cast writes from his scene animation each frame just before this
 * add-on's stage hook (update_scene_view: lifted.cpp:136800-136803), and when it differs from the one he plays he starts
 * it at frame 0 (lifted.cpp:177615-177629, 177721-177727). pose_and_light_scene_actor then plays the file
 * actor_animation_file gives (an animation file 0x2DD9-0x4C02 is played as it is; -9 the one the game plays after his
 * last animation's end pose, table 0x800F62C0), and loops it: a frame past its length goes back to 0
 * (lifted.cpp:74483-74503). So an ANIM writes its value there every frame, and a hold keeps his frame on the last one.
 *
 * The scene passes the animation driver no "keep the place" flag (func_80012130, the main mod's native driver: exe
 * arcade_bones.cpp drive(), flags & 1), so a move's travel lives in the animation and ends where his place is when the
 * next one starts. Where his body is: the driver's bone records (0x805254A0 + slot x 0xB24, bone i at + 124 i, world x /
 * z at +0x54 / +0x5C; scene wrestler n is slot n). When an animation of this add-on ends and another starts, the add-on
 * runs the driver on the new one's frame 0 itself, before the game draws it (the game's own call that frame then
 * decodes nothing again: same move, frame 0 already its last), and moves his place (and, for a body lying both before
 * and after, his facing) so that his bones are where they were: the game's own keep-the-place, done once.
 *
 * (M4 revision 2) A scene animation value (1-60) is one more value for actor_animation_file: below 0x124 it is the
 * wrestler's own file in his record (+4 + 2 x value; the main mod points 18-21 / 24 at his taunts), so ANIM plays it the
 * same way. A play-through is counted when his frame passes the file's length (pose_and_light_scene_actor then puts it
 * back to 0). The scene's own animation comes back by the same begin(), his body kept. The end of a scene (sequence
 * 0x2E, its fade: update_scene_view runs each frame, show_scene_cast writes his scene animation again) keeps the
 * animations held to its last frame. BELT also writes the cast's belt byte (story_cast_belts, 0x800BD5A2 + wrestler),
 * which start_scene_entrance reads for the game's own entrance (lifted.cpp:134776-134782: set_belt_carrier, the
 * entrant's belt flags); the byte is put back when the scene fades out (set_up_story_match clears all four anyway
 * before the match: lifted.cpp:89801-89804). */
#define CAST_VALUES  0x80104CD8u  /* s32 scene_cast_values x 4: the animation start_actor_animation gives him */
#define MEN_COSTUMES 0x80133C96u  /* s16 scene_men_costumes x 4: costume | 0x4000 | (belt + 1) << 8 (show_scene_cast copies it) */
#define BONES        0x805254A0u  /* the model bones, 0xB24 bytes a slot (exe six_layout.h SIX_800A1130) */
#define R_LOADED     0x266u       /* s16 loaded Superstar (below 0: none) */
#define R_ANIMATION  0x2F2u       /* s16 the animation value he plays */
#define R_ANIM_FILE  0x2F4u       /* s16 its file */
#define R_FRAME      0x2F6u       /* s16 its frame now (pose_and_light_scene_actor draws it, then adds 1) */
#define R_START      0x2F8u       /* s16 */
#define R_LENGTH     0x2FAu       /* s16 the file's frames (animation_frames) */
#define R_LOADING    0x2FCu       /* s16 his model's load countdown */
#define R_WANTED     0x2FEu       /* s16 wanted_animation */
#define R_DRIVE_FLAG 0x301u       /* s8 the driver's flags (the low byte of anim_change) */
#define R_LAST_FILE  0x302u       /* u16 the file before (what -9 looks at) */
#define R_DRAW       0x308u       /* s32 draw flags: 0x80 the frame his model was (re)built */
#define FILE_FIRST   0x2DD9
#define FILE_LAST    0x4C02
#define AFTER_POSE   (-9)
#define PAIR_FRONT   73.5f        /* a front lock-up: the other man 73.5 in front, facing back */
#define N_BONES      20
#define SPREAD2      900.0f       /* a body lying down: its bones spread more than 30 units round their middle */
#define MAX_LATER    4
#define SCENE_LAST   60           /* (M4 revision 2) the scene's own animation values 1-60 (scene_animation_flags: 61) */
#define CHAIN        (-1)         /* a delay: once his animation of this add-on has played out */
#define CAST_BELTS   0x800BD5A2u  /* u8 story_cast_belts x 4: the title + 1 each scene cast member carries (0 none) */

void func_80012130(s32 slot, s32 file, s32 frame, u32 place, s32 extra, s32 flags, s32 turn_x, s32 turn_z);
s32 func_800E609C(u32 record, s32 animation);       /* actor_animation_file */
void func_80025C98(s32 belt_slot, s32 wearer, s32 belt);   /* set_belt_model */

/* on: this add-on plays value on him; times: plays before the end (0: it loops), done: plays so far; then: 0 holds the
 * last frame, 1 gives him the scene's own animation back */
typedef struct { int on, times, done, release; s32 value; } Anim;
static Anim anims[N_ACTORS];
typedef struct { int who, end; s32 value, left; } Later;    /* left: frames to go; CHAIN: after his animation */
static Later later[MAX_LATER];
static const u8 bone_ids[N_BONES] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 22 };

/* He is on screen with his model built and not loading */
static int ready(int a, u32* rp) {
    u32 r;
    if (a < 0 || a >= N_ACTORS || !on_screen(a) || !(r = actor_rec(a))) return 0;
    if (MEM(s32, r + R_DRAW) == 0x80 || MEM(s16, r + R_LOADED) < 0 || MEM(s16, r + R_LOADING) != 0) return 0;
    *rp = r;
    return 1;
}

/* His bones' world x and z as the driver last left them */
static int bones_of(int a, float* x, float* z) {
    u32 base = BONES + 0xB24u * (u32)a;
    for (int k = 0; k < N_BONES; k++) {
        u32 b = base + 124u * bone_ids[k];
        x[k] = MEM(float, b + 0x54u);
        z[k] = MEM(float, b + 0x5Cu);
        if (!(x[k] > -8000.0f && x[k] < 8000.0f && z[k] > -8000.0f && z[k] < 8000.0f)) return 0;
    }
    return 1;
}

/* The driver on frame 0 of his file, with the arguments pose_and_light_scene_actor gives it (lifted.cpp:74492) */
static void drive0(int a, u32 r) {
    func_80012130(a, MEM(s16, r + R_ANIM_FILE), 0, r + A_X, 0, MEM(s8, r + R_DRIVE_FLAG), 0, 0);
}

static void put_at(u32 r, float x, float z, s32 f) {
    MEM(float, r + A_X) = x;
    MEM(float, r + A_X + 8u) = z;
    MEM(s32, r + A_FACING) = f & 4095;
}

static float gap2(const float* px, const float* pz, const float* qx, const float* qz) {
    float e = 0;
    for (int k = 0; k < N_BONES; k++) e += (px[k] - qx[k]) * (px[k] - qx[k]) + (pz[k] - qz[k]) * (pz[k] - qz[k]);
    return e;
}

/* His body (bones q, frame 0 of the new animation) back where it was (bones p): his middle where it was; a body lying
 * down before and after also keeps its heading. Each choice is tried with the driver and the closest kept (so it holds
 * whichever way a facing turns his bones). */
static void keep_body(int a, u32 r, const float* px, const float* pz, const float* qx, const float* qz) {
    float cpx = 0, cpz = 0, cqx = 0, cqz = 0, sp = 0, sq = 0, cr = 0, dt = 0;
    for (int k = 0; k < N_BONES; k++) { cpx += px[k]; cpz += pz[k]; cqx += qx[k]; cqz += qz[k]; }
    cpx /= N_BONES; cpz /= N_BONES; cqx /= N_BONES; cqz /= N_BONES;
    for (int k = 0; k < N_BONES; k++) {
        float ux = px[k] - cpx, uz = pz[k] - cpz, vx = qx[k] - cqx, vz = qz[k] - cqz;
        sp += ux * ux + uz * uz; sq += vx * vx + vz * vz;
        cr += vx * uz - vz * ux; dt += vx * ux + vz * uz;
    }
    float x = MEM(float, r + A_X), z = MEM(float, r + A_X + 8u);
    s32 f = MEM(s32, r + A_FACING) & 4095;
    float bx = x + cpx - cqx, bz = z + cpz - cqz;          /* the middle alone */
    s32 bf = f;
    if (sp > SPREAD2 * N_BONES && sq > SPREAD2 * N_BONES) {
        float deg = cam_atan2_deg(cr, dt);
        s32 u = (s32)(deg * (4096.0f / 360.0f) + (deg >= 0 ? 0.5f : -0.5f));
        if (u > 34 || u < -34) {                               /* (3 degrees and more) */
            float c = cos_units(u), s = sin_units(u), rx = x - cqx, rz = z - cqz;
            float nx = cpx + rx * c - rz * s, nz = cpz + rx * s + rz * c;
            float tx[N_BONES], tz[N_BONES], best;
            put_at(r, bx, bz, f); drive0(a, r);
            best = bones_of(a, tx, tz) ? gap2(px, pz, tx, tz) : 1e30f;
            for (int sgn = -1; sgn <= 1; sgn += 2) {
                put_at(r, nx, nz, f + sgn * u); drive0(a, r);
                float e = bones_of(a, tx, tz) ? gap2(px, pz, tx, tz) : 1e30f;
                if (e < best) { best = e; bx = nx; bz = nz; bf = f + sgn * u; }
            }
        }
    }
    put_at(r, bx, bz, bf);
}

/* He starts animation value v (a file, -9, or the scene's own value) at frame 0, this frame. The driver runs on its
 * frame 0 now; keep: his body stays where the last frame left it. */
static void begin(int a, u32 r, s32 v, int keep) {
    float px[N_BONES], pz[N_BONES], qx[N_BONES], qz[N_BONES];
    int have = keep && bones_of(a, px, pz);
    MEM(u16, r + R_LAST_FILE) = (u16)MEM(s16, r + R_ANIM_FILE);
    MEM(s16, r + R_ANIMATION) = (s16)v;
    MEM(s16, r + R_WANTED) = (s16)v;
    MEM(s16, r + R_FRAME) = 0;
    MEM(s16, r + R_START) = 0;
    MEM(s16, r + R_LENGTH) = 0x7FFF;                           /* (the game's draw sets it) */
    if (a < FIRST_EXTRA) MEM(s32, CAST_VALUES + 4u * (u32)a) = v;   /* (an extra one has no entry: M4.5) */
    MEM(s16, r + R_ANIM_FILE) = (s16)func_800E609C(r, v);
    drive0(a, r);
    if (have && bones_of(a, qx, qz)) keep_body(a, r, px, pz, qx, qz);
}

static s32 anim_value(s32 v) {
    if (v == AFTER_POSE) return AFTER_POSE;
    if (v >= 1 && v <= SCENE_LAST) return v;                  /* (M4 revision 2) the scene's own animation v (M4.5R1:
                                                                 0.5.0's, as approved in the game; 0.6.0's table look-up
                                                                 taken back) */
    v += 10000;
    return v >= FILE_FIRST && v <= FILE_LAST ? v : 0;
}

/* An ANIM / MOVE end: 0 loops; 1-9 plays it that many times and holds the last frame; -1 to -9 plays it 1-9 times and
 * gives the scene's own animation back. 0: not one. */
static int end_ok(s32 e) { return e >= -9 && e <= 9; }
static void set_end(Anim* m, s32 e) {
    m->times = (int)(e < 0 ? -e : e);
    m->release = e < 0;
    m->done = 0;
}

/* His file's length, once the game has drawn it (0: not known yet) */
static s16 length_of(u32 r) {
    s16 len = MEM(s16, r + R_LENGTH);
    return len > 0 && len != 0x7FFF ? len : 0;
}

/* The animation this add-on plays on him has played out: his frame past its length on its last play-through (a loop:
 * at the end of each) */
static int played_out(int a, u32 r) {
    const Anim* m = &anims[a];
    s16 len = length_of(r);
    if (!len || MEM(s16, r + R_ANIMATION) != (s16)m->value || MEM(s16, r + R_FRAME) <= len) return 0;
    return m->times == 0 || m->done + 1 >= m->times;
}

/* The animation he plays when this add-on plays none: the scene's (scene_cast_values), or an extra wrestler's own
 * (standing, walking: M4.5) */
static s32 extra_base(int a);
static void extra_walk_off(int a);
static s32 base_of(int a) { return a >= FIRST_EXTRA ? extra_base(a) : (s16)MEM(s32, CAST_VALUES + 4u * (u32)a); }

/* ANIM: wrestler a plays value v (0: back to the scene's own animation), end as above */
static void anim_now(int a, s32 v, s32 end) {
    u32 r;
    if (v == 0) {                                              /* release */
        if (!anims[a].on) return;
        anims[a].on = 0;
        if (ready(a, &r)) begin(a, r, base_of(a), 1);
        return;
    }
    if (a >= FIRST_EXTRA) extra_walk_off(a);                   /* (an extra wrestler's walk ends: M4.5) */
    int was = anims[a].on;
    anims[a].on = 1; anims[a].value = v;
    set_end(&anims[a], end);
    if (ready(a, &r)) begin(a, r, v, was);
}

static void anim(s32 who, s32 v, s32 end, s32 delay) {
    if (who < 0 || who >= N_ACTORS || !end_ok(end) || (delay != CHAIN && (delay < 0 || delay > 600))) return;
    if (v != 0 && !(v = anim_value(v))) return;
    if (delay == 0) { anim_now((int)who, v, end); return; }
    for (int k = 0; k < MAX_LATER; k++)
        if (later[k].left == 0) { later[k].who = (int)who; later[k].value = v; later[k].end = (int)end; later[k].left = delay; return; }
}

/* Each frame: the delayed ANIMs, and those waiting for his animation to play out (before keep_anims gives his own
 * animation back, so one follows the other with no frame between) */
static void tick_later(void) {
    for (int k = 0; k < MAX_LATER; k++) {
        Later* l = &later[k];
        u32 r;
        if (l->left == CHAIN) {
            if (anims[l->who].on && !(ready(l->who, &r) && played_out(l->who, r))) continue;
            l->left = 0;
            anim_now(l->who, l->value, l->end);
        } else if (l->left > 0 && --l->left == 0) anim_now(l->who, l->value, l->end);
    }
}

/* MOVE: attacker a and receiver b start their halves of a two-man move together, this frame. The receiver goes where
 * the pair's two files put him: on the attacker's place and facing when the files share one origin (the receiver's file
 * holds his offset), or 73.5 in front facing back (each file at its own man). Which: the driver runs both ways on frame
 * 0 and the one that keeps the two pelvises apart is the files' (the other puts them in one spot). */
static void move_pair(s32 a, s32 b, s32 va, s32 vb, s32 end) {
    u32 ra, rb;
    if (a < 0 || a >= N_ACTORS || b < 0 || b >= N_ACTORS || a == b || (end != 0 && end != 1)) return;
    if (!(va = anim_value(va)) || !(vb = anim_value(vb)) || !ready((int)a, &ra) || !ready((int)b, &rb)) return;
    if (a >= FIRST_EXTRA) extra_walk_off((int)a);              /* (M4.5) */
    if (b >= FIRST_EXTRA) extra_walk_off((int)b);
    begin((int)a, ra, va, anims[a].on);
    begin((int)b, rb, vb, 0);
    anims[a].on = anims[b].on = 1;
    set_end(&anims[a], end); set_end(&anims[b], end);
    anims[a].value = va; anims[b].value = vb;
    float ax[N_BONES], az[N_BONES], bx[N_BONES], bz[N_BONES];
    if (!bones_of((int)a, ax, az)) return;
    float x = MEM(float, ra + A_X), z = MEM(float, ra + A_X + 8u);
    s32 f = MEM(s32, ra + A_FACING) & 4095;
    MEM(float, rb + A_X + 4u) = MEM(float, ra + A_X + 4u);    /* (the same floor) */
    float d_same = 0, d_own = 0;
    put_at(rb, x, z, f); drive0((int)b, rb);
    if (bones_of((int)b, bx, bz)) d_same = (bx[0] - ax[0]) * (bx[0] - ax[0]) + (bz[0] - az[0]) * (bz[0] - az[0]);
    put_at(rb, x + PAIR_FRONT * sin_units(f), z + PAIR_FRONT * cos_units(f), f + 2048); drive0((int)b, rb);
    if (bones_of((int)b, bx, bz)) d_own = (bx[0] - ax[0]) * (bx[0] - ax[0]) + (bz[0] - az[0]) * (bz[0] - az[0]);
    if (d_same > d_own) put_at(rb, x, z, f);
}

/* (M4 revision 2) The cast's belt bytes BELT changed, with what they held (put back when the scene fades out) */
static u8 belt_kept[4];
static int belt_kept_mask;

static void belts_put_back(void) {
    for (int a = 0; a < 4; a++)
        if (belt_kept_mask & (1 << a)) MEM(u8, CAST_BELTS + (u32)a) = belt_kept[a];
    belt_kept_mask = 0;
}

/* (M4.6) The title line each scene wrestler's own entrance caption shows (BELT's third value): -1 none, else 0-6 */
#define N_TITLES 7
static s8 title_of[4] = { -1, -1, -1, -1 };
static int title_noted;                                 /* the wrestlers whose caption showed it (a log line each) */
static void titles_reset(void) { for (int a = 0; a < 4; a++) title_of[a] = -1; title_noted = 0; }

/* BELT: wrestler a carries belt b (0-8; -1 none): the game's own carried belt (set_belt_carrier's bits, lifted.cpp:138505
 * -138513; set_belt_model ties it to his bone, lifted.cpp:177734). The bits stay for the scene (update_story_scene_actor
 * shows them whenever his model is built); the model call shows it now. (M4 revision 2) The cast's belt byte: the game's
 * own entrance of his shows it too. */
static void belt(s32 a, s32 b) {
    u32 r;
    if (a < 0 || a > 3 || b < -1 || b > 8) return;
    u32 at = MEN_COSTUMES + 2u * (u32)a;
    MEM(u16, at) = (u16)((MEM(u16, at) & ~0x1F00u) | (b >= 0 ? (u32)(b + 1) << 8 : 0u));
    if (!(belt_kept_mask & (1 << a))) { belt_kept[a] = MEM(u8, CAST_BELTS + (u32)a); belt_kept_mask |= 1 << a; }
    MEM(u8, CAST_BELTS + (u32)a) = (u8)(b + 1);
    if (ready((int)a, &r)) func_80025C98(a, a, b >= 0 ? b : 9);
}

/* Each frame of a scene's commands (and of its fade-out): the animations this add-on plays, again in scene_cast_values.
 * On the last play-through a hold keeps the last frame (pose_and_light_scene_actor draws frame == length as the last
 * one decoded, and adds 1), a release gives the scene's own animation back once that frame is drawn. */
static void keep_anims(void) {
    for (int a = 0; a < N_ACTORS; a++) {
        Anim* m = &anims[a];
        u32 r;
        if (!m->on || !on_screen(a) || !(r = actor_rec(a))) continue;
        s16 len = length_of(r);
        if (m->times > 0 && len && MEM(s16, r + R_ANIMATION) == (s16)m->value && MEM(s16, r + R_FRAME) >= len) {
            int past = MEM(s16, r + R_FRAME) > len;
            if (m->done + 1 < m->times) {
                if (past) m->done++;                               /* the game starts it again at 0 */
            } else if (m->release) {
                if (past && ready(a, &r)) {
                    m->on = 0;
                    begin(a, r, base_of(a), 1);
                    continue;
                }
            } else {
                MEM(s16, r + R_FRAME) = len;
                MEM(s16, r + R_START) = len;
            }
        }
        if (a < FIRST_EXTRA) MEM(s32, CAST_VALUES + 4u * (u32)a) = m->value;
    }
}

static void anims_reset(void) {
    for (int a = 0; a < N_ACTORS; a++) anims[a].on = 0;
    for (int k = 0; k < MAX_LATER; k++) later[k].left = 0;
}

/* The MUSIC, CROWD, MIX (milestone 3.1), ANIM, MOVE and BELT (milestone 4), EXTRA and XWALK (milestone 4.5) blocks
 * whose step ran since the last frame (before pos), each once, in order. A place command among them ends every animation
 * of this add-on. */
static void extra_set(const Block* b);
static void extra_walk(const Block* b);
static void extras_off(void);
static void diag_set(const Block* b);
static void play_music(s32 pos) {
    if (theme_next >= 0) {
        own_theme = (recomp_arcade_entrance_media((u32)theme_next, 1, 1) & NATIVE_THEME) != 0;   /* sound only */
        theme_next = -1;
        MEM(s16, SCENE_SONG) = -1;
    }
    if (music_seen < 0 || music_seen > pos) music_seen = pos;
    for (s32 i = music_seen; i < pos; i++) {
        Block b;
        if ((word(i) >> 28) == 1) { anims_reset(); extras_off(); }
        if (is_end(word(i)) || (word(i) >> 28) == 7 || !block_at(i + 1, &b)) continue;
        if (b.kind == B_CROWD) { crowd(b.v[0], b.v[1], b.v[2]); continue; }
        if (b.kind == B_ANIM) { anim(b.v[0], b.v[1], b.v[2], b.v[3]); continue; }
        if (b.kind == B_MOVE) { move_pair(b.v[0], b.v[1], b.v[2], b.v[3], b.v[4]); continue; }
        if (b.kind == B_BELT) {
            belt(b.v[0], b.v[1]);
            if (b.n == 3 && b.v[0] >= 0 && b.v[0] <= 3 && b.v[2] >= -1 && b.v[2] < N_TITLES) title_of[b.v[0]] = (s8)b.v[2];
            continue;
        }
        if (b.kind == B_MIX) { mix(b.v[0], b.v[1]); continue; }
        if (b.kind == B_EXTRA) { extra_set(&b); continue; }          /* (M4.5) */
        if (b.kind == B_XWALK) { extra_walk(&b); continue; }
        if (b.kind == B_DIAG) { diag_set(&b); continue; }             /* (M4.5 revision 1) */
        if (b.kind != B_MUSIC) continue;
        if (b.v[0] >= 0 && b.v[0] < N_ACTORS) music_start((int)b.v[0]);
        else if (b.v[0] == -1) { music_level_off(0); music_stop(b.v[1] > 0 ? b.v[1] : 0); }
    }
    music_seen = pos;
}

/* ---- Extra wrestlers: a fifth to eighth on screen (milestone 4.5; revision 1, a diagnostic build) ----------------
 *
 * Where four is the limit (nmu-lab/directing/M45_ACTOR_CAPACITY_REPORT.md): the compilers (a scene's actors 0-3: op
 * 0x20's low nibble, the camera's 4-bit mask) and the front end's scene layer (allocate_scene_actors: 4 records of 0x318
 * bytes; scene_cast_values, actor_marks, scene_men_costumes, story_cast_belts and the other per-actor arrays, 4 entries
 * each; update_front_end_actors, draw_front_end_frame's pose_and_light_scene_actor, set_up_front_end_models and
 * free_models_after_front_end: loops of 4). The model layer below it has 32 slots (the six-man engine's arrays).
 *
 * Milestone 4.5 (0.6.0) built a fifth wrestler's model in ONE call, the match's build_slot_model(slot, id, costume), in
 * the scene's set-up frame, while the front end was still loading the scene's own four. In the game that never returned:
 * the game thread stopped, memory kept growing and a write ran off the end of the game's memory (M4.5 log: the add-on's
 * note "before" logged, its note "after" never; nmu-lab/directing/M45R1_ROOT_CAUSE.md). Which call inside it wrote is not
 * known yet (the crash report names it).
 *
 * Revision 1 builds him the way the front end builds its own wrestlers, one game call a frame, and only when the scene's
 * own four are loaded (each record's load countdown 0, loaded = wanted; the frame's load lock free):
 *   step 1  his animation stream (as init_animation_streams sets one up: two 0x80-byte heap buffers)
 *   step 2  his model slot set up: build_slot_model(slot, 0, 0), hidden -- what set_up_front_end_models does for 0-3
 *   step 3  his looks and model: the scene loader's own calls (step_actor_model_load): his looks unpacked from his roster
 *           record, his size, copy_actor_looks, build_model_from_looks, set_slot_loaded_id -- not set_actor_belt nor
 *           set_match_object_model (4-entry arrays)
 *   step 4  his moves: load_actor_moveset                  step 5 / 6  run_slot_load_step(slot, 0), then (slot, 1)
 *   (revision 2) step 1b, between 1 and 2: his slot's hand pictures, as load_hand_meshes sets them up for the match's
 *           own slots only (see below)
 *   step 7  shown: placed, his animation set, the game's pose_and_light_scene_actor on him (its record base pointed for
 *           the one call so that record n is his), and so every frame after.
 * Before each step: the checks it needs (heap, the scene record pool, the draw list, the slot free); refused, nothing
 * of his is kept and the scene plays on with its four. A failure INSIDE a game call cannot be caught here.
 * He goes: hidden, then 2 frames later free_model_slot and his stream's buffers freed (scene fade-out, a new scene's
 * set-up, the front end leaving the scene, EXTRA's 0); a build not finished is cancelled the same way.
 *
 * Revision 2 (the T3 crash, M45R1_ROOT_CAUSE.md section 13, from the crash's memory dump): build_slot_model's textures
 * (set_up_model_textures, the main mod's skel_textures) end, in phase 1, with keep_hand_pictures(slot), which copies
 * each hand part's picture into the slot's four hand entries (0x804DD860 + slot x 0x50: +4 the length, +0xC and +0x10
 * the buffers). load_hand_meshes fills those entries, and the slot's four triple pools (0x804DC660 + slot x 0x90) that
 * the main mod's hands_frame draws the hand poses with, only for the match's own slots ($gp: 4 in a four-man story).
 * Slot 4's were all 0, so it copied 0x200 bytes to address 0: the access violation at rdram + 0x80000000. Step 1b does
 * for his slot what load_hand_meshes does for each of its own (set_entry_picture with the four files at 0x80048468,
 * allocate_triple_pool), only for what is not set up already and only while the hand meshes are loaded; before
 * build_slot_model and before run_slot_load_step(slot, 1) the entries are checked and, not all set, the build stops
 * (checkpoint 39) instead of calling the game; they are freed with his model (free_three_buffers, free_triple_pool),
 * only the ones step 1b set up and only while they are still those.
 *
 * DIAG 7E001100 level (a diagnostic): the EXTRAs that follow in this scene stop at a step: 1 checked only (nothing
 * allocated); 2 built (steps 1-6) but never shown, posed or animated, freed when the scene ends; 0 everything.
 *
 * Checkpoints: each step logs one line before and one after it, once, never per frame, through the program's heap note
 * (recomp_arcade_heap_note, which writes and flushes the log line at once, so the last one survives a crash):
 *   [heap] first region: F KB free (largest L KB); second: 45ccs KB in use
 * "45ccs" is this add-on's checkpoint, not memory: cc the step (table: NMU_DIRECTING_REFERENCE.md §2.8.10), s the
 * wrestler 4-7 (0 for the scene); F and L the game heap's free memory and its largest block at that moment (checkpoint
 * 04: F the scene records in use, L the draw objects in use). */
#ifdef NMU_HOST_TEST
void func_800140B4(s32 slot, s32 id, s32 costume);
void func_80014678(s32 slot);
void func_80014E44(s32 slot, s32 flag);
void func_800E7C18(u32 record);
void func_800E6274(s32 actor, s32 angle);
u32 func_800007D4(u32 size);
void func_8000093C(u32 p);
u32 func_8000A900(s32 id, s32 costume);
void func_8001AC44(u32 packed, u32 looks);
s32 func_8000AA24(s32 id, s32 costume);
void func_800E65E8(u32 record, s32 with_part3);
void func_800148F0(s32 slot, u32 looks, s32 size);
void func_80017148(s32 slot, s32 id);
void func_80014D7C(s32 slot, s32 step);
void func_8000D688(u32 entry, s32 picture, s32 palette);
void func_8000DDA4(u32 pool);
void func_8000DD30(u32 holder);
void func_8000DE40(u32 pool);
void recomp_arcade_heap_note(u32 low, u32 high, u32 big);
#else
extern void func_800140B4(s32 slot, s32 id, s32 costume);    /* build_slot_model */
extern void func_80014678(s32 slot);                          /* free_model_slot */
extern void func_80014E44(s32 slot, s32 flag);                /* show_model_whole (the main mod's skel_show) */
extern void func_800E7C18(u32 record);                        /* load_actor_moveset */
extern void func_800E6274(s32 actor, s32 angle);              /* pose_and_light_scene_actor */
extern u32 func_800007D4(u32 size);                           /* heap_alloc */
extern void func_8000093C(u32 p);                             /* heap_free */
extern u32 func_8000A900(s32 id, s32 costume);                /* superstar_packed_looks (his roster record + 0x31) */
extern void func_8001AC44(u32 packed, u32 looks);             /* unpack_costume_looks */
extern s32 func_8000AA24(s32 id, s32 costume);                /* superstar_size */
extern void func_800E65E8(u32 record, s32 with_part3);        /* copy_actor_looks */
extern void func_800148F0(s32 slot, u32 looks, s32 size);     /* build_model_from_looks */
extern void func_80017148(s32 slot, s32 id);                  /* set_slot_loaded_id */
extern void func_80014D7C(s32 slot, s32 step);                /* run_slot_load_step */
extern void func_8000D688(u32 entry, s32 picture, s32 palette); /* set_entry_picture (revision 2) */
extern void func_8000DDA4(u32 pool);                          /* allocate_triple_pool */
extern void func_8000DD30(u32 holder);                        /* free_three_buffers */
extern void func_8000DE40(u32 pool);                          /* free_triple_pool */
RECOMP_IMPORT("*", void recomp_arcade_heap_note(u32 low, u32 high, u32 big));
#endif
#define HEAP_FREE_LIST 0x800435F0u  /* *: the heap's free blocks {next, size in 16-byte units} (mod/src/logic.c) */
#define HEAP_HIGH      0x90000000u  /* the program's second heap region (mod/src/arcade.h) */
#define SCREEN_FADE    0x801056D0u  /* s32 screen_fade: 0xFF white (step_fade_toward) */
#define LOAD_LOCK      0x800F6364u  /* s32 actor_load_lock: a scene wrestler's load step ran this frame */
#define AREA_CHANGE    0x800A8970u  /* s8 model_build_area_change (step_actor_model_load: 0) */
#define STREAMS        0x804B0000u  /* the model slots' animation streams, 0xC0 bytes each (init_animation_streams) */
#define ROPE_ROPES     0x804B1800u  /* s8 x 8 a slot */
#define ROPE_SIDES     0x804B1900u
#define BODY_CLASS     0x804B1A00u  /* u8 a slot */
#define POOLS          0x804B1AE0u  /* model_slot_mesh_pools: 0x10 a slot */
#define SLOT_LOADED    0x804DC4E0u  /* s8 model_slot_loaded */
#define SLOT_IDS       0x804DC500u  /* s16 model_slot_superstars */
#define MODEL_BONES    0x804EBDC0u  /* model_slot_bones: 0x1810 a slot, 28 bones of 0xDC (+0x14 the draw object) */
#define DRAW_LIST      0x805EA9A0u  /* frame_draw_list: u32 x 4800 (150 a slot) */
#define DRAW_COUNT     0x800619B2u  /* s16 draw_list_count */
#define DRAW_RECORDS   0x800619B0u  /* s16 draw_list_counts: the scene records handed out (start_graphics: 0) */
#define DRAW_CAP       4800
#define RECORDS_CAP    3372         /* 0x977A0 / 0xB8 (start_graphics) */
#define NEED_HEAP      0x6000u      /* 384 KB free at least (in 16s: the main mod's ANN_HEAP_NEED) */
#define NEED_RECORDS   520          /* a model takes about 72 (six-engine/work/patch_record_pool.py): his, with room */
#define NEED_DRAW      320          /* ... and about 47 draw objects (six-engine/work/spec.py) left for the scene's own four */
#define HIDE_FADE      0xB0         /* (step_fade_toward(0xFF, 0x10): frame 12 of 16; freed at 14, before the hand-over) */
#define FREE_AFTER     2            /* frames between hiding and freeing */
#define SETTLE_FRAMES  2            /* scene frames before a build may start */
#define SETTLE_MAX     300          /* ... and the most it waits for the scene's own four to load (10 s): then refused */
#define HANDS_LOADED   0x800484ECu  /* s32 hand_meshes_loaded (load_hand_meshes: 1; free_hand_meshes: 0) */
#define HAND_FILES     0x80048468u  /* u16 x 4: the hand pictures' files (palette = file, picture = file + 1) */
#define HAND_ENTRIES   0x804DD860u  /* 0x50 a slot: 4 entries of 0x14 (+4 length, +8, +0xC copy target, +0x10 kept) */
#define HAND_POOLS     0x804DC660u  /* 0x90 a slot: 4 triple pools of 0x24 (+0 u16 in use, +4 points) */
#define R_WANTED_ID    0x264u       /* s16 the Superstar wanted (step_actor_model_load) */
#define R_LOOKS        0x270u       /* his built looks (0x3F bytes) */
#define R_LOOKS_WANTED 0x2AFu       /* his wanted looks */
#define R_BUILT_SIZE   0x2EEu
#define R_WANTED_SIZE  0x2F0u

/* The checkpoints (the 45ccs codes) */
enum { CP_ACTIVE = 1, CP_SCENE = 2, CP_SETTLED = 3, CP_RESOURCES = 4, CP_DIAG = 5,
       CP_RECEIVED = 10, CP_QUEUED = 11, CP_CHECKED_ONLY = 12, CP_BAD = 13, CP_NO_HEAP = 14, CP_NO_ROOM = 15,
       CP_NO_STREAM = 16, CP_NEVER_SETTLED = 17, CP_CANCELLED = 18, CP_ABORTED = 19,
       CP_STREAM = 20, CP_SLOT = 22, CP_LOOKS = 24, CP_MOVES = 26, CP_TEX0 = 28, CP_TEX1 = 30, CP_HELD = 32,
       CP_POSE = 33, CP_DRAWN = 35, CP_HIDDEN = 50, CP_FREE = 52, CP_REBUILT = 54,
       CP_HANDS = 36, CP_HAND_PTRS = 38, CP_NO_HANDS = 39, CP_HANDS_FREE = 56,      /* (revision 2) */
       CP_TITLE = 60 };                                                              /* (milestone 4.6) */

enum { X_NONE = 0, X_QUEUED = 1, X_BUILDING = 2, X_HELD = 3, X_LIVE = 4, X_HIDDEN = 5 };
typedef struct { int on, leg, n, phase, run; s32 p[3 * MAX_POINTS], face; } XWalk;
typedef struct {
    int state, wait, step, level, built, drawn, pend, pend_level;
    s32 id, costume, records, place[4], pend_id, pend_costume, pend_place[4];
    u32 pool, bone_obj, buf_a, buf_b, hand_mask, hand_kept;
    XWalk walk;
} Extra;
static Extra extras[N_EXTRA];
static int diag_level, scene_noted, settled_noted, active_noted, scene_frames, unsettled, stage_seq;
#ifdef NMU_HOST_TEST
#define EXTRA_REC(k) (0x80320000u + 0x320u * (u32)(k))   /* (in the simulated memory) */
#else
static u32 extra_mem[N_EXTRA][0x318u / 4u + 2u];     /* their records (8-byte aligned: floats and words) */
#define EXTRA_REC(k) (((u32)&extra_mem[k][0] + 7u) & ~7u)
#endif

static u32 extra_rec(int a) {
    int k = a - FIRST_EXTRA;
    if (k < 0 || k >= N_EXTRA || extras[k].state != X_LIVE) return 0;
    return EXTRA_REC(k);
}
static u32 extra_word(int a) {
    int k = a - FIRST_EXTRA;
    if (k < 0 || k >= N_EXTRA || extras[k].state != X_LIVE) return 0;
    return (u32)extras[k].id | (u32)extras[k].costume << 12;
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
/* One checkpoint line (and flushed): the step cc, the wrestler s, the heap now */
static void note(int cc, int s) {
    u32 low, big;
    heap_walk(&low, &big);
    recomp_arcade_heap_note(low, 0xFFFFFFu - (u32)(45000 + 10 * cc + s) * 64u, big);
}
static void note_values(int cc, int s, u32 first, u32 largest) {
    recomp_arcade_heap_note(first * 64u, 0xFFFFFFu - (u32)(45000 + 10 * cc + s) * 64u, largest * 64u);
}
static void note_scene(void) {
    if (!active_noted) { active_noted = 1; note(CP_ACTIVE, 0); }
    if (!scene_noted) { scene_noted = 1; note(CP_SCENE, 0); }
}

/* The slot's animation stream as init_animation_streams sets one up */
static int stream_open(int slot, Extra* x) {
    u32 st = STREAMS + 0xC0u * (u32)slot;
    u32 a = func_800007D4(0x80u), b = a ? func_800007D4(0x80u) : 0;
    if (!a || !b) { if (a) func_8000093C(a); return 0; }
    x->buf_a = a; x->buf_b = b;
    MEM(u32, st + 8u) = a; MEM(u32, st + 0xCu) = b;
    MEM(u8, st) = 1; MEM(u8, st + 1u) = 0; MEM(u8, st + 2u) = 0; MEM(u8, st + 3u) = 0;
    MEM(s16, st + 4u) = -1; MEM(s16, st + 6u) = -1;
    for (u32 q = 0; q < 2; q++) {                      /* osCreateMesgQueue(st + 0x58 + 0x18 q, st + 0xB8 + 4 q, 1) */
        u32 m = st + 0x58u + 0x18u * q;
        MEM(u32, m) = 0; MEM(u32, m + 4u) = 0; MEM(s32, m + 8u) = 0; MEM(s32, m + 12u) = 0;
        MEM(s32, m + 16u) = 1; MEM(u32, m + 20u) = st + 0xB8u + 4u * q;
    }
    for (u32 k = 1; k < 8; k++) { MEM(s8, ROPE_ROPES + 8u * (u32)slot + k) = -1; MEM(s8, ROPE_SIDES + 8u * (u32)slot + k) = 0; }
    MEM(u8, BODY_CLASS + (u32)slot) = 1;
    return 1;
}
/* ... and closed: as free_animation_streams leaves it, when it is still his; his buffers are his either way */
static void stream_close(int slot, Extra* x) {
    u32 st = STREAMS + 0xC0u * (u32)slot;
    if (x->buf_a && MEM(u32, st + 8u) == x->buf_a && MEM(u32, st + 0xCu) == x->buf_b) {
        MEM(u32, st + 8u) = 0; MEM(u32, st + 0xCu) = 0; MEM(u8, st + 2u) = 0; MEM(u8, st + 3u) = 0;
        MEM(s16, st + 4u) = -1; MEM(s16, st + 6u) = -1;
        for (u32 q = 0; q < 2; q++) { MEM(s32, st + 0x58u + 0x18u * q + 8u) = 0; MEM(s32, st + 0x58u + 0x18u * q + 12u) = 0; }
    }
    if (x->buf_a) func_8000093C(x->buf_a);
    if (x->buf_b) func_8000093C(x->buf_b);
    x->buf_a = x->buf_b = 0;
}

/* (revision 2) The slot's hand entries and pools, as load_hand_meshes sets them up for the match's own slots */
static u32 hand_entry(int slot, u32 i) { return HAND_ENTRIES + 0x50u * (u32)slot + 0x14u * i; }
static u32 hand_pool(int slot, u32 i) { return HAND_POOLS + 0x90u * (u32)slot + 0x24u * i; }
/* All that keep_hand_pictures and hands_frame use for the slot is there (or the hand meshes are not loaded: unused) */
static int hands_ready(int slot) {
    if (MEM(s32, HANDS_LOADED) == 0) return 1;
    for (u32 i = 0; i < 4; i++) {
        u32 e = hand_entry(slot, i);
        if (MEM(s32, e + 4u) == 0 || MEM(u32, e + 0xCu) == 0 || MEM(u32, e + 0x10u) == 0) return 0;
        if (MEM(u16, hand_pool(slot, i)) == 0) return 0;
    }
    return 1;
}
static int hands_open(int slot, Extra* x) {
    x->hand_mask = 0;
    if (MEM(s32, HANDS_LOADED) == 0) return 1;
    for (u32 i = 0; i < 4; i++) {
        u32 e = hand_entry(slot, i);
        if (MEM(s32, e + 4u) == 0) {                         /* (free_three_buffers' "in use") */
            u32 file = MEM(u16, HAND_FILES + 2u * i);
            func_8000D688(e, (s16)(file + 1u), (s16)file);
            x->hand_mask |= 1u << i;
        }
        if (MEM(u16, hand_pool(slot, i)) == 0) { func_8000DDA4(hand_pool(slot, i)); x->hand_mask |= 0x10u << i; }
    }
    x->hand_kept = MEM(u32, hand_entry(slot, 0) + 0x10u);
    return hands_ready(slot);
}
/* ... and freed: only the ones step 1b set up, and only while entry 0 is still the one it set up */
static void hands_close(int slot, Extra* x) {
    u32 m = x->hand_mask;
    x->hand_mask = 0;
    if (!m || MEM(u32, hand_entry(slot, 0) + 0x10u) != x->hand_kept) return;
    note(CP_HANDS_FREE, slot);
    for (u32 i = 0; i < 4; i++) {
        if (m & (1u << i)) func_8000DD30(hand_entry(slot, i));
        if (m & (0x10u << i)) func_8000DE40(hand_pool(slot, i));
    }
    note(CP_HANDS_FREE + 1, slot);
}
/* A pointer for a checkpoint line: its address / 1024 (the line's "KB" figure x 1024 = the address) */
static u32 kb_of(u32 p) { return p >> 10; }

/* The slot still holds his model of this frame set-up */
static int same_build(int slot, const Extra* x) {
    u32 obj = MEM(u32, MODEL_BONES + 0x1810u * (u32)slot + 0xDCu + 0x14u);
    if (MEM(u32, POOLS + 0x10u * (u32)slot) != x->pool || !x->pool) return 0;
    if (MEM(s16, DRAW_RECORDS) < x->records || obj != x->bone_obj || !obj) return 0;
    s32 n = MEM(s16, DRAW_COUNT);
    for (s32 i = 0; i < n && i < DRAW_CAP; i++) if (MEM(u32, DRAW_LIST + 4u * (u32)i) == obj) return 1;
    return 0;
}
/* The slot's build as step 2 left it (to free it later only if it is still that one) */
static void keep_build(int slot, Extra* x) {
    x->pool = MEM(u32, POOLS + 0x10u * (u32)slot);
    x->bone_obj = MEM(u32, MODEL_BONES + 0x1810u * (u32)slot + 0xDCu + 0x14u);
    x->records = MEM(s16, DRAW_RECORDS);
}

static s32 scene_value(int v) { return (s16)MEM(u16, SCENE_ANIMS + 4u * (u32)v); }
/* His own animation: standing, or walking / running (scene animations 2, 10, 22) */
static s32 extra_base(int a) {
    const Extra* x = &extras[a - FIRST_EXTRA];
    return scene_value(x->walk.on && x->walk.phase == 1 ? (x->walk.run ? RUN : 10) : STAND);
}

/* Hidden: shown or not, his model off the screen; freed FREE_AFTER frames later (a build never made: given back now) */
static void extra_hide(int k) {
    Extra* x = &extras[k];
    int slot = FIRST_EXTRA + k;
    if (x->state == X_NONE || x->state == X_HIDDEN) return;
    anims[slot].on = 0;
    x->walk.on = 0;
    if (x->state == X_QUEUED || x->state == X_BUILDING) note(CP_CANCELLED, slot);
    if (!x->built) {                                          /* (nothing built: only his stream and hands, if made) */
        hands_close(slot, x);
        stream_close(slot, x);
        x->state = X_NONE;
        return;
    }
    MEM(s32, EXTRA_REC(k) + R_DRAW) = 0x80;
    func_80014E44(slot, 0x80);
    if (x->state == X_LIVE) note(CP_HIDDEN, slot);
    x->state = X_HIDDEN;
    x->wait = FREE_AFTER;
}
/* Queued: built from the next settled frame on (extras_build) */
static void extra_queue(int k, s32 id, s32 costume, const s32* place, int level) {
    Extra* x = &extras[k];
    x->id = id; x->costume = costume;
    for (int i = 0; i < 4; i++) x->place[i] = place[i];
    x->level = level;
    x->step = 1;
    x->built = x->drawn = x->pend = 0;
    x->buf_a = x->buf_b = 0;
    x->hand_mask = 0;
    x->walk.on = 0;
    x->state = X_QUEUED;
    note(CP_QUEUED, FIRST_EXTRA + k);
}

/* A step's result not as it should be: what was made goes, as a hidden one does; the scene plays on with its four */
static void extra_abort(int k) {
    Extra* x = &extras[k];
    note(CP_ABORTED, FIRST_EXTRA + k);
    x->state = X_HELD;                                        /* (so that extra_hide takes it without a "cancelled") */
    extra_hide(k);
}
static void extra_free(int k) {
    Extra* x = &extras[k];
    int slot = FIRST_EXTRA + k;
    if (same_build(slot, x)) {
        note(CP_FREE, slot);
        func_80014678(slot);
        MEM(s8, SLOT_LOADED + (u32)slot) = 0;
        stream_close(slot, x);
        hands_close(slot, x);
        note(CP_FREE + 1, slot);
    } else {
        stream_close(slot, x);
        hands_close(slot, x);
        note(CP_REBUILT, slot);
    }
    x->state = X_NONE;
    x->built = 0;
    if (x->pend) extra_queue(k, x->pend_id, x->pend_costume, x->pend_place, x->pend_level);   /* (the next one asked for) */
}

/* One frame of the game's own pose on him: pose_and_light_scene_actor(slot), its record base pointed so that his slot's
 * record is his own */
static void extra_pose(int a) {
    u32 r = extra_rec(a), base = MEM(u32, ACTORS);
    if (!r) return;
    MEM(u32, ACTORS) = r - 0x318u * (u32)a;
    func_800E6274(a, 0);
    MEM(u32, ACTORS) = base;
}

/* Where an EXTRA puts him (a facing 1000-1007: toward that wrestler) */
static void extra_place(int a, u32 r, const s32* p) {
    s32 f;
    MEM(float, r + A_X) = (float)p[0]; MEM(float, r + A_X + 4u) = (float)p[1]; MEM(float, r + A_X + 8u) = (float)p[2];
    if (goal_of(a, p[3], &f)) MEM(s32, r + A_FACING) = f;
}

/* EXTRA: wrestler 4-7 comes (a Superstar), moves (-1) or goes (0). A new one is only checked and queued here: the
 * build runs later, a step a frame (extras_build). */
static void extra_set(const Block* b) {
    s32 a = b->v[0], id = b->v[1], costume = b->v[2];
    int k = (int)a - FIRST_EXTRA, slot = (int)a;
    note_scene();
    if (a < FIRST_EXTRA || a >= N_ACTORS || id < -1 || id > 0xFFF || costume < 0 || costume > 3) {
        note(CP_BAD, a >= FIRST_EXTRA && a < N_ACTORS ? slot : 0);
        return;
    }
    Extra* x = &extras[k];
    u32 r;
    if (id == 0) { x->pend = 0; extra_hide(k); return; }
    if ((x->state == X_QUEUED || x->state == X_BUILDING) && (id == -1 || (id == x->id && costume == x->costume))) {
        for (int i = 0; i < 4; i++) x->place[i] = b->v[3 + i];   /* (not shown yet: where he will be) */
        return;
    }
    if (x->state == X_HIDDEN && (id == -1 || (id == x->id && costume == x->costume)) && same_build(slot, x) && x->drawn) {
        x->state = X_LIVE;                                    /* (hidden by a place, not freed yet: back) */
        MEM(s32, EXTRA_REC(k) + R_DRAW) = 4;
    }
    if (x->state == X_LIVE && (id == -1 || (id == x->id && costume == x->costume))) {   /* moved */
        r = extra_rec(slot);
        x->walk.on = 0;
        extra_place(slot, r, &b->v[3]);
        return;
    }
    if (id == -1) return;                                     /* (-1 with nobody there) */
    note(CP_RECEIVED, slot);
    if (diag_level == 1) { note(CP_CHECKED_ONLY, slot); return; }
    if (x->state == X_HIDDEN) {                               /* (the last one still going: this one after him) */
        x->pend = 1; x->pend_id = id; x->pend_costume = costume; x->pend_level = diag_level;
        for (int i = 0; i < 4; i++) x->pend_place[i] = b->v[3 + i];
        return;
    }
    if (x->state != X_NONE) { note(CP_BAD, slot); return; }   /* (another one there: ignored) */
    extra_queue(k, id, costume, &b->v[3], diag_level);
}

/* DIAG: the level for the EXTRAs that follow in this scene */
static void diag_set(const Block* b) {
    if (b->v[0] < 0 || b->v[0] > 2) return;
    note_scene();
    diag_level = (int)b->v[0];
    note(CP_DIAG, diag_level);
}

/* The scene's own four are loaded: each record's countdown out, loaded = wanted, and no load step this frame */
static int scene_settled(void) {
    u32 base = MEM(u32, ACTORS);
    if (base < 0x80000000u || base >= 0xA0000000u || MEM(s32, LOAD_LOCK) != 0) return 0;
    for (u32 a = 0; a < 4; a++) {
        u32 r = base + 0x318u * a;
        if (MEM(s16, r + R_LOADING) != 0 || MEM(s16, r + R_WANTED_ID) != MEM(s16, r + R_LOADED)) return 0;
    }
    return 1;
}

/* The slot is free for him: no model there (no mesh pool) */
static int slot_free(int slot) { return MEM(u32, POOLS + 0x10u * (u32)slot) == 0; }   /* (free_mesh_pool: 0) */

/* His record, as allocate_scene_actors resets one, then as the scene loader sets one up for a Superstar */
static void record_set_up(int k) {
    Extra* x = &extras[k];
    u32 r = EXTRA_REC(k);
    for (u32 o = 0; o < 0x318u; o += 4u) MEM(u32, r + o) = 0;
    for (u32 o = 0x270u; o < 0x2EEu; o++) MEM(u8, r + o) = 0xFF;
    MEM(u8, r + 0x2ACu) = 0; MEM(u8, r + 0x2EBu) = 0;
    MEM(s16, r + R_WANTED) = -1;
    MEM(s16, r + R_WANTED_ID) = MEM(s16, r + R_LOADED) = MEM(s16, r + 0x268u) = (s16)x->id;   /* wanted, loaded, the mode's */
    MEM(s16, r + 0x26Au) = MEM(s16, r + 0x26Eu) = MEM(s16, r + 0x26Cu) = (s16)x->costume;    /* item flags, costume */
    MEM(s32, r + R_DRAW) = 0x80;
}

/* One build step of the one wrestler being built, on a frame when the scene is settled */
static void extras_build(void) {
    int k;
    for (k = 0; k < N_EXTRA; k++) if (extras[k].state == X_BUILDING) break;
    if (k == N_EXTRA) for (k = 0; k < N_EXTRA; k++) if (extras[k].state == X_QUEUED) break;
    if (k == N_EXTRA) return;
    Extra* x = &extras[k];
    int slot = FIRST_EXTRA + k;
    u32 r = EXTRA_REC(k), low, big;
    if (scene_frames < SETTLE_FRAMES || !scene_settled()) {
        if (++unsettled >= SETTLE_MAX && x->state == X_QUEUED) { note(CP_NEVER_SETTLED, slot); x->state = X_NONE; unsettled = 0; }
        return;
    }
    unsettled = 0;
    if (!settled_noted) { settled_noted = 1; note(CP_SETTLED, 0); }
    switch (x->step) {
    case 1:                                                   /* his stream */
        note_values(CP_RESOURCES, slot, (u32)MEM(s16, DRAW_RECORDS), (u32)MEM(s16, DRAW_COUNT));
        heap_walk(&low, &big);
        if (low < NEED_HEAP) { note(CP_NO_HEAP, slot); x->state = X_NONE; return; }
        if (MEM(s16, DRAW_RECORDS) + NEED_RECORDS > RECORDS_CAP || MEM(s16, DRAW_COUNT) + NEED_DRAW > DRAW_CAP) {
            note(CP_NO_ROOM, slot); x->state = X_NONE; return;
        }
        if (!slot_free(slot)) { note(CP_BAD, slot); x->state = X_NONE; return; }
        x->state = X_BUILDING;
        note(CP_STREAM, slot);
        if (!stream_open(slot, x)) { note(CP_NO_STREAM, slot); x->state = X_NONE; return; }
        note(CP_STREAM + 1, slot);
        break;
    case 2: {                                                 /* (revision 2) his slot's hand pictures (step 1b) */
        heap_walk(&low, &big);
        if (low < NEED_HEAP) { note(CP_NO_HEAP, slot); stream_close(slot, x); x->state = X_NONE; return; }
        note(CP_HANDS, slot);
        int ok = hands_open(slot, x);
        note(CP_HANDS + 1, slot);
        note_values(CP_HAND_PTRS, slot, kb_of(MEM(u32, hand_entry(slot, 0) + 0x10u)), kb_of(MEM(u32, hand_pool(slot, 0) + 4u)));
        if (!ok) { note(CP_NO_HANDS, slot); hands_close(slot, x); stream_close(slot, x); x->state = X_NONE; return; }
        break;
    }
    case 3:                                                   /* his model slot: the front end's own set-up of one */
        heap_walk(&low, &big);
        if (low < NEED_HEAP) { note(CP_NO_HEAP, slot); hands_close(slot, x); stream_close(slot, x); x->state = X_NONE; return; }
        if (!hands_ready(slot)) { note(CP_NO_HANDS, slot); hands_close(slot, x); stream_close(slot, x); x->state = X_NONE; return; }
        note(CP_SLOT, slot);
        func_800140B4(slot, 0, 0);
        func_80014E44(slot, 0x80);
        x->built = 1;
        keep_build(slot, x);
        note(CP_SLOT + 1, slot);
        if (!x->pool || !x->bone_obj) { extra_abort(k); return; }
        break;
    case 4: {                                                 /* his looks and model: the scene loader's calls */
        record_set_up(k);
        note(CP_LOOKS, slot);
        func_8001AC44(func_8000A900(x->id, x->costume), r + R_LOOKS_WANTED);
        MEM(s16, r + R_WANTED_SIZE) = (s16)func_8000AA24(x->id, x->costume);
        func_800E65E8(r, 1);
        MEM(s16, r + R_BUILT_SIZE) = MEM(s16, r + R_WANTED_SIZE);
        func_80014E44(slot, 0x80);
        MEM(s8, AREA_CHANGE) = 0;
        func_800148F0(slot, r + R_LOOKS, MEM(s16, r + R_BUILT_SIZE));
        func_80017148(slot, x->id);
        keep_build(slot, x);
        note(CP_LOOKS + 1, slot);
        if (!x->pool || !x->bone_obj) { extra_abort(k); return; }
        break;
    }
    case 5:
        note(CP_MOVES, slot);
        func_800E7C18(r);                                     /* his moves: his record's table of animations */
        note(CP_MOVES + 1, slot);
        break;
    case 6:
        note(CP_TEX0, slot);
        func_80014D7C(slot, 0);
        note(CP_TEX0 + 1, slot);
        break;
    case 7:
        if (!hands_ready(slot)) { note(CP_NO_HANDS, slot); extra_abort(k); return; }   /* (keep_hand_pictures again) */
        note(CP_TEX1, slot);
        func_80014D7C(slot, 1);
        keep_build(slot, x);
        note(CP_TEX1 + 1, slot);
        if (x->level == 2) { x->state = X_HELD; note(CP_HELD, slot); return; }
        break;
    default: {                                                /* shown: placed, his animation, the first pose */
        extra_place(slot, r, x->place);
        MEM(s16, r + 0x300u) = 2;                             /* anim_change 2 (the driver's flags: the scene's) */
        MEM(s16, r + 0x30Cu) = 1;                             /* light him (pose_and_light_scene_actor, once) */
        s32 v = scene_value(STAND);
        MEM(s16, r + R_ANIMATION) = (s16)v; MEM(s16, r + R_WANTED) = (s16)v;
        MEM(s16, r + R_ANIM_FILE) = (s16)func_800E609C(r, v);
        MEM(u16, r + R_LAST_FILE) = (u16)MEM(s16, r + R_ANIM_FILE);
        MEM(s32, r + R_DRAW) = 4;                             /* built and shown */
        x->state = X_LIVE;
        note(CP_POSE, slot);
        extra_pose(slot);
        note(CP_POSE + 1, slot);
        return;
    }
    }
    x->step++;
}

static void extra_walk_off(int a) { int k = a - FIRST_EXTRA; if (k >= 0 && k < N_EXTRA) extras[k].walk.on = 0; }
/* A place command: the scene's own wrestlers leave the screen, and so do the extra ones on it (an EXTRA right after it,
 * before he is freed, brings him back) */
static void extras_off(void) { for (int k = 0; k < N_EXTRA; k++) if (extras[k].state == X_LIVE) extra_hide(k); }

/* XWALK: wrestler 4-7 walks or runs through the points, then turns */
static void extra_walk(const Block* b) {
    s32 a = b->v[0];
    if (a < FIRST_EXTRA || a >= N_ACTORS || (b->v[1] != 0 && b->v[1] != 1) || !extra_rec((int)a)) return;
    XWalk* w = &extras[a - FIRST_EXTRA].walk;
    w->n = (b->n - 3) / 3;
    for (int k = 0; k < 3 * w->n; k++) w->p[k] = b->v[2 + k];
    w->face = b->v[b->n - 1];
    w->run = b->v[1] == 1;
    w->leg = 0;
    w->phase = 0;
    w->on = 1;
    anims[a].on = 0;                                          /* (a walk ends an ANIM) */
}
static void walk_step(int a, u32 r, XWalk* w) {
    float x = MEM(float, r + A_X), y = MEM(float, r + A_X + 4u), z = MEM(float, r + A_X + 8u);
    s32 f = MEM(s32, r + A_FACING) & 4095, g;
    float speed = w->run ? 12.0f : 4.0f;
    for (int guard = 0; guard < MAX_POINTS + 2 && w->leg < w->n && w->phase < 2; guard++) {
        float px = (float)w->p[3 * w->leg], py = (float)w->p[3 * w->leg + 1], pz = (float)w->p[3 * w->leg + 2];
        float dx = px - x, dz = pz - z, d = cam_sqrt(dx * dx + dz * dz);
        if (d < 1.0f) { w->leg++; w->phase = 0; continue; }
        s32 h = units_toward(dx, dz);
        if (w->phase == 0 || (d < speed * 3.0f && units_apart(f, h) > SET_OFF)) {
            if (units_apart(f, h) <= (d < speed * 6.0f ? SET_OFF : LAST_LEG)) w->phase = 1;
            else { w->phase = 0; MEM(s32, r + A_FACING) = turn_toward(f, h, TURN_STEP); return; }
        }
        s32 f2 = turn_toward(f, h, WALK_TURN);
        if (d <= speed) {
            x = px; y = py; z = pz;
            w->leg++;
            if (w->leg < w->n) {
                float qx = (float)w->p[3 * w->leg] - x, qz = (float)w->p[3 * w->leg + 2] - z;
                if (qx * qx + qz * qz >= 1.0f && units_apart(f2, units_toward(qx, qz)) > SHARP) w->phase = 0;
            }
        } else {
            x += speed * sin_units(f2); z += speed * cos_units(f2); y += (py - y) * (speed / d);
        }
        MEM(float, r + A_X) = x; MEM(float, r + A_X + 4u) = y; MEM(float, r + A_X + 8u) = z;
        MEM(s32, r + A_FACING) = f2;
        return;
    }
    w->phase = 2;                                             /* there: the facing asked for */
    if (w->face == -1 || !goal_of(a, w->face, &g)) g = f;
    MEM(s32, r + A_FACING) = turn_toward(f, g, TURN_STEP);
    if (f == g) w->on = 0;
}

/* Each frame of a scene: the extra wrestlers' walks (move: the scene's commands run), their own animation when this
 * add-on plays none on them, and the game's pose; the frame after his first pose, a checkpoint (that frame was drawn) */
static void tick_extras(int move) {
    for (int k = 0; k < N_EXTRA; k++) {
        int a = FIRST_EXTRA + k;
        u32 r = extra_rec(a);
        if (!r) continue;
        if (!extras[k].drawn) { extras[k].drawn = 1; note(CP_DRAWN, a); }
        if (move && extras[k].walk.on) walk_step(a, r, &extras[k].walk);
        s32 v = extra_base(a);
        if (!anims[a].on && MEM(s16, r + R_ANIMATION) != (s16)v) begin(a, r, v, 0);
        extra_pose(a);
    }
}

/* A new scene's set-up (its first frame): nothing of the last scene's extra wrestlers stays */
static void extras_new_scene(void) {
    if (!active_noted) { active_noted = 1; note(CP_ACTIVE, 0); }
    for (int k = 0; k < N_EXTRA; k++) { extras[k].pend = 0; extra_hide(k); }
    diag_level = 0;
    scene_noted = settled_noted = 0;
    scene_frames = unsettled = 0;
}

/* Each front-end frame, first: an extra wrestler goes when the scene does (its fade-out past HIDE_FADE, the front end
 * elsewhere); one not built yet is cancelled; a hidden one is freed FREE_AFTER frames later */
static void extras_lifecycle(s32 seq) {
    int ending = (seq >= 0x2C && seq <= 0x2E && MEM(s32, SCREEN_FADE) >= HIDE_FADE) || seq < 0x29 || seq > 0x2E;
    for (int k = 0; k < N_EXTRA; k++) {
        Extra* x = &extras[k];
        if (x->state == X_HIDDEN) { if (--x->wait <= 0) { if (ending) x->pend = 0; extra_free(k); } }
        else if (x->state != X_NONE && ending) { x->pend = 0; extra_hide(k); }
    }
}

/* ---- Championship captions (milestone 4.6) ---------------------------------------------------------------------
 * The game's entrance caption (draw_entrance_caption_texts, lifted.cpp:118904) draws a line over the name only in a
 * title match (title_on_the_line >= 0): the text 0x801254F0[carried_belt] -- in Story Mode (menu context 8) the entrant's
 * entry in the belt carriers (carried_belt, lifted.cpp:118855); otherwise his nickname. A story scene has no title on the
 * line (-1), so the caption shows only the name and the nickname. For a wrestler BELT gave a title, while his caption
 * is up in his own entrance (front_end_sequence 0x2B, entrant_word & 0xFF: its timer), this hook -- the last game code
 * before the frame's entrance step (play_scene_script case 43) -- lends the title to title_on_the_line and, when the
 * carriers would not give it, to the first carrier entry; the next frame's first hook (run_scene_overlay_frame, before
 * anything else of the game runs) puts both back. In between run only the entrance step, the rest of the frame and its
 * drawing; of the code that reads the title (lifted.cpp: carried_belt, reset_entrance_sequence, set_entrant_belt_flags,
 * set_actor_belt and the match / menu code) only carried_belt runs there: the entrance can end only once its white-out
 * is done (save_screen_kind | 1, lifted.cpp:130634-130640: step_fade_toward(0xFF, 0x10)), and the lending stops before
 * that (the next scene command, perhaps another entrance and its reset_entrance_sequence, runs in that frame). Nothing
 * is written to the save, the titles' records or the match. */
#define TITLE_LINE   0x8055072Cu  /* s32 title_on_the_line: the title at stake, -1 none (set_up_story_match) */
#define MENU_CTX     0x800A9578u  /* s8 menu_context: 8 Story */
#define ENTRANT_WORD 0x80106260u  /* s32 entrant_word: >> 8 the caption's entrant slot, & 0xFF its timer */
#define SAVE_KIND    0x800A10D4u  /* s32 save_screen_kind: the entrance step's end (odd: over) */
#define SLOT_MEN     0x8053BCA0u  /* s32 match_slot_superstars x 4 (start_scene_entrance: the cast word & 0xFFF) */
#define SLOT_LOOKS   0x8054B840u  /* s32 match_slot_costumes x 4 (the cast word >> 12 & 3) */
#define CARRIER_MEN  0x800A9984u  /* s16 belt_carrier_superstars x 4 (set_belt_carrier) */
#define CARRIER_LOOK 0x80097EB8u  /* u8 belt_carrier_costumes x 4 */
#define CARRIER_TTL  0x80091CB5u  /* s8 belt_carrier_titles x 4 */
#define WHITE_NEAR   0xDF         /* screen_fade from here: the white-out may end the entrance this frame or the next */
static int title_lent;                                  /* 1: title_on_the_line lent; 2: also carrier entry 0 */
static s32 lent_line;
static s16 lent_man;
static u8 lent_look;
static s8 lent_ttl;

static void title_put_back(void) {
    if (!title_lent) return;
    if (title_lent & 2) {
        MEM(s16, CARRIER_MEN) = lent_man; MEM(u8, CARRIER_LOOK) = lent_look; MEM(s8, CARRIER_TTL) = lent_ttl;
    }
    MEM(s32, TITLE_LINE) = lent_line;
    title_lent = 0;
}

/* What carried_belt gives (id, look) in Story Mode now: his carrier entry's title, or -1 */
static s32 carrier_title(s32 id, s32 look) {
    for (u32 i = 0; i < 4; i++) {
        s32 t = MEM(s8, CARRIER_TTL + i);
        if (t >= 0 && MEM(u16, CARRIER_MEN + 2u * i) == (u16)id && MEM(u8, CARRIER_LOOK + i) == (u8)look) return t;
    }
    return -1;
}

static void title_lend(void) {
    s32 ew = MEM(s32, ENTRANT_WORD), kind = MEM(s32, SAVE_KIND);
    if (!(ew & 0xFF) || MEM(s8, MENU_CTX) != 8 || (kind & 1) || (kind != 0 && MEM(s32, SCREEN_FADE) >= WHITE_NEAR)) return;
    s32 slot = ew >> 8;
    if (slot < 0 || slot > 3) return;
    s32 id = MEM(s32, SLOT_MEN + 4u * (u32)slot), look = MEM(s32, SLOT_LOOKS + 4u * (u32)slot);
    if (look < 0 || look > 3) return;
    for (int a = 0; a < 4; a++) {
        u16 c = MEM(u16, CAST + 2u * (u32)a);
        s32 t = title_of[a];
        if (t < 0 || (s32)(c & 0xFFFu) != id || (s32)((c >> 12) & 3u) != look) continue;
        lent_line = MEM(s32, TITLE_LINE);
        MEM(s32, TITLE_LINE) = t;
        title_lent = 1;
        if (carrier_title(id, look) != t) {
            lent_man = MEM(s16, CARRIER_MEN); lent_look = MEM(u8, CARRIER_LOOK); lent_ttl = MEM(s8, CARRIER_TTL);
            MEM(s16, CARRIER_MEN) = (s16)id; MEM(u8, CARRIER_LOOK) = (u8)look; MEM(s8, CARRIER_TTL) = (s8)t;
            title_lent = 3;
        }
        if (!(title_noted & (1 << a))) { title_noted |= 1 << a; note(CP_TITLE, a); }
        return;
    }
}

RECOMP_HOOK("func_80106AB0") void nmu_on_overlay_frame(void) {
    restore_marks();
    title_put_back();                                   /* (M4.6) before anything else of the frame */
    s32 seq = MEM(s32, FE_SEQ);
    if ((seq == 0x2E || seq == 0x29) && (own_theme || theme_next >= 0))
        stop_player(seq == 0x2E ? 30 : 0);      /* the scene fades out, or a new one: a theme this add-on started stops */
    if (seq == 0x2E || seq == 0x29) sound_reset();
    if (seq != 0x2E && (seq < 0x29 || seq > 0x2B)) anims_reset();   /* (M4 revision 2) no story scene: nothing held */
    extras_lifecycle(seq);                                           /* (M4.5) */
    if (seq < 0x29 || seq > 0x2E) titles_reset();                    /* (M4.6) no story scene: no titles */
}

/* update_scene_view, once a frame in a story scene, before frame_scene_shot and before the frame's wait_scene_command
 * and commands (also play_scene_script's entrance step). */
RECOMP_HOOK("func_8010DD38") void nmu_on_scene_stage(s32 a0) {
    (void)a0;
    restore_marks();
    title_put_back();
    s32 seq = MEM(s32, FE_SEQ), was = stage_seq;
    stage_seq = seq;
    if (seq == 0x2E) {                                   /* (M4 revision 2) the scene's fade-out: a held animation */
        keep_anims();                                    /* stays to the end; the cast's belt bytes go back */
        belts_put_back();
        titles_reset();                                  /* (M4.6) */
        tick_extras(0);                                  /* (M4.5: the extra ones still drawn till they go) */
        return;
    }
    if (seq < 0x29 || seq > 0x2B) return;
    if (MEM(s16, SKIPPED) != 0) { tick_extras(0); return; }
    if (seq == 0x2B) title_lend();                       /* (M4.6) a caption up in an entrance: its title */
    if (seq == 0x29) {                                   /* a scene's set-up: nothing under way from the last one */
        move.kind = 0;
        for (int a = 0; a < 4; a++) walkers[a].cmd = -1;
        music_seen = -1;
        anims_reset();
        belt_kept_mask = 0;                              /* (the set-up writes the new cast's belt bytes) */
        if (was != 0x29) { extras_new_scene(); titles_reset(); }   /* (M4.5 revision 1; M4.6) */
    }
    tick_crowd();
    keep_mix();
    if (seq == 0x2A) tick_later();
    s32 pos = MEM(s16, SCRIPT_POS);
    if (pos < 0) return;
    s32 start = script_start(pos);
    if (seq != 0x2B) {
        if (!take_shot(pos)) move_camera(0);
        steer_walks(pos, start);
        play_music(seq == 0x29 ? start : pos);
        if (seq == 0x2A) keep_anims();
    }
    tick_extras(seq == 0x2A);                            /* (M4.5) */
    if (seq == 0x2A) { scene_frames++; extras_build(); } /* (M4.5 revision 1: a build step, when the scene is settled) */
    prepare_run(pos, start);
}
