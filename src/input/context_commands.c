/* Shared context actions at C1B664-C1B778 and C1BF8C-C1C0C8. */
#include "input/context_commands.h"
#include "game/globals.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <stdlib.h>
#include "game/game_image.h"

#define CONTEXT_VIEW_REQUEST 0xc45833u
#define CONTEXT_MAP_MIDDLE_CACHE 0xc45664u
#define CONTEXT_POSITION_PRESETS ((uint8_t *)&native_game_image.context_position_presets.at[0])

static void byte(const ContextCommandHooks *h,uint8_t *address,uint8_t value) {
    *address = value;
}
static void word(const ContextCommandHooks *h,uint8_t *address,uint16_t value) {
    *(GameWord *)address = value;
}
static void long_value(const ContextCommandHooks *h,uint8_t *address,uint32_t value) {
    *(GameLong *)address = value;
}
static void request(const ContextCommandHooks *h,unsigned bit) {
    uint8_t old=native_game_image.page.c4.vars.u599C.pending_command_word_b_byte;
    native_game_image.page.c4.vars.u599C.pending_command_word_b_byte = old|(1u<<bit);

}
static int16_t copy_record_angle(const ContextCommandHooks *h) {
    int16_t offset;

    offset=native_game_image.page.c4.vars.view_record;
    native_game_image.page.c4.vars.origin_angle_history = (uint16_t)(control_record_at((int32_t)offset)->u66.s66.f68);
    native_game_image.page.c4.vars.command_word = (uint16_t)(native_game_image.page.c4.vars.command_word|2);
    native_game_image.page.c4.vars.context_publish_return_mode = (uint8_t)(0xff);
    return offset;
}
static int16_t start_record_context(const ContextCommandHooks *h) {
    native_game_image.page.c4.vars.context_started = (uint8_t)(1); native_game_image.page.c4.vars.pause_a = (uint8_t)(0); return copy_record_angle(h);
}
static uint32_t swapped_scaled_word(int16_t word) {
    uint32_t value=(uint32_t)(int32_t)word;
    return ((value<<16)|(value>>16))<<6;
}
static ContextCommandExecution calculate_context(const ContextCommandHooks *h) {
    ContextCommandInput input={0,{0,0,0},{0,0,0}};
    ContextCommandResult result;
    ContextActionOutput output;
    int16_t offset,pose,v[6];
    unsigned i;
    request(h,2); native_game_image.page.c4.vars.track_started = (uint8_t)(0xff);

    offset=(int16_t)((int16_t)((int8_t)native_game_image.page.c4.vars.scene_pose_entry)*16);

    pose=(*(int16_t *)((uint8_t *)native_game_image.page.c4.vars.scene_pose_table + (int32_t)offset));

    if(pose<0) {
        uint8_t kind;
        uint16_t displacement=(uint16_t)(((uint16_t)pose&0x7fffu)*512u);
        input.record= control_record_at((int32_t)(int16_t)displacement);

        kind=input.record->f62;
        input.local[0]=kind==0x20?-36:0;
        input.local[1]=kind==0x20?47:20;
        input.local[2]=kind==0x20?-48:-106;
        /* C091E0 preserves the selected local Y while transforming the point. */
        output=(ContextActionOutput){.kind=CONTEXT_ACTION_LOCAL_HEIGHT,.local_height=input.local[1]};

        result=h->consume(h->context,CONTEXT_COMMAND_LOCAL_TO_WORLD,&input);
        for(i=0;i<3;++i) input.position[i]=result.position[i];
    } else {
        const WordTable *preset=(const WordTable *)(CONTEXT_POSITION_PRESETS+(int32_t)offset);
        int16_t pair_offset;
        for(i=0;i<6;++i) v[i]=preset->w[i];
        pair_offset=(int16_t)((uint16_t)v[2]*4u);
        input.position[0]=(int32_t)(swapped_scaled_word(v[0])+
            ((uint32_t)(int32_t)(*(int16_t *)((uint8_t *)native_game_image.page.c1.vars.grid_adjust_words + (int32_t)pair_offset))<<8)+
            ((uint32_t)(int32_t)v[4]<<8));
        input.position[2]=(int32_t)(swapped_scaled_word(v[1])+
            ((uint32_t)(int32_t)(*(int16_t *)((uint8_t *)native_game_image.page.c1.vars.grid_adjust_words + (int32_t)pair_offset + 2))<<8)+
            ((uint32_t)(int32_t)v[5]<<8));
        input.position[1]=(int32_t)((uint32_t)(int32_t)v[3]<<8);
        output=(ContextActionOutput){.kind=CONTEXT_ACTION_PRESET_X_DISPLACEMENT,
            .preset_x_displacement=(int32_t)((uint32_t)(int32_t)v[4]<<8)};

    }
    result=h->consume(h->context,CONTEXT_COMMAND_SET_OBSERVER,&input);
    native_game_image.page.c4.vars.context_smooth = (uint8_t)(0);
    if(!((uint8_t)native_game_image.page.c4.vars.context_select)) output=(ContextActionOutput){.kind=CONTEXT_ACTION_VIEW_RECORD,
        .view_record=start_record_context(h)};
    else native_game_image.page.c4.vars.track_started = (uint8_t)(0);
    return (ContextCommandExecution){result.event,output};
}
static uint32_t release_voices(const CommandRequest *r,const ContextCommandHooks *h,
                               enum ContextCommandChild child) {
    ContextCommandResult result;

    result=h->consume(h->context,child,NULL);

    return (result.event&0xffff0000u)|(r->raw_event&0xffffu);
}
int is_context_command(enum CommandAction action) {
    return action==COMMAND_CONTEXT_SPECIAL || action==COMMAND_CONTEXT_REFRESH ||
           action==COMMAND_CONTEXT_CALCULATION || action==COMMAND_MAP || action==COMMAND_CONTEXT_REQUEST;
}
uint32_t execute_context_command(const CommandRequest *r,const ContextCommandHooks *h) {
    return execute_context_command_result(r,h).event;
}
ContextCommandExecution execute_context_command_result(const CommandRequest *r,const ContextCommandHooks *h) {
    uint32_t event=r->raw_event,middle; uint8_t *cursor;
    ContextActionOutput output={.kind=CONTEXT_ACTION_PRESERVE};
    if(!h || !h->consume || !is_context_command(r->action)) abort();
    switch(r->action) {
    case COMMAND_CONTEXT_SPECIAL: native_game_image.page.c4.vars.key_taken = (uint8_t)(2); /* fall through */
    case COMMAND_CONTEXT_REFRESH:
        ((void)0);
        if(r->modifier) return calculate_context(h);
        request(h,1);
        if(!r->origin_mode) native_game_image.page.c4.vars.view_side = (uint8_t)(4);
        native_game_image.page.c4.vars.context_smooth = (uint8_t)(1);
        output=(ContextActionOutput){.kind=CONTEXT_ACTION_VIEW_RECORD,.view_record=start_record_context(h)};break;
    case COMMAND_CONTEXT_CALCULATION: return calculate_context(h);
    case COMMAND_MAP:
        if(((uint8_t)native_game_image.page.c4.vars.context_state)) break;
        request(h,0);
        if(((uint8_t)native_game_image.page.c4.vars.pause_a)) {
            middle=native_game_image.page.c4.vars.selector_origin[1];

            long_value(h,((uint8_t *)&native_game_image.page.c4.vars.context_map_middle_cache),middle);
            native_game_image.page.c4.vars.context_smooth = (uint8_t)(1);
            output=(ContextActionOutput){.kind=CONTEXT_ACTION_VIEW_RECORD,.view_record=start_record_context(h)};break;
        }
        event=release_voices(r,h,CONTEXT_COMMAND_MAP_VOICES);
        middle=native_game_image.page.c4.vars.context_map_middle_cache;

        long_value(h,((uint8_t *)&native_game_image.page.c4.vars.selector_origin),0x10c00000);
        long_value(h,SELECTOR_ORIGIN_MIDDLE,middle);
        long_value(h,SELECTOR_ORIGIN_THIRD,0x11400000);

        long_value(h,((uint8_t *)((uint8_t *)&native_game_image.page.c4.vars.origin_negated_companion)),0);
        long_value(h,((uint8_t *)((uint8_t *)((uint8_t *)&native_game_image.page.c4.vars.origin_negated_companion) + 4)),0u-middle);
        long_value(h,((uint8_t *)((uint8_t *)((uint8_t *)&native_game_image.page.c4.vars.origin_negated_companion) + 8)),0);
        long_value(h,((uint8_t *)&native_game_image.page.c4.vars.origin_smoothed_delta),0);
        long_value(h,((uint8_t *)&native_game_image.page.c4.vars.origin_auxiliary_delta),0);
        long_value(h,((uint8_t *)((uint8_t *)&native_game_image.page.c4.vars.origin_auxiliary_delta_04)),0);
        native_game_image.page.c4.vars.view_pan = (uint16_t)(0x1c20); native_game_image.page.c4.vars.view_rotate = (uint16_t)(0);
        native_game_image.page.c4.vars.context_started = (uint8_t)(0); native_game_image.page.c4.vars.context_smooth = (uint8_t)(1); native_game_image.page.c4.vars.pause_a = (uint8_t)(1);
        if(!((uint8_t)native_game_image.page.c4.vars.context_select)) output=(ContextActionOutput){.kind=CONTEXT_ACTION_VIEW_RECORD,
            .view_record=copy_record_angle(h)};
        else {
            native_game_image.page.c4.vars.line_last_row = (uint16_t)(0xb3);
            output=(ContextActionOutput){.kind=CONTEXT_ACTION_MAP_ORIGIN_X,
                .map_origin_x=(int32_t)(0u-(0x10c00000u&0x3fffffu))};
        }
        break;
    case COMMAND_CONTEXT_REQUEST:
        if((int8_t)((uint8_t)native_game_image.page.c4.vars.context_state)<0) break;
        if(((uint8_t)native_game_image.page.c4.vars.post_input_event)) {
            native_game_image.page.c4.vars.fire_state = (uint8_t)(0xfe);
            native_game_image.page.c4.vars.post_input_event = (uint8_t)(((uint8_t)native_game_image.page.c4.vars.post_input_event)?0:1); break;
        }
        event=release_voices(r,h,CONTEXT_COMMAND_REQUEST_VOICES);
        if(!((uint8_t)native_game_image.page.c4.vars.recorder_mode)) {
            cursor=native_game_image.page.c4.vars.recorder_cursor;
            if((int32_t)(intptr_t)cursor>0 && ((uint8_t)native_game_image.page.c4.vars.schedule_blocked)) {
                unsigned i;

                for(i=0;i<4;++i) {
                    cursor[i] = 0xff;
                }
            }
        }
        native_game_image.page.c4.vars.post_input_event = (uint8_t)(0xff); break;
    default: abort();
    }
    return (ContextCommandExecution){event,output};
}
