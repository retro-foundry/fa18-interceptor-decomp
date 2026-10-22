#ifndef FA18_GAME_STREAM_H
#define FA18_GAME_STREAM_H

/* Small accessors for the game's stream and table data. */

#include "game/game_image.h"
#include "game/shapes.h"


/* A word of the view parameter table at a signed byte offset (the offsets the source indexes it by are not always even). */
static inline int16_t view_parameter_word(int16_t byte_offset) {
    return *(const GameWord *)((const uint8_t *)native_game_image.page.c2.vars.view_parameter_table + byte_offset);
}


#endif
