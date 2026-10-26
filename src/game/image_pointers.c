#include "game/image_pointers.h"
#include "game/game_image.h"
#include <stddef.h>
#include <string.h>

typedef struct { uint32_t offset, count; } PointerWords;
#define WORDS(member) { (uint32_t)offsetof(struct GameImage, member), sizeof(((struct GameImage *)0)->member) / sizeof(void *) }
static const PointerWords pointer_words[] = {
    WORDS( control_stream), WORDS(aux), WORDS(bound_record),
    WORDS( plane_table), WORDS(long_table), WORDS(list_end), WORDS(list_write),
    WORDS( last_placement), WORDS(post_input_record_list), WORDS(keyboard_input_descriptor),
    WORDS( external_input_descriptor), WORDS(panel_image),
    WORDS( page_plane_table), WORDS(page_pointer_table),
    WORDS( sound_voices),
    WORDS( current_record),
    WORDS( selected_control),
    WORDS( instrument_object),
    WORDS( instrument_planes),
    WORDS( panel_mask),
    WORDS( frame_object),
    WORDS( frame_planes),
    WORDS( panel_workspace),
    WORDS( panel_subimages),
    WORDS( mode_table),
    WORDS( render_buffers_a),
    WORDS( render_buffers_b),
    { (uint32_t)offsetof(struct GameImage, descriptor_pointers), 11 },   /* the array is declared past its eleven packet pointers */
    WORDS( poly_mask_source), WORDS(poly_mask_end), WORDS(circle_spans_ptr),
    WORDS( recorder_start),
    WORDS( recorder_cursor),
    WORDS( recorder_words),
    WORDS( recorder_word_cursor),
    WORDS( playback_words),
    WORDS( playback_bytes),
    WORDS( mode_file_info_pointer),
    WORDS( voice_table),
    WORDS( voice_slots),
};

static uint32_t from_original(uint32_t value) {
    if (value - 0xC00000u < 0x80000u) return (uint32_t)(uintptr_t)NATIVE_GAME_IMAGE_BYTES + (value - 0xC00000u);
    if (value && value < 0x80000u) return (uint32_t)(uintptr_t)native_storage_buffers + value;
    return value;
}
/* The pointer words the disk's relocations produce (tools/native/gen_game_image.c lists them, without the original code
 * addresses the game only compares). */
extern const uint32_t native_image_reloc_count, native_image_reloc_offsets[];
typedef void (*WordFunction)(uint32_t offset, void *context);
static void each(uint32_t first, uint32_t length, WordFunction word, void *context) {
    for (unsigned i = 0; i < sizeof pointer_words / sizeof *pointer_words; ++i)
        for (uint32_t n = 0; n < pointer_words[i].count; ++n) {
            const uint32_t at = pointer_words[i].offset + 4u * n;
            if (at >= first && at + 4u <= first + length) word(at, context);
        }
    for (uint32_t i = 0; i < native_image_reloc_count; ++i) {
        const uint32_t at = native_image_reloc_offsets[i];
        if (at >= first && at + 4u <= first + length) word(at, context);
    }
}
static void out(uint32_t at, void *context) {
    uint8_t *p = (uint8_t *)context + at;
    const uint32_t value = native_address(*(GameLong *)(NATIVE_GAME_IMAGE_BYTES + at));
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
extern const uint32_t native_image_residual_count, native_image_residual_offsets[], native_image_native_count, native_image_native_offsets[];
/* The address cells that sit in byte regions of the image keep the original's big-endian bytes and addresses; this
 * decodes each once and stores the native pointer, in the target's byte order. */
void native_image_relocate(void) {
    static int done;
    if (done) return;
    done = 1;
    for (uint32_t i = 0; i < native_image_residual_count; ++i) {
        uint8_t *p = NATIVE_GAME_IMAGE_BYTES + native_image_residual_offsets[i];
        uint32_t value = (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
        value = from_original(value);
        memcpy(p, &value, sizeof value);
    }
    for (uint32_t i = 0; i < native_image_native_count; ++i) {
        uint8_t *p = NATIVE_GAME_IMAGE_BYTES + native_image_native_offsets[i];
        uint32_t value;
        memcpy(&value, p, sizeof value);
        value = from_original(value);
        memcpy(p, &value, sizeof value);
    }
}
