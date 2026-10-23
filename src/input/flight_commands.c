/* Aircraft controls and requests in the shared C1B126-C1C23C action body. */
#include "input/flight_commands.h"
#include "game/globals.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <stdlib.h>
#include "game/game_image.h"
#include "game/stream.h"

static uint8_t test_byte(const FlightCommandHooks *h,const uint8_t *address) {
    uint8_t value=*address;
     return value;
}
static void store_byte(const FlightCommandHooks *h,uint8_t *address,uint8_t value) {
    *address = value;
}
static void store_word(const FlightCommandHooks *h,uint8_t *address,uint16_t value) {
    *(GameWord *)address = value;
}
static uint8_t request_bit(const FlightCommandHooks *h,uint8_t *address,unsigned bit) {
    uint8_t old=*address;
    *address=(uint8_t)(old|(1u<<bit));
     return old;
}
static int test_bit(const FlightCommandHooks *h,const uint8_t *address,unsigned bit) {
    uint8_t value=*address&(1u<<bit);
     return value!=0;
}
static int compare_byte(const FlightCommandHooks *h,const uint8_t *address,uint8_t limit) {
    uint8_t value=*address;

    return (int8_t)value-(int8_t)limit;
}
/* The event word the sound children read (the shared argument the original kept at the call's frame). */
static uint32_t swap_event(uint32_t event,uint32_t *child_event) {
    event=(event<<16)|(event>>16);
    *child_event=event; return event;
}
static uint32_t sound_word(uint32_t event,uint16_t sound,uint32_t *child_event) {
    event=(event&0xffff0000u)|sound;
    *child_event=(*child_event&0xffff0000u)|sound; return event;
}

int is_flight_command(enum CommandAction action) {
    switch(action) {
    case COMMAND_SPACE: case COMMAND_SPACE_RELEASE: case COMMAND_EJECT:
    case COMMAND_NEXT_TARGET: case COMMAND_RADAR_RANGE: case COMMAND_INFO_PAGE:
    case COMMAND_HUD: case COMMAND_Y_DOWN: case COMMAND_Y_UP: case COMMAND_Y_RELEASE:
    case COMMAND_X_RIGHT: case COMMAND_X_LEFT: case COMMAND_X_RELEASE:
    case COMMAND_TRIM_A: case COMMAND_TRIM_B: case COMMAND_TRIM_RELEASE:
    case COMMAND_THROTTLE_UP: case COMMAND_THROTTLE_DOWN: case COMMAND_THROTTLE_RELEASE:
    case COMMAND_THROTTLE_MODE: case COMMAND_HOOK: case COMMAND_WEAPON_MODE:
    case COMMAND_GEAR: case COMMAND_TARGET: case COMMAND_FLARE: case COMMAND_CHAFF:
    case COMMAND_ECM: case COMMAND_SIGN_INPUT: return 1;
    default: return 0;
    }
}

static FlightCommandExecution countermeasure(const CommandRequest *request,int16_t carried,
                              const FlightCommandHooks *h,int flare) {
    uint8_t *count=((flare) ? (uint8_t *)((uint8_t *)&native_game_image.page.c4.vars.mission_level_b) : (uint8_t *)((uint8_t *)&native_game_image.page.c4.vars.mission_level_a));
    uint8_t old,value;
    uint32_t event=request->raw_event,child_event=event;
    FlightCommandResult result;
    request_bit(h,(&native_game_image.page.c4.vars.u599A.bytes[1]),flare?1:2);
    old=*count; value=(uint8_t)(old-1); *count=value;
    const int deployed=(int8_t)old>1;

    /* BLE follows the subtraction flags, including overflow for $80-1;
     * comparing the wrapped result as a signed byte would choose wrongly. */
    if(deployed) {
        store_byte(h,((flare) ? (uint8_t *)((uint8_t *)&native_game_image.page.c4.vars.command_flare_timer) : (uint8_t *)((uint8_t *)&native_game_image.page.c4.vars.command_chaff_timer)),0x1e);
        carried=(int16_t)event;
        event=sound_word(event,flare?0x4026:0x4028,&child_event);
        store_byte(h,((uint8_t *)&native_game_image.page.c4.vars.mission_flags_a),flare?2:1);
    } else {
        store_byte(h,count,0);
        event=sound_word(event,flare?0x4027:0x4029,&child_event);
    }
    result=h->consume(h->context,flare?FLIGHT_FLARE_SOUND:FLIGHT_CHAFF_SOUND,child_event,carried);
    /* Even the empty-count path restores the carried word. The sound child
     * owns its returned value; it need not preserve the incoming word. */
    event=(result.event&0xffff0000u)|(uint16_t)result.carried_event_word;

    const FlightActionOutput output=deployed
        ?(FlightActionOutput){.kind=FLIGHT_ACTION_COUNTERMEASURE_EVENT,
            .countermeasure_event=(uint16_t)result.carried_event_word}
        :result.output;
    return (FlightCommandExecution){event,output,carried,deployed};
}

