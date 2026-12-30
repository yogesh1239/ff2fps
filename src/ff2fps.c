/* Fatal Frame II: Crimson Butterfly REMAKE judder fix.
   The game updates 120 times a second with a fixed step however fast it renders, so a displayed
   frame shows one or two updates at random. This holds each update until the previous one has been
   picked up for rendering, and gives it the real elapsed time as its step. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include <stdio.h>
#include <wchar.h>
#include "MinHook.h"
#include "pace.h"
#include "sites.h"

typedef uint64_t (*fn4)(void *, void *, void *, void *);
extern void loop_stub(void), rumble_stub(void), dlaa_stub(void);
void *loop_body, *loop_exit, *rumble_done, *dlaa_done;
float *slider; /* the menu's resolution slider, 0..1 */
static fn4 clock_orig, take_orig, dlsize_orig, scale;
static uint64_t (*hist1_orig)(void *, void *, void *, void *, float);
static uint64_t (*hist2_orig)(void *, void *, void *, float);
static uint8_t **clock_global, *menu_option;
static unsigned *menu_table; /* rows of three; the first number is the frame rate */
static int64_t qpf;
static HANDLE take_event;
static volatile LONG enabled, takes;
static volatile LONG native_fps;
static volatile LONG64 exit_qpc;
static struct { volatile LONG ticks, timeouts, one; volatile LONG64 step_us; } st;

static int64_t qpc(void) { LARGE_INTEGER t; QueryPerformanceCounter(&t); return t.QuadPart; }
#ifdef TEST_HOLD
#include "../tests/hold.h"
#else
#define TRACE(c) ((void)0)
#endif
/* 30 fps is what the game selects for itself in places; it is left alone. */
static int active(void) { return enabled && native_fps > 30; }

/* Limiter loop, on whichever worker runs it. Nonzero = not yet: wait (and run queued jobs) one more round. */
int gate(int64_t now, int64_t prev, int64_t period)
{
    static LONG seen;
    static int64_t retry;
    if (active()) period = qpf / native_fps; /* the game derives it from the rate clock_hook wrote */
    if (now - prev < period) return 1;
    LONG t = takes;
    if (t == seen && active() && now >= retry) {
        if (now - prev < qpf / 10) { WaitForSingleObject(take_event, 1); return 1; }
        retry = now + qpf; /* nothing is being rendered (loading, minimised): run freely for a second */
        InterlockedIncrement(&st.timeouts);
        TRACE('X');
    }
    seen = t;
    exit_qpc = now;
    TRACE('E');
    return 0;
}

static uint64_t take_hook(void *a, void *b, void *c, void *d)
{
    static LONG ticks;
    uint64_t r = take_orig(a, b, c, d);
    if ((uint8_t)r) {
        LONG n = st.ticks;
        if (n - ticks == 1) InterlockedIncrement(&st.one);
        ticks = n;
        TRACE('T');
        InterlockedIncrement(&takes);
        SetEvent(take_event);
    }
    return r;
}

/* The game subtracts 1 every other update at 120, 1 at 60 and 2 at 30; this is the same for any rate. */
void rumble(uint8_t *pad)
{
    static float due;
    due += 60.0f / *(unsigned *)(*clock_global + 0x854);
    int n = (int)due;
    due -= n;
    pad[0x6b34] = !n; /* skip */
    *(int *)(pad + 0x6b30) = n;
}

/* These last as long as the character does, so size them for the full rate, not the current one. */
static uint64_t hist1_hook(void *a, void *b, void *c, void *d, float fps) { return hist1_orig(a, b, c, d, native_fps ? native_fps : fps); }
static uint64_t hist2_hook(void *a, void *b, void *c, float fps) { return hist2_orig(a, b, c, native_fps ? native_fps : fps); }

static void hotkey(void)
{
    static int was;
    int down = (GetAsyncKeyState(VK_F10) & 0x8000) != 0;
    if (down && !was) {
        DWORD pid = 0;
        GetWindowThreadProcessId(GetForegroundWindow(), &pid);
        if (pid == GetCurrentProcessId()) { InterlockedXor(&enabled, 1); MessageBeep(enabled ? MB_OK : MB_ICONHAND); }
    }
    was = down;
}

