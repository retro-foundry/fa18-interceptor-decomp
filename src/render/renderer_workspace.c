/* Source renderer workspace operations; no device registers. */
#include "render/render_state.h"
#include "game/shapes.h"
#include "game/game_image.h"
#define BLOCK_BYTES 40

void fill_column(gaddr *dest, uint16_t value, int16_t stride) {
    int i;
    for (i = 0; i < 16; i++) {
        GAME_WORD(*dest) = value;
        *dest += (gaddr)(int32_t)stride;
    }
}