uint32_t execute_flight_command(const CommandRequest *r,int16_t carried,
                               const FlightCommandHooks *h) {
    return execute_flight_command_result(r,carried,h).event;
}
FlightCommandExecution execute_flight_command_result(const CommandRequest *r,int16_t carried,
                               const FlightCommandHooks *h) {
    uint32_t event=r->raw_event,child_event=event;
    FlightActionOutput output={0};
    uint8_t value,old,input;
    uint16_t word;
    ControlRecord *record;
    if(!h || !h->consume || !is_flight_command(r->action)) abort();
    switch(r->action) {
    case COMMAND_EJECT:
        output.kind=FLIGHT_ACTION_PRESERVE;

        if(!r->modifier || test_byte(h,((uint8_t *)&native_game_image.page.c4.vars.post_input_event))) break;
        store_byte(h,((uint8_t *)&native_game_image.page.c4.vars.bar_redraws_e),8);

        {
            const FlightCommandResult child=h->consume(h->context,FLIGHT_EJECT_TOGGLE,child_event,carried);
            event=child.event;output=child.output;
        }
        request_bit(h,((uint8_t *)&native_game_image.page.c4.vars.u599A.event_flag_byte),5);
        store_byte(h,((uint8_t *)&native_game_image.page.c4.vars.command_block_flags),(uint8_t)(native_game_image.page.c4.vars.command_block_flags|0x0a));
        break;
    case COMMAND_NEXT_TARGET:
        output.kind=FLIGHT_ACTION_PRESERVE; /* C33186 preserves this output. */
        event=h->consume(h->context,FLIGHT_NEXT_TARGET,child_event,carried).event;
        request_bit(h,((uint8_t *)&native_game_image.page.c4.vars.u599A.event_flag_byte),7);
        store_byte(h,((uint8_t *)&native_game_image.page.c4.vars.command_next_target_flag),1); break;
    case COMMAND_RADAR_RANGE:
        event=h->consume(h->context,FLIGHT_RADAR_RANGE,child_event,carried).event;
        request_bit(h,((uint8_t *)&native_game_image.page.c4.vars.u599A.event_flag_byte),6);
        record = control_record_at((int32_t)native_game_image.page.c4.vars.view_record);

        value=record->f63;
        value&=0x0f;

        if(value==9) value=13;
        else {

            value=value==11?9:11;
        }

        output=(FlightActionOutput){.kind=FLIGHT_ACTION_RADAR_RANGE,.radar_range=value};
        store_byte(h,(uint8_t *)record+0x63,(uint8_t)(record->f63&0xf0));
        store_byte(h,(uint8_t *)record+0x63,(uint8_t)(record->f63|value));
        store_byte(h,((uint8_t *)&native_game_image.page.c4.vars.scale_redraws),3); break;
    case COMMAND_SPACE:
        output.kind=FLIGHT_ACTION_PRESERVE;

        if(!r->modifier) {
            const FlightCommandResult child=h->consume(h->context,FLIGHT_SPACE_PRESS,child_event,carried);
            event=child.event;output=child.output;
        }
        break;
    case COMMAND_SPACE_RELEASE:
        output.kind=FLIGHT_ACTION_PRESERVE; /* C08394 changes only memory. */
        event=h->consume(h->context,FLIGHT_SPACE_RELEASE,child_event,carried).event; break;
    case COMMAND_INFO_PAGE:
        output.kind=FLIGHT_ACTION_PRESERVE; /* C1B236-C1B260 use the event only. */
        word=native_game_image.page.c4.vars.info_page;
         ++word;

        if((int16_t)word>3) { word=1; event=1;  }
        word|=0x8000;
        event=(event&0xffff0000u)|word;
        store_word(h,((uint8_t *)&native_game_image.page.c4.vars.info_page),word); store_byte(h,((uint8_t *)&native_game_image.page.c4.vars.info_request),5);
        store_byte(h,((uint8_t *)&native_game_image.page.c4.vars.info_redraws),2); break;
    case COMMAND_HUD:
        value=native_game_image.page.c4.vars.post_input_expired;
         ++value;

        if((int8_t)value>1) { value=0;  }
        store_byte(h,((uint8_t *)&native_game_image.page.c4.vars.post_input_expired),value);
        output=(FlightActionOutput){.kind=FLIGHT_ACTION_HUD_MODE,.hud_mode=value}; break;
    case COMMAND_Y_DOWN: output.kind=FLIGHT_ACTION_PRESERVE;event=h->consume(h->context,FLIGHT_Y_DOWN,child_event,carried).event; break;
    case COMMAND_Y_UP: output.kind=FLIGHT_ACTION_PRESERVE;event=h->consume(h->context,FLIGHT_Y_UP,child_event,carried).event; break;
    case COMMAND_Y_RELEASE: output.kind=FLIGHT_ACTION_PRESERVE;event=h->consume(h->context,FLIGHT_Y_RELEASE,child_event,carried).event; break;
    case COMMAND_X_RIGHT: output.kind=FLIGHT_ACTION_PRESERVE;event=h->consume(h->context,FLIGHT_X_RIGHT,child_event,carried).event; break;
    case COMMAND_X_LEFT: output.kind=FLIGHT_ACTION_PRESERVE;event=h->consume(h->context,FLIGHT_X_LEFT,child_event,carried).event; break;
    case COMMAND_X_RELEASE: output.kind=FLIGHT_ACTION_PRESERVE;event=h->consume(h->context,FLIGHT_X_RELEASE,child_event,carried).event; break;
    case COMMAND_TRIM_A: case COMMAND_TRIM_B: case COMMAND_TRIM_RELEASE:
    case COMMAND_THROTTLE_UP: case COMMAND_THROTTLE_DOWN: case COMMAND_THROTTLE_RELEASE:
        output.kind=FLIGHT_ACTION_PRESERVE; /* C1B58E-C1B5D8 and C1B602. */
        if(r->action==COMMAND_TRIM_A || r->action==COMMAND_TRIM_B || r->action==COMMAND_TRIM_RELEASE) {
            input=r->action==COMMAND_TRIM_A?0x80:r->action==COMMAND_TRIM_B?0x40:0;

            value=native_game_image.page.c4.vars.player_stick;
            value&=0x3f;
            value|=input;
            store_byte(h,((uint8_t *)&native_game_image.page.c4.vars.player_stick),value); store_byte(h,((uint8_t *)&native_game_image.page.c4.vars.command_trim_input),input);
        } else {
            input=r->action==COMMAND_THROTTLE_UP?1:r->action==COMMAND_THROTTLE_DOWN?2:0;

            value=native_game_image.page.c4.vars.player_stick;
            value&=0xfc;
            value|=input;
            store_byte(h,((uint8_t *)&native_game_image.page.c4.vars.player_stick),value);
            event=h->consume(h->context,FLIGHT_THROTTLE_RELEASE,child_event,carried).event;
        }
        break;
    case COMMAND_THROTTLE_MODE:
        output.kind=FLIGHT_ACTION_PRESERVE; /* C1B602/C33186 and memory toggles. */
        event=h->consume(h->context,FLIGHT_THROTTLE_MODE_RELEASE,child_event,carried).event;
        event=h->consume(h->context,FLIGHT_THROTTLE_MODE,child_event,carried).event;
        request_bit(h,(&native_game_image.page.c4.vars.u599A.bytes[1]),0); store_byte(h,((uint8_t *)&native_game_image.page.c4.vars.bar_redraws_b),3);
        store_word(h,((uint8_t *)&native_game_image.page.c4.vars.control_records),player_record()->u00.s00.u00.head^0x0800); break;
    case COMMAND_HOOK:
        output.kind=FLIGHT_ACTION_PRESERVE; /* C25704 changes D0, preserves D4. */
        request_bit(h,((uint8_t *)&native_game_image.page.c4.vars.u599A.event_flag_byte),1);
        if(compare_byte(h,((uint8_t *)((uint8_t *)&native_game_image.records.control[0].f62)),0x11)) break;
        event=h->consume(h->context,FLIGHT_HOOK,child_event,carried).event;
        store_word(h,((uint8_t *)((uint8_t *)&native_game_image.records.control[0].u00.s00.u02.s02.f02b)),player_record()->u00.s00.u02.f02w^0x8000);
        old=native_game_image.page.c4.vars.script_count; native_game_image.page.c4.vars.script_count = old^0x80;

        store_byte(h,((uint8_t *)&native_game_image.page.c4.vars.bar_redraws_d),3);
        event=swap_event(event,&child_event);
        if(test_bit(h,((uint8_t *)((uint8_t *)&native_game_image.records.control[0].u00.s00.u02.s02.f02b)),7)) event=sound_word(event,0x4023,&child_event);
        event=h->consume(h->context,FLIGHT_HOOK_SOUND,child_event,carried).event;
        event=swap_event(event,&child_event); break;
    case COMMAND_WEAPON_MODE:
        output.kind=FLIGHT_ACTION_PRESERVE; /* Enable/message arms assign no output. */
        if(!compare_byte(h,((uint8_t *)&native_game_image.page.c4.vars.mode_select),2)) goto enable_weapon;
        if(!compare_byte(h,((uint8_t *)&native_game_image.page.c4.vars.mode_select),0x7d)) {
            if((int8_t)test_byte(h,((uint8_t *)&native_game_image.page.c4.vars.command_status_byte))<0) goto enable_weapon;
            event=swap_event(event,&child_event); event=sound_word(event,0x401f,&child_event);
            event=h->consume(h->context,FLIGHT_WEAPON_SOUND,child_event,carried).event;
            event=swap_event(event,&child_event); break;
        }
        event=h->consume(h->context,FLIGHT_WEAPON_MODE,child_event,carried).event;
        value=native_game_image.page.c4.vars.command_block_flags;
        value&=0x0f;
        output=(FlightActionOutput){.kind=FLIGHT_ACTION_WEAPON_BLOCK,.weapon_block=value};
        if(value) break;
        request_bit(h,((uint8_t *)&native_game_image.page.c4.vars.u599A.event_flag_byte),4);
        value=player_record()->f63;
        value&=0xf0;

        /* C1BBE0/C1BBE4 uses SUBI's signed overflow flags. $80-$10 is
         * negative before byte wrapping, so it also selects mode $30. */
        const int decreased=(int8_t)value-0x10;
        value=(uint8_t)decreased;
        if(decreased<0) { value=0x30;  }
        output=(FlightActionOutput){.kind=FLIGHT_ACTION_WEAPON_MODE,.weapon_mode=value};
        store_byte(h,((uint8_t *)((uint8_t *)&native_game_image.records.control[0].f63)),player_record()->f63&0x0f);
        store_byte(h,((uint8_t *)((uint8_t *)&native_game_image.records.control[0].f63)),(uint8_t)(player_record()->f63|value));
        store_byte(h,((uint8_t *)&native_game_image.page.c4.vars.stores_redraws),3); store_byte(h,((uint8_t *)&native_game_image.page.c4.vars.weapon_redraws),3);
        store_byte(h,((uint8_t *)&native_game_image.page.c4.vars.shoot_cue),0); break;
    enable_weapon:
        event=h->consume(h->context,FLIGHT_WEAPON_ENABLE,child_event,carried).event;
        request_bit(h,((uint8_t *)((uint8_t *)&native_game_image.records.control[0].u00.s00.u02.s02.f02b)),3); break;
    case COMMAND_GEAR:
        output.kind=FLIGHT_ACTION_PRESERVE;
        request_bit(h,((uint8_t *)&native_game_image.page.c4.vars.u599A.event_flag_byte),0);
        if(!test_bit(h,((uint8_t *)((uint8_t *)&native_game_image.records.control[0].u00.s00.u02.s02.f03)),7)) {
            old=native_game_image.page.c4.vars.command_block_flags; native_game_image.page.c4.vars.command_block_flags = old^0x80;

            event=native_game_image.page.c4.vars.u5B58.command_gear_gate;
            event&=0x40;
            output=(FlightActionOutput){.kind=FLIGHT_ACTION_GEAR_GATE,.gear_gate=event};
            if(event) { store_byte(h,((uint8_t *)&native_game_image.page.c4.vars.command_gear_message),0x83); event=r->raw_event; break; }
            event=r->raw_event;
        }
        event=h->consume(h->context,FLIGHT_GEAR,child_event,carried).event; break;
    case COMMAND_TARGET:
        output.kind=FLIGHT_ACTION_PRESERVE; /* Tone and target bit update only. */
        if(!compare_byte(h,((uint8_t *)&native_game_image.page.c4.vars.mode_select),0x7d)) {
            event=h->consume(h->context,FLIGHT_TARGET,child_event,carried).event;
            store_word(h,((uint8_t *)((uint8_t *)&native_game_image.records.control[4].u00.s00.u02.s02.f02b)),((uint16_t)native_game_image.records.control[4].u00.s00.u02.f02w)^0x1000);
        }
        break;
    case COMMAND_FLARE:
        output.kind=FLIGHT_ACTION_PRESERVE;

        if(!r->modifier) return countermeasure(r,carried,h,1);
        if(compare_byte(h,((uint8_t *)&native_game_image.page.c4.vars.mode_select),6)) break;
        word=native_game_image.page.c4.vars.mission_counter;
        if(word) break;
        if(test_bit(h,((uint8_t *)((uint8_t *)&native_game_image.records.control[1].u00.s00.u00.s00.flags)),6) && test_bit(h,((uint8_t *)((uint8_t *)&native_game_image.records.control[2].u00.s00.u00.s00.flags)),6) &&
           test_bit(h,((uint8_t *)((uint8_t *)&native_game_image.records.control[3].u00.s00.u00.s00.flags)),6)) break;
        store_byte(h,((uint8_t *)&native_game_image.page.c4.vars.command_block_flags),native_game_image.page.c4.vars.command_block_flags|0x0f);

        {
            const FlightCommandResult child=h->consume(h->context,FLIGHT_FLARE_SPAWN,child_event,carried);
            event=child.event;output=child.output;
        }
        event=(event&0xffff0000u)|(r->raw_event&0xffffu);
         break;
    case COMMAND_CHAFF: return countermeasure(r,carried,h,0);
    case COMMAND_ECM:
        output.kind=FLIGHT_ACTION_PRESERVE; /* Tone and C1C214's memory toggle. */
        request_bit(h,(&native_game_image.page.c4.vars.u599A.bytes[1]),3); store_byte(h,((uint8_t *)&native_game_image.page.c4.vars.bar_redraws_c),3);
        event=h->consume(h->context,FLIGHT_ECM,child_event,carried).event;

        value=test_byte(h,((uint8_t *)&native_game_image.page.c4.vars.player_flags_g))?0:1; store_byte(h,((uint8_t *)&native_game_image.page.c4.vars.player_flags_g),value); break;
    case COMMAND_SIGN_INPUT:
        output.kind=FLIGHT_ACTION_PRESERVE; /* C1C224 writes only SEQUENCE_PHASE. */
        store_byte(h,((uint8_t *)&native_game_image.page.c4.vars.sequence_phase),r->modifier?0xff:1); break;
    default: abort();
    }
    return (FlightCommandExecution){event,output,carried,0};
}
