/* Connected C0EFD4 cleanup/overlays; grid and scene labels have their own owners. */
#include "cockpit/frame_tail.h"
#include "input/player_input.h"
#include "game/globals.h"
#include "cockpit/hud_stream.h"
#include "cockpit/numbers.h"
#include "render/render_page.h"
#include "cockpit/text.h"
#include "game/game_vars.h"
#include <stdlib.h>
#include "game/game_image.h"

static HudStreamState numeric_child(void *context,enum StreamChild child,HudStreamState values) {
    switch(child) {
    case HS_BCD_FIRST: case HS_BCD_SECOND: case HS_BCD_THIRD:
        pack_display_value();
        break;
    case HS_DIGITS_FIRST: case HS_DIGITS_SECOND: case HS_DIGITS_THIRD: {
        /* C32AC8 clears stride/row modifiers and uses all four page planes.
         * Its incoming A5 is overwritten by PAGE_PLANE_TABLE, not a selector. */
        int count=(uint16_t)values.primary+1;
        format_digits(GAME_PTR(uint8_t,values.registers),count,0,0);
        Text line=text_line(count,GAME_PTR(uint8_t,values.stream),text_layout(values.pointers),values.screen,0);
        *(TextDrawResult *)context=draw_text(&line);
        break;
    }
    default: abort();
    }
    return values;
}

NativeInputReturn native_frame_selection_cleanup(NativeInputReturn prior) {
    native_game_image.page.c4.vars.cell_timer = 0x1d4;
    const SelectionCleanupResult cleanup=drop_lost_selection_result(); /* C12242; C31F4A is RTS. */
    if(!cleanup.published) return prior;
    return (NativeInputReturn){cleanup.view.queued?(uint8_t)cleanup.view.translated_index:cleanup.view.view_mode,
        NATIVE_INPUT_RETURN_VIEW_KEY};
}

NativeInputReturn native_frame_debug_overlay(NativeInputReturn prior) {
    /* C0F386 runs on both the drawing and idle branches, after C2B3C2.
     * The source's idle UPDATE_ACTIVE gate suppresses these overlays. */
    const int active=native_game_image.page.c4.vars.update_tail_condition && native_game_image.page.c4.vars.post_input_aux;
    if(active) {
        native_game_image.page.c4.vars.cell_timer = 0x210;
        draw_page_debug_mark();
        native_game_image.page.c4.vars.cell_timer = 0x218;
        TextDrawResult text={0};
        const HudStreamHooks hooks={.consume_values=numeric_child,.context=&text};
        draw_stream_numeric_fields((HudStreamState){0},&hooks);
        if(text.kind==TEXT_DRAW_CHARACTER)
            prior=(NativeInputReturn){text.character,NATIVE_INPUT_RETURN_DEBUG_TEXT};
        else if(text.kind==TEXT_DRAW_GLYPH)
            prior=(NativeInputReturn){(uint8_t)text.glyph,NATIVE_INPUT_RETURN_DEBUG_TEXT};
        else prior=(NativeInputReturn){0};
    }
    native_game_image.page.c4.vars.cell_timer = 0x220; /* C32CEE belongs to the frontend. */
    return prior;
}
