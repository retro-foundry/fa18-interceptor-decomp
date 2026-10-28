#include "diagnostics/lockstep_dump.h"

#include "game/game_image.h"
#include "game/image_pointers.h"
#include <fcntl.h>
#include <stdio.h>
#ifdef _WIN32
#include <io.h>
#define open _open
#define write _write
#define close _close
#else
#include <unistd.h>
#endif
#include <stdlib.h>
#include <string.h>

/* The integer leaves of the game data (game_data_layout.c, generated with the game data). */
extern const uint32_t native_game_leaf_run_count, native_game_leaf_runs[][3];

static void original_word(uint8_t *to,uint16_t value) {to[0]=(uint8_t)(value>>8);to[1]=(uint8_t)value;}
static void record_prefix(uint8_t copy[14],const ControlRecord *record) {
    original_word(copy,record->head);original_word(copy+2,record->f02w);
    copy[4]=record->state;copy[5]=record->kind;
    original_word(copy+6,record->cell_x);original_word(copy+8,record->cell_z);
    copy[10]=record->cell_square;copy[11]=record->region_square;
    original_word(copy+12,(uint16_t)record->x_fraction);
}
static void original_leaves(uint8_t *copy,uint32_t offset,uint32_t length) {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    for (uint32_t r = 0; r < native_game_leaf_run_count; ++r) {
        const uint32_t first = native_game_leaf_runs[r][0], size = native_game_leaf_runs[r][1], count = native_game_leaf_runs[r][2];
        if(first>=offset+length || first+size*count<=offset) continue;
        for (uint32_t i = 0; i < count; ++i) {
            const uint32_t at = first + i * size;
            if (at < offset || at + size > offset + length) continue;
            uint8_t *p = copy + (at - offset);
            for (uint32_t a = 0, b = size - 1; a < b; ++a, --b) { const uint8_t t = p[a]; p[a] = p[b]; p[b] = t; }
        }
    }
#endif
}
void native_record_copy_original_core(uint8_t copy[164],const ControlRecord *record) {
    memcpy(copy,record,164);
    original_leaves(copy,CONTROL_RECORDS-0xc00000u,164);
    record_prefix(copy,record);
}
int native_lockstep_copy_dump(uint8_t *copy, uint32_t offset, uint32_t length) {
    if (offset > 0x80000u || length > 0x80000u - offset) return 0;
    memcpy(copy, (const uint8_t *)&native_game_image + offset, length);
    original_leaves(copy,offset,length);
    native_image_pointers_to_original(copy, offset, length);
    /* The typed control prefix has native long/word/byte overlays. Its first
     * fourteen host bytes are reordered, not just independently byte-swapped. */
    for(unsigned slot=0;slot<16;++slot) {
        const unsigned first=CONTROL_RECORDS-0xc00000u+512*slot;
        uint8_t prefix[14];record_prefix(prefix,&native_game_image.control[slot]);
        for(unsigned i=0;i<sizeof prefix;++i)
            if(first+i>=offset && first+i<offset+length) copy[first+i-offset]=prefix[i];
    }
    return 1;
}
int native_lockstep_write_dump(const char *path, uint32_t offset, uint32_t length) {
    static uint8_t copy[0x80000];   /* no heap during gameplay */
    if(!native_lockstep_copy_dump(copy,offset,length)) return 0;
    const int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC
#ifdef _WIN32
                        | O_BINARY
#endif
                        , 0644);   /* stdio would allocate */
    if (fd < 0) return 0;
    const int ok = write(fd, copy, length) == (int)length;
    return close(fd) == 0 && ok;
}

void native_lockstep_inject(uint32_t offset, const uint8_t *bytes, uint32_t length) {
    if (offset > 0x80000u || length > 0x80000u - offset) return;
    memcpy((uint8_t *)&native_game_image + offset, bytes, length);
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    for (uint32_t r = 0; r < native_game_leaf_run_count; ++r) {
        const uint32_t first = native_game_leaf_runs[r][0], size = native_game_leaf_runs[r][1], count = native_game_leaf_runs[r][2];
        for (uint32_t i = 0; i < count; ++i) {
            const uint32_t at = first + i * size;
            if (at < offset || at + size > offset + length) continue;
            uint8_t *p = (uint8_t *)&native_game_image + at;
            for (uint32_t a = 0, b = size - 1; a < b; ++a, --b) { const uint8_t t = p[a]; p[a] = p[b]; p[b] = t; }
        }
    }
#endif
    native_image_pointers_from_original(offset, length);
}
