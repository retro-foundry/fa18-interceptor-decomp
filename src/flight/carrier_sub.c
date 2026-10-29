/* Optional destruction of the final mission's type-$21 surface record.
 * Original component contacts come from C266AE; missile hull contacts from
 * C26EBE. Neither contact changes the original aircraft completion counters. */
#include "flight/carrier_sub.h"
#include "flight/records.h"
#include "flight/simulation_time.h"
#include "game/frontend.h"
#include "game/game_image.h"
#include "game/messages.h"
#include "math/matrix.h"
#include "math/integer.h"
#include "render/projection.h"
#include "render/render_line.h"
#include <string.h>

enum { SUB_SLOT=NATIVE_CARRIER_SUB_SLOT, SUB_HITS=3, SINK_STEPS=90, SPARKS=192 };
static NativeCarrierSub *owner;
NativeCarrierSub *native_carrier_sub_bind(NativeCarrierSub *state) {
    NativeCarrierSub *previous=owner;owner=state;return previous;
}
void native_carrier_sub_reset(void) { if(owner) memset(owner,0,sizeof *owner); }
static int carrier_sub(const ControlRecord *record) {
    return native_game_image.mode_select==8 && record==&native_game_image.control[SUB_SLOT] && record->object_type==0x21;
}
int native_carrier_sub_removed(const ControlRecord *record) {
    return owner && owner->sunk && native_game_image.mode_select==8 && record==&native_game_image.control[SUB_SLOT];
}
int native_carrier_sub_hit(ControlRecord *target,const ControlRecord *attacker,unsigned damage) {
    if(!owner || !carrier_sub(target) || !(target->head&0x40u)) return 0;
    /* Cannon belongs to record zero. Player missiles occupy slots 1..3;
     * aircraft, rescue pods and enemy weapons cannot sink the submarine. */
    int player=attacker==&native_game_image.control[0];
    for(unsigned slot=1;slot<=3;++slot)
        if(attacker==&native_game_image.control[slot] && attacker->object_type<=1) player=1;
    if(!player) return 0;
    if(owner->sinking || owner->sunk) return 1;
    owner->hits=(uint16_t)(owner->hits+damage);
    if(owner->hits<SUB_HITS) return 1;
    owner->sinking=1;owner->age=0;
    memcpy(owner->position,target->position,sizeof owner->position);
    owner->heading=target->heading;
    /* Use the existing target message without C22ADE's aircraft expiry. */
    if(native_game_image.selected_record==SUB_SLOT*512u) {
        native_game_image.selected_record=0xffffu;
        native_game_image.warning_causes&=~0x4200u;
        post_message(0x4016);
    }
    return 1;
}
void native_carrier_sub_step(void) {
    if(!owner || !owner->sinking || native_game_image.post_input_event) return;
    ControlRecord *record=&native_game_image.control[SUB_SLOT];
    if(!carrier_sub(record)) return;
    owner->age=(uint16_t)(owner->age+native_simulation_delta(&owner->age,256));
    if(owner->age>=SINK_STEPS*256) {
        owner->age=SINK_STEPS*256;owner->sinking=0;owner->sunk=1;
        record->head&=(uint16_t)~0x40u;
        native_game_image.update_mask=0xff;
        return;
    }
    native_record_pose_position(record,owner->position[0],
        owner->position[1]-(int32_t)owner->age*6,owner->position[2]);
    set_record_orientation(record,(uint16_t)(owner->age/32),owner->heading,(uint16_t)(owner->age/64));
    native_game_image.update_mask|=0x0b;
}

/* Fixed particle seeds keep extra presentation draws from consuming the
 * game's random stream or advancing the effect. All storage is upfront. */
