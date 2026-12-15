/* nmu_extract: NMU Cutscene Lab, Phase 2 -- reads a RAM snapshot of Ultimate No Mercy 0.87.0 and writes the
 * scene engine's tables as text and CSV (TEST_PLAN T-ANI-01, T-ANI-01b, T-CAM-01, T-LOC-01, T-VIC-01).
 *
 *   nmu_extract <snapshot.rdram.bin | crash_..._rdram.bin> [output folder]
 *   nmu_extract --timestamp        (prints YYYYMMDD_HHMMSS, for the launcher's file names)
 *   nmu_extract --version
 *
 * The snapshot is the file the game itself writes (exe/WWFNoMercyRecomp/src/main/crash_report.cpp dump_memory):
 * the N64's 8 MB of RAM (0x80000000..0x807FFFFF) and then the mods' memory. The RAM is kept as 32-bit words in the
 * PC's byte order, so the byte at N64 address A is at file offset (A - 0x80000000) ^ 3 (qa/pages_dump.py reads it
 * the same way). Every address below is from exe/WWFNoMercyRecomp/src/game/lifted.cpp (see the nmu-lab reference documents).
 * Nothing is written to the snapshot or to the game; no ROM data is shipped with this tool.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>
#include <stdarg.h>
#include "labdata.h"

#ifdef _WIN32
#include <wchar.h>
#include <direct.h>
typedef wchar_t pchar;
#define PS(s) L##s
#define pfopen _wfopen
#define pmkdir(p) _wmkdir(p)
#define plen wcslen
#define pcpy wcscpy
#define pcat wcscat
#define pcmp wcscmp
#define PFMT "%ls"
#else
#include <sys/stat.h>
typedef char pchar;
#define PS(s) s
#define pfopen fopen
#define pmkdir(p) mkdir(p, 0777)
#define plen strlen
#define pcpy strcpy
#define pcat strcat
#define pcmp strcmp
#define PFMT "%s"
#endif

#define TOOL_VERSION "1.0 (" LAB_VERSION ")"
#define RAM_BASE 0x80000000u
#define RAM_SIZE 0x800000u

/* addresses (lifted.cpp's field names) */
#define A_MENU_CAMERA_MOVES   0x80104470u  /* menu_camera_moves: pointer to the camera move table in use */
#define A_SCENE_CAMERA_MOVES  0x80124148u  /* scene_camera_moves (ovl_b), installed by start_scene_overlay */
#define A_MENU_CAMERA_VALUES  0x80104540u  /* x, y, z, angle x, y, z (f32) */
#define A_SCENE_STAGE_BY_SCENE 0x80125870u /* 28 bytes */
#define A_SCENE_ANIMATIONS    0x8012588Cu  /* 61 x {u16 value, u16 flags} */
#define A_ANIM_CAM_HEIGHTS    0x80125980u  /* 4 x s16 */
#define A_VICTORY_SCENES      0x80125988u  /* 6 x {u16 superstar, u16 scene, u16 song} */
#define A_SCENE_MARKS         0x801259ACu  /* 99 x {s16 x, y, z, u16 facing} */
#define A_SCENE_SCRIPT        0x80125CF8u  /* the scene script's commands */
#define A_SCENE_ACTORS        0x80106128u  /* pointer to 4 x 0x318 scene actor records */
#define A_FRONT_END_SEQUENCE  0x800A872Cu  /* s32; 0x29..0x2E = the story-scene sequences */
#define A_CAMERA_SHOT_MEMORY  0x800F5594u
#define A_SCENE_POSITION      0x80133C40u  /* victory_scene: the script position being played (s16) */
#define A_SCENE_ONSCREEN_MASK 0x80133C48u
#define A_SCENE_SHOT_ARG      0x80133C60u
#define A_SCENE_SHOT          0x80133C68u
#define A_SCENE_SONG          0x80133C88u
#define A_SCENE_RUNNING_FX    0x80133C8Au
#define A_SCENE_MEN           0x80133C8Eu  /* s16 x 4 */
#define A_SCENE_PLACES        0x8015C850u  /* 8 x {f32 x, y, z; s32 facing} */
#define A_SCENE_STAGE         0x8015C8E0u
#define A_SCENE_ACTOR_ANIMS   0x8015CCCCu  /* s16 x 4 */

static unsigned char* ram;

