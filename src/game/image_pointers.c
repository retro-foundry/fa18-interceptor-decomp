#include "game/image_pointers.h"
#include "game/game_image.h"
#include <stddef.h>

typedef struct { uint32_t offset, count; } PointerWords;
#define WORDS(member) { (uint32_t)offsetof(union GameImage, member), sizeof(((union GameImage *)0)->member) / sizeof(void *) }
static const PointerWords pointer_words[] = {
    WORDS(page.c4.vars.control_stream), WORDS(page.c4.vars.aux), WORDS(page.c4.vars.bound_record),
    WORDS(page.c4.vars.page_plane_table), WORDS(page.c4.vars.page_pointer_table),
};

static uint32_t to_original(uint32_t value) {
    const uint32_t image = (uint32_t)(uintptr_t)NATIVE_GAME_IMAGE_BYTES, low = (uint32_t)(uintptr_t)native_storage_buffers;
    if (value - image < 0x80000u) return 0xC00000u + (value - image);
    if (low && value - low < 0x80000u) return value - low;
    return value;
}
static uint32_t from_original(uint32_t value) {
    if (value - 0xC00000u < 0x80000u) return (uint32_t)(uintptr_t)NATIVE_GAME_IMAGE_BYTES + (value - 0xC00000u);
    if (value && value < 0x80000u) return (uint32_t)(uintptr_t)native_storage_buffers + value;
    return value;
}
static void each(uint32_t first, uint32_t length, void (*word)(uint32_t offset, void *context), void *context) {
    for (unsigned i = 0; i < sizeof pointer_words / sizeof *pointer_words; ++i)
        for (uint32_t n = 0; n < pointer_words[i].count; ++n) {
            const uint32_t at = pointer_words[i].offset + 4u * n;
            if (at >= first && at + 4u <= first + length) word(at, context);
        }
}
static void out(uint32_t at, void *context) {
    uint8_t *p = (uint8_t *)context + at;
    const uint32_t value = to_original(*(GameLong *)(NATIVE_GAME_IMAGE_BYTES + at));
    p[0] = (uint8_t)(value >> 24); p[1] = (uint8_t)(value >> 16); p[2] = (uint8_t)(value >> 8); p[3] = (uint8_t)value;
}
static void in(uint32_t at, void *context) {
    (void)context;
    GameLong *word = (GameLong *)(NATIVE_GAME_IMAGE_BYTES + at);
    *word = from_original(*word);
}
void native_image_pointers_to_original(uint8_t *copy, uint32_t first, uint32_t length) {
    each(first, length, out, copy - first);
}
void native_image_pointers_from_original(uint32_t first, uint32_t length) {
    each(first, length, in, 0);
}
