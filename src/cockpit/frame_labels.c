/* Source scene-position labels, projected into ordinary host drawing planes. */
#include "cockpit/frame_labels.h"
#include "cockpit/flight_markers.h"
#include "game/globals.h"
#include "cockpit/numbers.h"
#include "render/projection.h"
#include "cockpit/text.h"
#include "game/game_vars.h"
#include <stdlib.h>
#include "game/game_image.h"

/* C32A44: choose one of four glyph shifts for a screen X; align the glyph
 * window to an even byte and use the source's wrapped 40-byte row offset. */
TextDrawResult native_draw_position_number(int16_t x,int16_t y,int16_t number,uint16_t width) {
    native_game_image.page.c4.vars.display_value = (uint32_t)(int32_t)number;
    pack_display_value();
    const GameWord *layout=text_layout((uint8_t *)&native_game_image.layout_three.at[0] + 4*(2+((uint16_t)x&15)/4));
    int16_t column=(int16_t)((x>>3)&~1);
    int16_t row=(int16_t)((uint16_t)y*40u);
    uint32_t rows=(uint32_t)(int32_t)row+(uint32_t)(int32_t)column;
    format_digits(native_game_image.page.c4.vars.text_line+1+width,width+1,0,1);
    Text line=text_line(width+1,native_game_image.page.c4.vars.text_line,layout,rows,column);
    return draw_text(&line);
}

NativeInputReturn native_frame_scene_labels(NativeInputReturn prior) {
    const SceneLabelResult result=draw_scene_position_labels();
    if(result.kind==SCENE_LABEL_NO_OUTPUT) return prior;
    if(result.kind==SCENE_LABEL_ROW_Z || result.kind==SCENE_LABEL_MATRIX_Z)
        return (NativeInputReturn){(uint8_t)result.component_z,NATIVE_INPUT_RETURN_SCENE_LABEL};
    if(result.number.kind==TEXT_DRAW_CHARACTER)
        return (NativeInputReturn){result.number.character,NATIVE_INPUT_RETURN_SCENE_LABEL};
    if(result.number.kind==TEXT_DRAW_GLYPH)
        return (NativeInputReturn){(uint8_t)native_address((uint32_t)(uintptr_t)(result.number.glyph)),NATIVE_INPUT_RETURN_SCENE_LABEL};
    return (NativeInputReturn){0};
}