static int in_ram(uint32_t a, uint32_t n) { return a >= RAM_BASE && (uint64_t)(a - RAM_BASE) + n <= RAM_SIZE; }
static uint8_t u8(uint32_t a) { return in_ram(a, 1) ? ram[(a - RAM_BASE) ^ 3] : 0; }
static uint16_t u16(uint32_t a) { return (uint16_t)((u8(a) << 8) | u8(a + 1)); }
static int16_t s16(uint32_t a) { return (int16_t)u16(a); }
static uint32_t u32(uint32_t a) { return ((uint32_t)u16(a) << 16) | u16(a + 2); }
static float f32(uint32_t a) { uint32_t v = u32(a); float f; memcpy(&f, &v, 4); return f; }

static const char* roster_name(int id) {
    for (int i = 0; i < ROSTER_N; i++) if (ROSTER[i].id == (uint16_t)id) return ROSTER[i].name;
    return "";
}

static const char* anim_kind(unsigned v) {
    /* update_entrance_actor (lifted.cpp:142998-143025) takes the value as s16: 0 -> -5; 0xFFFA-0xFFFF -> -6..-1, the
       actor's stance tables by its flags (actor_animation_file, lifted.cpp:74332+). The game's own table holds 0xFFFB. */
    if (v == 0) return "0: stance (animation -5)";
    if (v == 0xFFFB) return "stance (animation -5: the actor's stance, by its flags)";
    if (v >= 0xFFFA) return "stance (animation -1..-6: the actor's stance tables, by its flags)";
    if (v <= 0x123) return "relative: index into the actor's own table";
    if (v >= 0x2DD9 && v <= 0x4C02) return "absolute: one animation file for everyone";
    return "other: fallback file 0x2DDE";
}

static void flags_text(unsigned f, char* out, size_t n) {
    char tmp[256] = "";
    unsigned obj = f & 0x1F;
    if (obj == 31) strcat(tmp, "object: own weapon; ");
    else if (obj) { char b[48]; snprintf(b, sizeof b, "object: kind %u; ", obj - 1); strcat(tmp, b); }
    if (f & 0x100) strcat(tmp, "ENTRANCE ring (0x100); ");
    if (f & 0x200) strcat(tmp, "ENTRANCE bit 0x200; ");
    if (f & 0x400) strcat(tmp, "ENTRANCE tag (0x400); ");
    if (f & 0x800) strcat(tmp, "WALK (0x800); ");
    if (f & 0x3000) { char b[48]; snprintf(b, sizeof b, "camera height #%u; ", (f >> 12) & 3); strcat(tmp, b); }
    if (f & 0x8000) strcat(tmp, "look point: match wrestler (0x8000); ");
    if (f & 0x4000) strcat(tmp, "bit 0x4000 (unknown); ");
    if (f & 0xE0) { char b[48]; snprintf(b, sizeof b, "bits 0x%02X (unknown); ", f & 0xE0); strcat(tmp, b); }
    size_t l = strlen(tmp);
    if (l >= 2) tmp[l - 2] = 0;
    snprintf(out, n, "%s", tmp[0] ? tmp : "none");
}

/* ---- camera paths ---- */
typedef struct { int count; int16_t last_value, last_time; } PathInfo;
static PathInfo path_info(uint32_t path) {
    PathInfo p = {0, 0, 0};
    if (!in_ram(path, 4)) { p.count = -1; return p; }
    while (p.count < 4096 && in_ram(path + 4 * p.count, 4) && s16(path + 4 * p.count + 2) != 0x7FFF) p.count++;
    if (p.count >= 4096) { p.count = -1; return p; }
    if (p.count > 0) { p.last_value = s16(path + 4 * (p.count - 1)); p.last_time = s16(path + 4 * (p.count - 1) + 2); }
    return p;
}
static const char* motion_of(int first_count) {
    if (first_count < 0) return "unreadable";
    if (first_count < 4 && first_count != 2) return "CUT (select_menu_camera_move)";
    if (first_count == 2) return "GLIDE (straight line)";
    return "GLIDE (spline)";
}

static FILE* open_out(const pchar* dir, const pchar* name) {
    pchar path[1024];
    if (plen(dir) + plen(name) + 2 >= 1024) return NULL;
    pcpy(path, dir);
    pcat(path, PS("/"));
    pcat(path, name);
    FILE* f = pfopen(path, PS("wb"));
    if (!f) fprintf(stderr, "nmu_extract: can't write " PFMT "\n", path);
    return f;
}

