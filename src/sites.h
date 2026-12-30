/* The places in FatalFrameII.exe the mod needs. Each pattern must match exactly once. */
#pragma once
#include "aob.h"
enum { S_CLOCK, S_LOOP, S_TAKE, S_RUMBLE, S_MENU, S_HIST1, S_HIST2, S_DLSIZE, S_SCALE, S_DLMODE, S_COUNT, S_JUDDER = S_DLSIZE };
static const char *const site_aob[S_COUNT] = {
    /* once per update: turns the target fps into the time step */
    "40 55 41 56 48 83 EC 48 48 8B 05 ?? ?? ?? ?? 48 33 C4 48 89 44 24 30 48 8B 41 20 48 8B E9 48 85 C0 0F 84 ?? ?? ?? ?? 48 8B 40 38",
    /* head of the frame limiter's wait loop: rbx = now, r13 = previous exit, r15 = period */
    "48 8B C3 49 2B C5 49 3B C7 0F 83 ?? ?? ?? ?? 49 8B 7C 24 08 4C 8D 84 24",
    /* render thread asks for a finished update; returns 1 when it took a new one */
    "40 55 57 48 83 EC 48 80 B9 58 08 00 00 00 48 8B F9 48 89 5C 24 68 40 B5 01",
    /* controller rumble, once per update: how many 60ths of a second to count down.
       mov rax,[clock object]; mov ecx,[rax+854h]; cmp ecx,120 */
    "48 8B 05 ?? ?? ?? ?? 8B 88 54 08 00 00 83 F9 78 75 ?? 40 38 BE 34 6B 00 00 0F 94 C0 88 86 34 6B 00 00 C7 86 30 6B 00 00 01 00 00 00",
    /* reads the frame rate straight from the menu option's table: movzx eax,[option]; lea rax,[table] */
    "0F B6 05 ?? ?? ?? ?? 48 8D 0C 40 48 8D 05 ?? ?? ?? ?? 8B 04 88 0F 57 C0 F3 48 0F 2A C0 F3 0F 59 05 ?? ?? ?? ?? F3 0F 2C C0 3B C2",
    /* two animation history buffers, sized once as seconds * fps */
    "48 89 5C 24 08 48 89 6C 24 10 48 89 74 24 18 57 48 83 EC 50 49 8B 79 08 48 8B E9 48 8B CF",
    "48 89 5C 24 08 48 89 6C 24 10 48 89 74 24 18 57 41 54 41 55 41 56 41 57 48 83 EC 70 49 8B 40 08 48 8B F2 4C 8B 71 10 4D 8B E8",
    /* render size with DLSS: snaps the menu's slider to a DLSS mode and asks Streamline for that mode's size */
    "40 55 53 56 57 41 56 48 8D 6C 24 D1 48 81 EC E0 00 00 00 48 8B 05 ?? ?? ?? ?? 48 33 C4 48 89 45 1F 8B 1D ?? ?? ?? ?? 41 8B F1 45 8B F0",
    /* render size with the other scalers: output size * slider; same arguments */
    "4C 8B D2 66 41 0F 6E C1 0F 5B C0 B8 39 8E E3 38 66 41 0F 6E C8 0F 5B C9 F3 0F 5E C8 F3 0F 59 05",
    /* picks the mode DLSS runs in; a slider of 65 or more ends at the "mov ebx,3" (Quality) */
    "BB 02 00 00 00 EB 05 BB 03 00 00 00 83 BF 3C 21 00 00 02",
};
#define LOOP_BODY 15 /* from the loop head to the code that waits one more round, right after "jae exit" */
#define RUMBLE_DONE 0x45 /* from S_RUMBLE to the code after both of its branches */
#define SCALE_SLIDER 32 /* from S_SCALE to the address of the slider value (0..1) it multiplies by */
#define DLMODE_QUALITY 7 /* from S_DLMODE to "mov ebx,3" */

/* Finds sites from..to-1; returns the first one missing, or to. */
static inline int sites_find(const uint8_t *text, size_t len, uintptr_t at[S_COUNT], int from, int to)
{
    for (int i = from; i < to; i++) {
        aob_t a;
        if (aob_parse(site_aob[i], &a) || aob_scan(text, len, &a, &at[i], 1) != 1) return i;
    }
    return to;
}
