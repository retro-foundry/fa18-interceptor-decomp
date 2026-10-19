/* Source C0F138-C0F29E gates and cadence for HUD and panel owners.
 * Aircraft stores use the source normal-view contract in stores.c. */
#include "cockpit/hud.h"
#include "cockpit/stores.h"
#include "game/globals.h"
#include "cockpit/postflight_hud.h"
#include "cockpit/hud_readouts.h"
#include "cockpit/view_marks.h"
#include "cockpit/hud_bars.h"
#include "cockpit/postflight_variants.h"
#include "cockpit/message_line.h"
#include "cockpit/cockpit.h"
#include "game/records.h"
#include "game/game_vars.h"

static NativeInputReturn text_return(NativeInputReturn prior,TextDrawResult text) {
    if(text.kind==TEXT_DRAW_NONE) return prior;
    if(text.kind==TEXT_DRAW_CHARACTER)
        return (NativeInputReturn){text.character,NATIVE_INPUT_RETURN_HUD_TEXT};
    if(text.kind==TEXT_DRAW_GLYPH)
        return (NativeInputReturn){(uint8_t)text.glyph,NATIVE_INPUT_RETURN_HUD_TEXT};
    if(text.kind==TEXT_DRAW_FORMAT_POLICY)
        return (NativeInputReturn){text.keep_zeros,NATIVE_INPUT_RETURN_HUD_FORMAT};
    return (NativeInputReturn){0};
}
static NativeInputReturn bar_return(NativeInputReturn prior,BarDrawResult bar) {
    if(bar.kind==BAR_DRAW_NONE) return prior;
    if(bar.kind==BAR_DRAW_DESTINATION)
        return (NativeInputReturn){(uint8_t)bar.destination,NATIVE_INPUT_RETURN_HUD_BAR};
    if(bar.kind==BAR_DRAW_MARKER_LINE && bar.line.kind==LINE_DRAW_SIZE)
        return (NativeInputReturn){(uint8_t)bar.line.size,NATIVE_INPUT_RETURN_HUD_LINE};
    if(bar.kind==BAR_DRAW_MARKER_LINE && bar.line.kind==LINE_DRAW_X_DELTA)
        return (NativeInputReturn){(uint8_t)bar.line.x_delta,NATIVE_INPUT_RETURN_HUD_LINE};
    return (NativeInputReturn){0};
}
int native_hud_panel_visible(void) {
    if(GAME_VAR_GET(Vars_C4, context_select) && !GAME_VAR_GET(Vars_C4, redraw_first)) return 0;
    const gaddr record=CONTROL_RECORDS+((uint32_t)(int32_t)GAME_VAR_GET_AS(s16, Vars_C4, target_record)<<9);
    return GAME_GET(ControlRecord, record, f62)!=0x30 || GAME_VAR_GET(Vars_C4, redraw_first);
}
void native_hud_present_redraw(int original_branch) {
    const int external=GAME_VAR_GET(Vars_C4, context_select) && !GAME_VAR_GET(Vars_C4, redraw_first);
    const uint16_t lift=GAME_VAR_GET_AS(u16, Vars_C4, redraw_state_word);
    const uint32_t rows=GAME_VAR_GET(Vars_C4, redraw_state_long);
    const int8_t flash=GAME_VAR_GET_AS(s8, Vars_C4, bar_redraws_e);
    request_cockpit_redraw();
    GAME_VAR_SET(Vars_C4, bar_redraws_e, (uint8_t)(flash>0?flash:1));
    GAME_VAR_SET(Vars_C4, redraw_state_word, lift);GAME_VAR_SET(Vars_C4, redraw_state_long, rows);
    if(original_branch && external) GAME_VAR_SET(Vars_C4, redraw_first, 0);
}
static NativeInputReturn hud_draw(uint16_t saved_tick,int extended) {
    NativeInputReturn result={0};
    GAME_VAR_SET(Vars_C4, cell_timer, 0xd0);
    if(GAME_VAR_GET(Vars_C4, context_select) && !GAME_VAR_GET(Vars_C4, redraw_first)) {
        GAME_VAR_SET(Vars_C4, context_readouts, 1);
        result=text_return(result,draw_speed_readout());
        result=text_return(result,draw_altitude_readout());
        result=text_return(result,draw_heading_readout());
        if(GAME_VAR_GET(Vars_C4, mode_select)==2) result=text_return(result,draw_message_line());
        return result;
    }
    if(!native_hud_panel_visible()) return result;
    if(extended) draw_panel_frame_extended();else draw_panel_frame();
    draw_panel_image();
    draw_postflight_renderer_dispatch();
    draw_postflight_hud();
    draw_threat_lights();
    draw_compass_tape();
    if(GAME_VAR_GET(Vars_C4, gauge_refresh)>0 || (saved_tick&3u)>1) {
        draw_heading_readout();draw_speed_readout();
    }
    if(GAME_VAR_GET(Vars_C4, gauge_refresh)>0 || (saved_tick&3u)<2) draw_record_2b_readout();
    if(GAME_VAR_GET(Vars_C4, gauge_refresh)>0 || (saved_tick&3u)<2 || GAME_VAR_GET_AS(s32, Vars_C4, position_bias)>-0x8000)
        draw_altitude_readout();
    if(GAME_VAR_GET(Vars_C4, gauge_refresh)>0 || (saved_tick&7u)<2) draw_record_72_readout();
    if(GAME_VAR_GET(Vars_C4, gauge_refresh)>0 || (saved_tick&15u)<2) draw_gauge_bar();
    GAME_VAR_SET(Vars_C4, cell_timer, 0x1a0);
    draw_panel_mark();
    draw_weapon_status();
    native_hud_draw_stores(); /* C30A00 between weapon status and grid readouts. */
    draw_grid_z_readout();draw_grid_x_readout();result=text_return(result,draw_zoom_readout());
    result=bar_return(result,draw_mode_bar());
    result=text_return(result,draw_scale_readout());
    result=text_return(result,draw_message_line());
    result=bar_return(result,draw_indicator_bars());
    if(GAME_VAR_GET(Vars_C4, gauge_refresh)>=0) GAME_VAR_SET(Vars_C4, gauge_refresh, (uint8_t)(GAME_VAR_GET_AS(u8, Vars_C4, gauge_refresh)-1));
    GAME_VAR_SET(Vars_C4, cell_timer, 0x1d0);
    return result;
}
NativeInputReturn native_hud_draw(uint16_t saved_tick) { return hud_draw(saved_tick,0); }
NativeInputReturn native_hud_draw_extended(uint16_t saved_tick) { return hud_draw(saved_tick,1); }
