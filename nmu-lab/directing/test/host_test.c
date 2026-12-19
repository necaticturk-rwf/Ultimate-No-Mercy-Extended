/* host_test.c: the add-on's own code (src/nmu_directing.c, built with NMU_HOST_TEST) on a simulated memory, driven by a
 * model of a story scene's frames (lifted.cpp), frame by frame:
 *
 *   the scene overlay's frame (func_80106AB0: the add-on's first hook);
 *   play_scene_script: update_scene_view (build_pending_scene_stage: the add-on's second hook; then frame_scene_shot),
 *     wait_scene_command (a wrestler's walk wait: his walk state 0x80106450, lifted.cpp:137185-137205; a frame count;
 *     a speech bubble: "A" after a while), then run_scene_commands (put_scene_slot_on_mark reads the scene marks);
 *   the scene wrestlers' update (update_story_scene_actor -> place_or_walk_scene_actor / walk_scene_actor_to_target,
 *     lifted.cpp:177249-177342 and 177552-177570, ported here line by line: speeds, turns, the step's direction).
 *
 * Where the wrestlers' update falls in the frame isn't known from play_scene_script; "O 1" puts it first, "O 0" (the
 * default) last: the checks run both. Static check only: it shows what the add-on does with real compiler output, not
 * how the game looks.
 *
 *   host_test COMMANDS_FILE   lines "C <hex word> <flags>" (flags: 1 entrance animation, 2 walk animation),
 *                             "O <0|1>" (the order above), "D <frames>" (a speech bubble's A: 90 frames after it opens),
 *                             then "S <start>" for each scene to play. Prints the trace (see check.py):
 *     SCENE, PLACE, SHOT, END, NOTE   the events check.py's model of the rules predicts
 *     LIVE a x y z f                  wrestler a's place just before a PLACE of him (what a "live" placement must keep)
 *     F frame a x y z f anim state    each frame, each wrestler on screen, after the frame
 *     C frame ex ey ez lx ly lz       each frame the add-on wrote the camera: its eye and look point, in mark space
 *     DONE frame a x y z f            a walk command's wait ended (there and facing)
 *     MUS frame what a b c            (milestone 3) a call the add-on made: "media" recomp_arcade_entrance_media(a, b, c),
 *                                     "song" func_8000AAF4(a, b), "play" func_80017C64(a, b, c)
 *     SONG frame v                    scene_song after the add-on's hook, when it changed
 *     SND frame cue c h               (milestone 3.1) play_crowd_cue(c), its sound now under handle h
 *     SND frame vol h v               set_sound_volume(h, v)
 *     SND frame music h               the game's song (scene_song) now plays under handle h (0: none)
 *     SND frame loop h                the crowd's loop: handle h at the scene's start (level 128)
 *     RUN frame pos                   run_scene_commands starts at pos this frame
 *     CUT frame                       a place command ran this frame (the frame's camera is the last place's)
 *   "N <slot> <hex>": the scene's cast word for slot (text_cast_names); "T <id>": Superstar id has a theme file.
 *
 * Milestone 4: the scene's animation choice and its loop (show_scene_cast -> scene_cast_values before the add-on's stage
 * hook; update_story_scene_actor / start_actor_animation and pose_and_light_scene_actor after the commands: a new value
 * starts at frame 0, an actor command restarts his animation, a frame past the length goes back to 0), and a stand-in
 * animation driver (func_80012130) that puts 20 bones per wrestler from made-up poses: stock animations stand still at
 * his place; the files the demos play (Stunner 0x37EE / 0x37EF, get-up 0x2F79, climb in 0x2F5A; R3: clothesline 0x3445 / 0x3447, the lying man's hits 0x3265-0x326A) travel, sit and lie down. "P 0|1": a
 * two-man move's files share one origin (0) or each sits at its own man (1); "H 0|1": which side a facing turns a pose's
 * left and right to. "K 1": print the bodies. The poses are made up: this checks what the add-on does with bones, not
 * what the game's animations look like.
 *     B frame a x z                   wrestler a's body (his bones' middle) after the frame's draw
 *     OV frame a on value end         the add-on's animation for wrestler a changed (after its stage hook); end as
 *                                     ANIM's (0 loops, 1-9 plays then holds, -1 to -9 plays then gives his own back)
 *     COST frame a word               scene_men_costumes[a] changed (after the stage hook)
 *     BELT frame a b                  set_belt_model(a, a, b)
 * M4 revision 2: the scene's own animation values 1-60 as files 0x4400 + value (standing, 60 frames); the climb in
 * (0x2F5A) 40 frames, as measured in the M4R recording; after the scene's commands its fade-out (sequence 0x2E, 16
 * frames: update_scene_view each frame), then a sequence of no story scene (0x2C).
 *     ENT frame a byte                the game's own entrance of wrestler a starts: his cast belt byte (story_cast_belts)
 *     Z frame a animation frame len   each fade-out frame, each wrestler on screen, after the draw
 *     CBEND a byte                    the cast belt bytes after the scene (the set-up's 0 each)
 * Milestone 4.5: the extra wrestlers' game calls (build_slot_model, free_model_slot, show_model_whole, load_actor_moveset,
 * pose_and_light_scene_actor, heap_alloc / heap_free, the heap note) on a model of their state: a build adds 47 draw
 * objects and 72 scene records, the heap is one free block ("L units" sets its size); the scene's animation values 1-60
 * are 0x4400 + value; the fade-out raises screen_fade 0x10 a frame (step_fade_toward(0xFF, 0x10)), and the front end
 * hands over after its 16th frame.
 *     XBUILD frame slot id costume    build_slot_model                XFREE frame slot     free_model_slot
 *     XMOVES frame slot               load_actor_moveset              XHEAP frame code slot  the add-on's heap note
 *     XF frame a x y z f animation    pose_and_light_scene_actor on wrestler 4-7 (his place as posed)
 *     XLEFT a state                   an extra wrestler not gone when the front end hands over (a leak)
 *     XEND allocations loaded         after the scene: the heap blocks still out, the slots 4-7 still loaded
 *     XHANDS frame slot               (M4.5R2) set_entry_picture on the slot's first hand entry (step 1b)
 *     BAD ...                         anything a rule of the game's calls forbids
 * Milestone 4.6: the game's own entrance of a wrestler as start_scene_entrance sets it up (his match slot 0 from the cast
 * word, the belt carriers from his cast belt byte: set_belt_carrier, belt 0 becoming 7 for Superstar 2), then its
 * caption (step 5: entrant_word's timer from its 6th frame, 4 a frame up to 0x50; from its 44th frame the white-out,
 * save_screen_kind 2 and screen_fade 0x10 a frame, the step over (| 1) at 0xFF), each frame after the add-on's stage
 * hook; the caption's line over the name as draw_entrance_caption_texts / carried_belt pick it (title_on_the_line,
 * menu context 8, the carriers, the texts 0x801254F0: 0xF11B-0xF121, then 0 and 0xF5E7). Story Mode's state at the
 * start: no title on the line (-1), no carriers.
 *     ENTI frame i                    the entrance is command i
 *     CAP frame a line timer fade     each frame its caption is up: the line (-2 his nickname, the game's own without a
 *                                     title; -1 nothing; else the text id), its timer, screen_fade
 *     TEND line t0 t1 t2 t3           after the scene: title_on_the_line and the carriers' titles
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define NMU_HOST_TEST 1
#include "../src/nmu_directing.c"

#define PLACES  0x8015C850u     /* scene_places: {f32 x, y, z; s32 facing} x 8; 0-3 the wrestlers, 4-7 their walk targets */
#define PHASES  0x80106620u     /* s32 entrance_actor_phases x 4: a walk's legs */
#define LEG     0x801056A8u     /* s32 preview_man_animation x 4: the walk's leg now */
#define RECS    0x80300000u     /* (the simulated wrestlers' records) */
#define PI_D    3.14159265358979323846

unsigned char* nmu_host_mem;
static int flags_of[65536];
static int order, a_delay = 90, frame_no;
static int has_theme[0x1000];

