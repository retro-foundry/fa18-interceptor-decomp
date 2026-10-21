/* Old-versus-new equivalence test for game/stage_tables.c (sort_display_list_retained).
 * Same scheme as template_equiv.c: the real game image with perturbed state, both
 * versions run on identical copies, image, low memory, result and calls compared. */
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "world/placement_order.h"
#include "game/fault.h"
#include "math/fixed_math.h"
#include "flight/control_records.h"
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
/* the old code takes game addresses from these, the new code records (the run script renames the old references) */
gaddr old_control_record(uint16_t selector) { return CONTROL_RECORDS + (gaddr)(int32_t)(int16_t)((selector & 0xFF00) * 2); }
gaddr old_workspace_record(uint16_t selector) { return WORKSPACE_RECORDS + ((selector & 0xFF00u) >> 3); }
ControlRecord *control_record(uint16_t selector) { return CONTROL_RECORD(old_control_record(selector)); }
ControlRecord *workspace_record(uint16_t selector) { return CONTROL_RECORD(old_workspace_record(selector)); }
void fault_hook(void) { note(3, NULL, 0); }
int32_t cell_step(int16_t d) { int32_t a[] = {d}; note(4, a, 1); return (int32_t)(d & 3) * 0x100; }
static uint32_t mix(const uint8_t *p, unsigned n) { uint32_t h = 2166136261u; while (n--) h = (h ^ *p++) * 16777619u; return h; }
void read_record_fields(ControlRecord *r, int32_t *a, int32_t *b, int32_t *c) {
    int32_t args[] = {(int32_t)GAME_ADDR_OF(r)}; note(5, args, 1);
    uint32_t h = mix((const uint8_t *)r, 32); *a = (int32_t)(h & 0x3ff); *b = (int32_t)((h >> 8) & 0x3f); *c = (int32_t)((h >> 16) & 0x3ff); }
void read_record_pair(PlacementEntry *e, int16_t *high, int16_t *low) {
    int32_t args[] = {(int32_t)GAME_ADDR_OF(e)}; note(6, args, 1);
    uint32_t h = mix((const uint8_t *)e, 24); *high = (int16_t)(h & 0x7f); *low = (int16_t)((h >> 7) & 0x7f); }
void grid_relative_position(PlacementEntry *e, unsigned shift, int32_t out[3]) {
    int32_t args[] = {(int32_t)GAME_ADDR_OF(e), (int32_t)shift}; note(7, args, 2);
    uint32_t h = mix((const uint8_t *)e, 24); out[0] = (int32_t)(h & 0x3ff); out[1] = (int32_t)((h >> 6) & 0x3f); out[2] = (int32_t)((h >> 12) & 0x3ff); }
