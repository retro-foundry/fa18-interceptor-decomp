/* Old-versus-new equivalence test for render/draw_stream.c (the draw-stream commands that work in the model frame).
 * The drawing and face-test primitives are stubs that record their arguments, so the two versions must call them
 * identically; image, low memory (which holds the frame), result and stream cursor are compared. */
#include <setjmp.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include "render/draw_stream.h"
#include "render/plane_tests.h"
#include "render/polygon_clip.h"
#include "render/render_line.h"
#include "render/projection.h"
#include "render/canvas.h"
#include "game/game_image.h"

__attribute__((section("gimg"), aligned(4096))) char guard_before[0x100000];
__attribute__((section("gimg"), aligned(4096))) GameImage native_game_image;
__attribute__((section("gimg"), aligned(4096))) char guard_after[0x100000];
__attribute__((constructor)) static void protect_guards(void) { mprotect(guard_before, sizeof guard_before, PROT_NONE); mprotect(guard_after, sizeof guard_after, PROT_NONE); }
uint8_t equiv_low[0x80000];
uint8_t *native_storage_buffers = equiv_low;
/* the new commands keep their position as a pointer into the image or low memory */
static gaddr harness_addr(const uint8_t *p) {
    const uint8_t *img = (const uint8_t *)&native_game_image;
    return p >= img && p < img + 0x80000 ? 0xC00000u + (gaddr)(p - img) : (gaddr)(p - equiv_low);
}
static int stub_side;   /* 1 while the new code runs: the face-test stubs then get a StreamPtr *, else a gaddr * */
static uint64_t rng_state = 88172645463325252ull;
static uint32_t rnd(void) { rng_state ^= rng_state << 13; rng_state ^= rng_state >> 7; rng_state ^= rng_state << 17; return (uint32_t)(rng_state >> 11); }
static int clamped; static unsigned accesses; static jmp_buf escape; static sigjmp_buf crash_jump;
static void on_crash(int sig) { (void)sig; siglongjmp(crash_jump, 1); }   /* a wild pointer from impossible random data: the run is skipped */
uint8_t *native_data_scalar(uint32_t address, unsigned bytes) {
    if (++accesses > 3000000u) { longjmp(escape, 1); }
    uint8_t *base; uint32_t off;
    if (address - 0xC00000u < 0x80000u) { base = (uint8_t *)&native_game_image; off = address - 0xC00000u; }
    else { base = equiv_low; off = address & 0x7ffffu; if (address >= 0x80000u) clamped = 1; }
    if (off > 0x80000u - bytes) { off = 0x80000u - bytes; clamped = 1; }
    return base + off;
}
void abort(void) { clamped = 1; longjmp(escape, 1); }   /* the routines abort on states the original would fault on */
void native_storage_bind(NativeStorage *s) { (void)s; }
uint8_t *native_storage_span(NativeStorage *s, uint32_t a, size_t b) { (void)s; return native_data_scalar(a, (unsigned)b); }
uint8_t *native_storage_range(uint32_t a, size_t b) { return native_data_scalar(a, (unsigned)b); }
static uint64_t call_hash; static unsigned call_count;
static void note(uint32_t id, const int32_t *args, int n) {
    call_hash = (call_hash * 1099511628211ull) + id; ++call_count;
    for (int i = 0; i < n; ++i) call_hash = (call_hash ^ (uint32_t)args[i]) * 1099511628211ull;
}
static uint32_t answer(void) { return (uint32_t)(call_hash >> 29); }
int clip_and_draw_polygon(void) { note(1, 0, 0); return (int)(answer() & 1); }
int draw_projected_segment(void) { note(2, 0, 0); return (int)(answer() & 1); }
int draw_clipped_segment(void) { note(3, 0, 0); return (int)(answer() & 1); }
SegmentDrawResult draw_clipped_segment_result(void) { note(4, 0, 0); SegmentDrawResult r; memset(&r, 0, sizeof r); return r; }
void draw_scaled_view_circle(const Point3 *point, int16_t shift, int16_t radius) {
    /* the old code passes a game address in this slot, the new one a pointer */
    uint32_t at = stub_side ? harness_addr((const uint8_t *)point) : (uint32_t)(uintptr_t)point;
    int32_t a[] = {(int32_t)at, shift, radius}; note(5, a, 3);
}
struct NativeWidescreen *native_canvas_current(void) { return NULL; }
#ifdef NEW_STREAM_PTR
#define STUB_CURSOR(f) (stub_side ? harness_addr(*(f)) : *(gaddr *)(f))
#define STUB_ADVANCE(f, n) do { if (stub_side) *(f) += (n); else *(gaddr *)(f) += (n); } while (0)
#else
#define STUB_CURSOR(f) (*(gaddr *)(f))
#define STUB_ADVANCE(f, n) (*(gaddr *)(f) += (n))
#endif
static gaddr norm_points(uintptr_t v) { return (v >= 0xC00000u && v < 0xD00000u) || v < 0x100000u ? (gaddr)v : GAME_ADDR_OF((const void *)v); }   /* the previous revision passed addresses, this one pointers */
int stub_face_test_passes(uint16_t kind, uintptr_t points, StreamPtr *faces, const int16_t eye[3]) __asm__("face_test_passes");
int stub_face_test_passes(uint16_t kind, uintptr_t points, StreamPtr *faces, const int16_t eye[3]) {
    int32_t a[] = {kind, (int32_t)norm_points(points), (int32_t)STUB_CURSOR(faces), eye[0], eye[1], eye[2]}; note(6, a, 6); STUB_ADVANCE(faces, 2 * (answer() % 3)); return (int)(answer() & 1);
}
FaceTestResult stub_face_test_result(uint16_t kind, uintptr_t points, StreamPtr *faces, const int16_t eye[3]) __asm__("face_test_result");
FaceTestResult stub_face_test_result(uint16_t kind, uintptr_t points, StreamPtr *faces, const int16_t eye[3]) {
    int32_t a[] = {kind, (int32_t)norm_points(points), (int32_t)STUB_CURSOR(faces), eye[0], eye[1], eye[2]}; note(7, a, 6); STUB_ADVANCE(faces, 2 * (answer() % 3));
    FaceTestResult r; r.passes = (int)(answer() & 1); r.accumulation = (int32_t)(answer() >> 3); return r;
}
#ifdef OLD_FRAME_POINTER
#define OLD_FRAME_ARG(f) ((uint8_t *)native_data_scalar((f), 1))
typedef uint8_t *OldFrame;
#else
#define OLD_FRAME_ARG(f) (f)
typedef gaddr OldFrame;
#endif
#define NFN 13
int old_draw_block_face(gaddr *); int old_draw_side_triangle(gaddr *);
int old_draw_selected_segment(gaddr *); int old_draw_selected_segment_clipped(gaddr *); int old_draw_segment_pairs(gaddr *);
typedef int (*Fn)(gaddr *, gaddr);
int old_draw_interpolated_segments(gaddr *, OldFrame); int old_draw_tested_segment_pairs(gaddr *, OldFrame); int old_draw_record_shadow(gaddr *, OldFrame);
uint16_t old_test_stream_face_accumulation(gaddr *, OldFrame); int old_draw_tested_face(gaddr *, OldFrame); int old_draw_tested_parallelogram(gaddr *, OldFrame);
int old_draw_stream_circles(gaddr *, OldFrame); int old_draw_indexed_face_list(gaddr *, OldFrame);
#ifdef FRAME_POINTER
#define FRAME_ARG(f) ((uint8_t *)native_data_scalar((f), 1))
#else
#define FRAME_ARG(f) (f)
#endif
#ifdef NEW_STREAM_PTR
#define NEWCALL(e) ({ StreamPtr sp_ = (StreamPtr)native_data_scalar(*stream, 1); int r_ = (int)(e); *stream = harness_addr(sp_); r_; })
#define SPARG (&sp_)
#else
#define NEWCALL(e) (e)
#define SPARG stream
#endif
static int call(int side, int which, gaddr *stream, gaddr frame) {
    stub_side = side;
    switch (which) {
    case 0: return side ? NEWCALL(draw_interpolated_segments(SPARG, FRAME_ARG(frame))) : old_draw_interpolated_segments(stream, OLD_FRAME_ARG(frame));
    case 1: return side ? NEWCALL(draw_tested_segment_pairs(SPARG, FRAME_ARG(frame))) : old_draw_tested_segment_pairs(stream, OLD_FRAME_ARG(frame));
    case 2: return side ? NEWCALL(draw_record_shadow(SPARG, FRAME_ARG(frame))) : old_draw_record_shadow(stream, OLD_FRAME_ARG(frame));
    case 3: return side ? NEWCALL(test_stream_face_accumulation(SPARG, FRAME_ARG(frame))) : old_test_stream_face_accumulation(stream, OLD_FRAME_ARG(frame));
    case 4: return side ? NEWCALL(draw_tested_face(SPARG, FRAME_ARG(frame))) : old_draw_tested_face(stream, OLD_FRAME_ARG(frame));
    case 5: return side ? NEWCALL(draw_tested_parallelogram(SPARG, FRAME_ARG(frame))) : old_draw_tested_parallelogram(stream, OLD_FRAME_ARG(frame));
    case 6: return side ? NEWCALL(draw_stream_circles(SPARG, FRAME_ARG(frame))) : old_draw_stream_circles(stream, OLD_FRAME_ARG(frame));
    case 7: return side ? NEWCALL(draw_indexed_face_list(SPARG, FRAME_ARG(frame))) : old_draw_indexed_face_list(stream, OLD_FRAME_ARG(frame));
    case 8: return side ? NEWCALL(draw_selected_segment(SPARG)) : old_draw_selected_segment(stream);
    case 9: return side ? NEWCALL(draw_selected_segment_clipped(SPARG)) : old_draw_selected_segment_clipped(stream);
    case 10: return side ? NEWCALL(draw_segment_pairs(SPARG)) : old_draw_segment_pairs(stream);
    case 11: return side ? NEWCALL(draw_block_face(SPARG)) : old_draw_block_face(stream);
    default: return side ? NEWCALL(draw_side_triangle(SPARG)) : old_draw_side_triangle(stream);
    }
}
typedef struct { uint64_t image, low, calls; int ret; gaddr cursor; int clamped; } Outcome;
static uint64_t fnv(const uint8_t *p, size_t n) { uint64_t h = 1469598103934665603ull; while (n--) h = (h ^ *p++) * 1099511628211ull; return h; }
#define FRAME 0x4200u
#define STREAM 0x20000u
int main(int argc, char **argv) {
    unsigned iterations = argc > 1 ? (unsigned)atoi(argv[1]) : 3000; unsigned long cmp = 0, dif = 0, deep = 0, skp = 0;
    static uint8_t baseline[0x80000];
    { const char *path = getenv("EQUIV_IMAGE"); FILE *f = path ? fopen(path, "rb") : NULL;
      if (!f || fread(baseline, 1, sizeof baseline, f) != sizeof baseline) { fprintf(stderr, "set EQUIV_IMAGE\n"); return 2; } fclose(f); }
    if (argc > 2) rng_state ^= (uint64_t)atoll(argv[2]) * 0x9E3779B97F4A7C15ull;
    const char *only = getenv("DS_ONLY");
    for (unsigned it = 0; it < iterations; ++it) {
        static uint8_t img[0x80000], low0[0x80000];
        memcpy(img, baseline, sizeof img); memset(low0, 0, sizeof low0);
        for (unsigned i = 0; i < 0x400; ++i) img[0x40000 + 0x5000 + rnd() % 0x1800] = (uint8_t)(rnd() % 3 ? rnd() % 8 : rnd());   /* the c4 variables */
        for (unsigned r = 0; r < 16; ++r) { uint8_t *rec = img + (0xC46184u - 0xC00000u) + r * 512; for (unsigned k = 0; k < 512; ++k) rec[k] = (uint8_t)(rnd() % 3 ? rnd() & 0x3f : rnd()); }   /* the control records the shadow reads */
        { uint16_t sr = (uint16_t)(rnd() % 16); memcpy(img + offsetof(union GameImage, page.c4.vars.script_record), &sr, 2); }
        for (unsigned k = 0; k < 0x800; k += 2) { uint16_t v = (uint16_t)(rnd() % 3 ? (int)(rnd() % 40) - 20 : rnd()); memcpy(img + (0xC48390u - 0xC00000u) + k, &v, 2); }   /* the workspace vertices */
        for (unsigned k = 0; k < 0x1000; k += 2) { uint16_t v = (uint16_t)(rnd() % 3 ? rnd() % 6 : rnd() % 3 ? (int)(rnd() % 400) - 200 : rnd()); memcpy(low0 + FRAME - 0x200 + k, &v, 2); }   /* the frame */
        for (unsigned k = 0; k < 0x600; k += 2) { uint16_t v = (uint16_t)(rnd() % 3 ? rnd() % 6 : rnd() % 4 == 0 ? 0x8000u | (rnd() % 6) : (int)(rnd() % 600) - 300); memcpy(low0 + STREAM + k, &v, 2); }   /* the stream */
        for (unsigned k = 0; k < 0x2000; k += 2) { uint16_t v = (uint16_t)((int)(rnd() % 600) - 300); memcpy(low0 + 0x60000 + k, &v, 2); }   /* workspace-like data */
        int which = (int)(rnd() % NFN); if (only) which = atoi(only);
        signal(SIGSEGV, on_crash);
        if (sigsetjmp(crash_jump, 1)) { ++skp; continue; }
        Outcome o[2]; gaddr start = STREAM + (rnd() % 4) * 2;
        for (int side = 0; side < 2; ++side) {
            memcpy(&native_game_image, img, sizeof img); memcpy(equiv_low, low0, sizeof low0);
            clamped = 0; accesses = 0; call_hash = 14695981039346656037ull; call_count = 0;
            if (setjmp(escape)) { o[side].clamped = 1; continue; }
            gaddr stream = start;
            o[side].ret = call(side, which, &stream, FRAME);
            o[side].cursor = stream; o[side].clamped = clamped; o[side].calls = call_hash ^ call_count;
            o[side].image = fnv((uint8_t *)&native_game_image, sizeof native_game_image); o[side].low = fnv(equiv_low, sizeof equiv_low);
        }
        if (o[1].clamped && !o[0].clamped) { if (++dif < 4) printf("#%u (fn %d) new code makes an out-of-range access the old code does not\n", it, which); continue; }
        if (o[0].clamped) { ++skp; continue; }
        ++cmp; if (o[0].calls != (14695981039346656037ull ^ 0)) ++deep;
        if (o[0].image != o[1].image || o[0].low != o[1].low || o[0].calls != o[1].calls || o[0].ret != o[1].ret || o[0].cursor != o[1].cursor) {
            if (++dif < 4) printf("#%u (fn %d) differs: image %d low %d calls %d ret %d cursor %d\n", it, which, o[0].image == o[1].image, o[0].low == o[1].low, o[0].calls == o[1].calls, o[0].ret == o[1].ret, o[0].cursor == o[1].cursor);
        }
    }
    printf("%lu compared (%lu made primitive calls), %lu skipped, %lu DIFFER\n", cmp, deep, skp, dif);
    return dif != 0;
}
