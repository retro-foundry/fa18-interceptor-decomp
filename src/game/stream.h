#ifndef FA18_GAME_STREAM_H
#define FA18_GAME_STREAM_H

/* The byte, word and long at a game address (a stream position or a table entry), read without moving anything. The
 * stream routines keep their position as a game address (a `gaddr *`). */

#include "game/game_image.h"
#include "game/shapes.h"

static inline __attribute__((always_inline)) int16_t stream_word(gaddr at) { return GAME_IMAGE_REF(Shape_w0_l0, at)->u00.w0; }
static inline __attribute__((always_inline)) uint8_t stream_byte(gaddr at) { return GAME_IMAGE_REF(Shape_b0_w0_l0, at)->u00.s00.u00.b0; }
static inline __attribute__((always_inline)) uint32_t stream_long(gaddr at) { return GAME_IMAGE_REF(Shape_w0_l0, at)->u00.l0; }

/* A word of the view parameter table at a signed byte offset (the offsets the source indexes it by are not always even). */
static inline int16_t view_parameter_word(int16_t byte_offset) {
    return *(const GameWord *)((const uint8_t *)native_game_image.page.c2.vars.view_parameter_table + byte_offset);
}

static inline __attribute__((always_inline)) void stream_store_byte(gaddr at, uint8_t value) { GAME_IMAGE_REF(Shape_b0_w0_l0, at)->u00.s00.u00.b0 = value; }
static inline __attribute__((always_inline)) void stream_store_word(gaddr at, uint16_t value) { GAME_IMAGE_REF(Shape_w0_l0, at)->u00.w0 = value; }
static inline __attribute__((always_inline)) void stream_store_long(gaddr at, uint32_t value) { GAME_IMAGE_REF(Shape_w0_l0, at)->u00.l0 = value; }

#endif