/* ---- (milestone 4) The animation choice, its loop and a stand-in driver ---- */
#define NB N_BONES
static int pair_shared = 1, mirror_side = 0, show_bodies = 0, restart[8];
static s32 stream_file[8] = { -1, -1, -1, -1, -1, -1, -1, -1 }, stream_last[8];
typedef struct { float x[NB], z[NB]; } Pose;
static void pose_stand(Pose* p, float ox, float oz) {
    for (int k = 0; k < NB; k++) { p->x[k] = ox + (float)((k % 5) - 2) * 5.0f; p->z[k] = oz + (float)((k / 5) - 1.5f) * 4.0f; }
}
static void pose_lie(Pose* p, float ox, float oz, int along_x) {   /* (lying: 170 long, its middle 15 to one side) */
    for (int k = 0; k < NB; k++) {
        float a = ((float)k - 9.5f) * 9.0f, b = 15.0f + (float)((k % 3) - 1) * 6.0f;
        p->x[k] = ox + (along_x ? a : b); p->z[k] = oz + (along_x ? b : a);
    }
}
static void pose_turn(Pose* p) { for (int k = 0; k < NB; k++) { p->x[k] = -p->x[k]; p->z[k] = -p->z[k]; } }
static void pose_mix(Pose* o, const Pose* a, const Pose* b, float t) {
    for (int k = 0; k < NB; k++) { o->x[k] = a->x[k] + (b->x[k] - a->x[k]) * t; o->z[k] = a->z[k] + (b->z[k] - a->z[k]) * t; }
}
static s32 sim_frames(s32 file) {
    if (file == 0x37EE) return 90;
    if (file == 0x37EF) return 110;
    if (file == 0x2F79) return 80;
    if (file == 0x2F5A) return 40;
    if (file == 0x3447) return 70;                       /* (M4.5 R3) the clothesline's receiver */
    if (file == 0x41E3) return 31;                       /* (M4.5 R5) lengths seen in the R4 recording (+-2): the kick */
    if (file == 0x3265) return 12;                       /*   a lying man's small hit */
    if (file == 0x3266) return 23;                       /*   middling */
    if (file == 0x3267) return 33;                       /*   hard */
    if (file == 0x3AC4) return 40;                       /*   the punch */
    return 60;
}
static float ramp(s32 fr, s32 a, s32 b) { return fr <= a ? 0.0f : fr >= b ? 1.0f : (float)(fr - a) / (float)(b - a); }
/* The made-up poses: his bones in his own frame (+z ahead, +x to one side) */
static void sim_pose(s32 file, s32 fr, Pose* out) {
    Pose a, b;
    if (fr >= sim_frames(file)) fr = sim_frames(file) - 1;
    if (file == 0x37EE) {                                /* the attacker: a step in, then down to sitting */
        pose_stand(&a, 0, 0); pose_stand(&b, 0, 12);
        for (int k = 0; k < NB; k++) b.z[k] = 12 + (b.z[k] - 12) * 0.5f;
        pose_mix(out, &a, &b, ramp(fr, 10, 70));
    } else if (file == 0x37EF) {                         /* the receiver: in front, then knocked back and down */
        pose_stand(&a, 0, 0);                            /* (in his own frame: he faces +z, falls back to -z) */
        pose_lie(&b, 0, -66.5f, 0);
        if (pair_shared) {                               /* (one origin: his frame turned to face the attacker, 73.5 out) */
            pose_turn(&a); pose_turn(&b);
            for (int k = 0; k < NB; k++) { a.z[k] += 73.5f; b.z[k] += 73.5f; }
        }
        pose_mix(out, &a, &b, ramp(fr, 30, 70));
    } else if (file == 0x2F79) {                         /* the get-up: lying across, then up a little ahead */
        pose_lie(&a, 10, 0, 1); pose_stand(&b, 0, 20);
        pose_mix(out, &a, &b, ramp(fr, 10, 70));
    } else if (file == 0x3445) {                         /* (M4.5 R3) the clothesline's attacker: a step in, still up */
        pose_stand(&a, 0, 0); pose_stand(&b, 0, 12);
        pose_mix(out, &a, &b, ramp(fr, 5, 30));
    } else if (file == 0x3447) {                         /* (M4.5 R3) its receiver: knocked back and down, as 0x37EF */
        pose_stand(&a, 0, 0);
        pose_lie(&b, 0, -66.5f, 0);
        if (pair_shared) {
            pose_turn(&a); pose_turn(&b);
            for (int k = 0; k < NB; k++) { a.z[k] += 73.5f; b.z[k] += 73.5f; }
        }
        pose_mix(out, &a, &b, ramp(fr, 20, 50));
    } else if (file >= 0x3265 && file <= 0x326A) {       /* (M4.5 R3) a lying man hit: lying from start to end */
        pose_lie(out, 0, 0, 0);
    } else if (file == 0x3AC4) {                         /* (M4.5 R4) the punch: it carries him ~62 ahead (R3 recording) */
        pose_stand(&a, 0, 0); pose_stand(&b, 0, 62);
        pose_mix(out, &a, &b, ramp(fr, 5, 25));
    } else if (file == 0x3117) {                         /* (M4.5 R4) the knockdown hit: back and down, alone */
        pose_stand(&a, 0, 0); pose_lie(&b, 0, -66.5f, 0);
        pose_mix(out, &a, &b, ramp(fr, 10, 40));
    } else if (file == 0x2F5A) {                         /* the climb in: from the apron, through the ropes, 70 ahead */
        pose_stand(&a, 0, 0); pose_stand(&b, 0, 70);
        pose_mix(out, &a, &b, ramp(fr, 5, 35));
    } else pose_stand(out, 0, 0);                        /* everything else: standing still */
}
static void bones_put(int slot, const Pose* p, float px, float pz, s32 f) {
    double t = (double)(f & 4095) * 2.0 * PI_D / 4096.0;
    float s = (float)sin(t), c = (float)cos(t), side = mirror_side ? -1.0f : 1.0f;
    for (int k = 0; k < NB; k++) {
        u32 b = BONES + 0xB24u * (u32)slot + 124u * bone_ids[k];
        float lx = p->x[k] * side, lz = p->z[k];
        MEM(float, b + 0x54u) = px + lx * c + lz * s;    /* (+z ahead goes where the facing points: (sin, cos)) */
        MEM(float, b + 0x5Cu) = pz - lx * s + lz * c;
    }
}
void func_80012130(s32 slot, s32 file, s32 frame, u32 place, s32 extra, s32 flags, s32 turn_x, s32 turn_z) {
    (void)extra; (void)flags; (void)turn_x; (void)turn_z;
    if (slot < 0 || slot > 7) { printf("BAD driver slot %d\n", slot); return; }
    if (slot >= 4 && !MEM(u32, STREAMS + 0xC0u * (u32)slot + 8u)) printf("BAD driver slot %d with no stream\n", slot);
    if (file != stream_file[slot]) { stream_file[slot] = file; stream_last[slot] = -1; }
    if (frame != stream_last[slot] && frame < sim_frames(file)) stream_last[slot] = frame;
    Pose p;
    sim_pose(file, stream_last[slot] < 0 ? 0 : stream_last[slot], &p);
    bones_put(slot, &p, MEM(float, place), MEM(float, place + 8u), MEM(s32, place + 12u));
}
static u32 begun[16]; static int n_begun;               /* (M4.5 R5) records the add-on started an animation on, this frame */
static s32 host_anim_file(u32 record, s32 animation);
s32 func_800E609C(u32 record, s32 animation) {          /* actor_animation_file, as the add-on calls it (begin) */
    if (n_begun < 16) begun[n_begun++] = record;
    return host_anim_file(record, animation);
}
static s32 host_anim_file(u32 record, s32 animation) {
    if (animation == -9) return MEM(u16, record + R_LAST_FILE) == 0x37EF ? 0x2F79 : 0x2DE0;
    if (animation >= FILE_FIRST && animation <= FILE_LAST) return animation;
    if (animation >= 1 && animation <= SCENE_LAST) return 0x4400 + animation;   /* (his own file for a scene value) */
    return 0x2DDE;
}
void func_80025C98(s32 belt_slot, s32 wearer, s32 b) {
    printf("BELT %d %d %d\n", frame_no, wearer, b);
    if (belt_slot != wearer) printf("BAD belt slot %d wearer %d\n", belt_slot, wearer);
}
/* ---- (milestone 4.5) the extra wrestlers' game calls ---- */
#define SIM_ALLOC 0x80600000u
#define SIM_FREE_BLOCK 0x80700000u
static u32 alloc_next = SIM_ALLOC, alloc_at[256];
static u32 meshes[8][3];
static int looked[8], stepped[8];
static int alloc_n, builds, built[8], shown[8] = { 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80 }, xposed[8];
u32 func_800007D4(u32 size) {                            /* heap_alloc */
    if (alloc_n >= 256) return 0;
    u32 p = alloc_next; alloc_next += (size + 15u) & ~15u;
    alloc_at[alloc_n++] = p;
    return p;
}
void func_8000093C(u32 p) {                              /* heap_free */
    for (int k = 0; k < alloc_n; k++) if (alloc_at[k] == p) { alloc_at[k] = alloc_at[--alloc_n]; return; }
    printf("BAD heap_free of %08x (not out)\n", p);
}
static int build_step_frame = -1, steps_frame = -1, step_calls;
void recomp_arcade_heap_note(u32 low, u32 high, u32 big) {
    (void)low; (void)big;
    u32 n = (0xFFFFFFu - high) / 64u - 45000u;
    printf("XHEAP %d %u %u\n", frame_no, n / 10u, n % 10u);
}
/* (M4.5R1) one game call of a build a frame, never two; each one a frame the scene was settled */
static void one_call(const char* what, int slot) {
    if (steps_frame == frame_no) printf("BAD two build calls in frame %d (%s, slot %d)\n", frame_no, what, slot);
    for (int a = 0; a < 4; a++)
        if (MEM(s16, RECS + 0x318u * (u32)a + R_LOADING) != 0 || MEM(s16, RECS + 0x318u * (u32)a + R_LOADED) != MEM(s16, RECS + 0x318u * (u32)a + R_WANTED_ID))
            printf("BAD %s for slot %d while wrestler %d loads\n", what, slot, a);
    steps_frame = build_step_frame = frame_no;
    step_calls++;
}
/* (M4.5R2) The slots' hand pictures: load_hand_meshes sets them up for the match's own slots only; keep_hand_pictures
 * (build_slot_model's textures, run_slot_load_step 1) copies into them -- all 0, it wrote to address 0 (the T3 crash) */
