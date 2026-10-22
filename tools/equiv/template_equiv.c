/* Old-versus-new equivalence test for world/template_placements.c
 * (refresh_template_placements). Both versions are linked into one program, the
 * old one with its external names prefixed old_. Each iteration fills the game
 * image with random bytes (the tables included), runs both, and compares the
 * image, the calls made into the stubbed engine routines with their arguments,
 * and how the run ended (finished, or stopped by fatal_error with which code). */
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "world/template_placements.h"
#include "render/render_state.h"
#include "game/fault.h"
#include "game/game_image.h"

GameImage native_game_image;
uint8_t equiv_low[0x80000];
uint8_t *native_storage_buffers = equiv_low;

static uint64_t rng_state = 88172645463325252ull;
static uint32_t rnd(void) { rng_state ^= rng_state << 13; rng_state ^= rng_state >> 7; rng_state ^= rng_state << 17; return (uint32_t)(rng_state >> 11); }
static int clamped; static unsigned accesses; static jmp_buf escape; static int fatal_code;
#define ACCESS_LIMIT 3000000u
uint8_t *native_data_scalar(uint32_t address, unsigned bytes) {
    if (++accesses > ACCESS_LIMIT) { fatal_code = -1; longjmp(escape, 1); }
    uint8_t *base; uint32_t off;
    if (address - 0xC00000u < 0x80000u) { base = (uint8_t *)&native_game_image; off = address - 0xC00000u; }
    else { base = equiv_low; off = address & 0x7ffffu; if (address >= 0x80000u) clamped = 1; }   /* low memory is 512 KB; a wrap is not comparable */
    if (off > 0x80000u - bytes) { off = 0x80000u - bytes; clamped = 1; }   /* a stream ran off the image: not comparable */
    return base + off;
}
void native_storage_bind(NativeStorage *s) { (void)s; }
uint8_t *native_storage_span(NativeStorage *s, uint32_t a, size_t b) { (void)s; return native_data_scalar(a, (unsigned)b); }
uint8_t *native_storage_range(uint32_t a, size_t b) { return native_data_scalar(a, (unsigned)b); }

static uint64_t call_hash; static unsigned call_count; static int verbose;
static void note(uint32_t id, const int32_t *args, int n) {
    call_hash = (call_hash * 1099511628211ull) + id; ++call_count;
    if (verbose) { printf("   #%u id %u:", call_count - 1, id); for (int i = 0; i < n; ++i) printf(" %d", args[i]); printf("\n"); }
    for (int i = 0; i < n; ++i) call_hash = (call_hash ^ (uint32_t)args[i]) * 1099511628211ull;
}
static void hash_window(uint32_t address, size_t n) {
    const uint8_t *p = native_data_scalar(address, 1) ; (void)p;
    for (size_t i = 0; i + 8 <= n; i += 8) { uint64_t v; memcpy(&v, (uint8_t *)&native_game_image + (address - 0xC00000u) + i, 8); call_hash = (call_hash ^ v) * 1099511628211ull; call_hash ^= call_hash >> 29; }
}
static uint32_t stub_random(void) { return (uint32_t)((call_hash >> 7) ^ (call_hash >> 29)) * 2654435761u; }
void fill_column(gaddr *dest, uint16_t value, int16_t stride) {
    for (int i = 0; i < 16; i++) { *(uint16_t *)native_data_scalar(*dest, 2) = value; *dest += (gaddr)(int32_t)stride; }
}
/* the previous revision passed game addresses, this one pointers: hash both as addresses */
static gaddr norm(uintptr_t v) { return (v >= 0xC00000u && v < 0xD00000u) || v < 0x100000u ? (gaddr)v : GAME_ADDR_OF((const void *)v); }
void stub_expand_cell_templates(int16_t row, int16_t column, uintptr_t templates, uintptr_t bitmap, uintptr_t lists_in, uintptr_t cursor, FilingState *state) __asm__("expand_cell_templates");
void stub_expand_cell_templates(int16_t row, int16_t column, uintptr_t templates, uintptr_t bitmap, uintptr_t lists_in, uintptr_t cursor, FilingState *state) {
    gaddr lists = norm(lists_in);
    int32_t a[] = {row, column, (int32_t)norm(templates), (int32_t)norm(bitmap), (int32_t)lists, (int32_t)norm(cursor)}; note(1, a, 6);
    hash_window(0xC48390u, 0x5400);
    uint32_t r = stub_random() | 1; uint8_t *p = native_data_scalar(lists, 0x60);
    for (unsigned i = 0; i < 0x60; ++i) { r = r * 1664525u + 1013904223u; if ((r >> 28) < 6) p[i] = (uint8_t)(r >> 16); }
    state->level = (int8_t)stub_random(); state->index = 16;
}
void fatal_error(uint16_t code) { int32_t a[] = {code}; note(2, a, 1); fatal_code = code; longjmp(escape, 1); }
void fault_hook(void) { note(3, NULL, 0); }

