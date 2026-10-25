#include "math/integer.h"
/* Complete source history, zone exit, candidate scan and triangle consumers.
 * The original instructions and children, not a physics model, are authority. */
#include "flight/flight_geometry.h"
#include "flight/frame_layouts.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <stdlib.h>
#include "game/game_image.h"
#include "game/stream.h"
static GeometryState consume(const GeometryHooks *h,enum GeometryChild child) {
    if(h && h->consume) return h->consume(h->context,child); abort();
}
static GeometryState restored(const GeometryHooks *h,GeometryState w) {
    return h && h->restored?h->restored(h->context):w;
}
static uint32_t low_word(uint32_t old,uint16_t v) { return (old&0xffff0000u)|v; }
static uint32_t low_byte(uint32_t old,uint8_t v) { return (old&0xffffff00u)|v; }
static uint32_t sign_word(uint32_t v) { return (uint32_t)(int32_t)(int16_t)v; }
static uint32_t swapped(uint32_t v) { return (v<<16)|(v>>16); }
static uint32_t asr_long(uint32_t v,unsigned n) { n&=63; return (uint32_t)((int32_t)v>>(n<32?n:31)); }
static uint16_t asr_word(uint32_t v,unsigned n) { n&=63; return (uint16_t)((int16_t)v>>(n<16?n:15)); }
static uint8_t *indexed(const uint8_t *base,uint32_t offset) { return (uint8_t *)base+(int32_t)sign_word(offset); }
static int change_bit(const GeometryHooks *h, Shape_b0 *a, unsigned b, int set) {
    uint8_t old=a->b0; b&=7; a->b0 = set?(uint8_t)(old|(1u<<b)):(uint8_t)(old&~(1u<<b));
return (old&(1u<<b))!=0;
}
static int decrement(uint32_t *v,enum GeometryValue id,const GeometryHooks *h) {
    *v=low_word(*v,(uint16_t)(*v-1)); return (uint16_t)*v!=0xffff;
}
static void load_words(GeometryState *w,uint8_t *a,uint16_t mask,int advance,const GeometryHooks *h) {
    uint32_t *values[]={&w->primary,&w->detail,&w->x,&w->y,&w->z,&w->rate_x,&w->rate_y,&w->rate_z};
    unsigned i; const uint8_t *next=a;
    for(i=0;i<8;++i) if(mask&(1u<<i)) { *values[i]=sign_word(*(const uint16_t *)next); next+=2; }

    if(advance==2) w->geometry=(uint8_t *)next; else if(advance==4) w->table=(uint8_t *)next;
}
#define NEGB(f,id) do { w.f=low_byte(w.f,(uint8_t)(0u-w.f)); } while(0)

int advance_record_zone_exit(ZoneExitFrame *f,const GeometryHooks *h) {
    GeometryState w=f->work;
    if(f->phase==ZONE_AFTER_FAULT || f->phase==ZONE_COMPLETE) goto finished;
    if(f->phase==ZONE_AFTER_PLACE) { ((ControlRecord *)w.root)->view_link = (uint8_t)(255); goto finished; }
    int outside;
    w.root=((uint8_t *)(uintptr_t)(((uint8_t *)&native_game_image.control[0]))); w.primary=low_word(w.primary,(uint16_t)(native_game_image.u59B4.stream_mode)); w.primary=low_word(w.primary,(uint16_t)(w.primary<<(8))); w.primary=low_word(w.primary,(uint16_t)(w.primary+(uint16_t)(w.primary)));
    if(!(uint16_t)w.primary) goto finished;
    w.root=indexed(w.root,w.primary); w.rate_x=low_byte(w.rate_x,(uint8_t)(((ControlRecord *)w.root)->object_type)); w.rate_x=low_byte(w.rate_x,(uint8_t)(w.rate_x&(240))); 
    if((uint8_t)w.rate_x!=16) goto finished; if(((ControlRecord *)w.root)->u04.s04.u04.s04.kind==8) goto finished;
    w.primary=low_byte(w.primary,(uint8_t)(((ControlRecord *)w.root)->zone)); if((int8_t)w.primary<0) goto finished;
    { int32_t zone=(int8_t)w.primary-1; w.primary=low_byte(w.primary,(uint8_t)(w.primary-1)); if(zone<0) { native_game_image.error_code = 30; f->work=w; f->phase=ZONE_AFTER_FAULT; return 0; } }
    w.primary=low_word(w.primary,(uint16_t)(int16_t)(int8_t)w.primary); w.primary=low_word(w.primary,(uint16_t)(w.primary+(uint16_t)(w.primary))); w.primary=low_word(w.primary,(uint16_t)(w.primary+(uint16_t)(w.primary)));
    w.rate_x=low_word(w.rate_x,(uint16_t)(((ControlRecord *)w.root)->u04.s04.u06.s06.u06.cell_x)); w.rate_y=low_word(w.rate_y,(uint16_t)(((ControlRecord *)w.root)->u04.s04.u06.s06.u08.cell_z));
    w.scene=indexed(((uint8_t *)&native_game_image.u9720.zone_areas),w.primary); w.scene=((uint8_t *)(uintptr_t)(((ControlRecord *)w.scene)->u00.f00l)); load_words(&w,w.scene,0x1e,-1,h); w.scene+=8;
    outside=(int16_t)w.rate_x<(int16_t)w.detail;
    if(!outside) { outside=(int16_t)w.rate_x>(int16_t)w.x; }
    if(!outside) { outside=(int16_t)w.rate_y<(int16_t)w.y; }
    if(!outside) { outside=(int16_t)w.rate_y>(int16_t)w.z; }
    if(!outside) { if(((ControlRecord *)w.root)->f7A!=5) goto finished; }
    w.primary=low_word(w.primary,(uint16_t)(*(const GameWord *)w.scene)); w.scene+=2;
    { int32_t count=(int16_t)w.primary-1; w.primary=low_word(w.primary,(uint16_t)(w.primary-1)); if(count<0) goto finished; }
    do {
        w.scene+=4; w.detail=low_word(w.detail,(uint16_t)(*(const GameWord *)w.scene)); w.scene+=2;
        w.x=low_word(w.x,(uint16_t)(*(const GameWord *)w.scene)); w.scene+=4;
        w.table=((uint8_t *)(uintptr_t)(((uint8_t *)&native_game_image.view_parameter_table))); w.table=indexed(w.table,view_parameter_word((int16_t)w.x));
        load_words(&w,w.table,0x7c,4,h); w.detail=low_word(w.detail,(uint16_t)(w.detail&(127))); 
        if((uint16_t)w.detail!=native_game_image.u59B4.stream_mode) continue;
        if(!outside) goto finished;
        
        if(((ControlRecord *)w.root)->f7A==3) ((ControlRecord *)w.root)->f7A = 5;
        else { if(((ControlRecord *)w.root)->f7A==4) ((ControlRecord *)w.root)->f7A = 5; }
        ((ControlRecord *)w.root)->u00.s00.u00.head &= (uint16_t)(0xfffe); f->work=w; f->phase=ZONE_AFTER_PLACE; return 0;
    } while(decrement(&w.primary,FG_PRIMARY,h));
finished:
    f->work=w; f->phase=ZONE_COMPLETE; return 1;
}