void old_order_placement_cache_observed(const PlacementOrderObserver *);
typedef struct { int escaped, code, clamped; uint64_t image, low, calls; unsigned count; } Outcome;
static uint64_t fnv(const uint8_t *p, size_t n) { uint64_t h = 1469598103934665603ull; while (n--) h = (h ^ *p++) * 1099511628211ull; return h; }
static Outcome run(int side) {
    Outcome o = {0}; call_hash = 14695981039346656037ull; call_count = 0; accesses = 0; fatal_code = 0; clamped = 0;
    if (setjmp(escape)) { o.escaped = 1; o.code = fatal_code; }
    else if (side) order_placement_cache_observed(NULL); else old_order_placement_cache_observed(NULL);
    o.clamped = clamped;
    o.image = fnv((uint8_t *)&native_game_image, sizeof native_game_image); o.low = fnv(equiv_low, sizeof equiv_low);
    o.calls = call_hash; o.count = call_count; return o;
}
static uint8_t saved_image[0x80000], saved_low[0x80000], baseline[0x80000];
int main(int argc, char **argv) {
    unsigned iterations = argc > 1 ? (unsigned)atoi(argv[1]) : 3000; unsigned long partitioned = 0, changed = 0, cmp = 0, skp = 0, dif = 0, fatals = 0, deep = 0;
    { const char *path = getenv("EQUIV_IMAGE"); FILE *f = path ? fopen(path, "rb") : NULL;
      if (!f || fread(baseline, 1, sizeof baseline, f) != sizeof baseline) { fprintf(stderr, "set EQUIV_IMAGE to the raw game image\n"); return 2; } fclose(f); }
    if (argc > 2) rng_state ^= (uint64_t)atoll(argv[2]) * 0x9E3779B97F4A7C15ull;
    for (unsigned it = 0; it < iterations; ++it) {
        memcpy(&native_game_image, baseline, sizeof baseline);
        for (size_t i = 0; i < 400; ++i) { size_t at = 0x40000 + rnd() % 0x10000; if (!baseline[at]) ((uint8_t *)&native_game_image)[at] = (uint8_t)(rnd() % 3 ? rnd() % 32 : rnd()); }
        for (size_t i = 0; i < sizeof equiv_low; i += 4) *(uint32_t *)(equiv_low + i) = rnd() & 0x6fffe;   /* words that are plausible addresses */
        /* the placement cache: n entries (flag byte + model index, then random data), then a negative word */
        unsigned n = rnd() % 14; uint8_t *cache = (uint8_t *)&native_game_image + (0xC4F6CAu - 0xC00000u);
        for (unsigned e = 0; e < n; ++e) {
            uint8_t *rec = cache + 24 * e; for (int k = 0; k < 24; ++k) rec[k] = (uint8_t)rnd();
            uint16_t head = (uint16_t)(((rnd() % 3) ? (rnd() & 0x7f) : (rnd() & 0x7f)) << 8 | (rnd() % 3 ? 0 : 0x10) | (rnd() & 0x0f)); /* index high byte, flags low: bit 4 = control record */
            head &= 0x7fff; memcpy(rec, &head, 2);
            uint32_t desc = 0x1000 + (rnd() % 0x200) * 32; memcpy(rec + 2, &desc, 4);
            /* an eligible descriptor: data -> a model header whose attribute byte has bit 4 */
            if (rnd() % 8) { uint32_t data = 0x40000 + (rnd() % 0x100) * 32; memcpy(equiv_low + desc + 4, &data, 4);
                memset(equiv_low + data, 0, 8); equiv_low[data + 7] = 0x10; }
        }
        { uint16_t end = 0xffff; memcpy(cache + 24 * n, &end, 2); }
        native_game_image.page.c4.vars.projection_y = (int32_t)(rnd() & 0xfffff) - 0x80000;
        memcpy(saved_image, &native_game_image, sizeof saved_image); memcpy(saved_low, equiv_low, sizeof saved_low);
        uint64_t before = fnv((uint8_t *)&native_game_image, sizeof native_game_image);
        Outcome a = run(0);
        if (a.image != before) ++changed;
        { if (memcmp(saved_image + (0xC48390u - 0xC00000u), (uint8_t *)&native_game_image + (0xC48390u - 0xC00000u), 24 * 14)) ++partitioned; }
        memcpy(&native_game_image, saved_image, sizeof saved_image); memcpy(equiv_low, saved_low, sizeof saved_low);
        Outcome b = run(1);
        /* an address the game aborts on ('native data range invalid') that only the new code reaches: a hoisted reference the old code never evaluated */
        if (b.clamped && !a.clamped && !a.escaped && !b.escaped) { if (++dif < 4) printf("#%u new code makes an out-of-range access the old code does not\n", it); continue; }
        if ((a.escaped && a.code == -1) || (b.escaped && b.code == -1) || a.clamped) { ++skp; continue; }
        ++cmp; if (a.escaped) ++fatals; else if (a.count >= 1) ++deep;
        if (a.escaped != b.escaped || a.code != b.code || a.image != b.image || a.low != b.low || a.calls != b.calls) {
            ++dif; if (dif < 4) printf("#%u differs: escaped %d/%d code %d/%d image %d low %d calls %d (%u vs %u)\n", it, a.escaped, b.escaped, a.code, b.code, a.image == b.image, a.low == b.low, a.calls == b.calls, a.count, b.count);
        }
    }
    printf("%lu compared (%lu ended in fatal_error, %lu made calls into the engine), %lu skipped as runaway or out of range, %lu DIFFER; %lu runs wrote to the image, %lu ran the partition\n", cmp, fatals, deep, skp, dif, changed, partitioned);
    return dif != 0;
}
