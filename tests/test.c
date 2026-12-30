/* test.exe [unpacked game exe]: pacing maths, and that every pattern matches the game exactly once. */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <windows.h>
#include "../src/pace.h"
#include "../src/sites.h"
static int bad;
#define CHECK(c, ...) do { if (!(c)) { bad = 1; printf("FAIL %s: ", #c); printf(__VA_ARGS__); puts(""); } } while (0)
static void run(const char *name, double fps, double jitter, unsigned native, double speed_tol)
{
    pace_t p = {0}; double real = 0, game = 0, worst = 0; srand(1);
    for (int i = 0; i < 20000; i++) {
        double dt = 1 / fps * (1 + jitter * (2.0 * rand() / RAND_MAX - 1));
        unsigned n = pace_next(&p, dt, native);
        real += dt; game += 1.0 / n;
        CHECK(n >= PACE_MIN_FPS && n <= native, "%s n=%u", name, n);
        CHECK(n == native || (n != 30 && n != 60 && n != 120), "%s reserved n=%u", name, n);
        if (i > 100) worst = fmax(worst, fabs(1.0 / n - 1 / fps) * fps);
    }
    printf("%-14s speed=%.5f worst step error=%.1f%%\n", name, game / real, worst * 100);
    CHECK(fabs(game / real - 1) < speed_tol, "%s speed %f", name, game / real);
}
/* Moving between two rates and back must not build up an error; only the part carried forward is outstanding. */
static void change(double a, double b)
{
    pace_t p = {0}; double real = 0, game = 0;
    for (int i = 0; i < 200000; i++) { double dt = 1 / (i / 1000 % 2 ? b : a); real += dt; game += 1.0 / pace_next(&p, dt, 120); }
    printf("%g <-> %g drift=%.1f ms\n", a, b, (game - real) * 1000);
    CHECK(fabs(game - real) <= 0.05, "drift");
}
int main(int c, char **v)
{
    change(120, 44); change(44, 120); change(100, 25); change(90, 60);
    run("steady 120", 120, 0, 120, 1e-4); run("jitter 119", 119, .1, 120, 2e-3); run("90", 90, .15, 120, 1e-3); run("60", 60, .1, 120, 1e-3);
    run("45", 45, .2, 120, 1e-3); run("30", 30, .1, 120, 1e-3); run("22", 22, .1, 120, 1e-3); run("menu 60", 60, 0, 60, 1e-4); run("50 of 60", 50, .2, 60, 1e-3);
    pace_t p = {0};
    CHECK(pace_next(&p, 0, 120) == 120, "zero"); CHECK(pace_next(&p, NAN, 120) == 120, "nan"); CHECK(pace_next(&p, 5, 120) == PACE_MIN_FPS, "hitch");
    CHECK(p.debt == 0, "hitch debt");
    if (c > 1) {
        FILE *f = fopen(v[1], "rb"); if (!f) { puts("no exe"); return 1; }
        _fseeki64(f, 0, SEEK_END); size_t n = _ftelli64(f); rewind(f); uint8_t *b = malloc(n); fread(b, 1, n, f); fclose(f);
        IMAGE_NT_HEADERS64 *nt = (void *)(b + ((IMAGE_DOS_HEADER *)b)->e_lfanew); IMAGE_SECTION_HEADER *t = IMAGE_FIRST_SECTION(nt);
        uint8_t *text = b + t->PointerToRawData; uintptr_t at[S_COUNT]; int k = sites_find(text, t->SizeOfRawData, at, 0, S_COUNT);
        CHECK(k == S_COUNT, "site %d", k);
        static const unsigned want[S_COUNT] = {0x1203a0, 0x15fe600, 0x146af90, 0xc1089b, 0xb56d3e, 0x156d840, 0x1573510, 0x90f460, 0x90f130, 0xf2b684};
        for (int i = 0; i < k; i++) { unsigned rva = (unsigned)(at[i] - (uintptr_t)text + t->VirtualAddress); printf("site %d at %x\n", i, rva); CHECK(rva == want[i], "site %d", i); }
        if (k == S_COUNT) {
            CHECK(want[S_RUMBLE] + 7 + *(int32_t *)(at[S_RUMBLE] + 3) == 0x6fdcc60, "clock global");
            CHECK(want[S_MENU] + 7 + *(int32_t *)(at[S_MENU] + 3) == 0x2c31808, "menu option");
            CHECK(want[S_MENU] + 18 + *(int32_t *)(at[S_MENU] + 14) == 0x2c31580, "menu table");
            CHECK(want[S_SCALE] + SCALE_SLIDER + 4 + *(int32_t *)(at[S_SCALE] + SCALE_SLIDER) == 0x2c31888, "slider");
            CHECK(!memcmp((void *)(at[S_DLMODE] + DLMODE_QUALITY), "\xBB\3\0\0\0", 5), "dlaa mode");
        }
    }
    puts(bad ? "FAILED" : "PASS"); return bad;
}
