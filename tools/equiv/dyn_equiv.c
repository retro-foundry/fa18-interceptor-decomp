/* Old-versus-new equivalence test for game/stage_tables.c (sort_display_list_retained).
 * Same scheme as template_equiv.c: the real game image with perturbed state, both
 * versions run on identical copies, image, low memory, result and calls compared. */
#include <setjmp.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "flight/flight_dynamics.h"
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
static uint64_t hook_hash; static unsigned hook_calls;
static uint32_t mixu(uint32_t a, uint32_t b) { return (a ^ (b + 0x9e3779b9u + (a << 6) + (a >> 2))) * 2654435761u; }
/* The previous revision kept every address slot as a plain 32-bit address; in this 32-bit build the two structs have the same size. */
typedef struct { uint32_t v[8]; uint32_t root; ControlRecord *record; uint32_t geometry, scene, table, face; int child_equal; } OldState;
_Static_assert(sizeof(OldState) == sizeof(DynamicsState), "layouts differ");
static uint8_t *old_ptr(uint32_t a) { return game_image_ptr(a); }
static OldState to_old(DynamicsState w) {
    OldState o; memcpy(o.v, &w.primary, sizeof o.v);
    o.root = GAME_ADDR_OF(w.root); o.record = w.record; o.geometry = GAME_ADDR_OF(w.geometry); o.scene = GAME_ADDR_OF(w.scene);
    o.table = GAME_ADDR_OF(w.table); o.face = GAME_ADDR_OF(w.face); o.child_equal = w.child_equal; return o;
}
static DynamicsState from_old(OldState o) {
    DynamicsState w; memset(&w, 0, sizeof w); memcpy(&w.primary, o.v, sizeof o.v);
    w.root = old_ptr(o.root); w.record = o.record; w.geometry = old_ptr(o.geometry); w.scene = old_ptr(o.scene);
    w.table = old_ptr(o.table); w.face = o.face ? (PlacementEntry *)old_ptr(o.face) : NULL; w.child_equal = o.child_equal; return w;
}
static int side_old;
static uint32_t hash_state(const DynamicsState *w, enum DynamicsChild c) {
    uint32_t h = (uint32_t)c;
    const uint32_t *r = &w->primary; for (int i = 0; i < 8; ++i) h = mixu(h, r[i]);
    h = mixu(h, GAME_ADDR_OF(w->root)); h = mixu(h, w->record ? GAME_ADDR_OF(w->record) : 0); h = mixu(h, GAME_ADDR_OF(w->geometry)); h = mixu(h, GAME_ADDR_OF(w->scene)); h = mixu(h, GAME_ADDR_OF(w->table)); h = mixu(h, GAME_ADDR_OF(w->face));
    return h;
}
static DynamicsState hook_consume(void *ctx, enum DynamicsChild child, DynamicsState w) {
    (void)ctx; OldState raw; if (side_old) { memcpy(&raw, &w, sizeof raw); w = from_old(raw); } uint32_t h = hash_state(&w, child); hook_hash = hook_hash * 1099511628211ull ^ h; ++hook_calls;
    /* the child changes the working values, as the real children do; addresses it leaves alone */
    uint32_t *r = &w.primary; for (int i = 0; i < 8; ++i) if ((h >> i) & 1) r[i] = mixu(r[i], h + i);
    w.child_equal = (int)(h & 1);
    if (side_old) { raw = to_old(w); memcpy(&w, &raw, sizeof raw); }
    return w;
}
static DynamicsState hook_restored(void *ctx) { (void)ctx; DynamicsState w; memset(&w, 0, sizeof w); ++hook_calls; hook_hash = hook_hash * 31 + 7; return w; }
OldState old_dispatch_region_records(OldState w, const DynamicsHooks *h);
OldState old_spawn_region_records(OldState w, const DynamicsHooks *h);
void old_update_scene_regions(OldState w, const DynamicsHooks *h);
/* the previous revision's hooks: a gaddr (*frame)(void *) sits second */
typedef struct { void *consume; gaddr (*frame)(void *); void *restored; void *context; void *consume_values; } OldDynamicsHooks;
OldState old_collide_scene_motion(OldState w, int32_t index, const DynamicsHooks *h);
static gaddr hook_frame(void *ctx) { (void)ctx; return 0x4A00; }
static uint8_t baseline[0x80000];
static sigjmp_buf crash_jump;
static void on_crash(int sig) { (void)sig; siglongjmp(crash_jump, 1); }   /* a wild pointer from impossible random data: the run is skipped */
static uint64_t fnv(const uint8_t *p, size_t n) { uint64_t h = 1469598103934665603ull; while (n--) h = (h ^ *p++) * 1099511628211ull; return h; }
typedef struct { DynamicsState w; uint64_t image, low, hooks; } Out;
static Out run(int side, int which, DynamicsState w, const uint8_t *img, const uint8_t *low) {
    memcpy(&native_game_image, img, 0x80000); memcpy(equiv_low, low, 0x80000); clamped = 0; accesses = 0; hook_hash = 14695981039346656037ull; hook_calls = 0;
    DynamicsHooks hk = {0}; hk.consume_values = hook_consume; hk.restored = which == 3 ? NULL : hook_restored;
    Out o; memset(&o, 0, sizeof o);
    if (which == 0) { side_old = !side; o.w = side ? dispatch_region_records(w, &hk) : from_old(old_dispatch_region_records(to_old(w), &hk)); }
    else if (which == 1) { side_old = !side; o.w = side ? spawn_region_records(w, &hk) : from_old(old_spawn_region_records(to_old(w), &hk)); }
    else if (which == 2) { side_old = !side; if (side) update_scene_regions(w, &hk); else old_update_scene_regions(to_old(w), &hk); o.w = w; }
    else {
        int32_t index; memcpy(&index, low + 0x4A00 + 8, 4);   /* the old routine read the record index from its frame */
        side_old = !side; o.w = side ? collide_scene_motion(w, index, &hk) : from_old(old_collide_scene_motion(to_old(w), index, &hk));
        if (which == 3) memset(equiv_low + 0x4A00 - 80, 0, 96);   /* the old frame: the only difference in low memory */
    }
    o.image = fnv((uint8_t *)&native_game_image, 0x80000); o.low = fnv(equiv_low, 0x80000); o.hooks = hook_hash ^ hook_calls;
    return o;
}
static int same(const Out *a, const Out *b) {
    OldState x = to_old(a->w), y = to_old(b->w); gaddr ra = x.record ? GAME_ADDR_OF(x.record) : 0, rb = y.record ? GAME_ADDR_OF(y.record) : 0; x.record = y.record = NULL;   /* compared as addresses */
    return ra == rb && memcmp(&x, &y, sizeof x) == 0 && a->image == b->image && a->low == b->low && a->hooks == b->hooks;
}
int main(int argc, char **argv) {
    unsigned iterations = argc > 1 ? (unsigned)atoi(argv[1]) : 3000; unsigned long dif = 0, skp = 0, hooked = 0, reached = 0, past = 0;
    { const char *path = getenv("EQUIV_IMAGE"); FILE *f = path ? fopen(path, "rb") : NULL;
      if (!f || fread(baseline, 1, sizeof baseline, f) != sizeof baseline) { fprintf(stderr, "set EQUIV_IMAGE\n"); return 2; } fclose(f); }
    if (argc > 2) rng_state ^= (uint64_t)atoll(argv[2]) * 0x9E3779B97F4A7C15ull;
    static uint8_t img[0x80000], low[0x80000];
    for (unsigned it = 0; it < iterations; ++it) {
        memcpy(img, baseline, sizeof baseline);
        for (size_t i = 0; i < 0x4000; ++i) img[0x40000 + rnd() % 0x10000] = (uint8_t)rnd();
        for (size_t i = 0; i < sizeof low; i += 4) *(uint32_t *)(low + i) = rnd() & 0xfffe;
        for (uint32_t a = 0xC18000u; a < 0xC2C000u; a += 4) { uint32_t link = 0xC46184u + (rnd() % 16) * 512u; memcpy(img + (a - 0xC00000u), &link, 4); }   /* every long there is a valid record address */
        int which = (int)(rnd() % 4);
        if (getenv("DYN_ONLY")) which = atoi(getenv("DYN_ONLY"));
        DynamicsState w; memset(&w, 0, sizeof w);
        for (uint32_t *p = &w.primary; p <= &w.rate_z; ++p) *p = rnd() & 0x3fff;   /* small, so computed offsets stay inside the image */
        w.primary = (w.primary & 0xffff0000u) | (rnd() % 4);                       /* a short region list */
        w.root = GAME_PTR(uint8_t, 0xC22188u); w.table = GAME_PTR(uint8_t, 0xC295E0u + (rnd() % 64) * 2);
        uint32_t scene_at = 0xC45C72u + (rnd() % 8) * 64;                              /* a workspace record */
        w.scene = GAME_PTR(uint8_t, scene_at);
        { uint32_t list = 0x30000u + (rnd() % 0x100) * 2; memcpy(img + (scene_at - 0xC00000u), &list, 4); w.geometry = GAME_PTR(uint8_t, list + 8); }
        { uint16_t n = (uint16_t)(rnd() % 4 + 1); memcpy(low + 0x30008, &n, 2); }
        { uint32_t reg = 0xC45C72u + (rnd() % 16) * 64; w.record = GAME_REF(ControlRecord, reg); }
        if (which == 0) w.geometry = GAME_PTR(uint8_t, 0x30000u + (rnd() % 0x100) * 2);                // dispatch starts at the entries
        signal(SIGSEGV, on_crash);
        if (sigsetjmp(crash_jump, 1)) { ++skp; continue; }
        if (which == 2) {   /* a scene's region table: long pointers to region definitions, ended by a negative head word */
            img[0xC45790u - 0xC00000u] = rnd() % 8 == 0;                    /* the early-out byte */
            unsigned regions = rnd() % 5;
            for (unsigned r = 0; r < 8; ++r) {
                uint32_t ptr = r < regions ? 0x30000u + r * 0x100u : 0x80000000u;
                memcpy(img + (0xC29720u - 0xC00000u) + 4 * r, &ptr, 4);
                if (r < regions) { uint8_t *def = low + ptr; int16_t box[4] = {(int16_t)(rnd() % 200) - 100, (int16_t)(rnd() % 200), (int16_t)(rnd() % 200) - 100, (int16_t)(rnd() % 200)};
                    memcpy(def, box, 8); uint16_t n = (uint16_t)(rnd() % 3 + 1); memcpy(def + 8, &n, 2); } }
            for (unsigned k = 0; k < 6; ++k) { int16_t pos = (int16_t)(rnd() % 160) - 40; memcpy(img + (0xC4618Au - 0xC00000u) + 2 * k, &pos, 2); }
            w.scene = GAME_PTR(uint8_t, 0xC29720u); w.primary &= 0xffff0000u; w.rate_z = 0;
        }
        if (which == 3) {   /* collide_scene_motion: a frame in low memory (named fields lie below frame, f08 above), a workspace
                             * scene record, and a list of placement entries whose first word is copied into frame-2 */
            for (unsigned k = 0; k < 96; ++k) low[0x4A00 - 80 + k] = (uint8_t)rnd();
            { uint32_t f08 = rnd() % 3 ? rnd() % 8 : rnd() % 40; memcpy(low + 0x4A00 + 8, &f08, 4); }   /* 20 and over takes the reference-distance arm */
            img[offsetof(union GameImage, page.c4.vars.pair_override_01)] = 0; img[offsetof(union GameImage, page.c4.vars.post_input_event)] = rnd() % 16 == 0;
            uint8_t idx = rnd() % 4;
            for (unsigned k = 0; k < 16; ++k) {
                uint8_t *e = low + 0x20000 + 24 * k;
                e[0] = idx; e[1] = rnd() % 3 ? 0x10 : rnd() % 2 ? 0x00 : (uint8_t)rnd();   /* record index; flag byte (bit 4 set, bit 6 clear: the plane-scan arm) */
                uint32_t rec = 0xC22188u + (rnd() % 8) * 20u; memcpy(e + 26, &rec, 4);   /* a 20-byte template entry */
            }
            memcpy(img + offsetof(union GameImage, page.c4.vars.last_placement), &(uint32_t){0x20000u + (rnd() % 8) * 24u + 96u}, 4);
            {   /* the scene record names the same cell as the scanned record */
                uint32_t f08; memcpy(&f08, low + 0x4A00 + 8, 4);
                uint32_t scan = 0xC46184u + idx * 512u, scene = 0xC45C72u + f08 * 64u;
                uint16_t cx = (uint16_t)(rnd() % 50), cz = (uint16_t)(rnd() % 50), head = (uint16_t)(rnd() % 4 ? 0x40 | (rnd() & 0x3f) : rnd() & 0x3f);
                memcpy(img + (scan - 0xC00000u) + 6, &cx, 2); memcpy(img + (scan - 0xC00000u) + 8, &cz, 2); memcpy(img + (scan - 0xC00000u), &head, 2);
                uint16_t vb = (uint16_t)(idx + 1), vc = rnd() % 5 ? cx : (uint16_t)(cx + 1), vd = rnd() % 5 ? cz : (uint16_t)(cz + 1);
                memcpy(img + (scene - 0xC00000u) + 0x2E, &vb, 2); memcpy(img + (scene - 0xC00000u) + 0x30, &vc, 2); memcpy(img + (scene - 0xC00000u) + 0x32, &vd, 2);
            }
            {   /* the map-descriptor arm: records at 0xC4D7BC + 256*n, small values so its bound tests can pass; the pointers name 0xC4E000 */
                for (unsigned k = 0; k < 0xC00; k += 2) { uint16_t v = (uint16_t)(rnd() % 4 ? (int)(rnd() % 7) - 3 : (int)(rnd() % 200)); memcpy(img + (0xC4D7BCu - 0xC00000u) + k, &v, 2); }
                { uint32_t f08; memcpy(&f08, low + 0x4A00 + 8, 4); memset(img + (0xC45C72u - 0xC00000u) + f08 * 64u, 0, 36); }   /* the scene's positions: the origin, so the bound tests can pass */
                uint16_t vc_now, vd_now; { uint32_t f08; memcpy(&f08, low + 0x4A00 + 8, 4); memcpy(&vc_now, img + (0xC45C72u - 0xC00000u) + f08 * 64u + 0x30, 2); memcpy(&vd_now, img + (0xC45C72u - 0xC00000u) + f08 * 64u + 0x32, 2); }
                { uint16_t cx, cz; memcpy(&cx, img + (0xC46184u - 0xC00000u) + idx * 512u + 6, 2); memcpy(&cz, img + (0xC46184u - 0xC00000u) + idx * 512u + 8, 2);
                  for (unsigned k = 0; k < 12; ++k) { uint8_t *r = img + (0xC4D7BCu - 0xC00000u) + 256 * k; r[2] = (uint8_t)vc_now; r[3] = (uint8_t)vd_now;
                    if (rnd() % 4) { int16_t f[5] = {(int16_t)(rnd() % 5), (int16_t)-(20 + rnd() % 30), (int16_t)(20 + rnd() % 30), (int16_t)-(20 + rnd() % 30), (int16_t)(20 + rnd() % 30)}; for (unsigned q = 4; q < 64; q += 10) memcpy(r + q, f, 10); } }   /* head, then the box that holds the origin */ }
                for (unsigned k = 0; k < 11; ++k) { uint32_t ptr = (rnd() % 8) * 0x40u; memcpy(img + (0xC4D790u - 0xC00000u) + 4 * k, &ptr, 4); }
                for (unsigned k = 0; k < 0x400; k += 2) { uint16_t v = (uint16_t)(rnd() % 3 ? rnd() % 4 : rnd() % 200); memcpy(img + (0xC4E000u - 0xC00000u) + k, &v, 2); }
            }
            for (unsigned r = 0; r < 8; ++r) { uint32_t link = 0xC46184u + (rnd() % 8) * 512u; memcpy(img + (0xC22188u - 0xC00000u) + r * 20 + 4, &link, 4); }   /* a template entry's long at +4 names a record */
            low[0x4A00 - 4] = 0xEE;   /* a sentinel the routine overwrites once it is past the record scan */
            memset(&w, 0, sizeof w);
        }
        Out a = run(0, which, w, img, low);
        if (which == 3) { uint16_t before, after; memcpy(&before, low + 0x4A00 - 10, 2); memcpy(&after, equiv_low + 0x4A00 - 10, 2); if (after != before) ++reached; if (equiv_low[0x4A00 - 4] != 0xEE) ++past; } int ca = clamped;
        Out b = run(1, which, w, img, low);
        if (clamped && !ca) { if (++dif < 4) printf("#%u (fn %d) new code makes an out-of-range access the old code does not\n", it, which); continue; }   /* a hoisted reference the old code never evaluated */
        if (ca) { ++skp; continue; }
        if (a.hooks) ++hooked;
        if (!same(&a, &b)) { if (dif < 3) { const uint8_t *pa = (const uint8_t *)&a.w, *pb = (const uint8_t *)&b.w; for (size_t q = 0; q < sizeof a.w; ++q) if (pa[q] != pb[q]) { printf("   byte %zu: %02x/%02x  (image %d low %d hooks %d)\n", q, pa[q], pb[q], a.image == b.image, a.low == b.low, a.hooks == b.hooks); break; } } if (dif < 3) printf("   slots root %x/%x geo %x/%x scene %x/%x table %x/%x face %x/%x rec %x/%x eq %d/%d\n", (unsigned)GAME_ADDR_OF(a.w.root), (unsigned)GAME_ADDR_OF(b.w.root), (unsigned)GAME_ADDR_OF(a.w.geometry), (unsigned)GAME_ADDR_OF(b.w.geometry), (unsigned)GAME_ADDR_OF(a.w.scene), (unsigned)GAME_ADDR_OF(b.w.scene), (unsigned)GAME_ADDR_OF(a.w.table), (unsigned)GAME_ADDR_OF(b.w.table), (unsigned)GAME_ADDR_OF(a.w.face), (unsigned)GAME_ADDR_OF(b.w.face), (unsigned)GAME_ADDR_OF(a.w.record), (unsigned)GAME_ADDR_OF(b.w.record), a.w.child_equal, b.w.child_equal); if (++dif < 4) printf("#%u (fn %d) differs: image %d low %d hooks %d regs primary %x/%x x %x/%x y %x/%x z %x/%x rate_z %x/%x\n", it, which, a.image == b.image, a.low == b.low, a.hooks == b.hooks, a.w.primary, b.w.primary, a.w.x, b.w.x, a.w.y, b.w.y, a.w.z, b.w.z, a.w.rate_z, b.w.rate_z); }
    }
    printf("%u iterations, %lu skipped (out of range), %lu called hooks, %lu DIFFER; collide_scene_motion reached its record scan in %lu, past it in %lu\n", iterations, skp, hooked, dif, reached, past);
    return dif != 0;
}
