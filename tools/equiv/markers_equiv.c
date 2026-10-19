/* Old-versus-new equivalence test for the grid/aircraft-marker and scene-label
 * routines (cockpit/flight_markers.c, frame_markers.c, frame_labels.c).
 *
 * Both versions are linked into one program: the old one with its external
 * names prefixed old_. Each iteration fills the game image with random bytes,
 * runs the old entry points, restores the image, runs the new ones, and
 * compares the returned input value, the image, and a hash of every call the
 * routines make into the (stubbed) drawing code, including its arguments. */
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdlib.h>
#include "cockpit/frame_markers.h"
#include "cockpit/frame_labels.h"
#include "cockpit/text.h"
#include "render/render_line.h"
#include "render/projection.h"
#include "cockpit/numbers.h"
#include "game/game_image.h"

GameImage native_game_image;
uint8_t equiv_low[0x80000];
uint8_t *native_storage_buffers = equiv_low;

static uint64_t rng_state = 88172645463325252ull;
static uint32_t rnd(void) { rng_state ^= rng_state << 13; rng_state ^= rng_state >> 7; rng_state ^= rng_state << 17; return (uint32_t)(rng_state >> 11); }

static unsigned accesses;
static jmp_buf escape;
#define ACCESS_LIMIT 400000u
uint8_t *native_data_scalar(uint32_t address, unsigned bytes) {
    if (++accesses > ACCESS_LIMIT) longjmp(escape, 1);
    uint8_t *base; uint32_t off;
    if (address - 0xC00000u < 0x80000u) { base = (uint8_t *)&native_game_image; off = address - 0xC00000u; }
    else { base = equiv_low; off = address & 0x7ffffu; }
    if (off > 0x80000u - bytes) off = 0x80000u - bytes;
    return base + off;
}
void native_storage_bind(NativeStorage *s) { (void)s; }
uint8_t *native_storage_span(NativeStorage *s, uint32_t a, size_t b) { (void)s; return native_data_scalar(a, (unsigned)b); }
uint8_t *native_storage_range(uint32_t a, size_t b) { return native_data_scalar(a, (unsigned)b); }

/* ---- stubs: every call is hashed, and the memory the real code writes is scrambled ---- */
static uint64_t call_hash; static unsigned call_count; static int verbose;
typedef struct { uint32_t id; int32_t args[6]; uint64_t state; } Call;
#define TRACE 2048
static Call trace_buf[2][TRACE]; static int trace_side;
/* The memory the real drawing code reads when it is called. */
static void hash_window(const uint8_t *p, size_t n) {
    for (size_t i = 0; i + 8 <= n; i += 8) { uint64_t v; memcpy(&v, p + i, 8); call_hash = (call_hash ^ v) * 1099511628211ull; call_hash ^= call_hash >> 29; }
}
static void note(uint32_t id, const int32_t *args, int n) {
    call_hash = call_hash * 1099511628211ull + id; ++call_count;
    if (verbose) { printf("   call %u id %u:", call_count - 1, id); for (int i = 0; i < n; ++i) printf(" %d", args[i]); printf("\n"); }
    if (call_count <= TRACE) { Call *c = &trace_buf[trace_side][call_count - 1]; memset(c, 0, sizeof *c); c->id = id; for (int i = 0; i < n; ++i) c->args[i] = args[i]; }
    hash_window((uint8_t *)&native_game_image + 0x45700, 0x900);      /* variables up to the control records */
    hash_window((uint8_t *)&native_game_image + 0x4b300, 0x100);      /* polygon vertices */
    hash_window((uint8_t *)&native_game_image + 0x4c500, 0x100);      /* segment and clip points */
    /* (the grid frame in the low buffer is scratch and is not compared) */
    if (call_count <= TRACE) trace_buf[trace_side][call_count - 1].state = call_hash;
    for (int i = 0; i < n; ++i) call_hash = (call_hash ^ (uint32_t)args[i]) * 1099511628211ull;
}
static uint32_t stub_random(void) { return (uint32_t)((call_hash >> 7) ^ (call_hash >> 29)) * 2654435761u; }
static void scramble(uint32_t address, unsigned bytes) {
    uint8_t *p = native_data_scalar(address, bytes); uint32_t r = stub_random() | 1;
    for (unsigned i = 0; i < bytes; ++i) { r = r * 1664525u + 1013904223u; p[i] = (uint8_t)(r >> 24); }
}
int project_view_point_mode(int16_t x, int16_t y, int16_t depth, int16_t mode, int16_t size, int16_t radius) {
    int32_t a[] = {x, y, depth, mode, size, radius}; note(1, a, 6);
    scramble(PROJECTED_PAIR, 4); return (stub_random() >> 3) & 1;
}
SegmentDrawResult draw_clipped_segment_result(void) {
    note(2, NULL, 0); scramble(POLY_VERTICES, 40);
    SegmentDrawResult r = {.drawn = (int)((stub_random() >> 5) & 1), .kind = (enum SegmentDrawKind)((stub_random() >> 9) % 3),
        .y = (int16_t)stub_random(), .line = {(enum LineDrawKind)((stub_random() >> 13) % 3), (int16_t)stub_random(), (uint16_t)stub_random(), (int16_t)stub_random()}};
    return r;
}
LineDrawResult draw_line_to_row_result(int16_t x0, int16_t y0, int16_t x1, int16_t y1, int16_t last) {
    int32_t a[] = {x0, y0, x1, y1, last}; note(3, a, 5);
    LineDrawResult r = {(enum LineDrawKind)((stub_random() >> 4) % 3), (int16_t)stub_random(), (uint16_t)stub_random(), (int16_t)stub_random()};
    return r;
}
void pack_display_value(void) { note(4, NULL, 0); scramble(0xC457FAu, 8); }
void format_digits(gaddr end, int count, int hex, int keep) { int32_t a[] = {(int32_t)end, count, hex, keep}; note(5, a, 4); scramble(0xC457FAu, 16); }
Text text_line(int count, gaddr chars, gaddr layout, gaddr rows, int16_t x_origin) {
    int32_t a[] = {count, (int32_t)chars, (int32_t)layout, (int32_t)rows, x_origin}; note(6, a, 5);
    Text t = {count, layout, chars, 0, x_origin, rows}; return t;
}
TextDrawResult draw_text(const Text *t) {
    int32_t a[] = {t->count, (int32_t)t->layout, (int32_t)t->chars, t->column, t->x_origin, (int32_t)t->rows}; note(7, a, 6);
    TextDrawResult r = {(enum TextDrawKind)((stub_random() >> 6) % 5), (uint8_t)stub_random(), stub_random(), (uint8_t)(stub_random() >> 3)}; return r;
}

