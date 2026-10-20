/* Old-versus-new equivalence test for world/map_packet.c (prepare_map_packet_depth and the normal/wide passes scene.c runs).
 * Same scheme as template_equiv.c: the real game image with perturbed state, both
 * versions run on identical copies, image, low memory, result and calls compared. */
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "world/map_packet.h"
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
FA18MapPacketDepthStageResult old_prepare_map_packet_depth(gaddr frame);
int old_run_map_packet_pass(gaddr frame, int wide, const MapPacketHooks *hooks);
#define OLD_FRAME 0x4000u
static uint64_t hook_seed, hook_state, hook_hash; static unsigned hook_calls;
static void mix(uint64_t v) { hook_hash = (hook_hash ^ v) * 1099511628211ull; ++hook_calls; }
static int h_draw(void *c, gaddr end, int16_t ox) { (void)c; mix(end); mix((uint16_t)ox); hook_state = hook_state * 6364136223846793005ull + 1; return (int)((hook_state >> 60) == 0); }
static void h_begin(void *c, gaddr comp, const FA18MapPacketPassSelectorResult *p) { (void)c; mix(comp); mix(p->control_stream_address); mix((uint64_t)p->directory.layout); }
static void h_control(void *c, uint8_t m, const int8_t pair[2]) { (void)c; mix(m); mix((uint8_t)pair[0]); mix((uint8_t)pair[1]); }
static void h_cursor(void *c, gaddr n, int16_t l, uint8_t d) { (void)c; mix(n); mix((uint16_t)l); mix(d); }
static void h_packet(void *c, gaddr p) { (void)c; mix(p); }
static void h_seed(void *c, uint32_t v) { (void)c; mix(v); }
static void h_transform(void *c, uint32_t v) { (void)c; mix(v); }
static void h_limit(void *c, uint32_t v) { (void)c; mix(v); }
static void h_detail(void *c, uint8_t d, uint16_t v) { (void)c; mix(d); mix(v); }
static void h_end(void *c, gaddr n, int t) { (void)c; mix(n); mix((unsigned)t); }
typedef struct { uint64_t image, low, hooks, ret; int clamped; } Outcome;
static uint64_t fnv(const uint8_t *p, size_t n) { uint64_t h = 1469598103934665603ull; while (n--) h = (h ^ *p++) * 1099511628211ull; return h; }
static Outcome run(int side, int which) {
    Outcome o = {0}; accesses = 0; clamped = 0; hook_state = hook_seed; hook_hash = 14695981039346656037ull; hook_calls = 0;
    MapPacketHooks hk = {NULL, h_draw, h_begin, h_control, h_cursor, h_packet, h_seed, h_transform, h_limit, h_detail, h_end};
    uint64_t rets = 0;
    FA18MapPacketDepthStageResult dr = side ? prepare_map_packet_depth() : old_prepare_map_packet_depth(OLD_FRAME);
    mix((uint64_t)dr.metric); mix(dr.run_normal_pass); mix(dr.run_wide_pass);
    for (int wide = 0; wide < 2; ++wide) {
        if (!wide && !dr.run_normal_pass) continue;
        native_game_image.page.c4.vars.u5954.current_colour = 6;
        int r = side ? run_map_packet_pass(dr.metric, wide, &hk) : old_run_map_packet_pass(OLD_FRAME, wide, &hk);
        rets = rets * 3 + (uint64_t)(r + 2);
    }
    o.ret = rets;
    memset(equiv_low + OLD_FRAME - 80, 0, 96);   /* the old scratch frame: the only difference in low memory */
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
        for (size_t i = 0; i < 16 * 512; ++i) ((uint8_t *)&native_game_image)[0x46184 + i] = (uint8_t)(rnd() % 3 ? rnd() % 64 : rnd());   /* the control records */
        GAME_LONG(0xC45A78u) = (uint32_t)(rnd() % 3 ? (rnd() & 0xfffff) : rnd());   /* the depth metric source */
        native_game_image.page.c4.vars.view_record = (int16_t)((rnd() % 16) * 512);
        native_game_image.page.c4.vars.context_select = (uint8_t)(rnd() % 2);
        native_game_image.page.c4.vars.view_octant = (uint8_t)(rnd() % 8);
        native_game_image.page.c4.vars.condition_byte_a = (uint8_t)(rnd() % 8);
        native_game_image.page.c4.vars.update_map_override = (uint8_t)(rnd() % 2);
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
        ++cmp; if (a.ret == 2 || a.ret % 3 == 2) ++deep;   /* a pass completed (return 0) */
        if (a.image != b.image || a.low != b.low || a.hooks != b.hooks || a.ret != b.ret) {
            ++dif; if (dif < 4) printf("#%u (fn %d) differs: image %d low %d hooks %d\n", it, which, a.image == b.image, a.low == b.low, a.hooks == b.hooks);
        }
    }
    printf("%lu compared (%lu ran a pass to completion), %lu skipped, %lu DIFFER\n", cmp, deep, skp, dif);
    return dif != 0;
}
