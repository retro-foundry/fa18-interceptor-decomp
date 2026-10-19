/* HUD stores marks, from $C30AE2. */
#include "cockpit/hud_stores.h"

#include "game/globals.h"
#include "render/plot.h"
#include "render/render_line.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"

gaddr draw_stores_icon_stream(gaddr points, uint32_t *remaining) {
    uint32_t count = *remaining;

    for (;;) {
        int8_t before = (int8_t)count;
        int16_t x, y;
        uint16_t colour;

        /* SUBQ.B and BGE use the signed result including overflow. */
        count = (count & 0xFFFFFF00u) | (uint8_t)(count - 1);
        if (before <= 0) colour = 0;
        else if ((int32_t)count > 0 || (int8_t)count > 0) colour = 4;
        else colour = 1;
        GAME_VAR_SET(Vars_C4, current_colour, colour);

        x = GAME_GET_AS(s16, Shape_w0, points, w0);
        points += 2;
        if (x < 0) break;
        y = GAME_GET_AS(s16, Shape_w0, points, w0);
        points += 2;
        x = (int16_t)(x + GAME_VAR_GET(Vars_C4, span_origin_y));
        if (x <= 0 || x >= 0x13E) continue;
        y = (int16_t)(y + GAME_VAR_GET(Vars_C4, redraw_state_word));
        draw_line_to_row(x, y, x, (int16_t)(y + 6), 0xC7);
        plot_pixel((int16_t)(x - 1), (int16_t)(y + 6));
        plot_pixel((int16_t)(x + 1), (int16_t)(y + 6));
    }
    *remaining = count;
    return points;
}

void draw_stores_icons(uint32_t count_state, uint8_t status) {
    gaddr record;
    int16_t x;
    uint32_t count;

    if (GAME_VAR_GET_AS(s8, Vars_C4, stores_redraws) <= 0) return;
    GAME_VAR_SET(Vars_C4, stores_redraws, (uint8_t)(GAME_VAR_GET(Vars_C4, stores_redraws) - 1));
    record = CONTROL_RECORDS + (gaddr)(int32_t)GAME_VAR_GET(Vars_C4, view_record);
    if (!(GAME_GET(ControlRecord, record, f62) & 0xF0)) return;

    GAME_VAR_SET(Vars_C4, line_style, 0x000FFFFFu);
    x = (int16_t)(0x44 + GAME_VAR_GET(Vars_C4, span_origin_y));
    if (x >= 0 && x <= 0x13F) {
        int16_t y = (int16_t)(0xA3 + GAME_VAR_GET(Vars_C4, redraw_state_word));
        status = (uint8_t)(GAME_GET(ControlRecord, record, f63) & 0xF0);
        GAME_VAR_SET(Vars_C4, current_colour, status == 0x10 ? 1 : 0);
        plot_pixel(x, y);
        if (status != 0x10) GAME_VAR_SET(Vars_C4, current_colour, 4);
        plot_pixel(x, (int16_t)(y + 1));
    }

    count = (count_state & 0xFFFFFF00u) | (GAME_GET(ControlRecord, record, f5F) >> 4);
    if (status == 0x20) count |= 0x80000000u;
    else count &= 0x7FFFFFFFu;
    draw_stores_icon_stream(0xC309E2u, &count);

    count = (count & 0xFFFFFF00u) | (GAME_GET(ControlRecord, record, f5F) & 15);
    if (status == 0x30) count |= 0x80000000u;
    else count &= 0x7FFFFFFFu;
    draw_stores_icon_stream(0xC309ECu, &count);
}