NativeInputReturn old_native_frame_grid_and_markers(NativeInputReturn prior);
NativeInputReturn old_native_frame_scene_labels(NativeInputReturn prior);

typedef struct { NativeInputReturn ret; uint64_t image, low, calls; unsigned count; int escaped; } Outcome;
static uint64_t fnv(const uint8_t *p, size_t n) { uint64_t h = 1469598103934665603ull; while (n--) h = (h ^ *p++) * 1099511628211ull; return h; }
static Outcome run(NativeInputReturn (*fn)(NativeInputReturn), NativeInputReturn prior) {
    Outcome o = {0}; call_hash = 14695981039346656037ull; call_count = 0; accesses = 0;
    if (setjmp(escape)) { o.escaped = 1; return o; }
    o.ret = fn(prior);
    o.image = fnv((uint8_t *)&native_game_image, sizeof native_game_image);
    memset(equiv_low + 0x4b00, 0, 0x40); o.low = fnv(equiv_low, sizeof equiv_low);   /* the grid frame is scratch */
    o.calls = call_hash; o.count = call_count; return o;
}
static uint8_t saved_image[0x80000], saved_low[0x80000];
static void bias(int which) {
    /* Make the early exits less likely so the long paths run. */
    
    native_game_image.page.c4.vars.pause_a = (uint8_t)(1 + rnd() % 100);
    native_game_image.page.c4.vars.mode_select = (rnd() & 1) ? 1 : (rnd() & 1) ? 3 : (uint8_t)rnd();
    if (!which) return;
    native_game_image.page.c4.vars.context_state = (uint8_t)(5 + rnd() % 3);
    native_game_image.page.c4.vars.u5A66.position_bias = 0xf0000000u | (rnd() & 0x0fffffffu);
    /* End the pose table within a few rows so the scan always finishes. */
    uint16_t *terminator = (uint16_t *)((uint8_t *)&native_game_image + 0x42a02 + 16 * (rnd() % 20));
    *terminator = 0xffff;
    if (rnd() & 1) native_game_image.page.c4.vars.context_select = 0;
}
static void replay(const char *path, int which) {
    FILE *f = fopen(path, "rb"); if (!f) { perror(path); exit(2); }
    NativeInputReturn prior; fread(&prior, sizeof prior, 1, f);
    fread(saved_image, 1, sizeof saved_image, f); fread(saved_low, 1, sizeof saved_low, f); fclose(f);
    NativeInputReturn (*fns[2][2])(NativeInputReturn) = {{old_native_frame_grid_and_markers, native_frame_grid_and_markers}, {old_native_frame_scene_labels, native_frame_scene_labels}};
    for (int step = 0; step < 4; ++step) {
        const int side = getenv("EQUIV_ORDER") ? (getenv("EQUIV_ORDER")[step] == 'n') : (step & 1);
        memcpy(&native_game_image, saved_image, sizeof saved_image); memcpy(equiv_low, saved_low, sizeof saved_low);
        verbose = 1; trace_side = side; printf("%s (run %d):\n", side ? "new" : "old", step);
        Outcome o = run(fns[which][side], prior); verbose = 0;
        printf("  returns %u/%d\n", o.ret.value, o.ret.owner);
    }
}
int main(int argc, char **argv) {
    if (getenv("EQUIV_REPLAY")) { replay(getenv("EQUIV_REPLAY"), getenv("EQUIV_CASE") ? atoi(getenv("EQUIV_CASE")) : 1); return 0; }
    unsigned iterations = argc > 1 ? (unsigned)atoi(argv[1]) : 20000; unsigned long compared = 0, skipped = 0, differ = 0;
    if (argc > 2) rng_state ^= (uint64_t)atoll(argv[2]) * 0x9E3779B97F4A7C15ull;
    struct { const char *name; NativeInputReturn (*oldf)(NativeInputReturn), (*newf)(NativeInputReturn); } cases[] = {
        {"grid_and_markers", old_native_frame_grid_and_markers, native_frame_grid_and_markers},
        {"scene_labels", old_native_frame_scene_labels, native_frame_scene_labels}};
    for (unsigned c = 0; c < 2; ++c) {
        unsigned long cmp = 0, skp = 0, dif = 0, nontrivial = 0;
        for (unsigned it = 0; it < iterations; ++it) {
            for (size_t i = 0; i < sizeof native_game_image; i += 4) *(uint32_t *)((uint8_t *)&native_game_image + i) = rnd();
            for (size_t i = 0; i < sizeof equiv_low; i += 4) *(uint32_t *)(equiv_low + i) = rnd();
            bias(c);
            memcpy(saved_image, &native_game_image, sizeof saved_image); memcpy(saved_low, equiv_low, sizeof saved_low);
            NativeInputReturn prior = {(uint8_t)rnd(), (enum NativeInputReturnOwner)(rnd() % 4)};
            trace_side = 0; Outcome a = run(cases[c].oldf, prior);
            memcpy(&native_game_image, saved_image, sizeof saved_image); memcpy(equiv_low, saved_low, sizeof saved_low);
            trace_side = 1; Outcome b = run(cases[c].newf, prior);
            if (a.escaped || b.escaped) { ++skp; continue; }
            ++cmp; if (a.count) ++nontrivial;
            if (a.ret.value != b.ret.value || a.ret.owner != b.ret.owner || a.image != b.image || a.low != b.low || a.calls != b.calls || a.count != b.count) {
                if (dif < 3) for (unsigned k = 0; k < a.count && k < b.count && k < TRACE; ++k)
                    if (trace_buf[0][k].state != trace_buf[1][k].state || trace_buf[0][k].id != trace_buf[1][k].id) {
                        printf("  first divergence at call %u: old id %u args %d %d %d %d %d %d | new id %u args %d %d %d %d %d %d\n", k,
                            trace_buf[0][k].id, trace_buf[0][k].args[0], trace_buf[0][k].args[1], trace_buf[0][k].args[2], trace_buf[0][k].args[3], trace_buf[0][k].args[4], trace_buf[0][k].args[5],
                            trace_buf[1][k].id, trace_buf[1][k].args[0], trace_buf[1][k].args[1], trace_buf[1][k].args[2], trace_buf[1][k].args[3], trace_buf[1][k].args[4], trace_buf[1][k].args[5]); break; }
                if (!dif && getenv("EQUIV_EXPLAIN")) {
                    for (int side = 0; side < 3; ++side) {
                        memcpy(&native_game_image, saved_image, sizeof saved_image); memcpy(equiv_low, saved_low, sizeof saved_low);
                        verbose = 1; trace_side = side == 1; printf("explain %s:\n", side == 1 ? "new" : "old"); (void)run(side == 1 ? cases[c].newf : cases[c].oldf, prior); verbose = 0;
                        if (side == 1) { memcpy(&native_game_image, saved_image, sizeof saved_image); memcpy(equiv_low, saved_low, sizeof saved_low); verbose = 1; printf("explain new again:\n"); (void)run(cases[c].newf, prior); verbose = 0; side = 1; }
                    }
                }
                if (!dif && getenv("EQUIV_DUMP")) { FILE *d = fopen(getenv("EQUIV_DUMP"), "wb"); fwrite(&prior, sizeof prior, 1, d); fwrite(saved_image, 1, sizeof saved_image, d); fwrite(saved_low, 1, sizeof saved_low, d); fclose(d); }
                ++dif; if (dif < 4) printf("%s #%u differs: ret %u/%d vs %u/%d, image %d low %d calls %d (%u vs %u)\n", cases[c].name, it,
                    a.ret.value, a.ret.owner, b.ret.value, b.ret.owner, a.image == b.image, a.low == b.low, a.calls == b.calls, a.count, b.count);
            }
        }
        printf("%-18s %lu compared (%lu reached the drawing code), %lu skipped as runaway, %lu DIFFER\n", cases[c].name, cmp, nontrivial, skp, dif);
        compared += cmp; skipped += skp; differ += dif;
    }
    return differ != 0;
}
