/* Old-versus-new equivalence test for flight/record_control_actions.c (advance_control_record_action, initialise_control_record_action).
 * Same scheme as template_equiv.c: the real game image with perturbed state, both
 * versions run on identical copies, image, low memory, result and calls compared. */
#include <setjmp.h>
#include <signal.h>
#include <execinfo.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "flight/record_control_actions.h"
#include "flight/flight_record_actions.h"
#include "flight/simulation_time.h"
#include "game/fault.h"
#include "math/fixed_math.h"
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
static int clamped; static unsigned accesses; static jmp_buf escape; static int fatal_code;
uint8_t *native_data_scalar(uint32_t address, unsigned bytes) {
    if (++accesses > 3000000u) { fatal_code = -1; if (getenv("DYN_WHERE")) { void *bt[6]; int n = backtrace(bt, 6); backtrace_symbols_fd(bt, n, 2); } longjmp(escape, 1); }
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
static uint64_t hook_hash, hook_state; static unsigned hook_calls;
void native_simulation_time_reset(const void *key, uint32_t bytes) { hook_hash = (hook_hash ^ (uint64_t)(uintptr_t)key ^ ((uint64_t)bytes << 32)) * 1099511628211ull; ++hook_calls; }
static int side_now;
void old_aim_control_record_action(gaddr frame, const RecordActionHooks *h);
void old_publish_control_record_direction(gaddr frame, const RecordActionHooks *h);
void old_advance_control_record_action(int16_t index, const RecordActionHooks *h);
void old_initialise_control_record_action(const RecordActionHooks *h);
int32_t magnitude3(int16_t x, int16_t y, int16_t z) { (void)x; (void)y; (void)z; return 0; }
/* The normalise step: recorded and answered from its four inputs, so both versions must hand it the same frame. */
void normalise_flight_record_direction(NormaliseFlightRecordDirectionFrame *frame, const FlightActionHooks *h) {
    (void)h; uint32_t in[4] = {frame->u08.f08l, frame->f0C, frame->f10, frame->f14}; uint64_t k = 1469598103934665603ull;
    for (int i = 0; i < 4; ++i) k = (k ^ in[i]) * 1099511628211ull;
    hook_hash = (hook_hash ^ k) * 1099511628211ull; ++hook_calls;
    for (int i = 0; i < 3; ++i) native_game_image.page.c4.vars.normalized[i] = (uint16_t)(k >> (16 * i));
}
#define AIM 0x4900u
#define DIRECTION 0x4940u
#define NORMAL 0x4980u
static uint32_t hook_consume(void *ctx, enum RecordActionChild child) {
    RecordActionHooks self = {hook_consume, ctx};
    if (side_now == 0 && (int)child == 5) { old_aim_control_record_action(AIM, &self); return 0; }
    if (side_now == 1 && (int)child == 5) { aim_control_record_action(&self); return 0; }
    if (side_now == 0 && (int)child == 6) {   /* what control_effects did between the aim and publish steps */
        uint32_t w2 = (uint32_t)(int32_t)(int16_t)*(uint16_t *)native_data_scalar(AIM - 2, 2); memcpy(native_data_scalar(DIRECTION + 8, 4), &w2, 4);
        for (int i = 0; i < 3; ++i) { uint32_t v = (uint32_t)(int32_t)(int16_t)*(uint16_t *)native_data_scalar(AIM - 20 - 2 * i, 2); memcpy(native_data_scalar(DIRECTION + 12 + 4 * i, 4), &v, 4); }
        old_publish_control_record_direction(DIRECTION, &self); return 0;
    }
    if (side_now == 0 && (int)child == 7) {
        for (int i = 0; i < 4; ++i) memcpy(native_data_scalar(NORMAL + 8 + 4 * i, 4), native_data_scalar(DIRECTION + 8 + 4 * i, 4), 4);
        normalise_flight_record_direction((NormaliseFlightRecordDirectionFrame *)native_data_scalar(NORMAL, 0x18), NULL); return 0;
    }
    hook_state = hook_state * 6364136223846793005ull + 1442695040888963407ull + (uint64_t)child;
    hook_hash = (hook_hash ^ (uint64_t)child) * 1099511628211ull; ++hook_calls;
    static const uint32_t pick[] = {0, 1, 0xffffffffu, 0, 5, 0x80000000u};
    return pick[(hook_state >> 40) % 6];
}
#define OLD_FRAME 0x4600u
typedef struct { uint64_t image, low, hooks; int clamped; } Outcome;
static uint64_t fnv(const uint8_t *p, size_t n) { uint64_t h = 1469598103934665603ull; while (n--) h = (h ^ *p++) * 1099511628211ull; return h; }
int main(int argc, char **argv) {
    unsigned iterations = argc > 1 ? (unsigned)atoi(argv[1]) : 3000; unsigned long cmp = 0, dif = 0, deep = 0;
    static uint8_t baseline[0x80000];
    { const char *path = getenv("EQUIV_IMAGE"); FILE *f = path ? fopen(path, "rb") : NULL;
      if (!f || fread(baseline, 1, sizeof baseline, f) != sizeof baseline) { fprintf(stderr, "set EQUIV_IMAGE\n"); return 2; } fclose(f); }
    if (argc > 2) rng_state ^= (uint64_t)atoll(argv[2]) * 0x9E3779B97F4A7C15ull;
    for (unsigned it = 0; it < iterations; ++it) {
        uint8_t img[0x80000]; static uint8_t low0[0x80000];
        memcpy(img, baseline, sizeof img); memset(low0, 0, sizeof low0);
        for (unsigned r = 0; r < 16; ++r) {   /* the control records: random, with the flag-word pointer (+38) and the count (+40) drawn */
            uint8_t *rec = img + (0xC46184u - 0xC00000u) + r * 512;
            for (unsigned k = 0; k < 512; ++k) rec[k] = (uint8_t)(rnd() % 3 ? rnd() & 0x3f : rnd());
            uint16_t flagw = (uint16_t)(rnd() % 2 ? (rnd() & ~0x3000u) : (rnd() | (rnd() % 2 ? 0x1000u : 0x2000u)));   /* the flag word at +38: bits 12 and 13 vary */
            memcpy(rec + 38, &flagw, 2);
            int16_t count = (int16_t)(rnd() % 4 == 0 ? -(int)(rnd() % 3) : 1 + rnd() % 30); memcpy(rec + 40, &count, 2);
        }
        for (unsigned i = 0; i < 18; i += 2) { uint16_t v = (uint16_t)rnd(); memcpy(img + (0xC46216u - 0xC00000u) + i, &v, 2); }   /* the control matrix: full-range coefficients */
        { uint32_t sel = 0xC46184u + (rnd() % 16) * 512u; memcpy(img + offsetof(union GameImage, page.c1.vars.selected_control), &sel, 4); }
        for (unsigned i = 0; i < 0x200; ++i) img[0x40000 + 0x5700 + rnd() % 0x800] = (uint8_t)(rnd() % 3 ? rnd() % 8 : rnd());
        { uint16_t rec_index = (uint16_t)(rnd() % 16); memcpy(img + (0xC459B8u - 0xC00000u), &rec_index, 2); }   /* the record the aim step reads */
        int which = (int)(rnd() % 3); int16_t index = (int16_t)(rnd() % 20); uint64_t seed = ((uint64_t)rnd() << 32) | rnd();
        Outcome o[2];
        for (int side = 0; side < 2; ++side) {
            memcpy(&native_game_image, img, sizeof img); memset(equiv_low, 0, sizeof equiv_low);
            flight_stub_reset(); side_now = side; clamped = 0; accesses = 0; hook_hash = 14695981039346656037ull; hook_calls = 0; hook_state = seed;
            RecordActionHooks hk = {hook_consume, NULL};
            if (setjmp(escape)) { o[side].clamped = 1; o[side].hooks = 0; o[side].image = 0; o[side].low = 0; continue; }
            if (which == 0) {
                if (side) advance_control_record_action(index, &hk);
                else old_advance_control_record_action(index, &hk);
            } else if (which == 1) {
                if (side) initialise_control_record_action(&hk); else old_initialise_control_record_action(&hk);
            } else {
                if (side) aim_control_record_action(&hk); else old_aim_control_record_action(AIM, &hk);
            }
            memset(equiv_low + OLD_FRAME - 32, 0, 0x700);   /* the old frames: the only difference in low memory */
            o[side].clamped = clamped; o[side].hooks = hook_hash ^ hook_calls;
            o[side].image = fnv((uint8_t *)&native_game_image, sizeof native_game_image); o[side].low = fnv(equiv_low, sizeof equiv_low);
        }
        if (o[1].clamped && !o[0].clamped) { if (++dif < 4) printf("#%u new code makes an out-of-range access the old code does not\n", it); continue; }
        if (o[0].clamped) continue;
        ++cmp; if (which == 1 && (native_game_image.page.c4.vars.control_vector[0] | native_game_image.page.c4.vars.control_vector[1] | native_game_image.page.c4.vars.control_vector[2])) ++deep;
        if (o[0].image != o[1].image || o[0].low != o[1].low || o[0].hooks != o[1].hooks) {
            if (++dif < 4) printf("#%u (fn %d) differs: image %d low %d hooks %d\n", it, which, o[0].image == o[1].image, o[0].low == o[1].low, o[0].hooks == o[1].hooks);
        }
    }
    printf("%lu compared (%lu initialisations produced a vector), %lu DIFFER\n", cmp, deep, dif);
    return dif != 0;
}
