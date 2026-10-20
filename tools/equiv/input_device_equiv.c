/* Old-versus-new equivalence test for input/input_device_callbacks.c (the sampled callback, the viewport palette, bounds and counter set-up).
 * Same scheme as template_equiv.c: the real game image with perturbed state, both
 * versions run on identical copies, image, low memory, result and calls compared. */
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "input/input_device_callbacks.h"
#include "game/game_image.h"
#include "game/globals.h"

GameImage native_game_image;
uint8_t equiv_low[0x80000];
uint8_t *native_storage_buffers = equiv_low;
static uint64_t rng_state = 88172645463325252ull;
static uint32_t rnd(void) { rng_state ^= rng_state << 13; rng_state ^= rng_state >> 7; rng_state ^= rng_state << 17; return (uint32_t)(rng_state >> 11); }
static int clamped; static unsigned accesses; static jmp_buf escape; static int fatal_code;
uint8_t *native_data_scalar(uint32_t address, unsigned bytes) {
    if (++accesses > 3000000u) { fatal_code = -1; longjmp(escape, 1); }
    uint8_t *base; uint32_t off;
    if (address - 0xC00000u < 0x80000u) { base = (uint8_t *)&native_game_image; off = address - 0xC00000u; }
    else { base = equiv_low; off = address & 0x7ffffu; if (address >= 0x80000u) clamped = 1; }
    if (off > 0x80000u - bytes) { off = 0x80000u - bytes; clamped = 1; }
    return base + off;
}
void native_storage_bind(NativeStorage *s) { (void)s; }
uint8_t *native_storage_span(NativeStorage *s, uint32_t a, size_t b) { (void)s; return native_data_scalar(a, (unsigned)b); }
uint8_t *native_storage_range(uint32_t a, size_t b) { return native_data_scalar(a, (unsigned)b); }
static uint64_t call_hash; static unsigned call_count;
static void note(uint32_t id, const int32_t *args, int n) {
    call_hash = (call_hash * 1099511628211ull) + id; ++call_count;
    for (int i = 0; i < n; ++i) call_hash = (call_hash ^ (uint32_t)args[i]) * 1099511628211ull;
}
void old_advance_input_device_callback_sample(gaddr frame, const InputDeviceHooks *, uint16_t raw);
void old_advance_viewport_palette(gaddr frame, const InputDeviceHooks *);
void old_initialise_input_device_counters_sample(gaddr frame, const InputDeviceHooks *, uint16_t raw);
void old_set_input_device_bounds(void *frame, const InputDeviceHooks *);
#define OLD_FRAME 0x3080u
static InputDeviceState new_state; static int current_side;
static uint64_t hook_seed, hook_state, hook_hash; static unsigned hook_calls;
static int32_t hook_consume(void *context, enum InputDeviceChild child) {
    (void)context; hook_state = hook_state * 6364136223846793005ull + 1442695040888963407ull + (uint64_t)child;
    ++hook_calls; hook_hash = (hook_hash ^ (uint64_t)child) * 1099511628211ull;
    if (child == IDC_PALETTE_FIRST || child == IDC_PALETTE_SECOND) {   /* the presented palette address */
        uint32_t src; if (current_side) src = new_state.palette_source; else memcpy(&src, equiv_low + OLD_FRAME - 16, 4);
        hook_hash = (hook_hash ^ src) * 1099511628211ull;
    }
    { static const int32_t pick[] = {0, 1, -1, 0x50, 0x42414400, 0xffffffff, 0x3000, 7}; return pick[(hook_state >> 33) % 8]; }
}
typedef struct { uint64_t image, low, hooks, ret; int clamped; } Outcome;
static uint64_t fnv(const uint8_t *p, size_t n) { uint64_t h = 1469598103934665603ull; while (n--) h = (h ^ *p++) * 1099511628211ull; return h; }
static Outcome run(int side, int which) {
    Outcome o = {0}; accesses = 0; clamped = 0; hook_state = hook_seed; hook_hash = 14695981039346656037ull; hook_calls = 0;
    InputDeviceHooks hk = {hook_consume, NULL};
    current_side = side; memset(&new_state, 0, sizeof new_state);
    uint16_t raw = (uint16_t)(hook_seed >> 20);
    int16_t bx = -960 + (int16_t)(hook_seed % 5), by = (int16_t)(hook_seed >> 8) % 400, bw = 960, bh = 200;
    switch (which) {
    case 0: if (side) advance_input_device_callback_sample(&new_state, &hk, raw); else old_advance_input_device_callback_sample(OLD_FRAME, &hk, raw); break;
    case 1: if (side) advance_viewport_palette(&new_state, &hk); else old_advance_viewport_palette(OLD_FRAME, &hk); break;
    case 2: if (side) initialise_input_device_counters_sample(&new_state, &hk, raw); else old_initialise_input_device_counters_sample(OLD_FRAME, &hk, raw); break;
    default:
        if (side) { InputDeviceBounds b = {bx, by, bw, bh}; set_input_device_bounds(&b, &hk); }
        else { int16_t v[4] = {bx, by, bw, bh}; memcpy(equiv_low + OLD_FRAME + 0x0A, &v[0], 2); memcpy(equiv_low + OLD_FRAME + 0x0E, &v[1], 2); memcpy(equiv_low + OLD_FRAME + 0x12, &v[2], 2); memcpy(equiv_low + OLD_FRAME + 0x16, &v[3], 2); old_set_input_device_bounds(equiv_low + OLD_FRAME, &hk); }
        break;
    }
    memset(equiv_low + OLD_FRAME - 24, 0, 0x40);   /* the old frame region: the only difference in low memory */
    o.clamped = clamped; o.hooks = hook_hash ^ hook_calls;
    o.image = fnv((uint8_t *)&native_game_image, sizeof native_game_image); o.low = fnv(equiv_low, sizeof equiv_low); return o;
}
static uint8_t saved_image[0x80000], saved_low[0x80000], baseline[0x80000];
int main(int argc, char **argv) {
    unsigned iterations = argc > 1 ? (unsigned)atoi(argv[1]) : 3000; unsigned long cmp = 0, skp = 0, dif = 0, deep = 0;
    { const char *path = getenv("EQUIV_IMAGE"); FILE *f = path ? fopen(path, "rb") : NULL;
      if (!f || fread(baseline, 1, sizeof baseline, f) != sizeof baseline) { fprintf(stderr, "set EQUIV_IMAGE to the raw game image\n"); return 2; } fclose(f); }
    if (argc > 2) rng_state ^= (uint64_t)atoll(argv[2]) * 0x9E3779B97F4A7C15ull;
    for (unsigned it = 0; it < iterations; ++it) {
        memcpy(&native_game_image, baseline, sizeof baseline);
        for (size_t i = 0; i < sizeof equiv_low; i += 4) *(uint32_t *)(equiv_low + i) = rnd() & 0x7f7f7f7f;
        /* the vars the routines read: random, with small values likelier (countdown sign, mode, phase, mode table pointer in low memory) */
        for (size_t i = 0x5700; i < 0x5F00; ++i) ((uint8_t *)&native_game_image)[0x40000 + i] = (uint8_t)(rnd() % 3 ? rnd() % 6 : rnd());
        GAME_WORD(POST_INPUT_COUNTDOWN) = (uint16_t)(rnd() % 4 ? 0xFFFF : 1);   /* expired: the routines return at once otherwise */
        { static const uint8_t phases[] = {0xff, 0xff, 0xfe, 0xfc, 0, 1, 3}; GAME_BYTE(PLAYER_PHASE) = phases[rnd() % 7]; }
        GAME_BYTE(MESSAGE_STATE_C) = (uint8_t)(rnd() % 2 ? 0xff : rnd() % 4);
        for (size_t i = 0xC182B0u - 0xC00000u; i < 0xC182D0u - 0xC00000u; ++i) ((uint8_t *)&native_game_image)[i] = (uint8_t)rnd();   /* the page-pair tables the publication copies */
        GAME_WORD(0xc1ac06u) = (uint16_t)(rnd() & 255); GAME_WORD(0xc1ac08u) = (uint16_t)(rnd() & 255);   /* the previous counters: deltas of both signs, wraps included */
        GAME_BYTE(PLAYER_READY) = (uint8_t)(rnd() % 2);
        if (rnd() % 4) { GAME_WORD(0xc081acu) = (uint16_t)-30000; GAME_WORD(0xc081aeu) = (uint16_t)-30000; GAME_WORD(0xc081b0u) = 30000; GAME_WORD(0xc081b2u) = 30000; }   /* wide bounds: the clamp does not hide the deltas */
        GAME_WORD(DRAW_PAGE) = (uint16_t)(rnd() % 2);
        GAME_BYTE(VIEWPORT_MODE) = (uint8_t)(rnd() % 16); GAME_BYTE(VIEWPORT_TARGET) = (uint8_t)(rnd() % 16); GAME_BYTE(0xc458a3u) = (uint8_t)(rnd() % 4);   /* the page the display publishes */
        native_game_image.page.c1.vars.mode_table = 0x3000 + (rnd() % 0x400) * 2;
        native_game_image.page.c4.vars.mode_select = (uint8_t)(rnd() % 12 - 2);
        native_game_image.page.c4.vars.scene_dispatch_limit = (uint8_t)(rnd() % 6);
        hook_seed = ((uint64_t)rnd() << 32) | rnd();   /* the hook's answers vary between runs, not between old and new */
        memcpy(saved_image, &native_game_image, sizeof saved_image); memcpy(saved_low, equiv_low, sizeof saved_low);
        int which = (int)(rnd() % 4);
        if (setjmp(escape)) { ++skp; continue; }
        Outcome a = run(0, which);
        memcpy(&native_game_image, saved_image, sizeof saved_image); memcpy(equiv_low, saved_low, sizeof saved_low);
        Outcome b = run(1, which);
        if (b.clamped && !a.clamped) { if (++dif < 4) printf("#%u (fn %d) new code makes an out-of-range access the old code does not\n", it, which); continue; }
        if (a.clamped) { ++skp; continue; }
        ++cmp; if (a.hooks) ++deep;
        if (a.image != b.image || a.low != b.low || a.hooks != b.hooks || a.ret != b.ret) {
            ++dif; if (dif < 4) printf("#%u (fn %d) differs: image %d low %d hooks %d\n", it, which, a.image == b.image, a.low == b.low, a.hooks == b.hooks);
        }
    }
    printf("%lu compared (%lu called the child hook), %lu skipped, %lu DIFFER\n", cmp, deep, skp, dif);
    return dif != 0;
}