static int hand_set(int slot) {
    for (u32 i = 0; i < 4; i++) {
        u32 e = 0x804DD860u + 0x50u * (u32)slot + 0x14u * i, q = 0x804DC660u + 0x90u * (u32)slot + 0x24u * i;
        if (!MEM(s32, e + 4u) || !MEM(u32, e + 0xCu) || !MEM(u32, e + 0x10u) || !MEM(u16, q)) return 0;
    }
    return 1;
}
void func_8000D688(u32 entry, s32 picture, s32 palette) {   /* set_entry_picture */
    u32 off = entry - 0x804DD860u, i = (off % 0x50u) / 0x14u;
    int slot = (int)(off / 0x50u);
    if (entry < 0x804DD860u || (off % 0x50u) % 0x14u || slot < 4 || slot > 7) { printf("BAD hand entry %08x\n", entry); return; }
    if (i == 0) { printf("XHANDS %d %d\n", frame_no, slot); one_call("set_entry_picture", slot); }
    u32 file = MEM(u16, 0x80048468u + 2u * i);
    if (palette != (s32)file || picture != (s32)file + 1) printf("BAD hand picture %d / %d, file %u\n", picture, palette, file);
    if (MEM(s32, entry + 4u)) printf("BAD hand entry %08x set up again\n", entry);
    MEM(u32, entry) = 0x00200010u; MEM(s32, entry + 4u) = 0x208;
    for (u32 o = 8; o <= 0x10u; o += 4) MEM(u32, entry + o) = func_800007D4(0x208u);
}
void func_8000DD30(u32 holder) {                         /* free_three_buffers */
    if (!MEM(s32, holder + 4u)) return;
    MEM(s32, holder + 4u) = 0;
    for (u32 o = 8; o <= 0x10u; o += 4) if (MEM(u32, holder + o)) { func_8000093C(MEM(u32, holder + o)); MEM(u32, holder + o) = 0; }
}
void func_8000DDA4(u32 pool) {                           /* allocate_triple_pool */
    if (MEM(u16, pool)) printf("BAD triple pool %08x set up again\n", pool);
    MEM(u16, pool) = 1;
    MEM(u32, pool + 4u) = func_800007D4(0xC00u);
    MEM(u32, pool + 0x14u) = func_800007D4(0x60u);
}
void func_8000DE40(u32 pool) {                           /* free_triple_pool */
    if (!MEM(u16, pool)) return;
    MEM(u16, pool) = 0;
    func_8000093C(MEM(u32, pool + 4u)); MEM(u32, pool + 4u) = 0;
    func_8000093C(MEM(u32, pool + 0x14u)); MEM(u32, pool + 0x14u) = 0;
}
void func_800140B4(s32 slot, s32 id, s32 costume) {      /* build_slot_model */
    printf("XBUILD %d %d %d %d\n", frame_no, slot, id, costume);
    one_call("build_slot_model", slot);
    if (id != 0 || costume != 0) printf("BAD build_slot_model(%d, %d, %d): not the front end's set-up (0, 0)\n", slot, id, costume);
    if (slot < 4 || slot > 7) { printf("BAD build of slot %d\n", slot); return; }
    if (built[slot]) printf("BAD build of slot %d still built\n", slot);
    if (!MEM(u32, STREAMS + 0xC0u * (u32)slot + 8u)) printf("BAD build of slot %d with no stream\n", slot);
    if (MEM(s32, HANDS_LOADED) && !hand_set(slot)) printf("BAD build of slot %d with no hand pictures (keep_hand_pictures: a write to 0)\n", slot);
    builds++;
    MEM(u32, POOLS + 0x10u * (u32)slot) = 0x81000000u + (u32)builds;
    MEM(s16, SLOT_IDS + 2u * (u32)slot) = (s16)id;
    u32 obj = 0x80680000u + 0x100u * (u32)builds;
    MEM(u32, MODEL_BONES + 0x1810u * (u32)slot + 0xDCu + 0x14u) = obj;
    s32 n = MEM(s16, DRAW_COUNT);
    for (int k = 0; k < 47; k++) MEM(u32, DRAW_LIST + 4u * (u32)(n + k)) = obj + (u32)k;
    MEM(s16, DRAW_COUNT) = (s16)(n + 47);
    MEM(s16, DRAW_RECORDS) = (s16)(MEM(s16, DRAW_RECORDS) + 72);
    MEM(s8, SLOT_LOADED + (u32)slot) = 1;
    for (int k = 0; k < 3; k++) meshes[slot][k] = func_800007D4(0x8000u);   /* (his meshes and pictures) */
    built[slot] = 1;
    shown[slot] = 0;
}
void func_80014678(s32 slot) {                           /* free_model_slot */
    printf("XFREE %d %d\n", frame_no, slot);
    if (slot < 4 || slot > 7 || !built[slot]) { printf("BAD free of slot %d\n", slot); return; }
    if (shown[slot] != 0x80) printf("BAD free of slot %d shown\n", slot);
    if (xposed[slot] >= frame_no - 1) printf("BAD free of slot %d drawn %d frames before\n", slot, frame_no - xposed[slot]);
    for (int k = 0; k < 3; k++) if (meshes[slot][k]) { func_8000093C(meshes[slot][k]); meshes[slot][k] = 0; }
    built[slot] = 0; looked[slot] = 0; stepped[slot] = 0;
    MEM(u32, POOLS + 0x10u * (u32)slot) = 0;             /* (free_mesh_pool) */
}
u32 func_8000A900(s32 id, s32 costume) { return 0x80330000u + 0x100u * (u32)(id & 0xFF) + 0x20u * (u32)costume; }   /* superstar_packed_looks */
void func_8001AC44(u32 packed, u32 looks) {             /* unpack_costume_looks */
    if (packed < 0x80330000u || packed >= 0x80340000u) printf("BAD looks from %08x\n", packed);
    for (u32 k = 0; k < 0x3Fu; k++) MEM(u8, looks + k) = (u8)(k + 1);
}
s32 func_8000AA24(s32 id, s32 costume) { (void)id; (void)costume; return 70; }   /* superstar_size */
void func_800E65E8(u32 record, s32 with_part3) {         /* copy_actor_looks */
    (void)with_part3;
    for (u32 k = 0; k < 0x3Fu; k++) MEM(u8, record + 0x270u + k) = MEM(u8, record + 0x2AFu + k);
}
void func_800148F0(s32 slot, u32 looks, s32 size) {     /* build_model_from_looks */
    printf("XLOOKS %d %d %d\n", frame_no, slot, size);
    one_call("build_model_from_looks", slot);
    if (slot < 4 || slot > 7 || !built[slot]) { printf("BAD looks built into slot %d not set up\n", slot); return; }
    if (looks != EXTRA_REC(slot - 4) + 0x270u || MEM(u8, looks) != 1 || size != 70) printf("BAD looks %08x size %d\n", looks, size);
    if (shown[slot] != 0x80) printf("BAD looks built into slot %d shown\n", slot);
    looked[slot] = 1;
}
void func_80017148(s32 slot, s32 id) { MEM(s16, SLOT_IDS + 2u * (u32)slot) = (s16)id; }   /* set_slot_loaded_id */
void func_80014D7C(s32 slot, s32 step) {                 /* run_slot_load_step */
    printf("XSTEP %d %d %d\n", frame_no, slot, step);
    one_call("run_slot_load_step", slot);
    if (slot < 4 || slot > 7 || !looked[slot] || stepped[slot] != step) printf("BAD load step %d of slot %d\n", step, slot);
    if (step == 1 && MEM(s32, HANDS_LOADED) && !hand_set(slot)) printf("BAD load step 1 of slot %d with no hand pictures\n", slot);
    stepped[slot] = step + 1;
}
void func_80014E44(s32 slot, s32 flag) { if (slot >= 0 && slot < 8) shown[slot] = flag & 0xFF; }   /* show_model_whole */
void func_800E7C18(u32 record) {                         /* load_actor_moveset */
    int a = (int)((record - EXTRA_REC(0)) / 0x320u);
    printf("XMOVES %d %d\n", frame_no, 4 + a);
    one_call("load_actor_moveset", 4 + a);
    if (!looked[4 + a]) printf("BAD moveset of %d before his model\n", 4 + a);
    if (record < EXTRA_REC(0) || record > EXTRA_REC(3) || (record - EXTRA_REC(0)) % 0x320u) printf("BAD moveset record %08x\n", record);
}
void func_800E6274(s32 actor, s32 angle) {               /* pose_and_light_scene_actor */
    (void)angle;
    u32 r = MEM(u32, ACTORS) + 0x318u * (u32)actor;
    if (actor < 4 || actor > 7 || r != EXTRA_REC(actor - 4)) { printf("BAD pose of %d at %08x\n", actor, r); return; }
    if (!built[actor]) { printf("BAD pose of %d unbuilt\n", actor); return; }
    MEM(s32, r + A_FACING) &= 0xFFF;
    func_80014E44(actor, MEM(s32, r + R_DRAW) & 0xFF);
    if (MEM(s32, r + R_DRAW) == 0x80) return;
    s32 file = host_anim_file(r, MEM(s16, r + R_ANIMATION));
    MEM(s16, r + R_ANIM_FILE) = (s16)file;
    MEM(s16, r + R_LENGTH) = (s16)sim_frames(file);
    if (MEM(s16, r + R_LENGTH) < MEM(s16, r + R_FRAME)) { MEM(s16, r + R_FRAME) = 0; MEM(s16, r + R_START) = 0; }
    func_80012130(actor, file, MEM(s16, r + R_FRAME), r + A_X, 0, MEM(s8, r + R_DRIVE_FLAG), 0, 0);
    MEM(s16, r + R_FRAME) = (s16)(MEM(s16, r + R_FRAME) + 1);
    xposed[actor] = frame_no;
    if (show_bodies) {
        float cx = 0, cz = 0;
        for (int k = 0; k < NB; k++) {
            u32 bn = BONES + 0xB24u * (u32)actor + 124u * bone_ids[k];
            cx += MEM(float, bn + 0x54u); cz += MEM(float, bn + 0x5Cu);
        }
        printf("B %d %d %.2f %.2f\n", frame_no, actor, cx / NB, cz / NB);
    }
    printf("XF %d %d %.2f %.2f %.2f %d %d\n", frame_no, actor, MEM(float, r + A_X), MEM(float, r + A_X + 4u),
           MEM(float, r + A_X + 8u), MEM(s32, r + A_FACING), MEM(s16, r + R_ANIMATION));
}
static u32 sentinel[3];
static void sentinels_set(void) {
    for (u32 k = 0; k < 4; k++) { MEM(u32, CAST_VALUES + 16u + 4u * k) = 0x5A5A5A5Au; MEM(u16, MEN_COSTUMES + 8u + 2u * k) = 0x5A5A; }
    MEM(u32, CAST_BELTS + 4u) = 0x5A5A5A5Au;
    sentinel[0] = 1;
}
static void sentinels_check(const char* when) {
    for (u32 k = 0; k < 4; k++)
        if (MEM(u32, CAST_VALUES + 16u + 4u * k) != 0x5A5A5A5Au || MEM(u16, MEN_COSTUMES + 8u + 2u * k) != 0x5A5A)
            printf("BAD a 4-entry array written past its end (%s)\n", when);
    if (MEM(u32, CAST_BELTS + 4u) != 0x5A5A5A5Au) printf("BAD story_cast_belts written past its end (%s)\n", when);
    if (MEM(u16, ONSCREEN) & 0xFFF0u) printf("BAD scene_onscreen_mask past bit 3 (%s)\n", when);
    if (MEM(u32, ACTORS) != RECS) printf("BAD scene_actors not put back (%s)\n", when);
}

