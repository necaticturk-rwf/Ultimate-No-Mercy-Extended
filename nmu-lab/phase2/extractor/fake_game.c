/* fake_game.c -- a stand-in for "Ultimate No Mercy.exe", used ONLY by the lab's automatic Windows test
 * (.github/workflows/nmu-cutscene-lab.yml). It is never put in a lab package.
 *
 * It does what the real game's QA switches do (exe/WWFNoMercyRecomp/src/main/main.cpp WCW_QUIT_AFTER,
 * crash_report.cpp crash_report_qa_snapshot): with WCW_QA_STATE=<x.csv> and WCW_QUIT_AFTER=<s> set, it writes
 * <x.csv> and its "memory" to <x>.rdram.bin (the path with its extension replaced, as std::filesystem's
 * replace_extension does), then exits. The "memory" is a copy of the file NMU_FAKE_DUMP names (a synthetic
 * snapshot made by test_extract.py --make-dump).
 *   NMU_FAKE_MODE=crash   writes crash_reports\crash_20261211_120000_rdram.bin instead (a crash snapshot) and
 *                         no QA snapshot, as a game that crashed before its timer would
 * Every start appends what it saw to fake_game_log.txt in its working folder, so the test can check that the
 * .bat started it in the game's folder with the right switches.
 */
#include <direct.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int copy_file(const char *from, const char *to) {
    FILE *a = fopen(from, "rb"), *b;
    char buf[65536];
    size_t n;
    if (!a) return 1;
    b = fopen(to, "wb");
    if (!b) { fclose(a); return 1; }
    while ((n = fread(buf, 1, sizeof buf, a)) > 0) fwrite(buf, 1, n, b);
    fclose(a);
    return fclose(b) != 0;
}

int main(void) {
    const char *qa = getenv("WCW_QA_STATE"), *quit = getenv("WCW_QUIT_AFTER");
    const char *src = getenv("NMU_FAKE_DUMP"), *mode = getenv("NMU_FAKE_MODE");
    char cwd[1024] = "", dump[1200];
    FILE *log, *csv;
    char *dot, *sep;

    if (!_getcwd(cwd, sizeof cwd)) cwd[0] = 0;
    log = fopen("fake_game_log.txt", "a");
    if (log) {
        fprintf(log, "cwd=%s\nWCW_QA_STATE=%s\nWCW_QUIT_AFTER=%s\nmode=%s\n", cwd, qa ? qa : "(none)",
                quit ? quit : "(none)", mode ? mode : "(none)");
        fclose(log);
    }
    if (mode && strcmp(mode, "crash") == 0) {
        _mkdir("crash_reports");
        if (!src || copy_file(src, "crash_reports\\crash_20261211_120000_rdram.bin")) return 4;
        return 3;                                    /* (a crash: no QA snapshot) */
    }
    if (!qa || !quit || atoi(quit) <= 0) return 0;   /* a normal start: nothing to do */
    csv = fopen(qa, "w");
    if (csv) { fputs("ms,swaps,frame\n", csv); fclose(csv); }
    if (strlen(qa) >= sizeof dump - 16) return 5;
    strcpy(dump, qa);
    dot = strrchr(dump, '.');
    sep = strrchr(dump, '\\');
    if (!sep || (strrchr(dump, '/') && strrchr(dump, '/') > sep)) sep = strrchr(dump, '/');
    if (dot && (!sep || dot > sep)) *dot = 0;
    strcat(dump, ".rdram.bin");
    if (!src || copy_file(src, dump)) return 6;
    return 0;
}
