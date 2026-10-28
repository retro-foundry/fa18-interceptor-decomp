/* Host diagnostic: finds the code that touches the game image's untyped byte regions with anything but a byte access.
 *
 * Every page of the image holding untyped bytes is protected; each access faults once, is logged by the instruction's
 * address when it lies in an untyped byte, and is then single-stepped. The log is written at exit
 * (FA18_READ_TRAP=PATH). Typed data is held in the target's byte order, so any word or long read of the untyped
 * bytes is a table that still needs a type. */
#define _GNU_SOURCE
#include "diagnostics/read_trap.h"
#include "game/game_image.h"
#include "game/image_pointers.h"
#if defined(__linux__) && defined(__i386__)
#include <execinfo.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <ucontext.h>
#include <unistd.h>

extern char etext, __executable_start;
extern const uint32_t native_game_leaf_run_count, native_game_leaf_runs[][3];
extern const uint32_t native_image_reloc_count, native_image_reloc_offsets[];
extern const uint32_t native_image_native_count, native_image_native_offsets[];

#define IMAGE_BYTES 0x80000u
static uint8_t typed[IMAGE_BYTES];
static uint8_t leaf_size[IMAGE_BYTES];   /* the size of the typed value a byte belongs to */
typedef struct {uint32_t eip, first; uint8_t width, leaf, write; uint32_t count;} Mismatch;
static Mismatch mismatches[4096];
static uint8_t byte_reads[IMAGE_BYTES];   /* single-byte reads of bytes that belong to typed words or longs */
static unsigned mismatch_count;
static uint8_t *image;
static uint8_t *armed_page;
static uint32_t watch_offset = 0xffffffffu, last_eip;
static uint16_t watch_value;
typedef struct {uint32_t eip, count, first; uint8_t write, width;} Hit;
static Hit hits[4096];
static uint8_t kinds[IMAGE_BYTES];   /* per byte: 1 read word, 2 read long, 4 write word, 8 write long */
static unsigned hit_count;
static const char *log_path;