static s32 stock_value(int a) { return 0x2E00 + MEM(s16, ACTOR_ANIM + 2u * (u32)a); }   /* (a file for each scene animation) */
static void show_cast(void) {                            /* show_scene_cast's scene_cast_values */
    for (int a = 0; a < 4; a++)
        if ((MEM(u16, ONSCREEN) >> a) & 1) MEM(s32, CAST_VALUES + 4u * (u32)a) = stock_value(a);
}
static void draw_wrestlers(void) {                       /* update_story_scene_actor's animation part, then the pose */
    for (int a = 0; a < 4; a++) {
        u32 r = RECS + 0x318u * (u32)a;
        if (!((MEM(u16, ONSCREEN) >> a) & 1)) { restart[a] = 0; continue; }
        s16 want = (s16)MEM(s32, CAST_VALUES + 4u * (u32)a);
        MEM(s16, r + R_WANTED) = want;
        if (MEM(s16, r + R_ANIMATION) != want) {
            MEM(u16, r + R_LAST_FILE) = (u16)MEM(s16, r + R_ANIM_FILE);
            MEM(s16, r + R_ANIMATION) = want; MEM(s16, r + R_FRAME) = 0;
        } else if (restart[a]) {
            MEM(s16, r + R_FRAME) = 0; stream_file[a] = -1;
        }
        restart[a] = 0;
        s32 file = host_anim_file(r, MEM(s16, r + R_ANIMATION));
        MEM(s16, r + R_ANIM_FILE) = (s16)file;
        MEM(s16, r + R_LENGTH) = (s16)sim_frames(file);
        if (MEM(s16, r + R_LENGTH) < MEM(s16, r + R_FRAME)) MEM(s16, r + R_FRAME) = 0;
        func_80012130(a, file, MEM(s16, r + R_FRAME), r + A_X, 0, MEM(s8, r + R_DRIVE_FLAG), 0, 0);
        MEM(s16, r + R_FRAME) = (s16)(MEM(s16, r + R_FRAME) + 1);
        if (show_bodies) {
            float cx = 0, cz = 0;
            for (int k = 0; k < NB; k++) {
                u32 b = BONES + 0xB24u * (u32)a + 124u * bone_ids[k];
                cx += MEM(float, b + 0x54u); cz += MEM(float, b + 0x5Cu);
            }
            printf("B %d %d %.2f %.2f\n", frame_no, a, cx / NB, cz / NB);
        }
    }
}
static Anim seen_anim[8];
static u16 seen_cost[8];
static void note_m4(void) {
    for (int a = 0; a < N_ACTORS; a++) {
        int end = anims[a].release ? -anims[a].times : anims[a].times, was = seen_anim[a].release ? -seen_anim[a].times : seen_anim[a].times;
        int again = 0;                                   /* (M4.5 R5) the same animation started again from frame 0 */
        u32 ra = actor_rec(a);
        for (int k = 0; k < n_begun; k++) if (ra && begun[k] == ra) again = 1;
        if (anims[a].on != seen_anim[a].on || (anims[a].on && (anims[a].value != seen_anim[a].value || end != was || again)))
            printf("OV %d %d %d %d %d\n", frame_no, a, anims[a].on, anims[a].on ? anims[a].value : 0, anims[a].on ? end : 0);
        seen_anim[a] = anims[a];
        if (a >= 4) continue;
        u16 c = MEM(u16, MEN_COSTUMES + 2u * (u32)a);
        if (c != seen_cost[a]) { printf("COST %d %d %d\n", frame_no, a, c); seen_cost[a] = c; }
    }
    n_begun = 0;
}