static uint64_t clock_hook(void *a, void *b, void *c, void *d)
{
    static pace_t pace;
    static int64_t last;
    static const unsigned rates[] = {30, 60, 120};
    static unsigned ours;
    uint8_t *clk = *clock_global;
    if (!clk) return clock_orig(a, b, c, d);
    unsigned *fps = (unsigned *)(clk + 0x854), *fps2 = (unsigned *)(clk + 0x85c), n;
    hotkey();
    TRACE('C');
    if (*fps != ours) {
        /* The game changed the rate. A value of ours coming back is one it saved before a movie or
           event and is now restoring: go back to the rate chosen in the menu. */
        native_fps = *fps == 30 || *fps == 60 || *fps == 120 ? *fps : rates[*menu_option % 3];
    }
    int64_t now = exit_qpc;
    n = native_fps;
    if (!active()) pace = (pace_t){0};
    else if (last && now != last) n = pace_next(&pace, (double)(now - last) / qpf, native_fps);
    last = now;
    *fps = *fps2 = ours = n;
    for (int i = 0; i < 3; i++) menu_table[3 * i] = active() ? n : rates[i];
    InterlockedIncrement(&st.ticks);
    InterlockedAdd64(&st.step_us, 1000000 / n);
    return clock_orig(a, b, c, d);
}

/* With DLSS the game snaps the resolution slider to five fixed sizes and never goes above 77%. Use the
   slider's own value, and DLAA at 100%. Below 50% only DLSS's Ultra Performance size is allowed, so that stays. */
static uint64_t dlsize_hook(void *a, void *b, void *c, void *d) { return (*slider >= 0.495f ? scale : dlsize_orig)(a, b, c, d); }

static int fix_slider(const uintptr_t at[S_COUNT])
{
    void *mode = (void *)(at[S_DLMODE] + DLMODE_QUALITY);
    scale = (fn4)at[S_SCALE];
    slider = (float *)(at[S_SCALE] + SCALE_SLIDER + 4 + *(int32_t *)(at[S_SCALE] + SCALE_SLIDER));
    dlaa_done = (uint8_t *)mode + 5;
    if (MH_CreateHook(mode, (void *)dlaa_stub, NULL) == MH_OK &&
        MH_CreateHook((void *)at[S_DLSIZE], (void *)dlsize_hook, (void **)&dlsize_orig) == MH_OK &&
        MH_EnableHook(MH_ALL_HOOKS) == MH_OK) return 1;
    MH_RemoveHook(mode);
    MH_RemoveHook((void *)at[S_DLSIZE]);
    return 0;
}

static int hook_all(const uintptr_t at[S_COUNT])
{
    clock_global = (uint8_t **)(at[S_RUMBLE] + 7 + *(int32_t *)(at[S_RUMBLE] + 3));
    menu_option = (uint8_t *)(at[S_MENU] + 7 + *(int32_t *)(at[S_MENU] + 3));
    menu_table = (unsigned *)(at[S_MENU] + 18 + *(int32_t *)(at[S_MENU] + 14));
    if (menu_table[0] != 30 || menu_table[3] != 60 || menu_table[6] != 120) return 0;
    rumble_done = (void *)(at[S_RUMBLE] + RUMBLE_DONE);
    loop_body = (void *)(at[S_LOOP] + LOOP_BODY);
    loop_exit = (void *)(at[S_LOOP] + LOOP_BODY + *(int32_t *)(at[S_LOOP] + LOOP_BODY - 4));
    if (MH_CreateHook((void *)at[S_CLOCK], (void *)clock_hook, (void **)&clock_orig) == MH_OK &&
        MH_CreateHook((void *)at[S_LOOP], (void *)loop_stub, NULL) == MH_OK &&
        MH_CreateHook((void *)at[S_RUMBLE], (void *)rumble_stub, NULL) == MH_OK &&
        MH_CreateHook((void *)at[S_HIST1], (void *)hist1_hook, (void **)&hist1_orig) == MH_OK &&
        MH_CreateHook((void *)at[S_HIST2], (void *)hist2_hook, (void **)&hist2_orig) == MH_OK &&
        MH_CreateHook((void *)at[S_TAKE], (void *)take_hook, (void **)&take_orig) == MH_OK &&
#ifdef TEST_HOLD
        hold_hooks() &&
#endif
        MH_EnableHook(MH_ALL_HOOKS) == MH_OK) return 1;
    for (int i = 0; i < S_JUDDER; i++) MH_RemoveHook((void *)at[i]);
    return 0;
}

