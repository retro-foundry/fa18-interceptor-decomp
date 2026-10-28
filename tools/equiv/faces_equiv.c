/* Old-versus-new equivalence test for render/faces.c: the face drawing entry points and
 * split_edge, on the real game image with a random face stream. clip_and_draw_polygon is
 * stubbed to hash the clipper input it is handed. */
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "render/faces.h"
#include "render/polygon_clip.h"
#include "game/game_image.h"

GameImage native_game_image;
uint8_t equiv_low[0x80000];
uint8_t *native_storage_buffers = equiv_low;
static uint64_t rng_state = 88172645463325252ull;
static uint32_t rnd(void) { rng_state ^= rng_state << 13; rng_state ^= rng_state >> 7; rng_state ^= rng_state << 17; return (uint32_t)(rng_state >> 11); }
uint8_t *native_data_scalar(uint32_t address, unsigned bytes) {
    uint8_t *base; uint32_t off;
    if (address - 0xC00000u < 0x80000u) { base = (uint8_t *)&native_game_image; off = address - 0xC00000u; }
    else { base = equiv_low; off = address & 0x7ffffu; }
    if (off > 0x80000u - bytes) off = 0x80000u - bytes;
    return base + off;
}
void native_storage_bind(NativeStorage *s) { (void)s; }
uint8_t *native_storage_span(NativeStorage *s, uint32_t a, size_t b) { (void)s; return native_data_scalar(a, (unsigned)b); }
uint8_t *native_storage_range(uint32_t a, size_t b) { return native_data_scalar(a, (unsigned)b); }
static uint64_t fnv(const uint8_t *p, size_t n, uint64_t h) { while (n--) h = (h ^ *p++) * 1099511628211ull; return h; }
static uint64_t calls;
int clip_and_draw_polygon(void) {
    calls = fnv((uint8_t *)&native_game_image + (0xC4BF90u - 0xC00000u), 4 + 6 * 40, calls);
    return (int)(calls >> 33) & 0xff;
}
int old_draw_indexed_face(gaddr *); int old_draw_outlined_face(gaddr *); int old_draw_coloured_face(gaddr *);
void old_split_edge(EdgePoints *); void old_split_record_and_stream_edges(gaddr *);
typedef struct { int ret; gaddr face; uint64_t image, low, calls; } Outcome;
#ifdef NEW_STREAM_PTR
static gaddr harness_addr(const uint8_t *p) {
    const uint8_t *img = (const uint8_t *)&native_game_image;
    return p >= img && p < img + 0x80000 ? 0xC00000u + (gaddr)(p - img) : (gaddr)(p - equiv_low);
}
#define NEWCALL(e) ({ StreamPtr sp_ = (StreamPtr)native_data_scalar(face, 1); int r_ = (int)(e); face = harness_addr(sp_); r_; })
#define SPARG (&sp_)
#else
#define NEWCALL(e) (e)
#define SPARG (&face)
#endif
static Outcome run(int side, int which, gaddr start, gaddr edge) {
    Outcome o = {0}; gaddr face = start; calls = 14695981039346656037ull;
    switch (which) {
    case 0: o.ret = side ? NEWCALL(draw_indexed_face(SPARG)) : old_draw_indexed_face(&face); break;
    case 1: o.ret = side ? NEWCALL(draw_outlined_face(SPARG)) : old_draw_outlined_face(&face); break;
    case 2: o.ret = side ? NEWCALL(draw_coloured_face(SPARG)) : old_draw_coloured_face(&face); break;
    case 3: if (side) split_edge(GAME_REF(EdgePoints, edge)); else old_split_edge(GAME_REF(EdgePoints, edge)); break;
    default: if (side) NEWCALL((split_record_and_stream_edges(SPARG), 0)); else old_split_record_and_stream_edges(&face); break;
    }
    o.face = face; o.calls = calls;
    o.image = fnv((uint8_t *)&native_game_image, sizeof native_game_image, 14695981039346656037ull);
    o.low = fnv(equiv_low, sizeof equiv_low, 14695981039346656037ull); return o;
}
static uint8_t saved_image[0x80000], saved_low[0x80000], baseline[0x80000];
int main(int argc, char **argv) {
    unsigned iterations = argc > 1 ? (unsigned)atoi(argv[1]) : 3000; unsigned long dif = 0;
    { const char *path = getenv("EQUIV_IMAGE"); FILE *f = path ? fopen(path, "rb") : NULL;
      if (!f || fread(baseline, 1, sizeof baseline, f) != sizeof baseline) { fprintf(stderr, "set EQUIV_IMAGE to the raw game image\n"); return 2; } fclose(f); }
    if (argc > 2) rng_state ^= (uint64_t)atoll(argv[2]) * 0x9E3779B97F4A7C15ull;
    for (unsigned it = 0; it < iterations; ++it) {
        memcpy(&native_game_image, baseline, sizeof baseline);
        for (size_t i = 0; i < sizeof equiv_low; i += 4) *(uint32_t *)(equiv_low + i) = rnd();
        /* the face stream lives in low memory (random words); small counts so loops stay short */
        gaddr start = 0x2000 + (rnd() % 0x1000) * 2, edge = 0xC40000u + (rnd() % 0x400) * 2;
        uint16_t *w = (uint16_t *)(equiv_low + start);
        w[0] = (uint16_t)(4 + rnd() % 9);   /* real faces have 3+ vertices; a smaller count wraps to 65537 copies */ w[1] = (uint16_t)(rnd() % 0x400);
        for (int i = 2; i < 16; ++i) w[i] = (uint16_t)(rnd() % 0x500);
        memcpy(saved_image, &native_game_image, sizeof saved_image); memcpy(saved_low, equiv_low, sizeof saved_low);
        int which = (int)(rnd() % 5);
        Outcome a = run(0, which, start, edge);
        memcpy(&native_game_image, saved_image, sizeof saved_image); memcpy(equiv_low, saved_low, sizeof saved_low);
        Outcome b = run(1, which, start, edge);
        if (a.ret != b.ret || a.face != b.face || a.image != b.image || a.low != b.low || a.calls != b.calls) {
            ++dif; if (dif < 4) printf("#%u fn %d differs: ret %d/%d face %x/%x image %d low %d calls %d\n", it, which, a.ret, b.ret, a.face, b.face, a.image == b.image, a.low == b.low, a.calls == b.calls);
        }
    }
    printf("%u compared, %lu DIFFER\n", iterations, dif);
    return dif != 0;
}
