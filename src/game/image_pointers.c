#include "game/image_pointers.h"
#include "game/game_image.h"
#include <stddef.h>

typedef struct { uint32_t offset, count; } PointerWords;
#define WORDS(member) { (uint32_t)offsetof(union GameImage, member), sizeof(((union GameImage *)0)->member) / sizeof(void *) }
static const PointerWords pointer_words[] = {
    WORDS(page.c4.vars.control_stream), WORDS(page.c4.vars.aux), WORDS(page.c4.vars.bound_record),
    WORDS(page.c4.vars.plane_table), WORDS(page.c4.vars.long_table), WORDS(page.c4.vars.list_end), WORDS(page.c4.vars.list_write),
    WORDS(page.c4.vars.last_placement), WORDS(page.c4.vars.post_input_record_list), WORDS(page.c1.vars.keyboard_input_descriptor),
    WORDS(page.c1.vars.external_input_descriptor), WORDS(page.c3.vars.panel_image),
    WORDS(page.c4.vars.page_plane_table), WORDS(page.c4.vars.page_pointer_table),
    WORDS(page.c0.vars.sound_voices),
    WORDS(page.c1.vars.current_record),
    WORDS(page.c1.vars.selected_control),
    WORDS(page.c1.vars.instrument_object),
    WORDS(page.c1.vars.instrument_planes),
    WORDS(page.c1.vars.panel_mask),
    WORDS(page.c1.vars.frame_object),
    WORDS(page.c1.vars.frame_planes),
    WORDS(page.c1.vars.panel_workspace),
    WORDS(page.c1.vars.panel_subimages),
    WORDS(page.c1.vars.mode_table),
    WORDS(page.c4.vars.render_buffers_a),
    WORDS(page.c4.vars.render_buffers_b),
    { (uint32_t)offsetof(union GameImage, page.c4.vars.descriptor_pointers), 11 },   /* the array is declared past its eleven packet pointers */
    WORDS(page.c4.vars.poly_mask_source), WORDS(page.c4.vars.poly_mask_end), WORDS(page.c4.vars.circle_spans_ptr),
    WORDS(page.c4.vars.recorder_start),
    WORDS(page.c4.vars.recorder_cursor),
    WORDS(page.c4.vars.recorder_words),
    WORDS(page.c4.vars.recorder_word_cursor),
    WORDS(page.c4.vars.playback_words),
    WORDS(page.c4.vars.playback_bytes),
    WORDS(page.c4.vars.mode_file_info_pointer),
    WORDS(page.c4.vars.voice_table),
    WORDS(page.c4.vars.voice_slots),
};

static uint32_t from_original(uint32_t value) {
    if (value - 0xC00000u < 0x80000u) return (uint32_t)(uintptr_t)NATIVE_GAME_IMAGE_BYTES + (value - 0xC00000u);
    if (value && value < 0x80000u) return (uint32_t)(uintptr_t)native_storage_buffers + value;
    return value;
}
/* The pointer words the disk's relocations produce (tools/native/gen_game_image.c lists them, without the original code
 * addresses the game only compares). */
#ifdef FA18_EMBEDDED_IMAGE
extern const uint32_t native_image_reloc_count, native_image_reloc_offsets[];
#else
static const uint32_t native_image_reloc_count, native_image_reloc_offsets[1];
#endif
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
void native_image_relocate(void) {
    static int done;
    if (done) return;
    done = 1;
    each(0, 0x80000u, in, 0);
}
