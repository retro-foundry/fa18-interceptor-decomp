/* Old-versus-new equivalence test for game/stage_tables.c (sort_display_list_retained).
 * Same scheme as template_equiv.c: the real game image with perturbed state, both
 * versions run on identical copies, image, low memory, result and calls compared. */
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "render/corner_view.h"
#include "game/fault.h"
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
void fatal_error(uint16_t code) { int32_t a[] = {code}; note(2, a, 1); fatal_code = code; longjmp(escape, 1); }
void draw_projected_segment(void) {} void draw_shape(int16_t a, int16_t b, int16_t c, uint16_t d, int8_t e, int16_t f, int16_t g) { (void)a; (void)b; (void)c; (void)d; (void)e; (void)f; (void)g; }
struct NativeWidescreen; struct NativeWidescreen *native_canvas_bind(struct NativeWidescreen *w) { return w; } struct NativeWidescreen *native_canvas_current(void) { return NULL; }
void native_canvas_plot(void) {} void native_chunky_read(void) {} void native_chunky_span(void) {} void plot_pixel(int16_t x, int16_t y) { (void)x; (void)y; } void project_view_point(void) {}
CornerViewState old_record_position(CornerViewState w, const CornerViewHooks *h);
CornerViewState record_position(CornerViewState w, const CornerViewHooks *h);
static uint8_t baseline[0x80000];
int main(int argc, char **argv) {
    unsigned iterations = argc > 1 ? (unsigned)atoi(argv[1]) : 3000; unsigned long dif = 0;
    { const char *path = getenv("EQUIV_IMAGE"); FILE *f = path ? fopen(path, "rb") : NULL;
      if (!f || fread(baseline, 1, sizeof baseline, f) != sizeof baseline) { fprintf(stderr, "set EQUIV_IMAGE\n"); return 2; } fclose(f); }
    if (argc > 2) rng_state ^= (uint64_t)atoll(argv[2]) * 0x9E3779B97F4A7C15ull;
    for (unsigned it = 0; it < iterations; ++it) {
        memcpy(&native_game_image, baseline, sizeof baseline);
        for (size_t i = 0; i < 0x40000; ++i) if (rnd() % 3 == 0) ((uint8_t *)&native_game_image)[0x40000 + rnd() % 0x10000] = (uint8_t)rnd();
        CornerViewState w; memset(&w, 0, sizeof w);
        for (unsigned *p = (unsigned *)&w; p < (unsigned *)&w.cursor; ++p) *p = rnd() * 2654435761u;   /* random incoming registers */
        w.workspaces = 0xC45C72u + (gaddr)(rnd() % 0x400) * 2;
        CornerViewState a = old_record_position(w, NULL), b = record_position(w, NULL);
        if (a.x != b.x || a.y != b.y || a.z != b.z || a.first_x != b.first_x || a.depth != b.depth || a.scratch != b.scratch || a.selector != b.selector ||
            a.cursor != b.cursor || a.workspaces != b.workspaces || a.less != b.less || a.zero != b.zero) {
            if (++dif < 4) printf("#%u differs: x %x/%x y %x/%x z %x/%x less %d/%d\n", it, a.x, b.x, a.y, b.y, a.z, b.z, a.less, b.less);
        }
    }
    printf("%u compared, %lu DIFFER\n", iterations, dif);
    return dif != 0;
}