/* writes to the report and, for short lines, the console */
static FILE* REP;
static void rep(const char* fmt, ...) __attribute__((format(printf, 1, 2)));
static void rep(const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vfprintf(REP, fmt, ap);
    va_end(ap);
}

#ifdef _WIN32
int wmain(int argc, wchar_t** argv) {
#else
int main(int argc, char** argv) {
#endif
    if (argc >= 2 && !pcmp(argv[1], PS("--timestamp"))) {
        time_t t = time(NULL);
        struct tm* lt = localtime(&t);
        printf("%04d%02d%02d_%02d%02d%02d\n", lt->tm_year + 1900, lt->tm_mon + 1, lt->tm_mday, lt->tm_hour, lt->tm_min, lt->tm_sec);
        return 0;
    }
    if (argc >= 2 && !pcmp(argv[1], PS("--version"))) {
        printf("nmu_extract %s\n", TOOL_VERSION);
        return 0;
    }
    if (argc < 2) {
        printf("NMU Cutscene Lab snapshot reader %s\n\n"
               "Usage: nmu_extract <snapshot.rdram.bin> [output folder]\n"
               "Or drag a .rdram.bin file onto nmu_extract.exe (or onto \"2 - Read a snapshot.bat\").\n", TOOL_VERSION);
        return 1;
    }
    const pchar* in = argv[1];
    FILE* f = pfopen(in, PS("rb"));
    if (!f) { fprintf(stderr, "nmu_extract: can't open " PFMT "\n", in); return 1; }
    ram = (unsigned char*)malloc(RAM_SIZE);
    if (!ram) { fclose(f); return 1; }
    size_t got = fread(ram, 1, RAM_SIZE, f);
    fseek(f, 0, SEEK_END);
    long total = ftell(f);
    fclose(f);
    if (got < RAM_SIZE) {
        fprintf(stderr, "nmu_extract: " PFMT " is %ld bytes; a snapshot is at least 8 MB (8388608 bytes).\n", in, total);
        return 1;
    }

    /* the output folder: given, or <snapshot name>_report beside it */
    pchar dir[1024];
    if (argc >= 3) {
        if (plen(argv[2]) >= 1000) return 1;
        pcpy(dir, argv[2]);
    } else {
        if (plen(in) >= 1000) return 1;
        pcpy(dir, in);
        size_t l = plen(dir);
        const pchar* ends[] = {PS(".rdram.bin"), PS("_rdram.bin"), PS(".bin")};
        for (int k = 0; k < 3; k++) {
            size_t e = plen(ends[k]);
            if (l > e && !memcmp(dir + l - e, ends[k], e * sizeof(pchar))) { dir[l - e] = 0; break; }
        }
        pcat(dir, PS("_report"));
    }
    /* make the folder and any missing parents */
    for (size_t i = 1; dir[i]; i++) {
        if (dir[i] == '/' || dir[i] == '\\') {
            pchar keep = dir[i];
            if (i == 2 && dir[1] == ':') continue;          /* C:\ */
            dir[i] = 0;
            pmkdir(dir);
            dir[i] = keep;
        }
    }
    pmkdir(dir);
    REP = open_out(dir, PS("report.txt"));
    if (!REP) return 2;

    char buf[512];
    int warnings = 0;
    time_t now = time(NULL);
    char when[64];
    strftime(when, sizeof when, "%Y-%m-%d %H:%M:%S", localtime(&now));
    rep("NMU Cutscene Lab - snapshot report\r\n");
    rep("Tool: nmu_extract %s   Written: %s\r\n", TOOL_VERSION, when);
    rep("\nSnapshot file size: %ld bytes (the first 8388608 are the N64 RAM read here)\r\n", total);
    rep("Game: Ultimate No Mercy 0.87.0 (the addresses are this version's: exe/WWFNoMercyRecomp/src/game/lifted.cpp)\r\n");
    rep("Status of every value below: READ FROM YOUR SNAPSHOT (it is the game's own data at that moment).\r\n");
    rep("What the values MEAN is from the source code; how they LOOK in the game still needs the labs.\r\n");

    /* ---------------------------------------------------------------- 0. checks */
    uint32_t moves = u32(A_MENU_CAMERA_MOVES);
    uint32_t actors = u32(A_SCENE_ACTORS);
    int32_t seq = (int32_t)u32(A_FRONT_END_SEQUENCE);
    int plaus = 0, redirect = 0;
    for (int i = 0; i < 61; i++) {
        unsigned v = u16(A_SCENE_ANIMATIONS + 4 * i);
        if (v <= 0x123 || (v >= 0x2DD9 && v <= 0x4C02) || v >= 0xFFFA) plaus++;
    }
    const int tids[5] = {18, 19, 20, 21, 24}, tvals[5] = {227, 228, 229, 230, 235};
    for (int k = 0; k < 5; k++) if (u16(A_SCENE_ANIMATIONS + 4 * tids[k]) == tvals[k]) redirect++;
    rep("\r\n== 0. CHECKS ==\r\n");
    rep("Front-end sequence (0x800A872C): 0x%02X  %s\r\n", (unsigned)seq,
        seq >= 0x29 && seq <= 0x2E ? "= a story scene sequence (0x29-0x2E): GOOD, the snapshot was taken in a scene"
                                   : "= NOT a story scene sequence: the scene tables may not be loaded");
    if (!(seq >= 0x29 && seq <= 0x2E)) warnings++;
    rep("Camera move table in use (0x80104470): 0x%08X  %s\r\n", moves,
        moves == A_SCENE_CAMERA_MOVES ? "= the scene overlay's table 0x80124148: GOOD"
                                      : (in_ram(moves, 8) ? "= another table (not the scene overlay's): read with care" : "= not a RAM address"));
    if (moves != A_SCENE_CAMERA_MOVES) warnings++;
    rep("Animation table plausibility: %d of 61 values are 0..291, 0x2DD9..0x4C02 or a stance 0xFFFA..0xFFFF (%s)\r\n", plaus,
        plaus == 61 ? "GOOD" : "some values are unusual: is the scene overlay loaded?");
    if (plaus != 61) warnings++;
    rep("Custom-story taunt redirect (IDs 18-21, 24 = 227-230, 235; mod/src/story.c): %s\r\n",
        redirect == 5 ? "ACTIVE (a custom story is running: 18-21 and 24 show the redirect, not the game's own values)"
                      : redirect == 0 ? "not active (the game's own values for 18-21 and 24)" : "PARTLY (unexpected)");
    rep("Scene actor records (0x80106128): 0x%08X %s\r\n", actors, in_ram(actors, 4 * 0x318) ? "(in RAM: GOOD)" : "(not in RAM: no actor data)");
    if (!in_ram(actors, 4 * 0x318)) warnings++;
    rep("Warnings: %d\r\n", warnings);

    /* ---------------------------------------------------------------- 1. animations (T-ANI-01) */
    FILE* ca = open_out(dir, PS("animations.csv"));
    rep("\r\n== 1. SCENE ANIMATIONS 0-60 (T-ANI-01) at 0x8012588C ==\r\n");
    rep("ID  name               value   (hex)  kind                                         flags   meaning of the flags\r\n");
    if (ca) fprintf(ca, "id,name,value,value_hex,kind,flags_hex,flags_meaning,lab_codes\r\n");
    int entr_ids[61], n_entr = 0;
    for (int i = 0; i < 61; i++) {
        unsigned v = u16(A_SCENE_ANIMATIONS + 4 * i), fl = u16(A_SCENE_ANIMATIONS + 4 * i + 2);
        flags_text(fl, buf, sizeof buf);
        if (fl & 0x700) entr_ids[n_entr++] = i;
        rep("%2d  %-18s %5u  0x%04X  %-44s 0x%04X  %s\r\n", i, ANIM_NAMES[i][0] ? ANIM_NAMES[i] : "(unnamed)", v, v,
            anim_kind(v), fl, buf);
        if (ca) fprintf(ca, "%d,\"%s\",%u,0x%04X,\"%s\",0x%04X,\"%s\",\"%s\"\r\n", i, ANIM_NAMES[i], v, v, anim_kind(v), fl, buf,
                        ANIM_LAB_CODES[i]);
    }
    if (ca) fclose(ca);
    rep("Camera height offsets (0x80125980, by flag bits 12-13): %d %d %d %d\r\n", s16(A_ANIM_CAM_HEIGHTS), s16(A_ANIM_CAM_HEIGHTS + 2),
        s16(A_ANIM_CAM_HEIGHTS + 4), s16(A_ANIM_CAM_HEIGHTS + 6));
    rep("IDs with ENTRANCE flags (0x700: they start an entrance wherever they are played):");
    if (!n_entr) rep(" none");
    for (int k = 0; k < n_entr; k++) rep(" %d", entr_ids[k]);
    rep("\r\n  Animation Lab note: an ID listed here other than 0 and 26 starts an entrance in the lab's ring scenes.\r\n");
    rep("  Its lab steps are:");
    for (int k = 0; k < n_entr; k++) if (entr_ids[k] != 0 && entr_ids[k] != 26) rep(" [%d: %s]", entr_ids[k], ANIM_LAB_CODES[entr_ids[k]]);
    rep("\r\n");

    /* ---------------------------------------------------------------- 2. camera moves (T-CAM-01) */
    FILE* cm = open_out(dir, PS("camera_moves.csv"));
    FILE* cp = open_out(dir, PS("camera_paths.csv"));
    rep("\r\n== 2. CAMERA MOVES (T-CAM-01): table at 0x%08X ==\r\n", moves);
    if (cm) fprintf(cm, "entry,from_page,to_page,paths_ptr,points_x,points_y,points_z,points_ax,points_ay,points_az,"
                        "end_x,end_y,end_z,end_ax,end_ay,end_az,last_time,motion,scene_shot,known_shot_use\r\n");
    if (cp) fprintf(cp, "entry,from_page,to_page,path,path_name,point,value,time\r\n");
    static const char* pn[6] = {"x", "y", "z", "angle_x", "angle_y", "angle_z"};
    int n_moves = 0;
    if (in_ram(moves, 8)) {
        for (uint32_t e = moves; in_ram(e, 8) && u32(e) != 0 && n_moves < 1024; e += 8, n_moves++) {
            uint32_t paths = u32(e);
            unsigned from = u16(e + 4), to = u16(e + 6);
            PathInfo pi[6];
            for (int k = 0; k < 6; k++) pi[k] = path_info(in_ram(paths + 4 * k, 4) ? u32(paths + 4 * k) : 0);
            int scene_shot = from == 0x37 ? (int)to : (to == 0x37 ? (int)from : -1);
            const char* use = "";
            for (int k = 0; k < KNOWN_SHOTS_N; k++) if (KNOWN_SHOTS[k].shot == scene_shot) use = KNOWN_SHOTS[k].use;
            if (cm) {
                fprintf(cm, "%d,%u,%u,0x%08X", n_moves, from, to, paths);
                for (int k = 0; k < 6; k++) fprintf(cm, ",%d", pi[k].count);
                for (int k = 0; k < 6; k++) fprintf(cm, ",%d", pi[k].last_value);
                fprintf(cm, ",%d,\"%s\",%d,\"%s\"\r\n", pi[0].last_time, motion_of(pi[0].count), scene_shot, use);
            }
            if (cp) for (int k = 0; k < 6; k++) {
                uint32_t pa = in_ram(paths + 4 * k, 4) ? u32(paths + 4 * k) : 0;
                for (int q = 0; q < pi[k].count; q++)
                    fprintf(cp, "%d,%u,%u,%d,%s,%d,%d,%d\r\n", n_moves, from, to, k, pn[k], q, s16(pa + 4 * q), s16(pa + 4 * q + 2));
            }
        }
    }
    if (cm) fclose(cm);
    if (cp) fclose(cp);
    rep("Entries: %d (every one is in camera_moves.csv, every path point in camera_paths.csv)\r\n", n_moves);
    rep("\r\nThe 44 documented scene shots (the scene camera plays move 0x37 -> shot; CAMERA_REFERENCE section 2.1):\r\n");
    rep("shot place        forward  backward  motion                         end x  end y  end z   ang x  ang y  ang z  built for\r\n");
    int found = 0;
    for (int k = 0; k < KNOWN_SHOTS_N; k++) {
        int S = KNOWN_SHOTS[k].shot, fwd = -1, bwd = -1, i = 0;
        for (uint32_t e = moves; in_ram(moves, 8) && in_ram(e, 8) && u32(e) != 0 && i < n_moves; e += 8, i++) {
            if (u16(e + 4) == 0x37 && u16(e + 6) == S) fwd = i;
            if (u16(e + 4) == S && u16(e + 6) == 0x37) bwd = i;
        }
        int use = fwd >= 0 ? fwd : bwd;
        if (use >= 0) {
            found++;
            uint32_t paths = u32(moves + 8 * use);
            PathInfo pi[6];
            for (int q = 0; q < 6; q++) pi[q] = path_info(in_ram(paths + 4 * q, 4) ? u32(paths + 4 * q) : 0);
            rep("%4d %-12s %7d  %8d  %-30s %6d %6d %6d  %6d %6d %6d  %s\r\n", S, KNOWN_SHOTS[k].place, fwd, bwd, motion_of(pi[0].count),
                pi[0].last_value, pi[1].last_value, pi[2].last_value, pi[3].last_value, pi[4].last_value, pi[5].last_value, KNOWN_SHOTS[k].use);
        } else {
            rep("%4d %-12s       -         -  NOT IN THE TABLE: the camera would not move  %s\r\n", S, KNOWN_SHOTS[k].place, KNOWN_SHOTS[k].use);
        }
    }
    rep("Found: %d of %d documented shots.\r\n", found, KNOWN_SHOTS_N);
    rep("\r\nOther moves that start or end on page 0x37 (scene shots NOT in the compiler's tables: candidates for T-CAM-06,\r\n");
    rep("UNTESTED -- try them only from a new lab story, never on an important save):\r\n");
    {
        int i = 0, any = 0;
        for (uint32_t e = moves; in_ram(moves, 8) && in_ram(e, 8) && u32(e) != 0 && i < n_moves; e += 8, i++) {
            unsigned from = u16(e + 4), to = u16(e + 6);
            int S = from == 0x37 ? (int)to : (to == 0x37 ? (int)from : -1);
            if (S < 0) continue;
            int known = 0;
            for (int k = 0; k < KNOWN_SHOTS_N; k++) if (KNOWN_SHOTS[k].shot == S) known = 1;
            if (known) continue;
            PathInfo p0 = path_info(in_ram(u32(e), 4) ? u32(u32(e)) : 0);
            rep("  entry %3d: %s shot %d (%s)\r\n", i, from == 0x37 ? "0x37 ->" : "<- 0x37 (backward)", S, motion_of(p0.count));
            any = 1;
        }
        if (!any) rep("  none\r\n");
    }
    rep("Current camera (0x80104540): x %.1f y %.1f z %.1f  angles %.1f %.1f %.1f; shot memory %d; scene shot arg %d; scene shot 0x%X\r\n",
        f32(A_MENU_CAMERA_VALUES), f32(A_MENU_CAMERA_VALUES + 4), f32(A_MENU_CAMERA_VALUES + 8), f32(A_MENU_CAMERA_VALUES + 12),
        f32(A_MENU_CAMERA_VALUES + 16), f32(A_MENU_CAMERA_VALUES + 20), (int)(int32_t)u32(A_CAMERA_SHOT_MEMORY),
        (int)(int32_t)u32(A_SCENE_SHOT_ARG), u32(A_SCENE_SHOT));

    /* ---------------------------------------------------------------- 3. marks (T-LOC-01) */
    FILE* mk = open_out(dir, PS("marks.csv"));
    rep("\r\n== 3. CHARACTER MARKS 0-98 (T-LOC-01) at 0x801259AC ==\r\n");
    rep("mark      x      y      z  facing (hex)   deg if 65536/turn  deg if 4096/turn (low 12 bits)  owner (from the compiler's tables)\r\n");
    if (mk) fprintf(mk, "mark,x,y,z,facing,facing_hex,deg_if_65536,deg_if_4096,owner\r\n");
    unsigned maxf = 0;
    for (int m = 0; m < 99; m++) {
        uint32_t a = A_SCENE_MARKS + 8 * m;
        unsigned fc = u16(a + 6);
        if (fc > maxf) maxf = fc;
        rep("%4d %6d %6d %6d  %6u (0x%04X)  %8.1f           %8.1f          %s\r\n", m, s16(a), s16(a + 2), s16(a + 4), fc, fc,
            fc * 360.0 / 65536.0, (fc & 0xFFF) * 360.0 / 4096.0, MARK_OWNERS[m]);
        if (mk) fprintf(mk, "%d,%d,%d,%d,%u,0x%04X,%.2f,%.2f,\"%s\"\r\n", m, s16(a), s16(a + 2), s16(a + 4), fc, fc,
                        fc * 360.0 / 65536.0, (fc & 0xFFF) * 360.0 / 4096.0, MARK_OWNERS[m]);
    }
    if (mk) fclose(mk);
    rep("Largest facing value: %u (%s)\r\n", maxf, maxf < 4096 ? "all below 4096: a 4096-per-turn unit is likely" : "values reach 4096 or more: 65536 per turn is likely");

    /* ---------------------------------------------------------------- 4. stage lookup */
    FILE* sl = open_out(dir, PS("stage_lookup.csv"));
    rep("\r\n== 4. SCENE STAGE LOOKUP (scene_stage_by_scene, 28 bytes at 0x80125870) ==\r\n");
    rep("A stage of 25 or more means no set is built (lifted.cpp:136509-136528).\r\n");
    if (sl) fprintf(sl, "scene_index,meaning,stage\r\n");
    for (int i = 0; i < 28; i++) {
        unsigned st = u8(A_SCENE_STAGE_BY_SCENE + i);
        rep("  scene %-45s -> stage %3u%s\r\n", SCENE_INDEX_NAMES[i], st, st >= 25 ? " (none)" : "");
        if (sl) fprintf(sl, "%d,\"%s\",%u\r\n", i, SCENE_INDEX_NAMES[i], st);
    }
    if (sl) fclose(sl);

    /* ---------------------------------------------------------------- 5. victory scenes (T-VIC-01) */
    FILE* vs = open_out(dir, PS("victory_scenes.csv"));
    rep("\r\n== 5. VICTORY SCENE TABLE (T-VIC-01) at 0x80125988, 6 x {Superstar, scene, song} ==\r\n");
    if (vs) fprintf(vs, "entry,superstar_hex,superstar_name,scene_hex,song\r\n");
    for (int i = 0; i < 6; i++) {
        uint32_t a = A_VICTORY_SCENES + 6 * i;
        unsigned id = u16(a), sc = u16(a + 2), so = u16(a + 4);
        rep("  %d: Superstar 0x%04X %-20s scene 0x%04X  song %u\r\n", i, id, roster_name(id), sc, so);
        if (vs) fprintf(vs, "%d,0x%04X,\"%s\",0x%04X,%u\r\n", i, id, roster_name(id), sc, so);
    }
    if (vs) fclose(vs);

    /* ---------------------------------------------------------------- 6. scene actors (T-ANI-01b) */
    FILE* sa = open_out(dir, PS("scene_actors.csv"));
    FILE* aa = open_out(dir, PS("actor_animations.csv"));
    FILE* ot = open_out(dir, PS("own_tables.csv"));
    rep("\r\n== 6. SCENE ACTORS AND THEIR OWN ANIMATION TABLES (T-ANI-01b) ==\r\n");
    if (sa) fprintf(sa, "actor,record,wanted_hex,wanted_name,loaded_hex,loaded_name,costume,item_word_hex,item_bits_3_7,belt_bits_8_12,x,y,z,facing,current_anim\r\n");
    if (aa) fprintf(aa, "actor,superstar,scene_id,scene_name,scene_value,kind,own_table_value\r\n");
    if (ot) fprintf(ot, "actor,superstar,index,value,value_hex\r\n");
    if (in_ram(actors, 4 * 0x318)) {
        for (int a = 0; a < 4; a++) {
            uint32_t r = actors + a * 0x318;
            int wanted = s16(r + 0x264), loaded = s16(r + 0x266);
            unsigned it = u16(r + 0x26A);
            const char* nm = roster_name(loaded >= 0 ? loaded : wanted);
            rep("\r\nActor %d: record 0x%08X  Superstar wanted 0x%04X loaded 0x%04X  %s  costume %d\r\n", a, r, wanted & 0xFFFF,
                loaded & 0xFFFF, nm[0] ? nm : "(not a built-in name)", s16(r + 0x26C));
            rep("  item word 0x%04X (bits 3-7: %d, bits 8-12: %d)  place %.1f %.1f %.1f facing %d  current scene animation %d\r\n", it,
                (int)((it >> 3) & 31), (int)((it >> 8) & 31), f32(r + 0x254), f32(r + 0x258), f32(r + 0x25C),
                (int)(int32_t)u32(r + 0x260), s16(A_SCENE_ACTOR_ANIMS + 2 * a));
            if (sa) fprintf(sa, "%d,0x%08X,0x%04X,\"%s\",0x%04X,\"%s\",%d,0x%04X,%d,%d,%.2f,%.2f,%.2f,%d,%d\r\n", a, r, wanted & 0xFFFF,
                            roster_name(wanted), loaded & 0xFFFF, roster_name(loaded), s16(r + 0x26C), it, (int)((it >> 3) & 31),
                            (int)((it >> 8) & 31), f32(r + 0x254), f32(r + 0x258), f32(r + 0x25C), (int)(int32_t)u32(r + 0x260),
                            s16(A_SCENE_ACTOR_ANIMS + 2 * a));
            rep("  The scene IDs that are relative, and what THIS actor's own table holds there:\r\n  ");
            int col = 0;
            for (int i = 0; i < 61; i++) {
                unsigned v = u16(A_SCENE_ANIMATIONS + 4 * i);
                unsigned own = (v >= 1 && v <= 0x123) ? u16(r + 4 + 2 * v) : 0;
                if (aa) {
                    char ov[16] = "";
                    if (v >= 1 && v <= 0x123) snprintf(ov, sizeof ov, "0x%04X", own);
                    fprintf(aa, "%d,\"%s\",%d,\"%s\",%u,\"%s\",%s\r\n", a, nm, i, ANIM_NAMES[i], v, anim_kind(v), ov);
                }
                if (v >= 1 && v <= 0x123) {
                    rep("[%d->%u: 0x%04X] ", i, v, own);
                    if (++col % 6 == 0) rep("\r\n  ");
                }
            }
            rep("\r\n  Key entries: laugh 14 -> %s; own taunts 227-230: 0x%04X 0x%04X 0x%04X 0x%04X; win taunt 235: 0x%04X\r\n",
                (u16(A_SCENE_ANIMATIONS + 4 * 14) >= 1 && u16(A_SCENE_ANIMATIONS + 4 * 14) <= 0x123) ? "relative (see above)" : "absolute (same for everyone)",
                u16(r + 4 + 2 * 227), u16(r + 4 + 2 * 228), u16(r + 4 + 2 * 229), u16(r + 4 + 2 * 230), u16(r + 4 + 2 * 235));
            if (ot) for (int i = 1; i <= 0x123; i++) fprintf(ot, "%d,\"%s\",%d,%u,0x%04X\r\n", a, nm, i, u16(r + 4 + 2 * i), u16(r + 4 + 2 * i));
        }
    } else {
        rep("No scene actor records in RAM.\r\n");
    }
    if (sa) fclose(sa);
    if (aa) fclose(aa);
    if (ot) fclose(ot);

    /* ---------------------------------------------------------------- 7. the scene being played */
    rep("\r\n== 7. THE SCENE BEING PLAYED ==\r\n");
    rep("Script position 0x%04X; on screen mask 0x%X; scene stage %d; song %d; running effect %d\r\n", u16(A_SCENE_POSITION),
        u16(A_SCENE_ONSCREEN_MASK), s16(A_SCENE_STAGE), s16(A_SCENE_SONG), s16(A_SCENE_RUNNING_FX));
    rep("Scene men (0x80133C8E):");
    for (int i = 0; i < 4; i++) rep(" 0x%04X %s;", u16(A_SCENE_MEN + 2 * i), roster_name(u16(A_SCENE_MEN + 2 * i)));
    rep("\r\nScene places (0x8015C850; 0-3 the men, 4-7 their walk targets):\r\n");
    for (int i = 0; i < 8; i++) {
        uint32_t a = A_SCENE_PLACES + 16 * i;
        rep("  slot %d: %.1f %.1f %.1f facing %d\r\n", i, f32(a), f32(a + 4), f32(a + 8), (int)(int32_t)u32(a + 12));
    }
    rep("First 48 script commands at 0x80125CF8 (the scene scripts; a custom story's own when one runs):\r\n  ");
    for (int i = 0; i < 48; i++) {
        rep("%08X ", u32(A_SCENE_SCRIPT + 4 * i));
        if (i % 8 == 7) rep("\r\n  ");
    }
    rep("\r\nEnd of report. Files beside this one: animations.csv, camera_moves.csv, camera_paths.csv, marks.csv,\r\n"
        "stage_lookup.csv, victory_scenes.csv, scene_actors.csv, actor_animations.csv, own_tables.csv\r\n");
    fclose(REP);

    printf("nmu_extract %s\n", TOOL_VERSION);
    printf("  scene sequence: %s\n", seq >= 0x29 && seq <= 0x2E ? "yes (a story scene)" : "NO (not taken in a scene)");
    printf("  camera table:   %s\n", moves == A_SCENE_CAMERA_MOVES ? "the scene overlay's" : "another one");
    printf("  animations:     %d of 61 plausible; taunt redirect %s\n", plaus, redirect == 5 ? "active" : "not active");
    printf("  camera moves:   %d (documented shots found: %d of %d)\n", n_moves, found, KNOWN_SHOTS_N);
    printf("  warnings:       %d\n", warnings);
    printf("Report written to: " PFMT "\n", dir);
    free(ram);
    return 0;
}
