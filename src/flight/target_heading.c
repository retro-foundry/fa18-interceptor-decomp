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

    for(;;) {
        uint16_t state=((uint16_t)GAME_REF(ZoneEntry, item)->f00);
        if((int16_t)state<0) { return -1; }
        index=GAME_REF(ZoneEntry, item)->f04; item+=10;
        record=CONTROL_RECORDS+(gaddr)(int32_t)(int16_t)(uint16_t)(index<<9);
        type=CONTROL_RECORD(record)->f62; 
        if(type==0x15) continue;
        type&=0xf0u; 
        if(type!=0x10) continue;
        value=CONTROL_RECORD(record)->u00.s00.u00.s00.flags;
        if(value&0x40u) break;
    }

    if(h && h->world) h->world(h->context,record,point);
    else {
        int32_t native_point[3]; local_to_world(record,record+RECORD_INVERSE,0,0,0x1f4,native_point);
        for(i=0;i<3;++i) point[i]=(uint32_t)native_point[i];
    }
    player_x=CONTROL_RECORD(CONTROL_RECORDS)->u14.position_x; player_z=CONTROL_RECORD(CONTROL_RECORDS)->position_z;

    if(h && h->track) h->track(h->context,(uint32_t)((int32_t)(point[0]-player_x)>>8),(uint32_t)((int32_t)(point[2]-player_z)>>8));
    else {
        int32_t elevation=0,azimuth=0;
        track_direction(&elevation,&azimuth,(int32_t)(point[0]-player_x)>>8,0,(int32_t)(point[2]-player_z)>>8,-1);
    }
    heading=native_game_image.page.c4.vars.tracked_heading;
    dividend=(uint32_t)(int32_t)(int16_t)heading; quotient=dividend/0x50u;
    native_game_image.page.c4.vars.display_value = (uint32_t)(int32_t)(int16_t)(quotient<=0xffffu?quotient:dividend);
    if(h && h->pack) h->pack(h->context); else pack_display_value();
    packed=native_game_image.page.c4.vars.u5B22.display_value_bcd;
    value=(uint8_t)(native_game_image.page.c4.vars.u5B22.s5B22.u5B24.s5B24.display_value_bcd_03&0xf0u); native_game_image.page.c4.vars.u5B22.s5B22.u5B24.s5B24.display_value_bcd_03 = value;

    digit=(uint8_t)(packed&15u); 
    if(digit>=5) {
        digit_address+=2; native_game_image.page.c4.vars.postflight_bcd_tick = 10;
        for(i=0;i<2;++i) {
            source=GAME_REF(Shape_b0, --step)->b0; value=GAME_REF(Shape_b0, --digit_address)->b0;

            GAME_REF(Shape_b0, digit_address)->b0 = decimal_sum(source,value,&carry);
        }
        packed=native_game_image.page.c4.vars.u5B22.display_value_bcd;
        if((int32_t)packed>=0x360) { native_game_image.page.c4.vars.u5B22.s5B22.u5B24.display_value_bcd_02 = 0; }
    }
    value=GAME_REF(Shape_b0, digit_address++)->b0;
    digit=(uint8_t)(value&15u);
    digit=(uint8_t)(digit+0x30); GAME_REF(Shape_b0, text++)->b0 = digit;
    value=GAME_REF(Shape_b0, digit_address)->b0;
    value>>=4; digit=(uint8_t)(value&15u);
    digit=(uint8_t)(digit+0x30); GAME_REF(Shape_b0, text++)->b0 = digit;
    value=GAME_REF(Shape_b0, digit_address)->b0;
    digit=(uint8_t)(value&15u);
    digit=(uint8_t)(digit+0x30); GAME_REF(Shape_b0, text)->b0 = digit;
return 0;
}
int refresh_post_input_heading(void) { return refresh_menu_heading(NULL); }
