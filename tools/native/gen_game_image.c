/* Build-time generator: the game image, as C.
 *
 *   gen_game_image ADF OUTPUT.c [RAW_IMAGE.bin]
 *
 * The optional raw file holds the same 512 KB window, for tests that need the real tables.
 *
 * Reads the user's own disk, lays the original executable's DATA/BSS (and the
 * tables embedded in its CODE) out as the game does at start-up, and writes
 * the 512 KB image at $C00000 plus the one hunk that lives below it as a C
 * definition of native_game_image. The game linked with it no longer reads the
 * executable. The output holds game data: it belongs in ignored build
 * storage, never in the repository. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "assets/ofs.h"
#include "assets/media.h"
#include "assets/hunk.h"
#include "assets/placement.h"
#include "assets/sha256.h"

enum { WINDOW = 0xC00000, WINDOW_SIZE = 0x80000 };

/* Original code addresses the game names as ids (stage and placement routines, autopilot targets): they are compared,
 * never followed, so relocating the image leaves them alone. Read from the headers that name them. */
static uint32_t code_ids[512]; static unsigned code_id_count;
static void read_code_ids(const char *path) {
    FILE *f = fopen(path, "r"); char line[256];
    if (!f) { fprintf(stderr, "cannot read %s\n", path); exit(1); }
    while (fgets(line, sizeof line, f)) {
        for (const char *p = line; (p = strstr(p, "0x")); ) {
            char *end; unsigned long v = strtoul(p, &end, 16);
            if (v >= 0xC00000ul && v < 0xC80000ul && code_id_count < 512) code_ids[code_id_count++] = (uint32_t)v;
            p = end > p + 2 ? end : p + 2;
        }
    }
    fclose(f);
}
static int is_code_id(uint32_t value) { for (unsigned i = 0; i < code_id_count; ++i) if (code_ids[i] == value) return 1; return 0; }
static uint32_t reloc_offsets[200000]; static unsigned reloc_count;

static uint32_t be32(const uint8_t *p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }
static void put32(uint8_t *p, uint32_t v) { p[0] = (uint8_t)(v >> 24); p[1] = (uint8_t)(v >> 16); p[2] = (uint8_t)(v >> 8); p[3] = (uint8_t)v; }

int main(int argc, char **argv) {
    if (argc < 3 || argc > 4) { fprintf(stderr, "usage: gen_game_image ADF OUTPUT.c [RAW_IMAGE.bin]\n"); return 2; }
    AmigaOfs disk = {0}; AmigaHunks hunks = {0}; FA18MediaInfo media; size_t size = 0;
    if (!amiga_ofs_open(&disk, argv[1])) { fprintf(stderr, "cannot open OFS ADF %s\n", argv[1]); return 1; }
    uint8_t *exe = fa18_media_read_executable(&disk, &size);
    fa18_media_inspect(&disk, exe, size, &media);
    if (!media.supported) { fprintf(stderr, "unsupported executable or damaged game resources\n"); return 1; }
    if (!amiga_hunks_parse(&hunks, exe, size) || hunks.count != sizeof fa18_placements / sizeof *fa18_placements) {
        fprintf(stderr, "invalid executable hunks\n"); return 1;
    }
    read_code_ids("src/game/stage_routines.h"); read_code_ids("src/world/placement_routines.h"); read_code_ids("src/flight/autopilot_targets.h");
    static uint8_t window[WINDOW_SIZE], low[WINDOW_SIZE];
    uint32_t low_first = 0xffffffffu, low_last = 0;
    for (unsigned i = 0; i < hunks.count; ++i) {
        const AmigaHunkSegment *s = &hunks.segments[i]; const uint32_t base = fa18_placements[i].payload_base;
        uint8_t *buffer = base >= WINDOW ? window : low; const uint32_t offset = base >= WINDOW ? base - WINDOW : base;
        if (offset + s->size > WINDOW_SIZE) { fprintf(stderr, "hunk %u does not fit\n", i); return 1; }
        if (base < WINDOW) { if (offset < low_first) low_first = offset; if (offset + s->size > low_last) low_last = offset + s->size; }
        if (s->kind != AMIGA_HUNK_BSS) memcpy(buffer + offset, s->data, s->size);
        for (unsigned j = 0; j < s->reloc_count; ++j) {
            const AmigaHunkReloc *r = &s->relocs[j];
            const uint32_t value = be32(buffer + offset + r->offset) + fa18_placements[r->target].payload_base;
            put32(buffer + offset + r->offset, value);
            if (base >= WINDOW && reloc_count < sizeof reloc_offsets / sizeof *reloc_offsets &&
                ((value >= WINDOW && value < WINDOW + WINDOW_SIZE && !is_code_id(value)) || (value && value < WINDOW_SIZE)))
                reloc_offsets[reloc_count++] = offset + r->offset;
        }
    }
    if (argc == 4) {
        FILE *raw = fopen(argv[3], "wb");
        if (!raw || fwrite(window, 1, WINDOW_SIZE, raw) != WINDOW_SIZE || fclose(raw)) { perror(argv[3]); return 1; }
    }
    FILE *out = fopen(argv[2], "w");
    if (!out) { perror(argv[2]); return 1; }
    fprintf(out, "/* Generated from the user's disk (executable sha256 %s). Game data: do not commit. */\n", media.executable_sha256);
    fprintf(out, "#include \"game/game_image.h\"\n#include <stdint.h>\n");
    fprintf(out, "const char native_game_image_source_sha256[] = \"%s\";\n", media.executable_sha256);
    fprintf(out, "GameImage native_game_image __attribute__((aligned(4))) = {.bytes = {\n");
    for (size_t i = 0; i < WINDOW_SIZE; ++i) fprintf(out, "%u,%s", window[i], (i & 31) == 31 ? "\n" : "");
    fprintf(out, "}};\n");
    fprintf(out, "const uint32_t native_image_reloc_count = %u;\nconst uint32_t native_image_reloc_offsets[%u] = {\n", reloc_count, reloc_count ? reloc_count : 1);
    for (unsigned i = 0; i < reloc_count; ++i) fprintf(out, "%u,%s", reloc_offsets[i], (i & 15) == 15 ? "\n" : "");
    if (!reloc_count) fprintf(out, "0");
    fprintf(out, "};\n");
    const uint32_t n = low_last > low_first ? low_last - low_first : 0;
    fprintf(out, "const uint32_t native_game_low_first = %u, native_game_low_size = %u;\n", n ? low_first : 0, n);
    /* The low data is word-sized bitmaps: typed as words, it is native-endian in memory. */
    if ((n | low_first) & 1) { fprintf(stderr, "low data is not word aligned\n"); return 1; }
    fprintf(out, "const uint16_t native_game_low_init[%u] = {\n", n ? n / 2 : 1);
    for (uint32_t i = 0; i < n; i += 2) fprintf(out, "%u,%s", low[low_first + i] << 8 | low[low_first + i + 1], (i & 30) == 30 ? "\n" : "");
    if (!n) fprintf(out, "0");
    fprintf(out, "};\n");
    if (fclose(out)) { perror(argv[2]); return 1; }
    free(exe); amiga_hunks_free(&hunks); amiga_ofs_close(&disk);
    fprintf(stderr, "wrote %s: image %u bytes, low hunk %u bytes at $%06X\n", argv[2], WINDOW_SIZE, n, n ? low_first : 0);
    return 0;
}