static DWORD WINAPI init(void *self)
{
    wchar_t path[MAX_PATH];
    DWORD len = GetModuleFileNameW(self, path, MAX_PATH);
    if (!len || len >= MAX_PATH) return 0;
    wchar_t *dot = wcsrchr(path, L'.');
    if (!dot || dot - path > MAX_PATH - 5) return 0;
    wcscpy(dot, L".ini");
    enabled = GetPrivateProfileIntW(L"ff2fps", L"Enabled", 1, path) != 0;
    int stats = GetPrivateProfileIntW(L"ff2fps", L"Log", 0, path);
    wcscpy(dot, L".log");
    FILE *log = _wfopen(path, L"w");
    if (log) setvbuf(log, NULL, _IONBF, 0);

    uint8_t *base = (uint8_t *)GetModuleHandleW(NULL);
    IMAGE_NT_HEADERS64 *nt = (void *)(base + ((IMAGE_DOS_HEADER *)base)->e_lfanew);
    IMAGE_SECTION_HEADER *text = IMAGE_FIRST_SECTION(nt);
    uintptr_t at[S_COUNT];
    int found = 0;
    /* Steam's wrapper decrypts the code after this DLL is loaded, and only then makes it executable
       again (MinHook refuses it before that), so keep looking for a while. */
    MEMORY_BASIC_INFORMATION m;
    for (int i = 0; i < 1200 && found < S_JUDDER; i++) {
        Sleep(100);
        if (!VirtualQuery(base + text->VirtualAddress, &m, sizeof m) || !(m.Protect & (PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY))) continue;
        found = sites_find(base + text->VirtualAddress, text->Misc.VirtualSize, at, 0, S_JUDDER);
    }
    int mh = MH_Initialize() == MH_OK;
    int res = mh && sites_find(base + text->VirtualAddress, text->Misc.VirtualSize, at, S_JUDDER, S_COUNT) == S_COUNT && fix_slider(at);
    LARGE_INTEGER f;
    QueryPerformanceFrequency(&f);
    qpf = f.QuadPart;
    take_event = CreateEventW(NULL, FALSE, FALSE, NULL);
    timeBeginPeriod(1);
    int ok = mh && found == S_JUDDER && take_event && hook_all(at);
    if (log) fprintf(log, "DLSS resolution slider fix: %s\n", res ? "on" : "NOT applied");
    if (log && ok) fprintf(log, "ff2fps 1.0 active, fix %s (F10 switches it)\n", enabled ? "on" : "off");
    if (log && !ok) fprintf(log, "ff2fps 1.0 NOT active: %s (%d)\n", found == S_JUDDER ? "could not hook" : "this game version is not supported", found);
    if (!log || !ok || !stats) { if (log) fclose(log); return 0; }

    LONG ticks = 0, frames = 0, one = 0;
    int64_t t = qpc();
    LONG64 us = 0;
    for (;;) {
        Sleep(1000);
        int64_t u = qpc();
        double s = (double)(u - t) / qpf;
        LONG a = st.ticks, b = takes, c = st.one;
        LONG64 d = st.step_us;
        fprintf(log, "fix=%ld cap=%ld updates/s=%.1f frames/s=%.1f one-update-frames=%.1f%% speed=%.3f timeouts=%ld\n", enabled, native_fps,
                (a - ticks) / s, (b - frames) / s, b > frames ? 100.0 * (c - one) / (b - frames) : 0, (d - us) / 1e6 / s, st.timeouts);
#ifdef TEST_HOLD
        hold_step(log);
#endif
        t = u; ticks = a; frames = b; one = c; us = d;
    }
}

BOOL WINAPI DllMain(HINSTANCE self, DWORD reason, LPVOID reserved)
{
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) {
        HMODULE pinned;
        GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_PIN | GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS, (LPCWSTR)(void *)DllMain, &pinned);
        HANDLE h = CreateThread(NULL, 0, init, self, 0, NULL);
        if (h) CloseHandle(h);
    }
    return TRUE;
}
