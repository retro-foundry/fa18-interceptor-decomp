#include "game/interrupts.h"

#include "game/globals.h"
#include "game/shapes.h"

gaddr count_interrupt(gaddr data) {
    GAME_REF(Shape_w20, data)->w20 = (uint16_t)(GAME_REF(Shape_w20, data)->w20 + 1);
    return data;
}
