/* Old-versus-new equivalence test for game/main_loop_control_messages.c (advance_main_loop_control_records).
 * Same scheme as template_equiv.c: the real game image with perturbed state, both
 * versions run on identical copies, image, low memory, result and calls compared. */
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game/main_loop_control_messages.h"
#include "game/globals.h"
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
void old_advance_main_loop_control_records(gaddr frame, const MainControlHooks *h);
#define OLD_FRAME 0x4500u
static int old_side;
static uint64_t hook_seed, hook_state, hook_hash; static unsigned hook_calls;
int native_simulation_source_due(void) { hook_state = hook_state * 6364136223846793005ull + 12345; ++hook_calls; return (hook_state >> 61) != 0; }
static void mix(uint64_t v) { hook_hash = (hook_hash ^ v) * 1099511628211ull; ++hook_calls; }
static MessageWorking answer(enum MainControlChild child, uint32_t index) {
    hook_state = hook_state * 6364136223846793005ull + 1442695040888963407ull + (uint64_t)child;
    mix((uint64_t)child); if (child == MC_BEGIN_RECORD || child == MC_ADVANCE_RECORD) mix(index);
    MessageWorking w = {0}; return w;
}
static MessageWorking hook_consume(void *c, enum MainControlChild child) {   /* the old code: the loop index is the frame word at -16 */
    (void)c; uint16_t idx = 0; if (child == MC_BEGIN_RECORD || child == MC_ADVANCE_RECORD) { memcpy(&idx, equiv_low + OLD_FRAME - 16, 2); }
    return answer(child, idx);
}
static MessageWorking hook_values(void *c, enum MainControlChild child, MessageWorking w) { (void)c; return answer(child, (uint16_t)w.offset); }
typedef struct { uint64_t image, low, hooks; int clamped; } Outcome;
static uint64_t fnv(const uint8_t *p, size_t n) { uint64_t h = 1469598103934665603ull; while (n--) h = (h ^ *p++) * 1099511628211ull; return h; }
static Outcome run(int side, int which) {
    Outcome o = {0}; accesses = 0; clamped = 0; hook_state = hook_seed; hook_hash = 14695981039346656037ull; hook_calls = 0;
    MainControlHooks hk = {hook_consume, NULL, side ? hook_values : NULL};
    if (side) advance_main_loop_control_records(&hk); else old_advance_main_loop_control_records(OLD_FRAME, &hk);
    memset(equiv_low + OLD_FRAME - 32, 0, 48);   /* the old frame: the only difference in low memory */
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
        for (size_t i = 0; i < 20 * 64; ++i) ((uint8_t *)&native_game_image)[0x46184 + i] = (uint8_t)(rnd() % 3 ? rnd() % 40 : rnd());   /* the twenty control records */
        GAME_BYTE(0xc457bdu) = (uint8_t)(rnd() % 3 == 0); GAME_BYTE(0xc457aeu) = (uint8_t)(rnd() % 3 == 0); GAME_WORD(0xc458c6u) = (uint16_t)(rnd() % 2 ? 8 : 0);
        GAME_BYTE(0xc4588bu) = (uint8_t)(rnd() % 3); GAME_BYTE(0xc457adu) = (uint8_t)(rnd() % 2); GAME_BYTE(0xc45785u) = (uint8_t)(rnd() % 2);
        GAME_WORD(0xc461e4u) = (uint16_t)(rnd() % 5);
        GAME_BYTE(0xc46201u) = (uint8_t)(rnd() % 3 ? (rnd() & 0xf0) | (rnd() & 15) : 0); GAME_BYTE(0xc461bfu) = (uint8_t)(rnd() % 4 - 1);
        native_game_image.page.c1.vars.mode_table = 0x3000 + (rnd() % 0x400) * 2;
        native_game_image.page.c4.vars.mode_select = (uint8_t)(rnd() % 12 - 2);
        native_game_image.page.c4.vars.scene_dispatch_limit = (uint8_t)(rnd() % 6);
        hook_seed = ((uint64_t)rnd() << 32) | rnd();   /* the hook's answers vary between runs, not between old and new */
        memcpy(saved_image, &native_game_image, sizeof saved_image); memcpy(saved_low, equiv_low, sizeof saved_low);
        int which = 0;
        if (setjmp(escape)) { ++skp; continue; }
        Outcome a = run(0, which);
        memcpy(&native_game_image, saved_image, sizeof saved_image); memcpy(equiv_low, saved_low, sizeof saved_low);
        Outcome b = run(1, which);
        if (b.clamped && !a.clamped) { if (++dif < 4) printf("#%u (fn %d) new code makes an out-of-range access the old code does not\n", it, which); continue; }
        if (a.clamped) { ++skp; continue; }
        ++cmp; if (a.hooks) ++deep;
        if (a.image != b.image || a.low != b.low || a.hooks != b.hooks) {
            ++dif; if (dif < 4) printf("#%u (fn %d) differs: image %d low %d hooks %d\n", it, which, a.image == b.image, a.low == b.low, a.hooks == b.hooks);
        }
    }
    printf("%lu compared (%lu called the child hook), %lu skipped, %lu DIFFER\n", cmp, deep, skp, dif);
    return dif != 0;
}
