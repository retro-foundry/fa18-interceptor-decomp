/* Complete selected-record heading and original decimal rounding, C25070. */
#include "flight/target_heading.h"
#include "game/globals.h"
#include "math/matrix.h"
#include "cockpit/numbers.h"
#include "flight/tracking.h"
#include "flight/record_layouts.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include "game/game_image.h"

static void observe(const MenuHeadingHooks *h,enum MenuHeadingPhase phase,uint32_t value,gaddr address) {
    if(h && h->observe) h->observe(h->context,phase,value,address);
}
static uint8_t decimal_sum(uint8_t source,uint8_t value,unsigned *carry) {
    unsigned sum=(source&15u)+(value&15u)+*carry;
    if(sum>9) sum+=6;
    sum+=(source&0xf0u)+(value&0xf0u); *carry=sum>0x99u;
    if(*carry) sum-=0xa0u;
    return (uint8_t)sum;
}
int refresh_menu_heading(const MenuHeadingHooks *h) {
    gaddr item=native_game_image.page.c4.vars.post_input_record_list,record=0,text=POST_INPUT_HEADING_TEXT;
    gaddr digit_address=DISPLAY_VALUE_BCD+2,step=POSTFLIGHT_BCD_STEP;
    uint8_t type,digit,source,value; uint16_t index,heading;
    uint32_t point[3],player_x,player_z,dividend,quotient,packed;
    unsigned carry=0,i;
    observe(h,MH_LIST_START,item,0);
    for(;;) {
        uint16_t state=((uint16_t)GAME_REF(ZoneEntry, item)->f00); observe(h,MH_LIST_TEST,state,0);
        if((int16_t)state<0) { observe(h,MH_NOT_FOUND,0xffffffffu,0); return -1; }
        index=GAME_REF(ZoneEntry, item)->f04; item+=10; observe(h,MH_RECORD_OFFSET,index,0);
        record=CONTROL_RECORDS+(gaddr)(int32_t)(int16_t)(uint16_t)(index<<9);
        type=CONTROL_RECORD(record)->f62; observe(h,MH_TYPE,type,0); observe(h,MH_TYPE_COMPARE,type,0x15);
        if(type==0x15) continue;
        type&=0xf0u; observe(h,MH_TYPE_MASK,type,0); observe(h,MH_TYPE_COMPARE,type,0x10);
        if(type!=0x10) continue;
        value=CONTROL_RECORD(record)->u00.s00.u00.s00.flags; observe(h,MH_RECORD_FLAG,value,0);
        if(value&0x40u) break;
    }
    observe(h,MH_RECORD_SELECTED,record,0); observe(h,MH_WORLD_INPUT,0,0);
    if(h && h->world) h->world(h->context,record,point);
    else {
        int32_t native_point[3]; local_to_world(record,record+RECORD_INVERSE,0,0,0x1f4,native_point);
        for(i=0;i<3;++i) point[i]=(uint32_t)native_point[i];
    }
    player_x=CONTROL_RECORD(CONTROL_RECORDS)->u14.position_x; player_z=CONTROL_RECORD(CONTROL_RECORDS)->position_z;
    observe(h,MH_DIRECTION,player_x,player_z);
    if(h && h->track) h->track(h->context,(uint32_t)((int32_t)(point[0]-player_x)>>8),(uint32_t)((int32_t)(point[2]-player_z)>>8));
    else {
        int32_t elevation=0,azimuth=0;
        track_direction(&elevation,&azimuth,(int32_t)(point[0]-player_x)>>8,0,(int32_t)(point[2]-player_z)>>8,-1);
    }
    heading=native_game_image.page.c4.vars.tracked_heading; observe(h,MH_DIVIDE,heading,0);
    dividend=(uint32_t)(int32_t)(int16_t)heading; quotient=dividend/0x50u;
    native_game_image.page.c4.vars.display_value = (uint32_t)(int32_t)(int16_t)(quotient<=0xffffu?quotient:dividend);
    if(h && h->pack) h->pack(h->context); else pack_display_value();
    packed=native_game_image.page.c4.vars.u5B22.display_value_bcd; observe(h,MH_PACKED,packed,0);
    value=(uint8_t)(native_game_image.page.c4.vars.u5B22.s5B22.u5B24.s5B24.display_value_bcd_03&0xf0u); native_game_image.page.c4.vars.u5B22.s5B22.u5B24.s5B24.display_value_bcd_03 = value;
    observe(h,MH_NIBBLE_CLEAR,value,0);
    digit=(uint8_t)(packed&15u); observe(h,MH_DIGIT_MASK,digit,0); observe(h,MH_DIGIT_COMPARE,digit,5);
    if(digit>=5) {
        digit_address+=2; native_game_image.page.c4.vars.postflight_bcd_tick = 10; observe(h,MH_ROUND_BEGIN,digit,0);
        for(i=0;i<2;++i) {
            source=GAME_REF(Shape_b0, --step)->b0; value=GAME_REF(Shape_b0, --digit_address)->b0;
            observe(h,MH_DECIMAL,((uint32_t)source<<8)|value,0);
            GAME_REF(Shape_b0, digit_address)->b0 = decimal_sum(source,value,&carry);
        }
        packed=native_game_image.page.c4.vars.u5B22.display_value_bcd; observe(h,MH_ROUND_COMPARE,packed,0x360);
        if((int32_t)packed>=0x360) { native_game_image.page.c4.vars.u5B22.s5B22.u5B24.display_value_bcd_02 = 0; observe(h,MH_WORD_CLEAR,0,0); }
    }
    value=GAME_REF(Shape_b0, digit_address++)->b0; observe(h,MH_DIGIT_LOAD,value,1);
    digit=(uint8_t)(value&15u); observe(h,MH_DIGIT_MASK,digit,0);
    digit=(uint8_t)(digit+0x30); observe(h,MH_ASCII,0x30,0); GAME_REF(Shape_b0, text++)->b0 = digit; observe(h,MH_CHARACTER,digit,0);
    value=GAME_REF(Shape_b0, digit_address)->b0; observe(h,MH_DIGIT_LOAD,value,0);
    value>>=4; observe(h,MH_DIGIT_SHIFT,4,0); digit=(uint8_t)(value&15u); observe(h,MH_DIGIT_MASK,digit,0);
    digit=(uint8_t)(digit+0x30); observe(h,MH_ASCII,0x30,0); GAME_REF(Shape_b0, text++)->b0 = digit; observe(h,MH_CHARACTER,digit,0);
    value=GAME_REF(Shape_b0, digit_address)->b0; observe(h,MH_DIGIT_LOAD,value,0);
    digit=(uint8_t)(value&15u); observe(h,MH_DIGIT_MASK,digit,0);
    digit=(uint8_t)(digit+0x30); observe(h,MH_ASCII,0x30,0); GAME_REF(Shape_b0, text)->b0 = digit; observe(h,MH_CHARACTER,digit,0);
    observe(h,MH_COMPLETE,0,0); return 0;
}
int refresh_post_input_heading(void) { return refresh_menu_heading(NULL); }
