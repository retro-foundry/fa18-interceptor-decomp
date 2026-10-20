/* Old-versus-new equivalence test for game/stage_tables.c (sort_display_list_retained).
 * Same scheme as template_equiv.c: the real game image with perturbed state, both
 * versions run on identical copies, image, low memory, result and calls compared. */
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game/stages.h"
#include "game/fault.h"
#include "math/fixed_math.h"
#include "game/game_image.h"

GameImage native_game_image;
uint8_t equiv_low[0x80000];
uint8_t *native_storage_buffers = equiv_low;
static uint64_t rng_state = 88172645463325252ull;
static uint32_t rnd(void) { rng_state ^= rng_state << 13; rng_state ^= rng_state >> 7; rng_state ^= rng_state << 17; return (uint32_t)(rng_state >> 11); }
static unsigned accesses; static jmp_buf escape; static int fatal_code;
uint8_t *native_data_scalar(uint32_t address, unsigned bytes) {
    if (++accesses > 3000000u) { fatal_code = -1; longjmp(escape, 1); }
    uint8_t *base; uint32_t off;
    if (address - 0xC00000u < 0x80000u) { base = (uint8_t *)&native_game_image; off = address - 0xC00000u; }
    else { base = equiv_low; off = address & 0x7ffffu; }
    if (off > 0x80000u - bytes) off = 0x80000u - bytes;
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
void fatal_error(uint16_t code) { int32_t a[] = {code}; note(2, a, 1); fatal_code = code; longjmp(escape, 1); }
DistanceResult target_distance_result(int16_t x, int16_t y, int16_t z) {
    int32_t a[] = {x, y, z}; note(1, a, 3);
    DistanceResult r = {0}; uint32_t h = (uint32_t)(call_hash >> 11);
    r.length = (uint16_t)h; r.planar_factor = h * 2654435761u; return r;
}
void old_sort_display_list_retained(int all, DisplaySortResult *result);
void old_clear_scene_startup_state(void); void old_enable_scene_record_updates(void);
typedef struct { int escaped, code; uint64_t image, low, calls, result; unsigned count; } Outcome;
static uint64_t fnv(const uint8_t *p, size_t n) { uint64_t h = 1469598103934665603ull; while (n--) h = (h ^ *p++) * 1099511628211ull; return h; }
static Outcome run(void (*fn)(int, DisplaySortResult *), int all) {
    Outcome o = {0}; DisplaySortResult r; memset(&r, 0, sizeof r);
    call_hash = 14695981039346656037ull; call_count = 0; accesses = 0; fatal_code = 0;
    if (setjmp(escape)) { o.escaped = 1; o.code = fatal_code; }
    else fn(all, &r);
    o.image = fnv((uint8_t *)&native_game_image, sizeof native_game_image); o.low = fnv(equiv_low, sizeof equiv_low);
    o.result = fnv((uint8_t *)&r, sizeof r); o.calls = call_hash; o.count = call_count; return o;
}
static uint8_t saved_image[0x80000], saved_low[0x80000], baseline[0x80000];
int main(int argc, char **argv) {
    unsigned iterations = argc > 1 ? (unsigned)atoi(argv[1]) : 3000; unsigned long cmp = 0, skp = 0, dif = 0, fatals = 0, deep = 0;
    { const char *path = getenv("EQUIV_IMAGE"); FILE *f = path ? fopen(path, "rb") : NULL;
      if (!f || fread(baseline, 1, sizeof baseline, f) != sizeof baseline) { fprintf(stderr, "set EQUIV_IMAGE to the raw game image\n"); return 2; } fclose(f); }
    if (argc > 2) rng_state ^= (uint64_t)atoll(argv[2]) * 0x9E3779B97F4A7C15ull;
    for (unsigned it = 0; it < iterations; ++it) {
        memcpy(&native_game_image, baseline, sizeof baseline);
        for (size_t i = 0; i < 400; ++i) { size_t at = 0x40000 + rnd() % 0x10000; if (!baseline[at]) ((uint8_t *)&native_game_image)[at] = (uint8_t)(rnd() % 3 ? rnd() % 32 : rnd()); }
        for (size_t i = 0; i < sizeof equiv_low; i += 4) *(uint32_t *)(equiv_low + i) = rnd();
        /* sort lists: 6-byte slots {list pointer, count}, pointing into low memory at random entries */
        native_game_image.page.c4.vars.sort_lists_on = 1;
        native_game_image.page.c4.vars.sort_list_count = (uint8_t)(rnd() % 6);
        native_game_image.page.c4.vars.sort_list_next = (uint8_t)(native_game_image.page.c4.vars.sort_list_count + 1);
        for (int s = 0; s < 6; ++s) {
            uint8_t *slot = (uint8_t *)native_data_scalar(SORT_LISTS + 6 * s, 6); accesses = 0;
            uint32_t ptr = 0x1000 + (rnd() % 0x300) * 24; uint16_t n = rnd() % 30 + (rnd() % 8 == 0 ? 0 : 1);
            memcpy(slot, &ptr, 4); memcpy(slot + 4, &n, 2);   /* host-endian, as the structs read them */
            if (rnd() % 12 == 0) slot[3] = 0xFF;               /* high word negative: list absent */
            if (rnd() % 14 == 0) { uint16_t z = 0; memcpy(slot + 4, &z, 2); }
            for (unsigned e = 0; e < n && e < 30; ++e) {   /* make most entries reach the distance path */
                uint8_t *en = equiv_low + ptr + 24 * e;
                if (rnd() % 4) { en[0x10] = en[0x11] = 0; }
                if (rnd() % 4) en[0] &= ~0x40;
            }
        }
        memcpy(saved_image, &native_game_image, sizeof saved_image); memcpy(saved_low, equiv_low, sizeof saved_low);
        const int all = (int)(rnd() & 1);
        Outcome a = run(old_sort_display_list_retained, all);
        memcpy(&native_game_image, saved_image, sizeof saved_image); memcpy(equiv_low, saved_low, sizeof saved_low);
        Outcome b = run(sort_display_list_retained, all);
        if ((a.escaped && a.code == -1) || (b.escaped && b.code == -1)) { ++skp; continue; }
        if (getenv("EQUIV_STATS") && it < 12) printf("it %u esc %d code %d calls %u all %d next %u\n", it, a.escaped, a.code, a.count, all, native_game_image.page.c4.vars.sort_list_next);
        { /* the two block-fill routines, on the same random state */
          uint64_t h[2];
          for (int side = 0; side < 2; ++side) {
              memcpy(&native_game_image, saved_image, sizeof saved_image);
              { uint64_t r = rng_state ^ it; for (unsigned k = 0xC45780u; k < 0xC45940u; ++k) { r = r * 6364136223846793005ull + 1442695040888963407ull; ((uint8_t *)&native_game_image)[k - 0xC00000u] = (uint8_t)(r >> 56); } }
              if (side) { clear_scene_startup_state(); enable_scene_record_updates(); } else { old_clear_scene_startup_state(); old_enable_scene_record_updates(); }
              h[side] = fnv((uint8_t *)&native_game_image, sizeof native_game_image);
          }
          if (h[0] != h[1]) { ++dif; if (dif < 4) printf("#%u: scene fill routines differ\n", it); } }
        ++cmp; if (a.escaped) ++fatals; else if (a.count >= 1) ++deep;
        if (a.escaped != b.escaped || a.code != b.code || a.image != b.image || a.low != b.low || a.calls != b.calls || a.result != b.result) {
            ++dif; if (dif < 4) printf("#%u differs: escaped %d/%d code %d/%d image %d low %d calls %d result %d\n", it, a.escaped, b.escaped, a.code, b.code, a.image == b.image, a.low == b.low, a.calls == b.calls, a.result == b.result);
        }
    }
    printf("%lu compared (%lu ended in fatal_error, %lu sorted something), %lu skipped as runaway, %lu DIFFER\n", cmp, fatals, deep, skp, dif);
    return dif != 0;
}
