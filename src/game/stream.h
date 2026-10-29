#ifndef FA18_GAME_STREAM_H
#define FA18_GAME_STREAM_H

/* Small accessors for the game's stream and table data. */

#include "game/game_image.h"
#include "game/shapes.h"

/* C28B34: a model header selects its attribute bytes by its first
 * word, or by word +2/+4 when that word is nonnegative. It is model data,
 * not the endian-dependent prefix of a live ControlRecord. */
static inline int16_t model_header_selector(const uint8_t *model) {
    const int16_t head=*(const GameWord *)model;
    return head<0?head:*(const GameWord *)(model+((head&0x4000u)?2:4));
}


/* A word of the view parameter table at a signed byte offset (the offsets the source indexes it by are not always even). */
static inline int16_t view_parameter_word(int16_t byte_offset) {
    return *(const GameWord *)((const uint8_t *)native_game_image.view_parameter_table + byte_offset);
}


#endif
