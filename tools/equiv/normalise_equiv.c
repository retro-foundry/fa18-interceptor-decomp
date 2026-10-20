/* Old-versus-new equivalence test for flight/main_loop_flight_controls.c (normalise_main_loop_control_vector).
 * Same scheme as template_equiv.c: the real game image with perturbed state, both
 * versions run on identical copies, image, low memory, result and calls compared. */
#include <setjmp.h>
#include <signal.h>
#include <execinfo.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "flight/main_loop_flight_controls.h"
#include "flight/frame_layouts.h"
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
int native_simulation_time_active(void);
int32_t native_simulation_delta(uint32_t address, int32_t increment);
uint32_t native_simulation_long(uint32_t address, uint32_t old, uint32_t target);
int32_t native_simulation_velocity_response(uint32_t address, int32_t a, int32_t b, unsigned c);
static uint64_t hook_hash; static unsigned hook_calls;
static uint32_t mixu(uint32_t a, uint32_t b) { return (a ^ (b + 0x9e3779b9u + (a << 6) + (a >> 2))) * 2654435761u; }
static uint32_t hash_state(const FlightWorking *w, enum FlightChild c) {
    uint32_t h = (uint32_t)c;
    const uint32_t *r = &w->value; for (int i = 0; i < 8; ++i) h = mixu(h, r[i]);
    h = mixu(h, w->current); h = mixu(h, w->record ? GAME_ADDR_OF(w->record) : 0); h = mixu(h, w->auxiliary); h = mixu(h, w->viewer); h = mixu(h, w->route);
    return h;
}
static FlightWorking hook_consume(void *ctx, enum FlightChild child, FlightWorking w) {
    (void)ctx; uint32_t h = hash_state(&w, child); hook_hash = hook_hash * 1099511628211ull ^ h; ++hook_calls;
    uint32_t *r = &w.value; for (int i = 0; i < 8; ++i) if ((h >> i) & 1) r[i] = mixu(r[i], h + i) & 0x7fff;
    w.zero = (int)(h & 1);
    return w;
}
FlightWorking old_advance_main_loop_flight_record(FlightWorking w, const FlightHooks *h);
static FlightWorking hook_divide(void *ctx) { (void)ctx; FlightWorking w = {0}; w.value = 0x1234; w.turn = 3; hook_hash = hook_hash * 31 + 77; ++hook_calls; return w; }
void old_normalise_main_loop_control_vector(gaddr frame, const FlightHooks *h);
#define OLD_FRAME 0x4700u
typedef struct { uint64_t image, low, hooks; int clamped; } Outcome;
static uint64_t fnv(const uint8_t *p, size_t n) { uint64_t h = 1469598103934665603ull; while (n--) h = (h ^ *p++) * 1099511628211ull; return h; }
int main(int argc, char **argv) {
    unsigned iterations = argc > 1 ? (unsigned)atoi(argv[1]) : 3000; unsigned long cmp = 0, dif = 0, normalised = 0;
    if (argc > 2) rng_state ^= (uint64_t)atoll(argv[2]) * 0x9E3779B97F4A7C15ull;
    for (unsigned it = 0; it < iterations; ++it) {
        /* the arguments: a "value" long whose two halves are equal (the old code reads its high word on the Amiga, its
         * low word on this little-endian host), and three longs */
        uint16_t vh = (uint16_t)(rnd() % 3 == 0 ? 0 : rnd() % 3 == 0 ? (uint16_t)(0x8000 | rnd()) : (uint16_t)rnd());
        uint32_t value = ((uint32_t)vh << 16) | vh, z = rnd() % 4 ? rnd() & 0x7fff : rnd(), rate = rnd() % 4 ? rnd() & 0x7fff : rnd(), depth = rnd() % 4 ? rnd() & 0x7fff : rnd();
        Outcome o[2];
        for (int side = 0; side < 2; ++side) {
            memset(&native_game_image, 0, sizeof native_game_image); memset(equiv_low, 0, sizeof equiv_low);
            flight_stub_reset(); clamped = 0; accesses = 0; hook_hash = 14695981039346656037ull; hook_calls = 0;
            FlightHooks hk; memset(&hk, 0, sizeof hk); hk.consume_values = hook_consume; hk.divide_exception = hook_divide;
            if (side) { NormaliseVectorArgs a = {value, z, rate, depth}; normalise_main_loop_control_vector(&a, &hk); }
            else {
                memcpy(equiv_low + OLD_FRAME + 8, &value, 4); memcpy(equiv_low + OLD_FRAME + 12, &z, 4); memcpy(equiv_low + OLD_FRAME + 16, &rate, 4); memcpy(equiv_low + OLD_FRAME + 20, &depth, 4);
                old_normalise_main_loop_control_vector(OLD_FRAME, &hk);
                memset(equiv_low + OLD_FRAME - 8, 0, 40);   /* the old frame: the only difference in low memory */
            }
            o[side].clamped = clamped; o[side].hooks = hook_hash ^ hook_calls;
            o[side].image = fnv((uint8_t *)&native_game_image, sizeof native_game_image); o[side].low = fnv(equiv_low, sizeof equiv_low);
        }
        ++cmp; if (native_game_image.page.c4.vars.normalized[0] | native_game_image.page.c4.vars.normalized[1]) ++normalised;
        if (o[0].image != o[1].image || o[0].low != o[1].low || o[0].hooks != o[1].hooks || o[0].clamped != o[1].clamped) {
            if (++dif < 4) printf("#%u differs: image %d low %d hooks %d clamp %d/%d\n", it, o[0].image == o[1].image, o[0].low == o[1].low, o[0].hooks == o[1].hooks, o[0].clamped, o[1].clamped);
        }
    }
    printf("%lu compared (%lu normalised a non-zero vector), %lu DIFFER\n", cmp, normalised, dif);
    return dif != 0;
}