void old_refresh_template_placements(void);
/* The previous revision published every step as an event; the sort reads four of them. Its event layout, as that
 * revision declared it, and the numbers of the four phases (TEMPLATE_EXPAND_BEGIN, ORIGIN, CELL, REVERSE_RECORD). */
typedef struct { int phase; gaddr cursor, output, cell, group, table, other; int32_t x, y, z; uint32_t value; int16_t word, extra;
    uint8_t type, count, ordinal, flags, index, cycle; const void *filing; } OldEvent;
typedef struct { void (*observe)(void *, const OldEvent *); void *context; } OldObserver;
void old_refresh_template_placements_observed(const OldObserver *);
void old_retain_complete_placement_packs(void);

/* The new hooks and the old events must show the same translation, expansion and planar-factor sequence. */
static void old_event(void *context, const OldEvent *e) {
    (void)context;
    int32_t a[] = {e->y};
    if (e->phase == 11) note(100, a, 1);
    else if (e->phase == 4) note(101, NULL, 0);
    else if (e->phase == 9 || e->phase == 19) note(102, a, 1);
}
static void new_cell(void *context, int32_t translation) { (void)context; int32_t a[] = {translation}; note(100, a, 1); }
static void new_expand(void *context) { (void)context; note(101, NULL, 0); }
static void new_factor(void *context, int32_t planar) { (void)context; int32_t a[] = {planar}; note(102, a, 1); }
static const OldObserver old_observer = {old_event, 0};
static const TemplatePlacementHooks new_hooks = {new_cell, new_expand, new_factor, 0};
static void run_old_observed(void) { old_refresh_template_placements_observed(&old_observer); }
static void run_new_observed(void) { refresh_template_placements_hooked(&new_hooks); }
typedef struct { int escaped, code, clamped; uint64_t image, low, calls; unsigned count; } Outcome;
static uint64_t fnv(const uint8_t *p, size_t n) { uint64_t h = 1469598103934665603ull; while (n--) h = (h ^ *p++) * 1099511628211ull; return h; }
static Outcome run(void (*fn)(void)) {
    Outcome o = {0}; call_hash = 14695981039346656037ull; call_count = 0; accesses = 0; fatal_code = 0; clamped = 0;
    if (setjmp(escape)) { o.escaped = 1; o.code = fatal_code; o.calls = call_hash; o.count = call_count; }
    else fn();
    o.clamped = clamped;
    o.image = fnv((uint8_t *)&native_game_image, sizeof native_game_image); o.low = fnv(equiv_low, sizeof equiv_low);
    o.calls = call_hash; o.count = call_count; return o;
}
static uint8_t saved_image[0x80000], saved_low[0x80000], baseline[0x80000];
static void bias(void) {
    uint8_t *v = (uint8_t *)&native_game_image + 0x40000;       /* the C4 page */
    native_game_image.page.c4.vars.cell_checks = (rnd() & 1) ? 1 : 0;
    native_game_image.page.c4.vars.retain_context = (rnd() & 3) == 0;
    native_game_image.page.c4.vars.attitude_latch = (rnd() & 1) ? 1 : 0;
    native_game_image.page.c4.vars.refresh_alternate = (rnd() & 1) ? 1 : 0;
    (void)v;
}
static void replay(const char *path, int observed) {
    FILE *f = fopen(path, "rb"); if (!f) { perror(path); exit(2); }
    if (fread(saved_image, 1, sizeof saved_image, f) != sizeof saved_image || fread(saved_low, 1, sizeof saved_low, f) != sizeof saved_low) exit(2);
    fclose(f);
    for (int side = 0; side < 2; ++side) {
        memcpy(&native_game_image, saved_image, sizeof saved_image); memcpy(equiv_low, saved_low, sizeof saved_low);
        verbose = 1; printf("%s:\n", side ? "new" : "old");
        Outcome o = run(side ? (observed ? run_new_observed : refresh_template_placements) : (observed ? run_old_observed : old_refresh_template_placements));
        verbose = 0; printf("  escaped %d code %d\n", o.escaped, o.code);
        if (getenv("EQUIV_OUT")) { char name[512]; snprintf(name, sizeof name, "%s.%s", getenv("EQUIV_OUT"), side ? "new" : "old"); FILE *d = fopen(name, "wb"); fwrite(&native_game_image, 1, sizeof native_game_image, d); fwrite(equiv_low, 1, sizeof equiv_low, d); fclose(d); }
    }
}
int main(int argc, char **argv) {
    if (getenv("EQUIV_REPLAY")) {
        { const char *path = getenv("EQUIV_IMAGE"); (void)path; }
        replay(getenv("EQUIV_REPLAY"), getenv("EQUIV_OBSERVED") != NULL); return 0; }
    unsigned iterations = argc > 1 ? (unsigned)atoi(argv[1]) : 3000; unsigned long cmp = 0, esc = 0, skp = 0, dif = 0, fatals = 0, deep = 0;
    { const char *path = getenv("EQUIV_IMAGE"); FILE *f = path ? fopen(path, "rb") : NULL;
      if (!f || fread(baseline, 1, sizeof baseline, f) != sizeof baseline) { fprintf(stderr, "set EQUIV_IMAGE to the raw game image (gen_game_image ADF out.c image.bin)\n"); return 2; } fclose(f); }
    if (argc > 2) rng_state ^= (uint64_t)atoll(argv[2]) * 0x9E3779B97F4A7C15ull;
    for (unsigned it = 0; it < iterations; ++it) {
        /* The real image (valid tables), with the state variables perturbed: bytes that are zero in the
         * image (the variables) get random values, and the routine's own flags are drawn at random. */
        memcpy(&native_game_image, baseline, sizeof baseline);
        for (size_t i = 0; i < 400; ++i) {
            size_t at = 0x40000 + rnd() % 0x10000;
            if (!baseline[at]) ((uint8_t *)&native_game_image)[at] = (uint8_t)(rnd() % 3 ? rnd() % 32 : rnd());
        }
        for (size_t i = 0; i < sizeof equiv_low; i += 4) *(uint32_t *)(equiv_low + i) = rnd();
        bias();
        memcpy(saved_image, &native_game_image, sizeof saved_image); memcpy(saved_low, equiv_low, sizeof saved_low);
        const int observed = it & 1;
        Outcome a = run(observed ? run_old_observed : old_refresh_template_placements);
        memcpy(&native_game_image, saved_image, sizeof saved_image); memcpy(equiv_low, saved_low, sizeof saved_low);
        Outcome b = run(observed ? run_new_observed : refresh_template_placements);
        /* an address the game aborts on ('native data range invalid') that only the new code reaches: a hoisted reference the old code never evaluated */
        if (b.clamped && !a.clamped && !a.escaped && !b.escaped) { if (++dif < 4) printf("#%u new code makes an out-of-range access the old code does not\n", it); continue; }
        if ((a.escaped && a.code == -1) || (b.escaped && b.code == -1) || a.clamped) { ++skp; continue; }
        ++cmp; if (a.escaped) ++fatals; else if (a.count >= 1) ++deep;
        if (a.escaped != b.escaped || a.code != b.code || a.image != b.image || a.low != b.low || a.calls != b.calls || a.count != b.count) {
            if (!dif && getenv("EQUIV_DUMP")) { FILE *d = fopen(getenv("EQUIV_DUMP"), "wb"); fwrite(saved_image, 1, sizeof saved_image, d); fwrite(saved_low, 1, sizeof saved_low, d); fclose(d); printf("(observed run: %d)\n", observed); }
            ++dif; if (dif < 4) printf("#%u differs: escaped %d/%d code %d/%d image %d low %d calls %d (%u vs %u)\n", it, a.escaped, b.escaped, a.code, b.code, a.image == b.image, a.low == b.low, a.calls == b.calls, a.count, b.count);
        }
    }
    printf("%lu compared (%lu ended in fatal_error, %lu finished and called expand_cell_templates), %lu skipped as runaway, %lu DIFFER\n", cmp, fatals, deep, skp, dif);
    return dif != 0;
}
