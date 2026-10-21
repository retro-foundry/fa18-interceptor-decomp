/* Old-versus-new equivalence test for game/stage_tables.c (sort_display_list_retained).
 * Same scheme as template_equiv.c: the real game image with perturbed state, both
 * versions run on identical copies, image, low memory, result and calls compared. */
#include <setjmp.h>
#include <signal.h>
#include <execinfo.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "flight/main_loop_flight_controls.h"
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
/* The previous revision kept the current/auxiliary/viewer/route registers as plain 32-bit addresses (same size in this 32-bit build). */
typedef struct { uint32_t v[8]; uint32_t current; ControlRecord *record; uint32_t auxiliary, viewer, route; int zero; } OldWork;
_Static_assert(sizeof(OldWork) == sizeof(FlightWorking), "layouts differ");
static OldWork to_old(FlightWorking w) {
    OldWork o; memcpy(o.v, &w.value, sizeof o.v); o.current = GAME_ADDR_OF(w.current); o.record = w.record;
    o.auxiliary = GAME_ADDR_OF(w.auxiliary); o.viewer = GAME_ADDR_OF(w.viewer); o.route = GAME_ADDR_OF(w.route); o.zero = w.zero; return o;
}
static FlightWorking from_old(OldWork o) {
    FlightWorking w; memset(&w, 0, sizeof w); memcpy(&w.value, o.v, sizeof o.v); w.current = game_image_ptr(o.current); w.record = o.record;
    w.auxiliary = game_image_ptr(o.auxiliary); w.viewer = game_image_ptr(o.viewer); w.route = game_image_ptr(o.route); w.zero = o.zero; return w;
}
static int side_old;
static uint32_t hash_state(const FlightWorking *w, enum FlightChild c) {
    uint32_t h = (uint32_t)c;
    const uint32_t *r = &w->value; for (int i = 0; i < 8; ++i) h = mixu(h, r[i]);
    h = mixu(h, GAME_ADDR_OF(w->current)); h = mixu(h, w->record ? GAME_ADDR_OF(w->record) : 0); h = mixu(h, GAME_ADDR_OF(w->auxiliary)); h = mixu(h, GAME_ADDR_OF(w->viewer)); h = mixu(h, GAME_ADDR_OF(w->route));
    return h;
}
static FlightWorking hook_consume(void *ctx, enum FlightChild child, FlightWorking w) {
    (void)ctx; OldWork raw; if (side_old) { memcpy(&raw, &w, sizeof raw); w = from_old(raw); }
    uint32_t h = hash_state(&w, child); hook_hash = hook_hash * 1099511628211ull ^ h; ++hook_calls;
    uint32_t *r = &w.value; for (int i = 0; i < 8; ++i) if ((h >> i) & 1) r[i] = mixu(r[i], h + i) & 0x7fff;
    w.zero = (int)(h & 1);
    if (side_old) { raw = to_old(w); memcpy(&w, &raw, sizeof raw); }
    return w;
}
OldWork old_advance_main_loop_flight_record(OldWork w, const FlightHooks *h);
static uint8_t baseline[0x80000];
static sigjmp_buf crash_jump;
static void on_crash(int sig) { (void)sig; siglongjmp(crash_jump, 1); }
static uint64_t fnv(const uint8_t *p, size_t n) { uint64_t h = 1469598103934665603ull; while (n--) h = (h ^ *p++) * 1099511628211ull; return h; }
typedef struct { FlightWorking w; uint64_t image, low, hooks; int clamped; } Out;
static Out run(int side, FlightWorking w, const uint8_t *img, const uint8_t *low) {
    memcpy(&native_game_image, img, 0x80000); memcpy(equiv_low, low, 0x80000); flight_stub_reset(); clamped = 0; accesses = 0; hook_hash = 14695981039346656037ull; hook_calls = 0;
    FlightHooks hk; memset(&hk, 0, sizeof hk); hk.consume_values = hook_consume;
    Out o; memset(&o, 0, sizeof o);
    side_old = !side; o.w = side ? advance_main_loop_flight_record(w, &hk) : from_old(old_advance_main_loop_flight_record(to_old(w), &hk));
    o.image = fnv((uint8_t *)&native_game_image, 0x80000); o.low = fnv(equiv_low, 0x80000); o.hooks = hook_hash ^ hook_calls; o.clamped = clamped;
    return o;
}
static int same(const Out *a, const Out *b) {
    OldWork x = to_old(a->w), y = to_old(b->w); gaddr ra = x.record ? GAME_ADDR_OF(x.record) : 0, rb = y.record ? GAME_ADDR_OF(y.record) : 0; x.record = y.record = NULL;
    return ra == rb && memcmp(&x, &y, sizeof x) == 0 && a->image == b->image && a->low == b->low && a->hooks == b->hooks;
}
int main(int argc, char **argv) {
    unsigned iterations = argc > 1 ? (unsigned)atoi(argv[1]) : 3000; unsigned long dif = 0, skp = 0, hooked = 0;
    { const char *path = getenv("EQUIV_IMAGE"); FILE *f = path ? fopen(path, "rb") : NULL;
      if (!f || fread(baseline, 1, sizeof baseline, f) != sizeof baseline) { fprintf(stderr, "set EQUIV_IMAGE\n"); return 2; } fclose(f); }
    if (argc > 2) rng_state ^= (uint64_t)atoll(argv[2]) * 0x9E3779B97F4A7C15ull;
    static uint8_t img[0x80000], low[0x80000];
    for (unsigned it = 0; it < iterations; ++it) {
        accesses = 0;   /* setup also goes through native_data_scalar */
        memcpy(img, baseline, sizeof baseline);
        for (size_t i = 0; i < 0x4000; ++i) img[0x40000 + rnd() % 0x10000] = (uint8_t)(rnd() % 3 ? rnd() & 0x3f : rnd());
        for (size_t i = 0; i < sizeof low; i += 4) *(uint32_t *)(low + i) = rnd() & 0xfffe;
        /* control records: random bytes, with the type nibble and flags drawn so every arm of the routine is reachable */
        for (unsigned r = 0; r < 16; ++r) {
            uint8_t *rec = img + (0xC46184u - 0xC00000u) + r * 512;
            for (unsigned k = 0; k < 512; ++k) rec[k] = (uint8_t)(rnd() % 4 ? rnd() & 0x7f : rnd());
            { static const uint8_t kinds[] = {0x00, 0x10, 0x14, 0x15, 0x11, 0x20, 0x30, 0x04, 0x05}; rec[0x62] = kinds[rnd() % 9]; }   /* the kind byte */
            { uint16_t f4a = (uint16_t)(0x100 + rnd() % 0x800); memcpy(rec + 0x4A, &f4a, 2); }
            if (rnd() % 3) rec[0x38] = 255;                                      /* view_link */
            rec[1] = (uint8_t)(rnd() % 2 ? 0x50 | (rnd() & 0x2f) : rnd());      /* flags: often the live-record pair */
            uint32_t link = 0xC46184u + (rnd() % 16) * 512u; if (rnd() % 3) memcpy(rec + 4, &link, 4);   /* else the union holds state flags and kind */
            else { static const uint8_t kinds5[] = {8, 0, 0, 1, 1, 6}; rec[5] = kinds5[rnd() % 6]; if (rnd() % 2) rec[2] &= 0xfe; }
        }
        {   /* the route rows: every offset word names the row area at +0x100, whose first row matches the view pair the records carry */
            uint8_t *tab = img + (0xC295E0u - 0xC00000u); uint16_t off = 0x100; uint32_t k1 = 0x11223344u, k2 = 0x55667788u;
            for (unsigned i = 0; i < 0xC0; i += 2) memcpy(tab + i, &off, 2);
            memcpy(tab + 0x100, &k1, 4); memcpy(tab + 0x104, &k2, 4);
            for (unsigned i = 1; i < 4; ++i) for (unsigned j = 0; j < 10; j += 2) { uint16_t v = (uint16_t)(rnd() % 6 ? rnd() & 0x7fff : rnd()); memcpy(tab + 0x100 + 10 * i + j, &v, 2); }
            for (unsigned r = 0; r < 16; ++r) { uint8_t *rec = img + (0xC46184u - 0xC00000u) + r * 512; rec[0x3A] &= 0x3f;
                if (rnd() % 2) { memcpy(rec + 0x2C, &k1, 4); memcpy(rec + 0x30, &k2, 4); } }
        }
        { uint8_t *mf = img + offsetof(union GameImage, page.c4.vars.mission_flags_b); mf[0] = (uint8_t)(rnd() % 2 ? 1 + rnd() % 3 : 0); mf[1] = (uint8_t)(rnd() % 2 ? 1 + rnd() % 3 : 0); }   /* selected-control target */
        {   /* the zone lists the routine walks: 10-byte entries (head word, ..., word at +4 holding the mode) ended by a negative head */
            uint8_t mode = (uint8_t)(rnd() % 8);
            img[offsetof(union GameImage, page.c4.vars.u59B4.stream_mode)] = mode;
            uint32_t list = 0x30000u; memcpy(img + offsetof(union GameImage, page.c4.vars.post_input_record_list), &list, 4);
            for (unsigned z = 0; z < 9; ++z) {
                uint32_t base = z == 0 ? 0x30000u : 0x30100u + z * 0x40u; if (z) memcpy(img + (0xC29720u - 0xC00000u) + 4 * (z - 1), &base, 4);
                for (unsigned e = 0; e < 4; ++e) {
                    uint8_t *ent = low + base + e * 10; uint16_t head = e == 3 ? 0x8000 : 1, f04 = (uint16_t)(rnd() % 3 == 0 ? mode : (rnd() % 8));
                    memcpy(ent, &head, 2); memcpy(ent + 4, &f04, 2);
                }
            }
        }
        FlightWorking w; memset(&w, 0, sizeof w);
        for (uint32_t *p = &w.value; p <= &w.depth; ++p) *p = rnd() % 4 == 0 ? 0xFFFFFF00u | (rnd() & 0xff) : rnd() & 0x3fff;   /* some sign-extended negatives: stale registers the routine never dereferences */
        w.record = GAME_REF(ControlRecord, 0xC46184u + (rnd() % 16) * 512u);
        w.auxiliary = game_image_ptr(0xC46184u + (rnd() % 16) * 512u); w.viewer = game_image_ptr(0xC46184u + (rnd() % 16) * 512u); w.route = game_image_ptr(0xC22188u + (rnd() % 8) * 20u); w.current = w.auxiliary;
        signal(SIGSEGV, on_crash);
        if (sigsetjmp(crash_jump, 1)) { ++skp; continue; }
        if (setjmp(escape)) { ++skp; continue; }   /* a runaway loop: too many accesses (the data is not a real state) */
        Out a = run(0, w, img, low);
        Out b = run(1, w, img, low);
        /* an address the game would abort on ("native data range invalid"): fatal when only the new code reaches it, e.g. a hoisted reference the old code never evaluated */
        if (b.clamped && !a.clamped) { if (++dif < 4) printf("#%u new code makes an out-of-range access the old code does not\n", it); continue; }
        if (clamped || a.clamped) { ++skp; continue; }
        if (a.hooks) ++hooked;
        if (!same(&a, &b)) { if (++dif < 4) printf("#%u differs: image %d low %d hooks %d value %x/%x speed %x/%x\n", it, a.image == b.image, a.low == b.low, a.hooks == b.hooks, a.w.value, b.w.value, a.w.speed, b.w.speed); }
    }
    printf("%u iterations, %lu skipped, %lu called hooks, %lu DIFFER\n", iterations, skp, hooked, dif);
    return dif != 0;
}