/* (milestone 3) The calls MUSIC makes: logged. The exe's player: a theme file for the IDs "T" names (only asked: on = 2) */
int recomp_arcade_entrance_media(u32 id, u32 variant, int on) {
    printf("MUS %d media %u %u %d\n", frame_no, id, variant, on);
    return on && id < 0x1000 && has_theme[id] ? 1 : 0;
}
s32 func_8000AAF4(u32 id, s32 costume) {
    printf("MUS %d song %u %d\n", frame_no, id, costume);
    return id < 0x1000 && has_theme[id] ? 0x5F : (s32)(0x20 + (id & 0x1F));   /* (0x5F: the main mod's MEDIA_SONG, silent) */
}
s32 func_80017C64(s32 song, s32 fade, s32 level) {
    printf("MUS %d play %d %d %d\n", frame_no, song, fade, level);
    return 0;
}

/* The stand-in mark table: mark m at (1000 + m, 2000 + m, 3000 + m), facing m x 8 */
/* (milestone 3.1) The sound calls CROWD and MIX make: logged, on a model of the sound channels (channel 0 the crowd's
 * loop, 1 the game's song, 2-15 the cues in turn). Cue c plays sound 0x100 + c; cue 70 plays sound 0x46, which goes
 * round its three handles. */
#define SIM_CHANNELS 0x80310000u
static s32 next_handle = 1000, cue_channel = 2;
static void channel_set(int k, s32 h) {
    u32 ch = SIM_CHANNELS + 0x13Cu * (u32)k;
    MEM(s32, ch + 4u) = h ? 1 : 0; MEM(s32, ch + 0x44u) = h; MEM(s16, ch + 0x9Eu) = 0x80;
}
void func_80017568(s32 cue) {
    if (cue <= 0) {                     /* (M4.5 revision 3) the game's keep_ambient_sound_playing: the loop, if none */
        if (MEM(s32, AMBIENT_HANDLE) == 0) {
            s32 h = next_handle++;
            channel_set(0, h); MEM(s32, AMBIENT_HANDLE) = h; MEM(s16, AMBIENT_LEVEL) = 0x80;
        }
        printf("SND %d cue 0 %d\n", frame_no, MEM(s32, AMBIENT_HANDLE));
        return;
    }
    s32 sound = MEM(s16, CUE_SOUNDS + 2u * (u32)cue), h = next_handle++;
    channel_set(cue_channel, h);
    cue_channel = cue_channel == 15 ? 2 : cue_channel + 1;
    if (sound == 0x46) {
        s32 t = MEM(s16, CUE_TURN);
        MEM(s32, CUE_ROTATING + 4u * (u32)t) = h;
        MEM(s16, CUE_TURN) = (s16)((t + 1) % 3);
    } else if (sound >= 0) MEM(s32, CUE_HANDLES + 4u * (u32)sound) = h;
    printf("SND %d cue %d %d\n", frame_no, cue, h);
}
s32 func_80027884(s32 h, s32 v) {
    printf("SND %d vol %d %d\n", frame_no, h, v);
    s32 n = 0;
    for (u32 k = 0; k < 16; k++)
        if (MEM(s32, SIM_CHANNELS + 0x13Cu * k + 0x44u) == h) { MEM(s16, SIM_CHANNELS + 0x13Cu * k + 0x9Eu) = (s16)v; n++; }
    return n;
}

/* The game's marks as the test holds them: made-up ones (1000 + m ...) unless an "M" line gives a mark its real values
 * (M5.1: the backstage sets' marks, so that native placements and walks have real places). */
static s16 stock_v[N_MARKS][4];
static void set_stock(u32 m, s16 x, s16 y, s16 z, u16 f) {
    stock_v[m][0] = x; stock_v[m][1] = y; stock_v[m][2] = z; stock_v[m][3] = (s16)f;
    MEM(s16, MARKS + 8u * m) = x; MEM(s16, MARKS + 8u * m + 2u) = y; MEM(s16, MARKS + 8u * m + 4u) = z;
    MEM(u16, MARKS + 8u * m + 6u) = f;
}
static void stock_marks(void) {
    for (u32 m = 0; m < N_MARKS; m++) set_stock(m, (s16)(1000 + m), (s16)(2000 + m), (s16)(3000 + m), (u16)(m * 8));
}
static int marks_stock(void) {
    for (u32 m = 0; m < N_MARKS; m++)
        if (MEM(s16, MARKS + 8u * m) != stock_v[m][0] || MEM(s16, MARKS + 8u * m + 2u) != stock_v[m][1] ||
            MEM(s16, MARKS + 8u * m + 4u) != stock_v[m][2] || MEM(u16, MARKS + 8u * m + 6u) != (u16)stock_v[m][3]) return 0;
    return 1;
}

#define REC(a, off, t) MEM(t, RECS + 0x318u * (u32)(a) + (off))
#define I32(base, a) MEM(s32, (base) + 4u * (u32)(a))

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

/* ---- The game's wrestler update (ported from lifted.cpp) ---- */
static s32 g_atan(s32 across, s32 along) {          /* integer_atan2: 4096 a turn, -1 for (0, 0) */
    if (!across && !along) return -1;
    return (s32)lround(atan2((double)across, (double)along) * 4096.0 / (2.0 * PI_D)) & 4095;
}
static s32 g_turn(s32 a, s32 b, s32 step) {          /* turn_angle_toward_by */
    s32 t = a;
    if (t != b) {
        if (!((t - b) & 0x800)) { t -= step; if ((t - b) & 0x800) t = b; }
        else { t += step; if (!((t - b) & 0x800)) t = b; }
    }
    return t & 0xFFF;
}
static void walk_to_target(int a) {                  /* walk_scene_actor_to_target */
    s32 anim = MEM(s16, ACTOR_ANIM + 2u * (u32)a), speed;
    if (anim == 0x16) speed = 0xC;
    else if (anim == 0xA || anim == 0x22 || anim == 0x28) speed = 4;
    else return;
    u32 t = TARGETS + 16u * (u32)a;
    float x = REC(a, 0x254, float), y = REC(a, 0x258, float), z = REC(a, 0x25C, float);
    s32 dx = (s32)(MEM(float, t) - x), dz = (s32)(MEM(float, t + 8u) - z), dy = (s32)(MEM(float, t + 4u) - y);
    s32 ang = g_atan(dx, dz), step = 0, arrived, avg;
    if (ang >= 0) {
        REC(a, 0x260, s32) = g_turn(REC(a, 0x260, s32), ang, 0x40);
        step = (s32)sqrtf((float)(dx * dx + dz * dz));
        arrived = step < speed;
        if (speed < step) step = speed;
        u32 s0 = (u32)ang + (u32)REC(a, 0x260, s32);
        avg = (s32)(s0 + (s0 >> 31)) >> 1;
    } else {
        arrived = 1;
        avg = REC(a, 0x260, s32);
    }
    double h = (double)avg * 0.087890625 * PI_D / 180.0;  /* gu_position_f about y; transform_point (0, dy, step) */
    REC(a, 0x254, float) = (float)(x + step * sin(h));
    REC(a, 0x258, float) = y + (float)dy;
    REC(a, 0x25C, float) = (float)(z + step * cos(h));
    if (arrived) {
        REC(a, 0x260, s32) = g_turn(REC(a, 0x260, s32), MEM(s32, t + 12u), 0x80);
        if (REC(a, 0x260, s32) == MEM(s32, t + 12u)) I32(WALK_STATE, a) = 2;
    }
}
static void update_wrestlers(void) {                 /* update_story_scene_actor -> place_or_walk_scene_actor */
    for (int a = 0; a < 4; a++) {
        if (!((MEM(u16, ONSCREEN) >> a) & 1)) continue;
        if (I32(WALK_STATE, a) == 0) {
            u32 p = PLACES + 16u * (u32)a;
            REC(a, 0x254, float) = MEM(float, p); REC(a, 0x258, float) = MEM(float, p + 4u);
            REC(a, 0x25C, float) = MEM(float, p + 8u); REC(a, 0x260, s32) = MEM(s32, p + 12u);
            I32(WALK_STATE, a) = 1;
            continue;
        }
        if (I32(WALK_STATE, a) > 0) walk_to_target(a);
    }
}

