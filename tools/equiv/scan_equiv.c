/* Old-versus-new equivalence test for math/fixed_math.c (condition_table_scan).
 * Same scheme as template_equiv.c: the real game image with perturbed state, both
 * versions run on identical copies, image, low memory, result and calls compared. */
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "math/fixed_math.h"
#include "game/game_image.h"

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
void fatal_error(uint16_t code) { fatal_code = code; longjmp(escape, 1); }
void play_context_tone_4(int16_t kind) { (void)kind; }
int old_condition_table_scan(gaddr table, int *last_byte);
typedef struct { int ret, last; uint64_t image, low; int clamped; } Outcome;
static uint64_t fnv(const uint8_t *p, size_t n) { uint64_t h = 1469598103934665603ull; while (n--) h = (h ^ *p++) * 1099511628211ull; return h; }
static Outcome run(int side, gaddr table) {
    Outcome o = {0}; accesses = 0; clamped = 0; int last = -2;
    o.ret = side ? condition_table_scan(table, &last) : old_condition_table_scan(table, &last);
    o.last = last; o.clamped = clamped;
    o.image = fnv((uint8_t *)&native_game_image, sizeof native_game_image); o.low = fnv(equiv_low, sizeof equiv_low); return o;
}
static uint8_t saved_image[0x80000], saved_low[0x80000], baseline[0x80000];
static void put16(uint8_t *p, uint16_t v) { memcpy(p, &v, 2); }
int main(int argc, char **argv) {
    unsigned iterations = argc > 1 ? (unsigned)atoi(argv[1]) : 3000; unsigned long cmp = 0, skp = 0, dif = 0, ones = 0, deep = 0;
    { const char *path = getenv("EQUIV_IMAGE"); FILE *f = path ? fopen(path, "rb") : NULL;
      if (!f || fread(baseline, 1, sizeof baseline, f) != sizeof baseline) { fprintf(stderr, "set EQUIV_IMAGE to the raw game image\n"); return 2; } fclose(f); }
    if (argc > 2) rng_state ^= (uint64_t)atoll(argv[2]) * 0x9E3779B97F4A7C15ull;
    for (unsigned it = 0; it < iterations; ++it) {
        memcpy(&native_game_image, baseline, sizeof baseline);
        memset(equiv_low, 0, sizeof equiv_low);
        gaddr T = 0x2000 + (rnd() % 0x100) * 2; uint8_t *t = equiv_low + T;
        uint16_t key_b = (uint16_t)(rnd() % 4), key_a = (uint16_t)(rnd() % 4);
        native_game_image.page.c4.vars.condition_key_b = key_b; native_game_image.page.c4.vars.condition_key_a = key_a;
        native_game_image.page.c4.vars.condition_byte_a = (uint8_t)(rnd() % 6); native_game_image.page.c4.vars.view_octant = (uint8_t)(rnd() % 6);
        native_game_image.page.c4.vars.projection_y = (int32_t)(rnd() % 7) - 3;
        /* level 1: keys 0..3, terminator, offsets to level-2 lists */
        for (int i = 0; i < 4; ++i) put16(t + 2 * i, (uint16_t)i);
        put16(t + 8, 0xFFFF);
        for (int i = 0; i < 4; ++i) put16(t + 10 + 2 * i, (uint16_t)(0x100 + 0x80 * i));
        for (int l = 0; l < 4; ++l) {   /* level 2: keys, terminator, offsets to entry lists */
            uint8_t *l2 = t + 0x100 + 0x80 * l;
            for (int i = 0; i < 4; ++i) put16(l2 + 2 * i, (uint16_t)i);
            put16(l2 + 8, 0xFFFF);
            for (int i = 0; i < 4; ++i) put16(l2 + 10 + 2 * i, (uint16_t)(0x400 + 0x100 * l + 0x40 * i));
        }
        for (int e = 0; e < 16; ++e) {   /* entries: mode word, threshold long, byte lists; several entries in a row */
            uint8_t *en = t + 0x400 + 0x40 * e;
            for (int k = 0; k < 2; ++k) {
                uint8_t *q = en + k * 0x20;
                put16(q, (uint16_t)(rnd() % 8 == 0 ? 0x8000 : rnd() % 2));
                int32_t th = (int32_t)(rnd() % 9) - 4; uint32_t u = (uint32_t)th; q[2] = (uint8_t)(u >> 24); q[3] = (uint8_t)(u >> 16); q[4] = (uint8_t)(u >> 8); q[5] = (uint8_t)u;
                for (int b = 0; b < 24; ++b) q[6 + b] = (uint8_t)(rnd() % 4 == 0 ? 0x80 | (rnd() & 0x7f) : rnd() % 6);
            }
        }
        memcpy(saved_image, &native_game_image, sizeof saved_image); memcpy(saved_low, equiv_low, sizeof saved_low);
        if (setjmp(escape)) { ++skp; continue; }
        Outcome a = run(0, T);
        memcpy(&native_game_image, saved_image, sizeof saved_image); memcpy(equiv_low, saved_low, sizeof saved_low);
        Outcome b = run(1, T);
        if (b.clamped && !a.clamped) { if (++dif < 4) printf("#%u new code makes an out-of-range access the old code does not\n", it); continue; }
        if (a.clamped) { ++skp; continue; }
        ++cmp; if (a.ret) ++ones; if (a.last >= 0) ++deep;
        if (a.ret != b.ret || a.last != b.last || a.image != b.image || a.low != b.low) {
            ++dif; if (dif < 4) printf("#%u differs: ret %d/%d last %d/%d image %d low %d\n", it, a.ret, b.ret, a.last, b.last, a.image == b.image, a.low == b.low);
        }
    }
    printf("%lu compared (%lu matched, %lu reached the byte lists), %lu skipped, %lu DIFFER\n", cmp, ones, deep, skp, dif);
    return dif != 0;
}