static uint32_t seed(unsigned index) {
    uint32_t value=(index+1u)*0x9e3779b9u;
    value^=value>>16;value*=0x85ebca6bu;return value^(value>>13);
}
static uint16_t spark_colour(const NativeFrontend *game,unsigned phase) {
    const unsigned colours[]={0xfff,0xff3,0xf90,0xf30};
    unsigned best=0,distance=~0u,target=colours[phase];
    for(unsigned i=0;i<16;++i) {
        unsigned colour=game->palette[i];int sum=0;
        for(unsigned shift=0;shift<=8;shift+=4) {
            int difference=(int)((colour>>shift)&15)-(int)((target>>shift)&15);
            sum+=difference*difference;
        }
        if((unsigned)sum<distance) {distance=(unsigned)sum;best=i;}
    }
    return (uint16_t)best;
}
static int project_spark(const int32_t world[3],int16_t screen[2]) {
    int32_t relative[3]={
        world[0]-(int32_t)native_game_image.grid_origin_x*16384+(int16_t)native_game_image.projection_words[0],
        world[1]+native_game_image.projection_y,
        world[2]-(int32_t)native_game_image.grid_origin_z*16384+(int16_t)native_game_image.projection_words[2]};
    int32_t view[3];
    for(unsigned row=0;row<3;++row) {
        int64_t value=0;
        for(unsigned axis=0;axis<3;++axis) {
#ifdef FA18_AMIGA
            value+=(int64_t)native_mulu64_words((uint64_t)(int64_t)relative[axis],
                (uint64_t)(int64_t)native_game_image.view_angle_matrix.m[row][axis]);
#else
            value+=(int64_t)relative[axis]*native_game_image.view_angle_matrix.m[row][axis];
#endif
        }
        /* Only the low result long survives the arithmetic shift. Its top
         * byte comes from the wide high word, including for negative values. */
        view[row]=(int32_t)(((uint32_t)value>>8)|(native_u64_high((uint64_t)value)<<24));
    }
    while(view[0]>16383 || view[0]<-16383 || view[1]>16383 || view[1]<-16383 || view[2]>16383 || view[2]<-16383)
        for(unsigned axis=0;axis<3;++axis) view[axis]>>=1;
    if(view[2]<=0 || !project_view_point((int16_t)view[0],(int16_t)view[1],(int16_t)view[2])) return 0;
    screen[0]=native_game_image.projected_pair.x;screen[1]=native_game_image.projected_pair.y;return 1;
}
void native_carrier_sub_draw(const NativeFrontend *game) {
    const NativeCarrierSub *state=&game->carrier_sub;
    if(!game->enhanced || game->flight_cadence.external || native_game_image.mode_select!=8 || !state->sinking) return;
    const uint32_t saved_style=native_game_image.line_style;
    const uint32_t saved_complement=native_game_image.poly_complement;
    const uint16_t saved_colour=native_game_image.current_colour;
    const ScreenPair saved_pair=native_game_image.projected_pair;
    uint16_t colours[4];for(unsigned i=0;i<4;++i) colours[i]=spark_colour(game,i);
    Matrix3 rotation;rotation_matrix(0,state->heading,0,&rotation);
    reset_line_style();native_game_image.poly_complement=0;
    for(unsigned i=0;i<SPARKS;++i) {
        uint32_t bits=seed(i);
        int start=(int)(bits%18)*256,age=(int)state->age-start;
        if(age<0) continue;
        start+=age/(18*256)*(18*256);age%=18*256;
        if(start>65*256 || age>14*256) continue;
        /* Each burst starts on the hull at its emission time. Already
         * emitted sparks keep their ballistic motion as the hull descends. */
        int32_t local[3]={(int32_t)((bits>>8)%181)-90,50-start*6/256,(int32_t)((bits>>17)%1201)-600};
        int32_t velocity[3]={(int32_t)((bits>>3)%41)-20,30+(int32_t)((bits>>12)%35),(int32_t)((bits>>22)%41)-20};
        int16_t ends[2][2];int visible=1;
        for(unsigned end=0;end<2;++end) {
            int t=age-(int)end*256;if(t<0) t=0;
            int32_t point[3],offset[3]={local[0]+velocity[0]*t/256,local[1]+velocity[1]*t/256-3*t*t/65536,local[2]+velocity[2]*t/256};
            for(unsigned axis=0;axis<3;++axis) {
                int32_t value=0;
                for(unsigned k=0;k<3;++k) value+=rotation.m[axis][k]*offset[k];
                point[axis]=(state->position[axis]>>8)+(value>>14);
            }
            if(point[1]<0) {visible=0;break;}
            if(!project_spark(point,ends[end])) {visible=0;break;}
        }
        if(visible) {
            native_game_image.current_colour=colours[(unsigned)age*3/(14*256)];
            draw_line(ends[0][0],ends[0][1],ends[1][0],ends[1][1]);
        }
    }
    native_game_image.line_style=saved_style;native_game_image.current_colour=saved_colour;
    native_game_image.poly_complement=saved_complement;
    native_game_image.projected_pair=saved_pair;
}
