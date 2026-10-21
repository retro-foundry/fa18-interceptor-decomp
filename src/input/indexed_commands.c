/* C1BC50-C1BEE4: indexed controls, function-key levels and scene modes.
 * C1BEE4's sealed unconditional branch goes straight to queue publication. */
#include "input/indexed_commands.h"
#include "game/globals.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <stdlib.h>
#include "game/game_image.h"
#include "game/stream.h"

#define INDEXED_MODE_REQUEST 0xc45792u
#define INDEXED_ENABLE_SELECTION 0xc45849u

static uint8_t test(const IndexedCommandHooks *h,gaddr address) {
    uint8_t value=GAME_BYTE(address); return value;
}
static void byte(const IndexedCommandHooks *h,gaddr address,uint8_t value) {
    GAME_BYTE(address) = value;
}
static void word(const IndexedCommandHooks *h,gaddr address,uint16_t value) {
    GAME_WORD(address) = value;
}
static int compare(const IndexedCommandHooks *h,int16_t index,int16_t limit) {

    return (int)index-limit;
}
static int compare_byte(const IndexedCommandHooks *h,uint8_t value,uint8_t limit) {
return (int8_t)value-(int8_t)limit;
}
static int16_t select_byte(const IndexedCommandHooks *h,int16_t index,uint8_t value) {
return (int16_t)(((uint16_t)index&0xff00u)|value);
}
static int16_t select_constant(const IndexedCommandHooks *h,int16_t value) {
return value;
}
static int16_t add_index(const IndexedCommandHooks *h,int16_t index,int16_t amount) {

    return (int16_t)((uint16_t)index+(uint16_t)amount);
}
int is_indexed_command(enum CommandAction action) {
    return action==COMMAND_LOW_INDEX || action==COMMAND_FUNCTION_LEVEL || action==COMMAND_INDEXED;
}