/* ---- wait_scene_command and run_scene_commands (the parts a story scene uses) ---- */
enum { W_NONE, W_ACTOR, W_TEXT, W_FRAMES };
static int wait_kind, wait_actor, wait_count, timer;

/* ---- (milestone 4.6) The game's entrance: its set-up, the caption's timer and white-out, the caption's title line ---- */
static int ent_on, ent_lo, ent_k;
static u8 car_snap[16];
static void carriers_snap(void) {
    for (u32 i = 0; i < 8; i++) car_snap[i] = MEM(u8, CARRIER_MEN + i);
    for (u32 i = 0; i < 4; i++) { car_snap[8 + i] = MEM(u8, CARRIER_LOOK + i); car_snap[12 + i] = MEM(u8, CARRIER_TTL + i); }
}
static int carriers_same(void) {
    for (u32 i = 0; i < 8; i++) if (car_snap[i] != MEM(u8, CARRIER_MEN + i)) return 0;
    for (u32 i = 0; i < 4; i++) if (car_snap[8 + i] != MEM(u8, CARRIER_LOOK + i) || car_snap[12 + i] != MEM(u8, CARRIER_TTL + i)) return 0;
    return 1;
}
static void entrance_start(int lo) {                     /* start_scene_entrance, lifted.cpp:134700 */
    u16 c = MEM(u16, CAST + 2u * (u32)lo);
    s32 id = c & 0xFFF, look = (c >> 12) & 3;
    if (MEM(s32, TITLE_LINE) >= 0 || title_lent) printf("BAD an entrance set up with a title on the line\n");
    MEM(s32, SLOT_MEN) = id; MEM(s32, SLOT_LOOKS) = look;
    for (u32 i = 0; i < 4; i++) MEM(s8, CARRIER_TTL + i) = -1;
    u8 byte = MEM(u8, CAST_BELTS + (u32)lo);
    if (byte) {                                          /* set_belt_carrier (the ability 0x29 case not modelled) */
        s32 kind = byte - 1;
        if (kind == 0 && id == 2) kind = 7;
        MEM(s16, CARRIER_MEN) = (s16)id; MEM(u8, CARRIER_LOOK) = (u8)look; MEM(s8, CARRIER_TTL) = (s8)kind;
    }
    carriers_snap();
    MEM(s32, ENTRANT_WORD) = 0; MEM(s32, SAVE_KIND) = 0; MEM(s32, SCREEN_FADE) = 0;
    ent_on = 1; ent_lo = lo; ent_k = 0;
}
static void entrance_step(void) {                        /* run_entrance_step, step 5 (after the stage hook) */
    if (!ent_on || MEM(s32, FE_SEQ) != 0x2B) return;
    ent_k++;
    s32 low = ent_k < 6 ? 0 : (ent_k - 5) * 4 > 0x50 ? 0x50 : (ent_k - 5) * 4;
    MEM(s32, ENTRANT_WORD) = low;                        /* (entrant slot 0) */
    if (MEM(s32, SAVE_KIND) == 0 && ent_k >= 44) MEM(s32, SAVE_KIND) = 2;
    else if (MEM(s32, SAVE_KIND) == 2) {
        s32 fd = MEM(s32, SCREEN_FADE) + 0x10;
        MEM(s32, SCREEN_FADE) = fd >= 0xFF ? 0xFF : fd;
        if (fd >= 0xFF) MEM(s32, SAVE_KIND) = 3;
    }
}
static s32 sim_carried_belt(s32 id, s32 look) {         /* carried_belt in menu context 8, lifted.cpp:118855 */
    if (MEM(s32, TITLE_LINE) < 0) return -1;
    int not_carrier = 0;
    for (u32 i = 0; i < 4; i++) {
        s32 t = MEM(s8, CARRIER_TTL + i);
        if (t < 0) continue;
        not_carrier = 1;
        if (MEM(u16, CARRIER_MEN + 2u * i) == (u16)id && MEM(u8, CARRIER_LOOK + i) == (u8)look) return t;
    }
    (void)not_carrier;                                   /* (no title holders here: -1 either way) */
    return -1;
}
static void caption_draw(void) {                         /* draw_entrance_caption_texts' line over the name */
    s32 ew = MEM(s32, ENTRANT_WORD);
    if (!ent_on || !(ew & 0xFF) || MEM(s8, MENU_CTX) != 8) return;
    s32 slot = ew >> 8, id = MEM(s32, SLOT_MEN + 4u * (u32)slot), look = MEM(s32, SLOT_LOOKS + 4u * (u32)slot);
    s32 line = -2;
    if (MEM(s32, TITLE_LINE) >= 0) {
        static const s32 texts[9] = { 0xF11B, 0xF11C, 0xF11D, 0xF11E, 0xF11F, 0xF120, 0xF121, 0, 0xF5E7 };  /* (the dump's) */
        s32 cb = sim_carried_belt(id, look);
        line = cb < 0 ? -1 : cb < 9 ? texts[cb] : -3;
    }
    printf("CAP %d %d %d %d %d\n", frame_no, ent_lo, line, ew & 0xFF, MEM(s32, SCREEN_FADE));
}
static void entrance_end(void) {
    if (!ent_on) return;
    ent_on = 0;
    MEM(s32, ENTRANT_WORD) = 0; MEM(s32, SAVE_KIND) = 0; MEM(s32, SCREEN_FADE) = 0;
}

static int wait_done(void) {
    if (wait_kind == W_ACTOR) {
        int a = wait_actor;
        s32 anim = MEM(s16, ACTOR_ANIM + 2u * (u32)a);
        if (wait_count >= 0) return timer >= wait_count;
        if (!(MEM(u16, ANIM_FLAGS + 4u * (u32)anim) & 0x800)) return 1;
        if (I32(WALK_STATE, a) >= 2) {
            s32 leg = I32(LEG, a) + 1;
            I32(LEG, a) = leg;
            if (I32(PHASES, a) >= leg) { put(a + 4, I32(ACTOR_MARK, a) + leg, -1); I32(WALK_STATE, a) = 1; return 0; }
            printf("DONE %d %d %.2f %.2f %.2f %d\n", frame_no, a, REC(a, 0x254, float), REC(a, 0x258, float),
                   REC(a, 0x25C, float), REC(a, 0x260, s32));
            return 1;
        }
        return 0;
    }
    if (wait_kind == W_TEXT) return timer >= (wait_count < 0 ? a_delay : wait_count);
    if (wait_kind == W_FRAMES) return timer >= wait_count;
    return 1;
}

