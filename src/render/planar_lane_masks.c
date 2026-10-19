/* Four-plane word writes selected by the renderer's two handler tables. */
#include "render/planar_lane_masks.h"
#include "game/shapes.h"

uint16_t apply_planar_lane_masks(unsigned set_lanes, int two_rows,
                                 const gaddr plane_words[4],
                                 const uint16_t clear_masks[4],
                                 const uint16_t set_masks[4]) {
    uint16_t result = 0;
    unsigned lane;
    for (lane = 0; lane < 4; ++lane) {
        const int set = (set_lanes & (1u << lane)) != 0;
        const uint16_t mask = set ? set_masks[lane] : clear_masks[lane];
        const gaddr address = plane_words[lane];
        uint16_t value = GAME_REF(Shape_w0_w28, address)->w0;
        result = set ? (uint16_t)(value | mask) : (uint16_t)(value & mask);
        GAME_REF(Shape_w0_w28, address)->w0 = result;
        if (two_rows) {
            value = GAME_REF(Shape_w0_w28, address)->w28;
            result = set ? (uint16_t)(value | mask) : (uint16_t)(value & mask);
            GAME_REF(Shape_w0_w28, address)->w28 = result;
        }
    }
    return result;
}
