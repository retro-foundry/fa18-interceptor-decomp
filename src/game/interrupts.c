#include "game/interrupts.h"

#include "game/globals.h"
#include "game/shapes.h"

gaddr count_interrupt(gaddr data) {
    Shape_w20 *data_ref = GAME_REF(Shape_w20, data);
    data_ref->w20 = (uint16_t)(data_ref->w20 + 1);
    return data;
}
