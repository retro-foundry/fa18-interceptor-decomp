/* Old-versus-new equivalence test for game/stage_tables.c (sort_display_list_retained).
 * Same scheme as template_equiv.c: the real game image with perturbed state, both
 * versions run on identical copies, image, low memory, result and calls compared. */
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "render/circle.h"
#include "game/fault.h"
#include "math/fixed_math.h"
#include "render/plot.h"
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
void fatal_error(uint16_t code) { int32_t a[] = {code}; note(2, a, 1); fatal_code = code; longjmp(escape, 1); }
void plot_pixel_pair(int16_t x, int16_t y) { int32_t a[] = {x, y}; note(1, a, 2); }
struct NativeWidescreen; struct NativeWidescreen *native_canvas_current(void) { return NULL; }
void native_canvas_circle(int16_t x, int16_t y, int16_t r, gaddr t) { (void)x; (void)y; (void)r; (void)t; }
void old_draw_filled_circle(int16_t x, int16_t y, int16_t radius);
typedef struct { uint64_t image, low, calls; } Outcome;
static uint64_t fnv(const uint8_t *p, size_t n) { uint64_t h = 1469598103934665603ull; while (n--) h = (h ^ *p++) * 1099511628211ull; return h; }
static Outcome run(int side, int16_t x, int16_t y, int16_t r) {
    Outcome o = {0}; call_hash = 14695981039346656037ull; call_count = 0; accesses = 0; clamped = 0;
    if (side) draw_filled_circle(x, y, r); else old_draw_filled_circle(x, y, r);
    o.image = fnv((uint8_t *)&native_game_image, sizeof native_game_image); o.low = fnv(equiv_low, sizeof equiv_low); o.calls = call_hash; return o;
}
static uint8_t saved_image[0x80000], saved_low[0x80000], baseline[0x80000];
int main(int argc, char **argv) {
    unsigned iterations = argc > 1 ? (unsigned)atoi(argv[1]) : 3000; unsigned long cmp = 0, skp = 0, dif = 0;
    { const char *path = getenv("EQUIV_IMAGE"); FILE *f = path ? fopen(path, "rb") : NULL;
      if (!f || fread(baseline, 1, sizeof baseline, f) != sizeof baseline) { fprintf(stderr, "set EQUIV_IMAGE to the raw game image\n"); return 2; } fclose(f); }
    if (argc > 2) rng_state ^= (uint64_t)atoll(argv[2]) * 0x9E3779B97F4A7C15ull;
    for (unsigned it = 0; it < iterations; ++it) {
        memcpy(&native_game_image, baseline, sizeof baseline);
        for (size_t i = 0; i < sizeof equiv_low; i += 4) *(uint32_t *)(equiv_low + i) = rnd() & 0x6fffe;
        /* a span table somewhere in low memory, a plane table pointing at a row base in the image's bitmap area */
        native_game_image.page.c4.vars.circle_spans_ptr = 0x10000 + (rnd() % 0x400) * 2;
        native_game_image.page.c4.vars.line_last_row = (int16_t)(rnd() % 220);
        { uint32_t pt = 0x20000 + (rnd() % 0x100) * 4; native_game_image.page.c4.vars.page_plane_table = pt;
          uint32_t row = 0x30000 + (rnd() % 0x1000) * 2; memcpy(equiv_low + pt + 0xC, &row, 4); }
        native_game_image.page.c4.vars.u5954.current_colour = (uint16_t)(rnd() & 15);
        int16_t x = (int16_t)(rnd() % 400) - 40, y = (int16_t)(rnd() % 260) - 40, r = (int16_t)(rnd() % 140) - 3;
        memcpy(saved_image, &native_game_image, sizeof saved_image); memcpy(saved_low, equiv_low, sizeof saved_low);
        Outcome a = run(0, x, y, r);
        memcpy(&native_game_image, saved_image, sizeof saved_image); memcpy(equiv_low, saved_low, sizeof saved_low);
        Outcome b = run(1, x, y, r);
        if (clamped) { ++skp; continue; }
        ++cmp;
        if (a.image != b.image || a.low != b.low || a.calls != b.calls) {
            ++dif; if (dif < 4) printf("#%u (%d,%d,r=%d) differs: image %d low %d calls %d\n", it, x, y, r, a.image == b.image, a.low == b.low, a.calls == b.calls);
        }
    }
    printf("%lu compared, %lu skipped (out of range), %lu DIFFER\n", cmp, skp, dif);
    return dif != 0;
}
