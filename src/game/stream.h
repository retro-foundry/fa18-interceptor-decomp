#ifndef FA18_GAME_STREAM_H
#define FA18_GAME_STREAM_H

/* The word and the long at a stream position, read without moving it. The
 * stream routines keep their position as a game address (a `gaddr *`). */

#include "game/game_image.h"
#include "game/shapes.h"

static inline __attribute__((always_inline)) int16_t stream_word(gaddr at) { return GAME_REF(Shape_w0_l0, at)->u00.w0; }
static inline __attribute__((always_inline)) uint32_t stream_long(gaddr at) { return GAME_REF(Shape_w0_l0, at)->u00.l0; }

#endif