/* Returns the position after the waiting command, or -1 at the end */
static s32 run(s32 pos) {
    s32 i = pos;
    wait_kind = W_NONE;
    for (;;) {
        u32 w = word(i), op = w >> 28, lo = (w >> 24) & 0xF, wt = (w >> 16) & 0xFF, prm = w & 0xFFFF;
        if (op == 0 || op >= 0xB) { printf("END %d\n", i); return -1; }
        int waits = wt != 0, kind = W_FRAMES;
        switch (op) {
        case 1: MEM(u16, ONSCREEN) = 0; printf("CUT %d\n", frame_no); break;   /* a place: no one on screen */
        case 2:
            if (lo > 3) { printf("BAD actor nibble at %d\n", i); return -1; }
            if (((MEM(u16, ONSCREEN) >> lo) & 1) && I32(WALK_STATE, lo) > 0)   /* (on screen before: where he is) */
                printf("LIVE %u %.2f %.2f %.2f %d\n", lo, REC(lo, 0x254, float), REC(lo, 0x258, float), REC(lo, 0x25C, float),
                       REC(lo, 0x260, s32));
            MEM(u16, ONSCREEN) |= (u16)(1u << lo);
            MEM(s16, ACTOR_ANIM + 2u * lo) = (s16)(prm & 0xFF);
            I32(ACTOR_MARK, lo) = (s32)(prm >> 8);
            restart[lo] = 1;                             /* (milestone 4: run_scene_commands' actor_stream_restart) */
            I32(PHASES, lo) = 0; I32(LEG, lo) = 0;
            kind = W_ACTOR; wait_actor = (int)lo;
            if (flags_of[i] & 1) {                       /* an entrance: the game's own (seq 0x2B), 60 frames here */
                printf("ENT %d %u %u\n", frame_no, lo, MEM(u8, CAST_BELTS + lo));   /* (start_scene_entrance reads it) */
                printf("ENTI %d %d\n", frame_no, i);
                entrance_start((int)lo);                 /* (M4.6) */
                I32(WALK_STATE, lo) = -1;
                MEM(s32, FE_SEQ) = 0x2B;
                waits = 1; kind = W_FRAMES; wt = 60;
                break;
            }
            if (I32(WALK_STATE, lo) == -1) I32(WALK_STATE, lo) = 0;
            put((int)lo, (int)(prm >> 8), i);
            I32(WALK_STATE, lo) = 0;
            if (flags_of[i] & 2) {
                u32 nx = word(i + 1);
                I32(LEG, lo) = 1;
                if ((nx >> 24) == (w >> 24) && (nx & 0xFF) == (prm & 0xFF)) {
                    i++;
                    I32(PHASES, lo) = (s32)((nx & 0xFFFF) >> 8) - (s32)(prm >> 8);
                    wt = (nx >> 16) & 0xFF; waits = wt != 0;
                } else I32(PHASES, lo) = 1;
                put((int)lo + 4, (int)(prm >> 8) + 1, i);
            }
            break;
        case 3: kind = W_TEXT; break;
        case 4: case 0xA: waits = 1; kind = W_TEXT; wt = 0xFF; break;
        case 5: if (lo == 0 || lo == 1 || lo == 2 || lo == 7 || lo == 8) waits = 0; break;
        case 6: MEM(u32, SHOT) = lo; MEM(u32, SHOT_ARG) = prm; break;
        case 7:
            waits = 0;
            if (wt && (lo & 8)) {                        /* a choice test: the game's own (story_scene_cond) */
                int hit = MEM(u8, CHOICE) == prm, skip = (lo & 1) ? !hit : hit;
                if (skip) i += (s32)wt;
            } else if (wt) printf("NOTE condition at %d (skip %u) assumed not taken\n", i, wt);
            break;
        case 8: case 9: waits = 0; break;
        default: break;
        }
        if (waits) {
            wait_kind = kind;
            wait_count = wt == 0xFF ? -1 : (int)wt;
            return i + 1;
        }
        i++;
    }
}

/* (M4.5R1) The scene's own loader after the set-up: one wrestler's countdown a frame (the frame's lock), each 3 + his
 * number frames in all; the add-on builds no extra one before all four are loaded */
static int load_left[4];
static void scene_loader(void) {
    MEM(s32, LOAD_LOCK) = 0;
    for (int a = 0; a < 4; a++) {
        u32 r = RECS + 0x318u * (u32)a;
        if (load_left[a] <= 0) continue;
        load_left[a]--;
        MEM(s16, r + R_LOADING) = (s16)(load_left[a] > 3 ? 3 : load_left[a]);
        MEM(s16, r + R_LOADED) = load_left[a] ? -1 : MEM(s16, r + R_WANTED_ID);
        MEM(s32, LOAD_LOCK) = 1;
        if (build_step_frame == frame_no) printf("BAD an extra build step in a frame the scene's loader ran\n");
        return;
    }
}

static void play(s32 start) {
    printf("SCENE %d\n", start);
    MEM(s32, FE_SEQ) = 0x29;
    MEM(s16, SKIPPED) = 0;
    MEM(u32, SHOT) = 0x100u;                             /* (the last scene's shot, taken) */
    MEM(u16, ONSCREEN) = 0;
    MEM(s16, SCENE_SONG) = 0;                            /* (the scene's set-up: lifted.cpp case 41) */
    s16 song = 0, playing = 0;
    for (int a = 0; a < 4; a++) I32(WALK_STATE, a) = -1;
    for (int a = 0; a < 4; a++) {                        /* (milestone 4: built models, nothing played yet) */
        u32 r = RECS + 0x318u * (u32)a;
        MEM(s16, r + R_LOADED) = (s16)(0x100 + a); MEM(s16, r + R_LOADING) = 0; MEM(s32, r + R_DRAW) = 4;
        MEM(s16, r + R_WANTED_ID) = (s16)(0x100 + a);
        load_left[a] = 3 + a;                            /* (M4.5R1: the scene's loader, one wrestler a frame, below) */
        MEM(s16, r + R_ANIMATION) = -1; MEM(s16, r + R_ANIM_FILE) = 0x2DDE; MEM(s16, r + R_FRAME) = 0;
        MEM(u8, r + R_DRIVE_FLAG) = 2; restart[a] = 0; stream_file[a] = -1;
        MEM(u16, MEN_COSTUMES + 2u * (u32)a) = (u16)(a == 1 ? 1 : 0); seen_cost[a] = MEM(u16, MEN_COSTUMES + 2u * (u32)a);
    }
    MEM(s32, CAST_VALUES) = MEM(s32, CAST_VALUES + 4) = MEM(s32, CAST_VALUES + 8) = MEM(s32, CAST_VALUES + 12) = 0;
    MEM(u32, CAST_BELTS) = 0;                            /* (the set-up's cast belt bytes: none) */
    sentinels_set();
    MEM(s32, SCREEN_FADE) = 0;
    MEM(u32, CHANNELS) = SIM_CHANNELS; MEM(s32, N_CHANNELS) = 16;
    for (int k = 0; k < 16; k++) channel_set(k, 0);
    channel_set(0, 900); MEM(s32, AMBIENT_HANDLE) = 900; MEM(s16, AMBIENT_LEVEL) = 0x80; MEM(s32, MUSIC_HANDLE) = 0;
    printf("SND 0 loop 900\n");
    for (int c = 0; c < 128; c++) MEM(s16, CUE_SOUNDS + 2u * (u32)c) = (s16)(c == 70 ? 0x46 : 0x100 + c);
    s32 pos = start;
    int first = 1;
    wait_kind = W_NONE; timer = 0;
    for (frame_no = 0; frame_no < 40000; frame_no++) {
        nmu_on_overlay_frame();
        if (!marks_stock()) printf("LEAK marks still changed at a frame's start\n");
        if (MEM(s32, TITLE_LINE) != -1 || (ent_on && !carriers_same()))   /* (M4.6) */
            printf("BAD title or carriers still lent at a frame's start (%d)\n", MEM(s32, TITLE_LINE));
        if (order == 1) update_wrestlers();
        MEM(s16, SCRIPT_POS) = (s16)pos;
        u32 before = MEM(u32, SHOT);
        MEM(float, 0x80104490u) = -12345.0f;
        show_cast();
        nmu_on_scene_stage(0);
        note_m4();
        if (MEM(s16, SCENE_SONG) != song) { song = MEM(s16, SCENE_SONG); printf("SONG %d %d\n", frame_no, song); }
        if (song > 0 && song != playing) {               /* play_scene_music: a new song, a new handle */
            playing = song; channel_set(1, next_handle); MEM(s32, MUSIC_HANDLE) = next_handle++;
            printf("SND %d music %d\n", frame_no, MEM(s32, MUSIC_HANDLE));
        } else if (song == 0 && playing) {               /* song 0: the music stops at once */
            playing = 0; channel_set(1, 0); MEM(s32, MUSIC_HANDLE) = 0;
            printf("SND %d music 0\n", frame_no);
        } else if (song < 0) playing = -1;               /* (a fade: it plays on, fading; the next song is new) */
        u32 after = MEM(u32, SHOT);
        float e[3], l[3];
        for (u32 k = 0; k < 3; k++) { e[k] = MEM(float, 0x80104490u + 4u * k) + 0.0f; l[k] = MEM(float, 0x8010449Cu + 4u * k) + 0.0f; }   /* (+ 0: no "-0" in the trace) */
        if (!(before & 0x100u) && after == 0x100u)
            printf("SHOT %d custom eye %.0f %.0f %.0f dir %.4f %.4f %.4f\n", pos, e[0], e[1], e[2],
                   (l[0] - e[0]) / 500.0f, (l[1] - e[1]) / 500.0f, (l[2] - e[2]) / 500.0f);
        else if (!(after & 0x100u)) {
            printf("SHOT %d fallback %u mask %u\n", pos, MEM(u32, SHOT_ARG), after & 0xFu);
            MEM(u32, SHOT) = after | 0x100u;             /* frame_scene_shot takes the game's shot */
        }
        if (e[0] != -12345.0f)                           /* (the look point 500 on: back to a point on that line) */
            printf("C %d %.2f %.2f %.2f %.4f %.4f %.4f\n", frame_no, -e[0], e[1], e[2], -(l[0] - e[0]) / 500.0f,
                   (l[1] - e[1]) / 500.0f, (l[2] - e[2]) / 500.0f);
        int go = first || wait_done();
        if (first) { MEM(s32, FE_SEQ) = 0x2A; first = 0; }
        entrance_step();                                 /* (M4.6) the entrance's step after the stage hook */
        if (go) {
            if (MEM(s32, FE_SEQ) == 0x2B) entrance_end();
            MEM(s32, FE_SEQ) = 0x2A;                     /* (after an entrance: back to the commands) */
            printf("RUN %d %d\n", frame_no, pos);
            pos = run(pos);
            timer = 0;
            if (pos < 0) break;
        }
        if (order == 0) update_wrestlers();
        scene_loader();
        draw_wrestlers();
        caption_draw();                                  /* (M4.6) the frame's drawing, the caption last */
        sentinels_check("a frame");
        for (int a = 0; a < 4; a++)
            if (((MEM(u16, ONSCREEN) >> a) & 1) && I32(WALK_STATE, a) > 0)
                printf("F %d %d %.2f %.2f %.2f %d %d %d\n", frame_no, a, REC(a, 0x254, float), REC(a, 0x258, float),
                       REC(a, 0x25C, float), REC(a, 0x260, s32), MEM(s16, ACTOR_ANIM + 2u * (u32)a), I32(WALK_STATE, a));
        timer++;
    }
    MEM(s32, FE_SEQ) = 0x2E;                             /* the scene fades out (play_scene_script case 46) */
    for (int k = 0; k < 16; k++, frame_no++) {
        nmu_on_overlay_frame();
        show_cast();
        nmu_on_scene_stage(0);
        MEM(s32, SCREEN_FADE) = MEM(s32, SCREEN_FADE) + 0x10 > 0xFF ? 0xFF : MEM(s32, SCREEN_FADE) + 0x10;
        note_m4();
        draw_wrestlers();
        sentinels_check("the fade-out");
        for (int a = 0; a < 4; a++) {
            u32 r = RECS + 0x318u * (u32)a;
            if ((MEM(u16, ONSCREEN) >> a) & 1)
                printf("Z %d %d %d %d %d\n", frame_no, a, MEM(s16, r + R_ANIMATION), MEM(s16, r + R_FRAME), MEM(s16, r + R_LENGTH));
        }
    }
    for (int k = 0; k < N_EXTRA; k++)                    /* (the front end hands over here: nothing of theirs left) */
        if (extras[k].state != X_NONE) printf("XLEFT %d %d\n", FIRST_EXTRA + k, extras[k].state);
    MEM(s32, FE_SEQ) = 0x2C;                             /* no story scene any more */
    nmu_on_overlay_frame();                              /* the frame after the scene */
    {
        int loaded = 0;
        for (u32 k = 4; k < 8; k++) loaded += MEM(s8, SLOT_LOADED + k) != 0 || MEM(u32, STREAMS + 0xC0u * k + 8u) != 0;
        printf("XEND %d %d\n", alloc_n, loaded);
    }
    if (!marks_stock()) printf("LEAK marks still changed after the scene\n");
    for (int a = 0; a < 4; a++) printf("CBEND %d %u\n", a, MEM(u8, CAST_BELTS + (u32)a));
    entrance_end();
    printf("TEND %d %d %d %d %d\n", MEM(s32, TITLE_LINE), MEM(s8, CARRIER_TTL), MEM(s8, CARRIER_TTL + 1u),
           MEM(s8, CARRIER_TTL + 2u), MEM(s8, CARRIER_TTL + 3u));
    for (u32 i = 0; i < 4; i++) MEM(s8, CARRIER_TTL + i) = -1;   /* (the next scene's set-up: none) */
    for (int a = 0; a < N_ACTORS; a++) seen_anim[a] = anims[a];   /* (the reset after the scene: no OV line) */
}