static void protect(uint8_t *page, int on) {mprotect(page, 4096, on ? PROT_NONE : PROT_READ | PROT_WRITE);}
/* The width of the access the instruction at `code` makes, from its opcode (the common integer forms). */
static unsigned access_width(const uint8_t *code) {
    unsigned word = 4;
    for (;; ++code) {
        if (*code == 0x66) word = 2;
        else if (*code == 0xf3 || *code == 0xf2 || *code == 0x2e || *code == 0x3e || *code == 0x26 || *code == 0x36 || *code == 0x64 || *code == 0x65) continue;
        else break;
    }
    const uint8_t op = *code;
    if (op == 0x0f) {
        const uint8_t second = code[1];
        if (second == 0xb6 || second == 0xbe) return 1;
        if (second == 0xb7 || second == 0xbf) return 2;
        return 0;
    }
    switch (op) {
    case 0x8a: case 0x88: case 0xc6: case 0x80: case 0x82: case 0x84: case 0xa4: case 0xa6: case 0xaa: case 0xac: case 0xae: case 0xfe:
    case 0x00: case 0x02: case 0x08: case 0x0a: case 0x10: case 0x12: case 0x18: case 0x1a: case 0x20: case 0x22: case 0x28: case 0x2a:
    case 0x30: case 0x32: case 0x38: case 0x3a: case 0xa0: case 0xa2: case 0xd0: case 0xd2: case 0xc0: case 0xf6:
        return 1;
    default:
        return word;
    }
}
static void record(uint32_t eip, uint32_t address, int write, unsigned width) {
    if (eip < (uint32_t)(uintptr_t)&__executable_start || eip >= (uint32_t)(uintptr_t)&etext) return;   /* the C library copying bytes is not the game reading them */
    for (unsigned b = 0; b < width && address + b < IMAGE_BYTES; ++b) kinds[address + b] |= (uint8_t)(width == 1 ? (write ? 32 : 16) : (write ? 4 : 1) << (width == 4));
    if (width == 1) return;
    for (unsigned i = 0; i < hit_count; ++i)
        if (hits[i].eip == eip) {++hits[i].count; return;}
    if (hit_count < sizeof hits / sizeof *hits) hits[hit_count++] = (Hit){eip, 1, address, (uint8_t)write, (uint8_t)width};
}
static void mismatch(uint32_t eip, uint32_t offset, int write, unsigned width) {
    if (eip < (uint32_t)(uintptr_t)&__executable_start || eip >= (uint32_t)(uintptr_t)&etext) return;
    const unsigned leaf = leaf_size[offset];
    if (leaf >= 2 && width == 1 && !write) byte_reads[offset] = 1;
    if (!leaf || leaf == width) return;
    for (unsigned i = 0; i < mismatch_count; ++i)
        if (mismatches[i].eip == eip && mismatches[i].width == width && mismatches[i].leaf == leaf) {++mismatches[i].count; return;}
    if (mismatch_count < sizeof mismatches / sizeof *mismatches)
        mismatches[mismatch_count++] = (Mismatch){eip, offset, (uint8_t)width, (uint8_t)leaf, (uint8_t)write, 1};
}
static void on_fault(int sig, siginfo_t *info, void *context) {
    ucontext_t *uc = context;
    uint8_t *at = info->si_addr;
    (void)sig;
    if (at < image || at >= image + IMAGE_BYTES) _exit(139);
    uint8_t *page = (uint8_t *)((uintptr_t)at & ~(uintptr_t)4095);
    const uint32_t offset = (uint32_t)(at - image);
    mismatch((uint32_t)uc->uc_mcontext.gregs[14], offset, (uc->uc_mcontext.gregs[13] & 2) != 0, access_width((const uint8_t *)(uintptr_t)uc->uc_mcontext.gregs[14]));
    if (!typed[offset]) record((uint32_t)uc->uc_mcontext.gregs[14], offset, (uc->uc_mcontext.gregs[13] & 2) != 0, access_width((const uint8_t *)(uintptr_t)uc->uc_mcontext.gregs[14]));
    last_eip = (uint32_t)uc->uc_mcontext.gregs[14];
    protect(page, 0);
    armed_page = page;
    uc->uc_mcontext.gregs[16] |= 0x100;   /* single step the access */
}
static void on_step(int sig, siginfo_t *info, void *context) {
    ucontext_t *uc = context;
    (void)sig; (void)info;
    if (watch_offset != 0xffffffffu) {
        uint16_t now;
        uint8_t *const watch_page = (uint8_t *)((uintptr_t)(image + watch_offset) & ~(uintptr_t)4095);
        mprotect(watch_page, 4096, PROT_READ | PROT_WRITE);
        memcpy(&now, image + watch_offset, 2);
        if (watch_page != armed_page) mprotect(watch_page, 4096, PROT_NONE);
        if (now != watch_value) {
            static unsigned seen;
            const unsigned skip = getenv("FA18_WATCH_SKIP") ? (unsigned)strtoul(getenv("FA18_WATCH_SKIP"), NULL, 10) : 0;
            if (seen++ >= skip) {
                void *frames[16];
                int n = backtrace(frames, 16);
                fprintf(stderr, "WATCH %05x %04x -> %04x by %08x\n", watch_offset, watch_value, now, last_eip);
                backtrace_symbols_fd(frames, n, 2);
            }
            watch_value = now;
        }
    }
    if (armed_page) {protect(armed_page, 1); armed_page = NULL;}
    uc->uc_mcontext.gregs[16] &= ~0x100;
}
static void report(void) {
    const int file = open(log_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (file < 0) return;
    for (unsigned i = 0; i < hit_count; ++i)
        dprintf(file, "%08x %u %s w%u first=%05x\n", hits[i].eip, hits[i].count, hits[i].write ? "W" : "R", hits[i].width, hits[i].first);
    for (uint32_t i = 0; i < IMAGE_BYTES; ++i) if (byte_reads[i]) dprintf(file, "BYTEREAD %05x\n", i);
    for (unsigned i = 0; i < mismatch_count; ++i)
        dprintf(file, "MISMATCH %08x %u %s w%u leaf%u first=%05x\n", mismatches[i].eip, mismatches[i].count, mismatches[i].write ? "W" : "R", mismatches[i].width, mismatches[i].leaf, mismatches[i].first);
    for (uint32_t at = 0; at < IMAGE_BYTES;) {
        if (!kinds[at]) {++at; continue;}
        uint32_t end = at;
        while (end < IMAGE_BYTES && kinds[end]) ++end;
        uint8_t all = 0;
        for (uint32_t i = at; i < end; ++i) all |= kinds[i];
        dprintf(file, "RANGE %05x %u kinds=%x\n", at, end - at, all);
        at = end;
    }
    close(file);
}
static void report_and_die(int sig) {(void)sig; report(); _exit(134);}
void native_read_trap_start(void) {
    log_path = getenv("FA18_READ_TRAP");
    if (getenv("FA18_WATCH")) {watch_offset = (uint32_t)strtoul(getenv("FA18_WATCH"), NULL, 16); memcpy(&watch_value, (uint8_t *)&native_game_image + watch_offset, 2);}
    if (!log_path) return;
    image = (uint8_t *)&native_game_image;
    memset(typed, 0, sizeof typed);
    for (uint32_t r = 0; r < native_game_leaf_run_count; ++r)
        for (uint32_t i = 0; i < native_game_leaf_runs[r][2]; ++i)
            for (uint32_t b = 0; b < native_game_leaf_runs[r][1]; ++b)
                {typed[native_game_leaf_runs[r][0] + i * native_game_leaf_runs[r][1] + b] = 1;leaf_size[native_game_leaf_runs[r][0] + i * native_game_leaf_runs[r][1] + b] = (uint8_t)native_game_leaf_runs[r][1];}
    for (uint32_t i = 0; i < native_image_reloc_count; ++i) {memset(typed + native_image_reloc_offsets[i], 1, 4);memset(leaf_size + native_image_reloc_offsets[i], 4, 4);}
    for (uint32_t i = 0; i < native_image_native_count; ++i) memset(typed + native_image_native_offsets[i], 1, 4);
    struct sigaction fault = {.sa_sigaction = on_fault, .sa_flags = SA_SIGINFO | SA_NODEFER}, step = {.sa_sigaction = on_step, .sa_flags = SA_SIGINFO | SA_NODEFER};
    sigaction(SIGSEGV, &fault, NULL);
    sigaction(SIGTRAP, &step, NULL);
    atexit(report);
    signal(SIGABRT, (void (*)(int))report_and_die);
    const uint32_t skip = (uint32_t)((4096 - ((uintptr_t)image & 4095)) & 4095);
    for (uint32_t page = skip; page + 4096 <= IMAGE_BYTES; page += 4096) {
        unsigned bytes = 0;
        for (uint32_t i = 0; i < 4096; ++i) bytes += !typed[page + i];
        if (bytes || getenv("FA18_READ_TRAP_ALL")) protect(image + page, 1);
    }
}
#else
#include <stdio.h>
#include <stdlib.h>
void native_read_trap_start(void) {
    if (getenv("FA18_READ_TRAP") || getenv("FA18_WATCH")) {
        fputs("FA18_READ_TRAP/FA18_WATCH require the Linux i386 diagnostic build\n", stderr);
        abort();
    }
}
#endif
