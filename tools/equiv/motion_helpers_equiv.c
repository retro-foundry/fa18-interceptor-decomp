/* Old-versus-new equivalence test for flight/flight_motion_helpers.c (test_component_motion, test_face_motion).
 * Same scheme as template_equiv.c: the real game image with perturbed state, both
 * versions run on identical copies, image, low memory, result and calls compared. */
#include <setjmp.h>
#include <signal.h>
#include <execinfo.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "flight/flight_record_actions.h"
#include "flight/flight_motion_helpers.h"
#include "game/game_image.h"

/* The image sits between two protected 1 MB guards, so a wild pointer from impossible random data faults (and the run is
 * skipped) instead of silently writing into neighbouring globals or the stack. */
#include <sys/mman.h>
__attribute__((section("gimg"), aligned(4096))) char guard_before[0x100000];
__attribute__((section("gimg"), aligned(4096))) GameImage native_game_image;
__attribute__((section("gimg"), aligned(4096))) char guard_after[0x100000];
__attribute__((constructor)) static void protect_guards(void) { mprotect(guard_before, sizeof guard_before, PROT_NONE); mprotect(guard_after, sizeof guard_after, PROT_NONE); }
uint8_t equiv_low[0x80000];
void flight_stub_reset(void);
uint8_t *native_storage_buffers = equiv_low;
static uint64_t rng_state = 88172645463325252ull;
static uint32_t rnd(void) { rng_state ^= rng_state << 13; rng_state ^= rng_state >> 7; rng_state ^= rng_state << 17; return (uint32_t)(rng_state >> 11); }
static int side_now; static int clamped; static unsigned accesses; static jmp_buf escape; static int fatal_code;
uint8_t *native_data_scalar(uint32_t address, unsigned bytes) {
    if (++accesses > 3000000u) { fatal_code = -1; if (getenv("DYN_WHERE")) { void *bt[6]; int n = backtrace(bt, 6); backtrace_symbols_fd(bt, n, 2); } longjmp(escape, 1); }
    uint8_t *base; uint32_t off;
    if (address - 0xC00000u < 0x80000u) { base = (uint8_t *)&native_game_image; off = address - 0xC00000u; }
    else { base = equiv_low; off = address & 0x7ffffu; if (address >= 0x80000u) { clamped = 1; if (getenv("MH_TRACE")) fprintf(stderr, "clamp side=%d %08x\n", side_now, address); } }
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
static uint64_t call_hash2;
static gaddr harness_addr(const uint8_t *p) {
    const uint8_t *img = (const uint8_t *)&native_game_image;
    return p >= img && p < img + 0x80000 ? 0xC00000u + (gaddr)(p - img) : (gaddr)(p - equiv_low);
}
int faces_all_behind(StreamPtr *stream, ControlRecord *record, int16_t shift, int16_t eye_x, int32_t eye_y, int16_t eye_z) {
    /* answered from its arguments, so both versions must pass the same shift and eye */
    uint64_t k = 1469598103934665603ull; /* the old code keeps a gaddr here, the new one a pointer */
    uint32_t cursor = side_now ? harness_addr(*stream) : *(gaddr *)stream;
    uint32_t in[5] = {cursor, (uint32_t)shift & 0xffff, (uint32_t)eye_x & 0xffff, (uint32_t)eye_y, (uint32_t)eye_z & 0xffff};
    for (int i = 0; i < 5; ++i) k = (k ^ in[i]) * 1099511628211ull;
    call_hash2 = (call_hash2 ^ k) * 1099511628211ull;
    if (side_now) *stream += 2 * (1 + (k >> 20) % 3); else *(gaddr *)stream += 2 * (1 + (k >> 20) % 3);
    return (int)((k >> 33) % 3 == 0);
}
void old_dummy(void);
MotionState old_test_component_motion(MotionState w, gaddr frame, const MotionHooks *h);
MotionState old_test_face_motion(MotionState w, gaddr frame, const MotionHooks *h);
#define OLD_FRAME 0x4a00u
typedef struct { uint64_t image, low, extra; int clamped; MotionState w; } Outcome;
static uint64_t fnv(const uint8_t *p, size_t n) { uint64_t h = 1469598103934665603ull; while (n--) h = (h ^ *p++) * 1099511628211ull; return h; }
static gaddr pick_pointer(void) {
    switch (rnd() % 4) {
    case 0: return 0xC46184u + (rnd() % 16) * 512u;
    case 1: return 0xC38000u + (rnd() % 0x2000) * 2u;
    case 2: return 0xC39000u + (rnd() % 0xf00) * 2u;
    default: return 0xC40000u + (rnd() % 0x8000) * 2u;
    }
}
static uint32_t pick_value(void) { switch (rnd() % 3) { case 0: return rnd() % 64; case 1: return (uint32_t)(int32_t)(int16_t)rnd(); default: return rnd(); } }
int main(int argc, char **argv) {
    unsigned iterations = argc > 1 ? (unsigned)atoi(argv[1]) : 3000; unsigned long cmp = 0, dif = 0, deep = 0;
    static uint8_t baseline[0x80000];
    { const char *path = getenv("EQUIV_IMAGE"); FILE *f = path ? fopen(path, "rb") : NULL;
      if (!f || fread(baseline, 1, sizeof baseline, f) != sizeof baseline) { fprintf(stderr, "set EQUIV_IMAGE\n"); return 2; } fclose(f); }
    if (argc > 2) rng_state ^= (uint64_t)atoll(argv[2]) * 0x9E3779B97F4A7C15ull;
    for (unsigned it = 0; it < iterations; ++it) {
        uint8_t img[0x80000]; static uint8_t low0[0x80000];
        memcpy(img, baseline, sizeof img); memset(low0, 0, sizeof low0);
        for (unsigned r = 0; r < 16; ++r) {
            uint8_t *rec = img + (0xC46184u - 0xC00000u) + r * 512;
            for (unsigned k = 0; k < 512; ++k) rec[k] = (uint8_t)(rnd() % 8 ? rnd() & 0x3 : rnd() % 3 ? rnd() & 0xf : rnd());
        }
        /* the pointer tables and face lists the routines walk are built by the game at run time, so the saved image lacks them:
         * synthesise lists (words with an end flag and an offset) at 0xC47000 and tables of pointers to them */
        for (unsigned k = 0; k < 0x800; k += 2) {
            uint16_t v = (uint16_t)(rnd() % 8 == 0 ? 0x8000u | (rnd() & 0x7fff) : ((rnd() % 2 ? 0x4000u : 0u) | ((rnd() % 0x180) * 2)));
            memcpy(img + 0x47000 + k, &v, 2);
        }
        { static const uint32_t tables[] = {0xC38B34u, 0xC39168u, 0xC391E4u, 0xC39E48u, 0xC39E68u};
          for (unsigned t = 0; t < 5; ++t) for (unsigned k = 0; k < 0x100; k += 4) {
              uint32_t ptr = (rnd() % 2 ? 0xC47000u : 0xC48000u) + (rnd() % 0x300) * 2u; memcpy(img + (tables[t] - 0xC00000u) + k, &ptr, 4);
          } }
        { uint16_t v = (uint16_t)(rnd() % 16); memcpy(img + offsetof(union GameImage, page.c4.vars.script_record_02), &v, 2); }
        for (unsigned i = 0; i < 0x100; ++i) img[0x40000 + 0x5700 + rnd() % 0x800] = (uint8_t)(rnd() % 3 ? rnd() % 8 : rnd());
        MotionState w; memset(&w, 0, sizeof w);
        w.value = pick_value(); w.selector = pick_value(); w.x = pick_value(); w.y = pick_value(); w.z = pick_value();
        w.nx = pick_value(); w.ny = pick_value(); w.nz = pick_value();
        w.root = pick_pointer(); w.record = rnd() % 2 ? pick_pointer() : pick_value(); w.point_x = pick_value(); w.scene = 0xC46184u + (rnd() % 16) * 512u; w.table = pick_pointer(); w.face = pick_pointer();
        int which = (int)(rnd() % 2); uint8_t fill = (uint8_t)rnd();
        Outcome o[2];
        for (int side = 0; side < 2; ++side) {
            memcpy(&native_game_image, img, sizeof img); memset(equiv_low, fill & 1 ? 0x5a : 0, sizeof equiv_low);
            side_now = side; clamped = 0; accesses = 0; call_hash2 = 14695981039346656037ull;
            if (setjmp(escape)) { o[side].clamped = 1; o[side].extra = 0; o[side].image = 0; o[side].low = 0; continue; }
            MotionState r;
            if (which == 0) r = side ? test_component_motion(w, NULL) : old_test_component_motion(w, OLD_FRAME, NULL);
            else r = side ? test_face_motion(w, NULL) : old_test_face_motion(w, OLD_FRAME, NULL);
            memset(equiv_low + OLD_FRAME - 0x60, fill & 1 ? 0x5a : 0, 0x80);   /* the old frame: the only difference in low memory */
            o[side].w = r; o[side].clamped = clamped; o[side].extra = call_hash2;
            o[side].image = fnv((uint8_t *)&native_game_image, sizeof native_game_image); o[side].low = fnv(equiv_low, sizeof equiv_low);
        }
        if (o[1].clamped && !o[0].clamped) { if (++dif < 4) printf("#%u (fn %d) new code makes an out-of-range access the old code does not\n", it, which); continue; }
        if (o[0].clamped) continue;
        ++cmp; if (o[0].extra != 14695981039346656037ull || o[0].w.child_equal) ++deep;
        if (o[0].image != o[1].image || o[0].low != o[1].low || o[0].extra != o[1].extra || memcmp(&o[0].w, &o[1].w, sizeof(MotionState))) {
            if (++dif < 4) printf("#%u (fn %d) differs: image %d low %d calls %d result %d\n", it, which, o[0].image == o[1].image, o[0].low == o[1].low, o[0].extra == o[1].extra, !memcmp(&o[0].w, &o[1].w, sizeof(MotionState)));
        }
    }
    printf("%lu compared (%lu reached the face tests or a hit), %lu DIFFER\n", cmp, deep, dif);
    return dif != 0;
}