int main(int argc, char** argv) {
    if (argc != 2) { fprintf(stderr, "usage: host_test COMMANDS_FILE\n"); return 2; }
    nmu_host_mem = calloc(1, 0x800000);
    FILE* f = fopen(argv[1], "r");
    if (!f || !nmu_host_mem) { perror(argv[1]); return 2; }
    stock_marks();
    MEM(u32, ACTORS) = RECS;
    for (u32 v = 1; v <= SCENE_LAST; v++) MEM(u16, SCENE_ANIMS + 4u * v) = (u16)(0x4400u + v);   /* (M4.5) the values */
    MEM(u32, HEAP_FREE_LIST) = SIM_FREE_BLOCK;           /* (M4.5) the heap: one free block, 1 MB */
    MEM(u32, SIM_FREE_BLOCK) = SIM_FREE_BLOCK; MEM(u32, SIM_FREE_BLOCK + 4u) = 0x10000u;
    MEM(s16, DRAW_COUNT) = 300; MEM(s16, DRAW_RECORDS) = 600;   /* (the scene's own four built)  */
    MEM(s32, TITLE_LINE) = -1; MEM(s8, MENU_CTX) = 8;    /* (M4.6) Story Mode, no title on the line, no carriers */
    for (u32 i = 0; i < 4; i++) MEM(s8, CARRIER_TTL + i) = -1;
    MEM(s32, HANDS_LOADED) = 1;                          /* (M4.5R2) the hand meshes loaded, the four files (the dump's) */
    for (u32 i = 0; i < 4; i++) MEM(u16, HAND_FILES + 2u * i) = 0x2955;
    char kind[4];
    unsigned long a, b;
    long sx, sy, sz;
    s32 n = 0;
    while (fscanf(f, "%3s", kind) == 1) {
        if (kind[0] == 'C' && fscanf(f, "%lx %lu", &a, &b) == 2) {
            MEM(u32, SCRIPTS + 4u * (u32)n) = (u32)a;
            flags_of[n++] = (int)b;
            if ((a >> 28) == 2)                          /* the scene animation table's flags for this command's animation */
                MEM(u16, ANIM_FLAGS + 4u * (u32)(a & 0xFF)) = (u16)((b & 1) ? 0x100 : (b & 2) ? 0x800 : 0);
        }
        else if (kind[0] == 'O' && fscanf(f, "%lu", &a) == 1) order = (int)a;
        else if (kind[0] == 'D' && fscanf(f, "%lu", &a) == 1) a_delay = (int)a;
        else if (kind[0] == 'N' && fscanf(f, "%lu %lx", &a, &b) == 2 && a < 4) MEM(u16, CAST + 2u * (u32)a) = (u16)b;
        else if (kind[0] == 'T' && fscanf(f, "%lx", &a) == 1 && a < 0x1000) has_theme[a] = 1;
        else if (kind[0] == 'P' && fscanf(f, "%lu", &a) == 1) pair_shared = a == 0;
        else if (kind[0] == 'H' && fscanf(f, "%lu", &a) == 1) mirror_side = (int)a;
        else if (kind[0] == 'K' && fscanf(f, "%lu", &a) == 1) show_bodies = (int)a;
        else if (kind[0] == 'L' && fscanf(f, "%lu", &a) == 1) MEM(u32, SIM_FREE_BLOCK + 4u) = (u32)a;
        else if (kind[0] == 'M' && fscanf(f, "%lu %ld %ld %ld %lu", &a, &sx, &sy, &sz, &b) == 5 && a < N_MARKS)
            set_stock((u32)a, (s16)sx, (s16)sy, (s16)sz, (u16)b);   /* (M5.1) a mark's real values */
        else if (kind[0] == 'S' && fscanf(f, "%lu", &a) == 1) play((s32)a);
        else { fprintf(stderr, "bad line\n"); return 2; }
    }
    return 0;
}