uint32_t execute_indexed_command(const CommandRequest *r,int16_t index,const IndexedCommandHooks *h) {
    return execute_indexed_command_result(r,index,h).event;
}
static IndexedCommandExecution selection_result(uint32_t event,int16_t selection) {
    return (IndexedCommandExecution){event,{.kind=INDEXED_ACTION_SELECTION,.selection=selection}};
}
IndexedCommandExecution execute_indexed_command_result(const CommandRequest *r,int16_t index,const IndexedCommandHooks *h) {
    uint32_t event=r->raw_event;
    uint8_t value,level,twice;
    uint16_t entry,offset;
    gaddr table;
    if(!h || !h->mode_changed || !is_indexed_command(r->action)) abort();
    if(r->action==COMMAND_FUNCTION_LEVEL) {

        if((int16_t)event>0x59) goto throttle_level;
        if(((uint8_t)native_game_image.page.c4.vars.mode_select) && !test(h,KEY_STATE+1)) goto throttle_level;
        index=(int16_t)event;
        index=add_index(h,index,-0x50); index=add_index(h,index,10);
    } else if(r->action==COMMAND_LOW_INDEX) {
        index=(int16_t)event;
        index=add_index(h,index,-1);
    } else index=r->index;
    if(((uint8_t)native_game_image.page.c4.vars.command_enable_gate)) {
        if(compare(h,index,0)<0 || compare(h,index,1)>0) return selection_result(event,index);
        index=select_byte(h,index,index==1?0x10:0x11);
        native_game_image.page.c4.vars.postflight_failure_input = (uint8_t)((uint8_t)index); native_game_image.page.c4.vars.command_enable_gate = (uint8_t)(0); return selection_result(event,index);
    }
    if(!((uint8_t)native_game_image.page.c4.vars.command_mode_gate)) {
        if(compare(h,index,0)<0 || compare(h,index,8)>0) return selection_result(event,index);
        index=add_index(h,index,1); native_game_image.page.c4.vars.command_mode_gate = (uint8_t)((uint8_t)index); return selection_result(event,index);
    }
    if(((uint8_t)native_game_image.page.c4.vars.mode_select)) goto select_pose;
    if(compare_byte(h,(uint8_t)index,0)<0) return selection_result(event,index);

    if(!(uint8_t)index) {
        uint32_t playback;
        native_game_image.page.c4.vars.menu_table_action = (uint8_t)(1);
        playback=native_game_image.page.c4.vars.playback_bytes;
        if(!playback) return selection_result(event,index);
        index=select_constant(h,0x7f); goto store_mode;
    }
    if(!compare_byte(h,(uint8_t)index,1)) {

        if(r->modifier) native_game_image.page.c4.vars.menu_table_action = (uint8_t)(2);
        goto store_mode;
    }
    if(!compare_byte(h,(uint8_t)index,2)) goto store_mode;
    if(!compare_byte(h,(uint8_t)index,3)) { index=select_constant(h,0x7d); goto store_mode; }
    if(!compare_byte(h,(uint8_t)index,4)) { index=select_constant(h,9); goto store_mode; }
    if(!compare_byte(h,(uint8_t)index,5)) { index=select_constant(h,-1); goto store_mode; }
    if(!compare_byte(h,(uint8_t)index,7)) { index=select_constant(h,-2); goto store_mode; }
    table=native_game_image.page.c1.vars.mode_table;
    const gaddr table_ref_addr = table;
    entry=((uint16_t)((int16_t)stream_word(table_ref_addr)));
    if(!entry) return selection_result(h->mode_changed(h->context),index);
    if(!compare_byte(h,(uint8_t)index,6)) {
        native_game_image.page.c4.vars.menu_table_action = (uint8_t)(1);
        level=((uint8_t)stream_byte((table_ref_addr) + 6u));
++level;
        index=(int16_t)(((uint16_t)index&0xff00u)|level);
        if(compare_byte(h,level,3)<0 || compare_byte(h,level,8)>0) index=select_constant(h,3);
        goto store_mode;
    }

    index=(int16_t)(((uint16_t)index&0xff00u)|(uint8_t)((uint8_t)index-10));
    if(compare_byte(h,(uint8_t)index,0)<0 || compare_byte(h,(uint8_t)index,5)>0) return selection_result(event,index);

    index=(int16_t)(((uint16_t)index&0xff00u)|(uint8_t)((uint8_t)index+1));

    index=(int16_t)(((uint16_t)index&0xff00u)|(uint8_t)((uint8_t)index+2));
    if(!compare_byte(h,(uint8_t)index,3)) goto store_mode;
    table+=0x12; index=(int8_t)index;

    if(!test(h,table+(gaddr)(int32_t)index-1)) return selection_result(event,index);
store_mode:
    native_game_image.page.c4.vars.mode_select = (uint8_t)((uint8_t)index); return selection_result(h->mode_changed(h->context),index);

select_pose:
    value=native_game_image.page.c4.vars.u58CC.s58CC.cockpit_flags_byte;
    if(value&8) {
        value=native_game_image.page.c4.vars.recorder_mode;
        if(!value) goto increment_and_queue;

        if(value!=2) return selection_result(event,index);
    increment_and_queue:
        index=add_index(h,index,1); return selection_result(event,index);
    }
    table=SCENE_POSE_TABLE;
    offset=(uint16_t)((int16_t)(int8_t)index*16);

    for(entry=0;;entry=(uint16_t)(entry+16)) {
        int16_t pose=(*(GameWord *)(GAME_PTR(uint8_t, table) + ((int32_t)(int16_t)entry)));

        if(pose<0) {

            if(pose==-1) return selection_result(event,index);
            break;
        }

        if((int16_t)offset<=(int16_t)entry) break;

    }
    native_game_image.page.c4.vars.scene_pose_entry = (uint8_t)((uint8_t)index);
    if((int8_t)((uint8_t)native_game_image.page.c4.vars.context_state)<0 || ((uint8_t)native_game_image.page.c4.vars.context_gate)) return selection_result(event,index);

    native_game_image.page.c4.vars.context_smooth = (uint8_t)(((uint8_t)native_game_image.page.c4.vars.context_smooth)?0:1); return selection_result(event,index);

throttle_level:
    value=native_game_image.page.c4.vars.recorder_mode;
    if((int8_t)value>0) return (IndexedCommandExecution){event,{.kind=INDEXED_ACTION_PRESERVE}};


    if(value==0xfd) {
        const int16_t previous=index;
        index=add_index(h,index,-0x50); index=add_index(h,index,11);
        return (IndexedCommandExecution){event,{.kind=INDEXED_ACTION_RECORDER_LEVEL_CHANGE,
            .recorder_level_change=(int16_t)((uint16_t)index-(uint16_t)previous)}};
    }

    if(value || ((uint8_t)native_game_image.page.c4.vars.post_input_event)) return (IndexedCommandExecution){event,{.kind=INDEXED_ACTION_PRESERVE}};
    index=(int16_t)event;
    index=add_index(h,index,-0x4f);
    if(!compare(h,index,1)) {
        value=((uint8_t)native_game_image.page.c4.vars.function_key_level);
        if(!value) {
            if(!compare_byte(h,CONTROL_RECORD(CONTROL_RECORDS)->f2B,0x0c)) {
                native_game_image.page.c4.vars.function_key_level = (uint8_t)(0xff); return selection_result(event,index);
            }
        }
        if(!compare_byte(h,native_game_image.page.c4.vars.function_key_level,0x0c)) {
            native_game_image.page.c4.vars.function_key_level = (uint8_t)(0xff); return selection_result(event,index);
        }
    }
    level=(uint8_t)index;
level=(uint8_t)(level+level);
    twice=level;
level=(uint8_t)(level+level);
level=(uint8_t)(level+twice);
level=(uint8_t)(level+level);
    if(compare_byte(h,level,0x78)>=0) {
++level;
    }
    native_game_image.page.c4.vars.function_key_level = (uint8_t)(level);
    if(!((uint8_t)native_game_image.page.c4.vars.player_ready)) return (IndexedCommandExecution){event,
        {.kind=INDEXED_ACTION_THROTTLE_LEVEL,.throttle_level=level}};
    index=(int8_t)level;
index=(int16_t)((uint16_t)index<<3);

    if(index>0x3c0) { index=0x3c0; }
    native_game_image.page.c4.vars.input_ticks[2] = (uint16_t)((uint16_t)index);
    native_game_image.page.c4.vars.control_accumulator_companion = (uint16_t)((uint16_t)index);
    return (IndexedCommandExecution){event,{.kind=INDEXED_ACTION_THROTTLE_ACCUMULATOR,
        .throttle_accumulator=index}};
}
