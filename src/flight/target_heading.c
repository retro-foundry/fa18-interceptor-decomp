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
    const ZoneEntry *item = ((ZoneEntry *)native_game_image.post_input_record_list);
    ControlRecord *record=NULL;
    uint8_t *text=POST_INPUT_HEADING_TEXT;
    uint8_t bcd[4];
    uint8_t type,digit,source,value; uint16_t index,heading;
    uint32_t point[3],player_x,player_z,dividend,quotient,packed;
    unsigned carry=0,i;

    for(;;) {
        if(item->f00<0) { return -1; }
        index=item->f04; ++item;
        record=(ControlRecord *)(((uint8_t *)&native_game_image.control[0])+(int32_t)(int16_t)(uint16_t)(index<<9));
        type=record->object_type; 
        if(type==0x15) continue;
        type&=0xf0u; 
        if(type!=0x10) continue;
        value=record->u00.s00.u00.s00.flags;
        if(value&0x40u) break;
    }

    if(h && h->world) h->world(h->context,record,point);
    else {
        int32_t native_point[3]; local_to_world(record,&record->inverse,0,0,0x1f4,native_point);
        for(i=0;i<3;++i) point[i]=(uint32_t)native_point[i];
    }
    player_x=player_record()->u14.position_x; player_z=player_record()->position_z;

    if(h && h->track) h->track(h->context,(uint32_t)((int32_t)(point[0]-player_x)>>8),(uint32_t)((int32_t)(point[2]-player_z)>>8));
    else {
        int32_t elevation=0,azimuth=0;
        track_direction(&elevation,&azimuth,(int32_t)(point[0]-player_x)>>8,0,(int32_t)(point[2]-player_z)>>8,-1);
    }
    heading=native_game_image.tracked_heading;
    dividend=(uint32_t)(int32_t)(int16_t)heading; quotient=dividend/0x50u;
    native_game_image.display_value = (uint32_t)(int32_t)(int16_t)(quotient<=0xffffu?quotient:dividend);
    if(h && h->pack) h->pack(h->context); else pack_display_value();
    packed=native_game_image.u5B22.display_value_bcd;
    for(i=0;i<4;++i) bcd[i]=(uint8_t)(packed>>(24-8*i));  /* the digits in display order, as the original reads them */
    bcd[3]&=0xf0u;

    digit=(uint8_t)(packed&15u);
    if(digit>=5) {
        native_game_image.postflight_bcd_tick = 10;
        for(i=0;i<2;++i) {
            source=(uint8_t)(native_game_image.postflight_bcd_tick>>(8*i)); value=bcd[3-i];
            bcd[3-i] = decimal_sum(source,value,&carry);
        }
        if(((uint32_t)bcd[0]<<24|(uint32_t)bcd[1]<<16|(uint32_t)bcd[2]<<8|bcd[3])>=0x360) bcd[2]=bcd[3]=0;
    }
    native_game_image.u5B22.display_value_bcd=(uint32_t)bcd[0]<<24|(uint32_t)bcd[1]<<16|(uint32_t)bcd[2]<<8|bcd[3];
    *text++ = (uint8_t)((bcd[2]&15u)+0x30);
    *text++ = (uint8_t)((bcd[3]>>4)+0x30);
    *text = (uint8_t)((bcd[3]&15u)+0x30);
return 0;
}
int refresh_post_input_heading(void) { return refresh_menu_heading(NULL); }
