/* Complete flight-record actions: C230E8..C23A24 and C257EC..C25862.
 * Shared exits are named state operations; all consumers remain original. */
#include "flight/flight_record_actions.h"
#include "game/globals.h"
#include "flight/frame_layouts.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <stdlib.h>
#include "game/game_image.h"
#include "game/stream.h"
static void initialized(const FlightActionHooks *h,gaddr record) {
    if(h && h->initialized) h->initialized(h->context,record);
}
static FlightActionState consume(const FlightActionHooks *h,enum FlightActionChild child) {
    if(h && h->consume) return h->consume(h->context,child);
    abort();
}
static FlightActionState consume_input(const FlightActionHooks *h,enum FlightActionChild child,FlightActionState w) {
    if(h && h->consume_values) return h->consume_values(h->context,child,w);
    return consume(h,child);
}
static uint32_t word_half(uint32_t old,uint16_t v) { return (old&0xffff0000u)|v; }
static uint32_t byte_half(uint32_t old,uint8_t v) { return (old&0xffffff00u)|v; }
static uint32_t extended_word(uint32_t v) { return (uint32_t)(int32_t)(int16_t)v; }
static uint32_t asr(uint32_t v,unsigned count) { count&=63u; return (uint32_t)((int32_t)v>>(count<32?count:31)); }
static uint32_t swapped(uint32_t v) { return (v<<16)|(v>>16); }
static void byte(const FlightActionHooks *h,uint8_t *a,uint8_t v) { *a = v; }
static int test_byte(const FlightActionHooks *h,const uint8_t *a) { return *a!=0; }
static uint8_t bit_change(const FlightActionHooks *h,uint8_t *a,unsigned bit,int set) {
    uint8_t old=*a; *a=(uint8_t)(set?(uint8_t)(old|(1u<<bit)):(uint8_t)(old&~(1u<<bit)));
return old;
}
static void increment_word(const FlightActionHooks *h,uint16_t *a) { *a = (uint16_t)(*a+1); }
static void copy_record(FlightActionState *w,const FlightActionHooks *h) {
    uint32_t last=0; unsigned i;
    for(i=0;i<41;++i) { last=GAME_PTR(LongTable, w->source)->l[i]; (*(GameLong *)(((uint8_t *)w->record) + (4*i)) = (last)); }
    w->coefficients=w->source+164; w->copy=CONTROL_ADDR(w->record)+164; w->primary=0xffff;

}
#define B(field,id,v) do { w.field=byte_half(w.field,(uint8_t)(v)); } while(0)
#define W(field,id,v) do { w.field=word_half(w.field,(uint16_t)(v)); } while(0)
#define L(field,id,v) do { w.field=(uint32_t)(v); } while(0)
#define P(field,id,v) do { w.field=(gaddr)(v); } while(0)
#define AW(field,id,v) do { uint16_t n_=(uint16_t)(v); w.field=word_half(w.field,(uint16_t)(w.field+n_)); } while(0)
#define AB(field,id,v) do { uint8_t n_=(uint8_t)(v); w.field=byte_half(w.field,(uint8_t)(w.field+n_)); } while(0)
#define EW(field,id) do { w.field=word_half(w.field,(uint16_t)(int16_t)(int8_t)w.field); } while(0)
#define EL(field,id) do { w.field=extended_word(w.field); } while(0)
#define ASW(field,id,n) do { w.field=word_half(w.field,(uint16_t)((int16_t)w.field>>(n))); } while(0)
#define ASL(field,id,n) do { w.field=asr(w.field,n); } while(0)
#define ALW(field,id,n) do { w.field=word_half(w.field,(uint16_t)(w.field<<(n))); } while(0)
#define CWORD(a,b) ((void)0)
#define CBYTE(a,b) ((void)0)
#define CLONG(a,b) ((void)0)
int select_flight_record_action(FlightActionState w,int allow_release,const FlightActionHooks *h) {
    uint8_t code;
    if((native_game_image.page.c4.vars.context_record != 0)) goto no_action;
    P(source,FA_SOURCE,0xc46184u); B(primary,FA_PRIMARY,CONTROL_RECORD(w.source)->f7C);
    if(allow_release) B(selector,FA_SELECTOR,w.primary);
    w.primary=byte_half(w.primary,w.primary&15); code=(uint8_t)w.primary;
    if(allow_release) {
        CBYTE(code,14);
        if((int8_t)code>=14) { w.selector=byte_half(w.selector,w.selector&0xf0); byte(h,GAME_PTR(uint8_t,w.source+124),(uint8_t)w.selector); consume_input(h,FA_RELEASE_ACTION,w); goto action_done; }
    }
    CBYTE(code,9);
    if(code==9 && !(native_game_image.page.c4.vars.context_select != 0)) { consume_input(h,FA_ACTION_SOUND,w); goto no_action; }
    CBYTE(code,1);
    if(code==1) { native_game_image.page.c4.vars.selection_active_02 = (uint8_t)(0x3f); native_game_image.page.c4.vars.selection_active_01 = (uint8_t)(0x78); native_game_image.page.c4.vars.fire_record_pending_01 = (uint8_t)(255); goto no_action; }
    CBYTE(code,3); if(code!=3) goto no_action;
    consume_input(h,FA_MANOEUVRE_ACTION,w);
action_done:
    L(primary,FA_PRIMARY,1); return 1;
no_action:
    L(primary,FA_PRIMARY,0); return 0;
}
void queue_flight_record_action_sound(const FlightActionHooks *h) {
consume(h,FA_SOUND_MESSAGE);
}
static void play_flight_record_stream(FlightActionState w,const FlightActionHooks *h) {
    ControlRecord *saved_record; uint8_t old;
    if((native_game_image.page.c4.vars.post_input_event != 0) || !((w.record->u00.s00.u02.s02.f02b & (1u << 0)) != 0)) return;
    CBYTE(native_game_image.page.c4.vars.mode_select,2); if(native_game_image.page.c4.vars.mode_select!=2) goto choose_stream;
    if(!(native_game_image.page.c4.vars.text_always != 0)) return;
    old=bit_change(h,(uint8_t *)CONTROL_RECORD(CONTROL_RECORDS)+2,3,0); if(!(old&8)) goto choose_stream;
    saved_record = w.record; w.record->u00.s00.u00.head = (uint16_t)(0); w=consume_input(h,FA_RESET_STREAM_RECORD,w);
w.record= saved_record; w.record->u00.s00.u02.s02.f02b |= (uint8_t)(1u << 0); (w.record->f2B = 0x60); w=consume_input(h,FA_BEGIN_STREAM,w);
    P(stream,FA_STREAM,0xc2366au); B(primary,FA_PRIMARY,native_game_image.page.c4.vars.player_phase_01); EW(primary,FA_PRIMARY); ALW(primary,FA_PRIMARY,3); goto read_stream;
choose_stream:
    P(stream,FA_STREAM,0xc2366au); B(primary,FA_PRIMARY,native_game_image.page.c4.vars.player_phase_01); EW(primary,FA_PRIMARY); ALW(primary,FA_PRIMARY,3);
    if((int16_t)w.primary>0) goto read_stream;
    CBYTE(native_game_image.page.c4.vars.mode_select,2); if(native_game_image.page.c4.vars.mode_select!=2) goto read_stream;
    (w.record->f2B = 0x60); native_game_image.page.c4.vars.fire_state = (uint8_t)(0xfe); L(primary,FA_PRIMARY,(*(GameLong *)((uint8_t *)&GAME_PTR(Shape_b0_l0_l4, w.stream)->l4 + ((uint32_t)(int32_t)(int16_t)w.primary))));
    if(!w.primary) return; if((int32_t)w.primary<0) goto stream_end;
    CWORD(native_game_image.page.c4.vars.menu_return_word,20); if(((int16_t)native_game_image.page.c4.vars.menu_return_word)>20) goto stream_end; goto read_command;
read_stream:
    L(primary,FA_PRIMARY,(*(GameLong *)((uint8_t *)&GAME_PTR(Shape_b0_l0_l4, w.stream)->l4 + ((uint32_t)(int32_t)(int16_t)w.primary)))); if(!w.primary) return; if((int32_t)w.primary<0) goto negative_stream;
read_command:
    P(stream,FA_STREAM,w.primary); P(stream,FA_STREAM,((uint32_t)stream_long(w.stream))); P(stream,FA_STREAM,w.stream+2); P(coefficients,FA_COEFFICIENTS,0xc4fda2u);
    const gaddr coefficients_ref_addr = w.coefficients;
    P(stream,FA_STREAM,w.stream+(uint32_t)(int32_t)((int16_t)stream_word(coefficients_ref_addr))); B(primary,FA_PRIMARY,((uint8_t)stream_byte(w.stream))); if((int8_t)w.primary<0) goto stream_end;
    w.record->u00.s00.u02.s02.f02b &= (uint8_t)~(1u << 3); (w.record->controls = (uint8_t)w.primary); increment_word(h,GAME_PTR(uint16_t,w.coefficients)); CWORD(((uint16_t)((int16_t)stream_word(coefficients_ref_addr))),0x1fd);
    if(((int16_t)stream_word(coefficients_ref_addr))<0x1fd) return; W(primary,FA_PRIMARY,29); consume_input(h,FA_STREAM_LIMIT_MESSAGE,w); w.record->u00.s00.u02.s02.f02b &= (uint8_t)~(1u << 0); return;
negative_stream:
    if(!(native_game_image.page.c4.vars.menu_return_word != 0)) { w.record->u00.s00.u02.s02.f02b &= (uint8_t)~(1u << 3); (w.record->u04.s04.u04.s04.kind = (uint8_t)w.primary); native_game_image.page.c4.vars.menu_return_word = (uint16_t)(1); return; }
    if((w.record->u04.s04.u04.s04.kind != 0)) return; (w.record->controls = w.record->controls&0xc3);
stream_end:
    CBYTE(native_game_image.page.c4.vars.mode_select,2); if(native_game_image.page.c4.vars.mode_select==2) goto begin_next;
    old=bit_change(h,(uint8_t *)w.record+2,3,0); if(old&8) goto begin_next;
    { uint8_t pending=native_game_image.page.c4.vars.command_status_byte; if((int8_t)pending<0) return; }
    native_game_image.page.c4.vars.command_status_byte = (uint8_t)(255); B(primary,FA_PRIMARY,native_game_image.page.c4.vars.player_phase_01); AB(primary,FA_PRIMARY,1); CBYTE(w.primary,7);
    if((int8_t)w.primary>7) B(primary,FA_PRIMARY,1); EW(primary,FA_PRIMARY); ALW(primary,FA_PRIMARY,3);
    P(copy,FA_COPY,0xc23622u); W(primary,FA_PRIMARY,((uint16_t)*(GameWord *)(GAME_PTR(uint8_t, w.copy) + ((uint32_t)(int32_t)(int16_t)w.primary)))); consume_input(h,FA_STREAM_END_MESSAGE,w); return;
begin_next:
    native_game_image.page.c4.vars.command_status_byte = (uint8_t)(0); CBYTE(native_game_image.page.c4.vars.player_phase_01,7);
    if(((int8_t)native_game_image.page.c4.vars.player_phase_01)>=7) {
        saved_record = w.record; w.record->u00.s00.u00.head = (uint16_t)(0); w=consume_input(h,FA_RESET_NEXT_RECORD,w);
w.record= saved_record; w.record->u00.s00.u02.s02.f02b |= (uint8_t)(1u << 0); (w.record->f2B = 0x60);
    }
    w=consume_input(h,FA_NEXT_STREAM,w); goto choose_stream;
}
void advance_flight_record_stream(FlightActionState w,const FlightActionHooks *h) {
    CBYTE(native_game_image.page.c4.vars.mode_select,125);
    if(native_game_image.page.c4.vars.mode_select==125 && !((w.record->u00.s00.u02.s02.f02b & (1u << 0)) != 0)) {
        (w.record->u04.s04.u04.s04.kind = 0); if(!(native_game_image.page.c4.vars.player_stick_09 != 0)) return; w.record->u00.s00.u02.s02.f02b |= (uint8_t)(1u << 0); native_game_image.page.c4.vars.menu_return_word = (uint16_t)(0);
    }
    play_flight_record_stream(w,h);
}
void advance_flight_record_control(FlightActionState w,const FlightActionHooks *h) {
    uint8_t saved_class,code,old;
    W(primary,FA_PRIMARY,w.record->u56.s56.f56w); W(selector,FA_SELECTOR,w.primary); ASW(selector,FA_SELECTOR,3); AW(primary,FA_PRIMARY,w.selector); AW(primary,FA_PRIMARY,native_game_image.page.c4.vars.load_trim); ASW(primary,FA_PRIMARY,3);
    if((int16_t)w.primary<0) { w.primary=word_half(w.primary,(uint16_t)(0u-w.primary)); }
    CWORD(w.primary,78);
    if((int16_t)w.primary>=78) { if(!test_byte(h,&native_game_image.page.c4.vars.magnitude_alert_latch)) { byte(h,&native_game_image.page.c4.vars.magnitude_alert_latch,1); L(primary,FA_PRIMARY,8); w=consume_input(h,FA_MAGNITUDE_ALERT,w); } }
    else byte(h,&native_game_image.page.c4.vars.magnitude_alert_latch,0);
    CBYTE(native_game_image.page.c4.vars.mode_select,125);
    if(native_game_image.page.c4.vars.mode_select==125) {
        old=bit_change(h,(uint8_t *)w.record+2,3,0);
        if(old&8) {
            B(primary,FA_PRIMARY,native_game_image.page.c4.vars.player_phase_01); CBYTE(native_game_image.page.c4.vars.command_status_byte,255);
            if(native_game_image.page.c4.vars.command_status_byte!=255) { AB(primary,FA_PRIMARY,1); CBYTE(w.primary,7); if((int8_t)w.primary>7) B(primary,FA_PRIMARY,1); }
            native_game_image.page.c4.vars.player_phase_01 = (uint8_t)((uint8_t)w.primary); AB(primary,FA_PRIMARY,1); CBYTE(w.primary,7); if((int8_t)w.primary>7) B(primary,FA_PRIMARY,1);
            EW(primary,FA_PRIMARY); ALW(primary,FA_PRIMARY,3); P(copy,FA_COPY,0xc23622u); W(primary,FA_PRIMARY,((uint16_t)*(GameWord *)(GAME_PTR(uint8_t, w.copy) + ((uint32_t)(int32_t)(int16_t)w.primary)))); w=consume_input(h,FA_CLONE_MESSAGE,w);
            native_game_image.page.c4.vars.command_status_byte = (uint8_t)(0xfe); saved_class=w.record->f63; B(selector,FA_SELECTOR,saved_class); copy_record(&w,h); (w.record->f63 = saved_class);
            (w.record->f5E = 0); (w.record->f62 = 17); w.record->u00.s00.u02.s02.f02b &= (uint8_t)~(1u << 0); (w.record->u04.s04.u04.s04.kind = 0); (w.record->controls = 0);
            L(x,FA_X,9); L(y,FA_Y,1); W(z,FA_Z,0xff9f); w=consume_input(h,FA_CLONE_PROJECTION,w);
            (w.record->u14.position_x = w.primary); (w.record->position_y = w.selector); (w.record->position_z = w.detail);
            L(x,FA_X,w.primary); L(y,FA_Y,w.detail); ASL(x,FA_X,8); ASL(y,FA_Y,8);
            w.x=word_half(w.x,w.x&0x3fff); w.y=word_half(w.y,w.y&0x3fff);
            w.primary=swapped(w.primary); w.detail=swapped(w.detail); ASW(primary,FA_PRIMARY,6); ASW(detail,FA_DETAIL,6);
            w.record->u04.s04.u06.s06.u06.cell_x = (uint16_t)w.primary; w.record->u04.s04.u06.s06.u08.cell_z = (uint16_t)w.detail; w.record->u0A.s0A.x_fraction = (uint16_t)w.x; w.record->z_fraction = (uint16_t)w.y;
            ASL(selector,FA_SELECTOR,8); (w.record->height = w.selector); native_game_image.page.c4.vars.update_mask = (uint8_t)(255);
            initialized(h,CONTROL_ADDR(w.record));
        }
    }
    code=native_game_image.page.c4.vars.command_status_byte_02; if((int8_t)code<0) return;
    if((native_game_image.page.c4.vars.post_input_event != 0)) return;
    /* C2334E BNE and C23350 BEQ consume the same TST result. The sealed
     * entry always takes the latter here. The append arm is separately kept
     * above and proved as an internal segment, without fabricating an entry. */
    play_flight_record_stream(w,h);
}
void select_next_flight_record_stream(FlightActionState w,const FlightActionHooks *h) {
    B(primary,FA_PRIMARY,native_game_image.page.c4.vars.player_phase_01); AB(primary,FA_PRIMARY,1); CBYTE(w.primary,7); if((int8_t)w.primary>7) B(primary,FA_PRIMARY,1);
    native_game_image.page.c4.vars.player_phase_01 = (uint8_t)((uint8_t)w.primary); native_game_image.page.c4.vars.track_started = (uint8_t)(0); native_game_image.page.c4.vars.menu_return_word = (uint16_t)(0); (w.record->controls = 0);
    B(primary,FA_PRIMARY,native_game_image.page.c4.vars.player_phase_01); if((int8_t)w.primary<=0) L(primary,FA_PRIMARY,1); EW(primary,FA_PRIMARY); W(selector,FA_SELECTOR,w.primary);
    W(primary,FA_PRIMARY,native_game_image.page.c4.vars.u59B4.stream_mode); CWORD(w.primary,native_game_image.page.c4.vars.target_record);
    if((uint16_t)w.primary==native_game_image.page.c4.vars.target_record) { ALW(primary,FA_PRIMARY,3); P(copy,FA_COPY,0xc2366au); P(copy,FA_COPY,w.copy+(uint32_t)(int32_t)(int16_t)w.primary); L(primary,FA_PRIMARY,CONTROL_RECORD(w.copy)->u00.f00l); native_game_image.page.c4.vars.view_side = (uint8_t)((uint8_t)w.primary); }
    CBYTE(native_game_image.page.c4.vars.mode_select,2);
    if(native_game_image.page.c4.vars.mode_select==2 && (native_game_image.page.c4.vars.context_select != 0)) {
        w.primary=word_half(w.primary,(uint16_t)w.primary>>8); w.primary=byte_half(w.primary,w.primary&255);
        if((int8_t)w.primary<=0) L(primary,FA_PRIMARY,0xffffffffu); native_game_image.page.c4.vars.context_select = (uint8_t)((uint8_t)w.primary);
    }
    native_game_image.page.c4.vars.update_mask = (uint8_t)(255); CBYTE(w.selector,4);
    if((uint8_t)w.selector==4) { CLONG(((uint32_t)w.record->position_y),0x100000); if(w.record->position_y<=0x100000) { W(primary,FA_PRIMARY,53); goto message; } }
    P(copy,FA_COPY,0xc23622u); ALW(selector,FA_SELECTOR,3); W(primary,FA_PRIMARY,((uint16_t)*(GameWord *)((uint8_t *)&GAME_PTR(Shape_w0_l0_w2_and_4_more_1cff93, w.copy)->u00.s00.w2 + ((uint32_t)(int32_t)(int16_t)w.selector))));
message:
    consume_input(h,FA_NEXT_MESSAGE,w);
}
void apply_flight_record_action_motion(FlightActionState w,const FlightActionHooks *h) {
    uint32_t last;
    P(coefficients,FA_COEFFICIENTS,0xc22048u); P(coefficients,FA_COEFFICIENTS,w.coefficients+(uint32_t)(int32_t)(int16_t)w.primary); P(copy,FA_COPY,0xc22188u);
    W(x,FA_X,native_game_image.page.c4.vars.u59B4.stream_mode); AW(x,FA_X,w.x); AW(x,FA_X,w.x); W(y,FA_Y,w.x); AW(x,FA_X,w.x); AW(x,FA_X,w.x); AW(x,FA_X,w.y);
    P(copy,FA_COPY,w.copy+(uint32_t)(int32_t)(int16_t)w.x);
    const gaddr coefficients_ref_addr = w.coefficients;
    w.detail=((uint32_t)stream_long(coefficients_ref_addr)); w.x=((uint32_t)stream_long((coefficients_ref_addr) + 4u)); w.y=((uint32_t)stream_long((coefficients_ref_addr) + 8u)); w.z=((uint32_t)stream_long((coefficients_ref_addr) + 12u)); w.product_a=((uint32_t)stream_long((coefficients_ref_addr) + 16u));

    const gaddr copy_ref_addr = w.copy;
    stream_store_long(copy_ref_addr, (uint32_t)(w.detail)); stream_store_long((copy_ref_addr) + 4u, (uint32_t)(w.x)); stream_store_long((copy_ref_addr) + 8u, (uint32_t)(w.y)); stream_store_long((copy_ref_addr) + 12u, (uint32_t)(w.z)); stream_store_long((copy_ref_addr) + 16u, (uint32_t)(w.product_a));
    (w.record->u56.s56.f56w = 0); (w.record->u56.s56.f58 = 0); (w.record->f5A = 0); (w.record->f64 = 0); w.record->u00.s00.u02.s02.f03 &= (uint8_t)~(1u << 2);
    B(selector,FA_SELECTOR,w.record->f62); w.selector=byte_half(w.selector,w.selector&0xf0); CBYTE(w.selector,48);
    if((uint8_t)w.selector==48) { P(coefficients,FA_COEFFICIENTS,0xc23a26u); L(primary,FA_PRIMARY,0); CBYTE(w.record->f62,48); if(w.record->f62!=48) L(primary,FA_PRIMARY,1); }
    else {
        B(selector,FA_SELECTOR,CONTROL_RECORD(w.source)->f5F); B(detail,FA_DETAIL,w.selector); B(primary,FA_PRIMARY,CONTROL_RECORD(w.source)->f63); w.primary=byte_half(w.primary,w.primary&0xf0); CBYTE(w.primary,48);
        if((uint8_t)w.primary!=48) {
            w.selector=byte_half(w.selector,w.selector&0xf0); w.detail=byte_half(w.detail,w.detail&15);
            w.selector=byte_half(w.selector,(uint8_t)(w.selector-16)); B(primary,FA_PRIMARY,w.selector); w.primary=byte_half(w.primary,(uint8_t)w.primary>>4);
        } else {
            w.selector=byte_half(w.selector,w.selector&15); w.detail=byte_half(w.detail,w.detail&0xf0);
            w.selector=byte_half(w.selector,(uint8_t)(w.selector-1)); B(primary,FA_PRIMARY,w.selector); AB(primary,FA_PRIMARY,2);
        }
        w.selector=byte_half(w.selector,w.selector|w.detail); byte(h,GAME_PTR(uint8_t,w.source+95),(uint8_t)w.selector); native_game_image.page.c4.vars.stores_redraws = (uint8_t)(3); native_game_image.page.c4.vars.weapon_redraws = (uint8_t)(3);
        CBYTE(CONTROL_RECORD(w.source)->f62,16); P(coefficients,FA_COEFFICIENTS,CONTROL_RECORD(w.source)->f62==16?0xc23a32u:0xc23a56u);
    }
    EW(primary,FA_PRIMARY); AW(primary,FA_PRIMARY,w.primary); W(selector,FA_SELECTOR,w.primary); AW(selector,FA_SELECTOR,w.selector); AW(primary,FA_PRIMARY,w.selector);
    last=w.coefficients+(uint32_t)(int32_t)(int16_t)w.primary;
    Point3 *last_ref = GAME_PTR(Point3, last);
    w.x=extended_word(((uint16_t)last_ref->u00.s00.x)); w.y=extended_word(((uint16_t)last_ref->u00.s00.y)); w.z=extended_word(((uint16_t)last_ref->z));
    /* MOVEM.W sign-extends all coefficients and leaves CCR unchanged. */
    ((void)0);
#define MULT(field,id,offset) do { uint16_t operand=((uint16_t)*(GameWord *)((uint8_t *)&GAME_PTR(ControlRecord, w.source)->u00.s00.u00.head + ((offset)))); w.field=(uint32_t)((int32_t)(int16_t)w.field*(int32_t)(int16_t)operand); } while(0)
#define AL(field,id,v) do { uint32_t n_=(uint32_t)(v); w.field+=n_; } while(0)
    W(product_a,FA_PRODUCT_A,w.x); W(primary,FA_PRIMARY,w.y); W(product_b,FA_PRODUCT_B,w.z); MULT(product_a,FA_PRODUCT_A,146); MULT(primary,FA_PRIMARY,148); MULT(product_b,FA_PRODUCT_B,150); AL(primary,FA_PRIMARY,w.product_a); AL(primary,FA_PRIMARY,w.product_b);
    W(product_a,FA_PRODUCT_A,w.x); W(selector,FA_SELECTOR,w.y); W(product_b,FA_PRODUCT_B,w.z); MULT(product_a,FA_PRODUCT_A,152); MULT(selector,FA_SELECTOR,154); MULT(product_b,FA_PRODUCT_B,156); AL(selector,FA_SELECTOR,w.product_a); AL(selector,FA_SELECTOR,w.product_b);
    W(detail,FA_DETAIL,w.y); MULT(x,FA_X,158); MULT(detail,FA_DETAIL,160); MULT(z,FA_Z,162); AL(detail,FA_DETAIL,w.x); AL(detail,FA_DETAIL,w.z);
    ASL(primary,FA_PRIMARY,6); ASL(selector,FA_SELECTOR,6); ASL(detail,FA_DETAIL,6);
    last=w.record->u14.position_x; w.record->u14.position_x = last+w.primary;
    last=((uint32_t)w.record->position_y); w.record->position_y = last+w.selector;
    last=w.record->position_z; w.record->position_z = last+w.detail;
    W(primary,FA_PRIMARY,150); CBYTE(w.record->f62,0); if(w.record->f62!=0) W(primary,FA_PRIMARY,200); (w.record->f4C = (uint16_t)w.primary); (w.record->f26 = 20);
    w.record->u00.s00.u00.head = (uint16_t)(w.record->u00.s00.u00.head|0x10c0); w.record->u00.s00.u00.head = (uint16_t)(w.record->u00.s00.u00.head|0x100); w.record->u00.s00.u00.head = (uint16_t)(w.record->u00.s00.u00.head|2); (w.record->f76 = 0);
    W(primary,FA_PRIMARY,w.record->u00.s00.u02.f02w); w.primary=word_half(w.primary,w.primary&0x80); if((uint16_t)w.primary) (w.record->f42 = 0);
    (w.record->u00.s00.u02.f02w = w.record->u00.s00.u02.f02w&0xff7f); (w.record->u2C.s2C.view_a = 0xffff); native_game_image.page.c4.vars.update_mask = (uint8_t)(0x8c); (w.record->view_link = CONTROL_RECORD(w.source)->view_link);
    B(primary,FA_PRIMARY,w.record->f62); w.primary=byte_half(w.primary,w.primary&0xf0); CBYTE(w.primary,48);
    if((uint8_t)w.primary!=48) {
        initialized(h,CONTROL_ADDR(w.record));return;
    }
    W(z,FA_Z,CONTROL_RECORD(w.source)->f94); W(product_a,FA_PRODUCT_A,CONTROL_RECORD(w.source)->f9A); W(product_b,FA_PRODUCT_B,CONTROL_RECORD(w.source)->fA0); ASW(z,FA_Z,2); ASW(product_a,FA_PRODUCT_A,2); ASW(product_b,FA_PRODUCT_B,2);
    CBYTE(w.record->f62,48);
    if(w.record->f62!=48) { w.z=word_half(w.z,(uint16_t)(0u-w.z)); w.product_a=word_half(w.product_a,(uint16_t)(0u-w.product_a)); w.product_b=word_half(w.product_b,(uint16_t)(0u-w.product_b)); }
    W(primary,FA_PRIMARY,960); w=consume_input(h,FA_ACTION_NORMALISE,w);
    w.primary=((uint32_t)w.record->f3E); w.selector=w.record->f42; w.detail=w.record->f46;
    AL(z,FA_Z,w.primary); AL(product_a,FA_PRODUCT_A,w.selector); AL(product_b,FA_PRODUCT_B,w.detail);
    w.record->f3E = w.z; w.record->f42 = w.product_a; w.record->f46 = w.product_b; (w.record->f4C = 0xffec);
    initialized(h,CONTROL_ADDR(w.record));
#undef AL
#undef MULT
}
void initialise_flight_record_manoeuvre(FlightActionState w,const FlightActionHooks *h) {
    gaddr saved_record;
    gaddr saved_source;
    L(selector,FA_SELECTOR,CONTROL_ADDR(w.record)); w.selector-=0xc46184u; native_game_image.page.c4.vars.context_record = (uint16_t)((uint16_t)w.selector);
    if(!(native_game_image.page.c4.vars.context_select != 0)) { W(selector,FA_SELECTOR,native_game_image.page.c4.vars.u59B4.stream_mode); w=consume_input(h,FA_REFRESH_ACTION_VIEW,w); }
    copy_record(&w,h); w.record->u00.s00.u00.s00.f00b &= (uint8_t)~(1u << 7); (w.record->f62 = 48); W(primary,FA_PRIMARY,0xe10); W(detail,FA_DETAIL,0x3840); W(y,FA_Y,0x3840); P(coefficients,FA_COEFFICIENTS,CONTROL_ADDR(w.record)+128);
    saved_record=CONTROL_ADDR(w.record); saved_source=w.source; w=consume_input(h,FA_ACTION_ROTATION,w);
    w.record->u66.s66.f66w = (uint16_t)w.y; w.record->u66.s66.f68 = (uint16_t)w.z; w.record->f6A = (uint16_t)w.product_a;
    w=consume_input(h,FA_ACTION_MATRIX,w); w.record= CONTROL_RECORD(saved_record); w.source=saved_source;
    W(primary,FA_PRIMARY,40); apply_flight_record_action_motion(w,h);
}
void initialise_flight_record_release(FlightActionState w,const FlightActionHooks *h) {
    L(selector,FA_SELECTOR,CONTROL_ADDR(w.record)); w.selector-=0xc46184u; native_game_image.page.c4.vars.mission_counter = (uint16_t)((uint16_t)w.selector);
    copy_record(&w,h); w.record->u00.s00.u00.s00.f00b &= (uint8_t)~(1u << 7); (w.record->f62 = 49); W(primary,FA_PRIMARY,220); apply_flight_record_action_motion(w,h);
}
static void try_record_action(FlightActionState w,const FlightActionHooks *h,int primary) {
    uint32_t mask; uint8_t kind;
    if(primary) {
        /* C2374C's selected-fire prefix jumps over the C2377E gates. */
        byte(h,GAME_PTR(uint8_t,SPACE_COMMAND_LATCH),0);native_game_image.page.c4.vars.fire_record_pending = (uint8_t)(1);
        if(native_game_image.page.c4.vars.u5B50.warning_causes&0x4000u) {
            native_game_image.page.c4.vars.u5B50.warning_causes = (uint32_t)(native_game_image.page.c4.vars.u5B50.warning_causes&0xffffbfffu);
            native_game_image.page.c4.vars.u5B54.event_bits = (uint32_t)(native_game_image.page.c4.vars.u5B54.event_bits|8u);
        }
        goto source_stores;
    }
    if(!test_byte(h,&native_game_image.page.c4.vars.record_action_inactive)) goto inactive;
    CBYTE(native_game_image.page.c4.vars.scene_dispatch_limit,3);
    if(((int8_t)native_game_image.page.c4.vars.scene_dispatch_limit)>=3) L(selector,FA_SELECTOR,3);
    else { CBYTE(native_game_image.page.c4.vars.scene_dispatch_limit,2); L(selector,FA_SELECTOR,((int8_t)native_game_image.page.c4.vars.scene_dispatch_limit)>=2?5:7); }
    if((native_game_image.page.c4.vars.player_flags_g != 0)) { w.selector=word_half(w.selector,(uint16_t)w.selector>>1); }
    W(primary,FA_PRIMARY,native_game_image.page.c4.vars.u58DA.stream_skip); w.primary=word_half(w.primary,w.primary&w.selector); if((uint16_t)w.primary) goto inactive;
source_stores:
    B(selector,FA_SELECTOR,CONTROL_RECORD(w.source)->f5F); B(primary,FA_PRIMARY,CONTROL_RECORD(w.source)->f63); w.primary=byte_half(w.primary,w.primary&0xf0); CBYTE(w.primary,48);
    mask=(uint8_t)w.primary==48?15:0xf0; w.selector=byte_half(w.selector,w.selector&mask); if(!(uint8_t)w.selector) goto inactive;
    L(primary,FA_PRIMARY,w.source); w.primary-=0xc46184u; CWORD(w.primary,((uint16_t)native_game_image.page.c4.vars.view_record));
    if((uint16_t)w.primary==((uint16_t)native_game_image.page.c4.vars.view_record)) { native_game_image.page.c4.vars.fire_alert_countdown = (uint8_t)(8); native_game_image.page.c4.vars.fire_state = (uint8_t)(0xfb); }
    copy_record(&w,h); (w.record->u04.s04.u04.s04.kind = 0); P(stats,FA_STATS,native_game_image.page.c1.vars.mode_table); B(primary,FA_PRIMARY,w.record->f63); w.primary=byte_half(w.primary,w.primary&0xf0); kind=(uint8_t)w.primary; CBYTE(kind,48);
    (w.record->f62 = kind==48?1:0); W(primary,FA_PRIMARY,kind==48?20:0);
    if(w.source==0xc46184u) { increment_word(h,GAME_PTR(uint16_t,w.stats+(kind==48?62:66))); native_game_image.page.c4.vars.mode_table_changed = (uint8_t)(1); }
    apply_flight_record_action_motion(w,h); return;
inactive:
    w.record->u00.s00.u00.s00.flags &= (uint8_t)~(1u << 6);
}
void try_primary_flight_record_action(FlightActionState w,const FlightActionHooks *h) { try_record_action(w,h,1); }
void try_flight_record_action(FlightActionState w,const FlightActionHooks *h) { try_record_action(w,h,0); }
void normalise_flight_record_direction(NormaliseFlightRecordDirectionFrame *frame, const FlightActionHooks *h) {
    FlightActionState w={0}; uint32_t factor,length,quotient; unsigned shift; uint16_t divisor;
w.primary=frame->u08.f08l; w.z=frame->f0C; w.product_a=frame->f10; w.product_b=frame->f14;

    if(!(uint16_t)w.primary) { for(;;) { native_game_image.page.c4.vars.error_code = (uint16_t)(21); consume_input(h,FA_DIRECTION_FAULT,w); } }
    if((int16_t)w.primary<0) { w.primary=word_half(w.primary,(uint16_t)(0u-w.primary)); }
    W(detail,FA_DETAIL,w.z); if((int16_t)w.detail<0) { w.detail=word_half(w.detail,(uint16_t)(0u-w.detail)); }
    W(x,FA_X,w.product_a); if((int16_t)w.x<0) { w.x=word_half(w.x,(uint16_t)(0u-w.x)); }
    W(y,FA_Y,w.product_b); if((int16_t)w.y<0) { w.y=word_half(w.y,(uint16_t)(0u-w.y)); }
    w=consume_input(h,FA_DIRECTION_LENGTH,w); L(detail,FA_DETAIL,3); EL(primary,FA_PRIMARY); factor=w.primary; length=w.selector; shift=3;
    for(;;) { CLONG(factor,length); if((int32_t)factor>(int32_t)length) break; factor<<=2; shift=(uint16_t)(shift+2); }
    for(;;) {
        factor=asr(factor,2); shift=(uint16_t)(shift-2); CWORD(shift,1); if((int16_t)shift<=1) break;
        CLONG(factor,length); if((int32_t)factor<=(int32_t)length) break;
    }
    factor<<=2; shift=(uint16_t)(shift+2); factor<<=8; divisor=(uint16_t)length;
    if(!divisor) { if(!h || !h->divide_exception) abort(); w=h->divide_exception(h->context); quotient=w.primary; shift=(uint16_t)w.detail; }
    else { quotient=factor/divisor; quotient=quotient>0xffff?factor:((factor%divisor)<<16)|quotient; }
#define PRODUCT(field,id) do { w.field=(uint32_t)((int32_t)(int16_t)w.field*(int32_t)(int16_t)quotient); } while(0)
    PRODUCT(z,FA_Z); PRODUCT(product_a,FA_PRODUCT_A); PRODUCT(product_b,FA_PRODUCT_B); ASL(z,FA_Z,shift); ASL(product_a,FA_PRODUCT_A,shift); ASL(product_b,FA_PRODUCT_B,shift);

    if(((int16_t)frame->u08.f08w)<0) { w.z=word_half(w.z,(uint16_t)(0u-w.z)); w.product_a=word_half(w.product_a,(uint16_t)(0u-w.product_a)); w.product_b=word_half(w.product_b,(uint16_t)(0u-w.product_b)); }
    native_game_image.page.c4.vars.normalized[0] = (uint16_t)w.z; native_game_image.page.c4.vars.normalized[1] = (uint16_t)w.product_a; native_game_image.page.c4.vars.normalized[2] = (uint16_t)w.product_b;
#undef PRODUCT
}
#undef B
#undef W
#undef L
#undef P
#undef AW
#undef AB
#undef EW
#undef EL
#undef ASW
#undef ASL
#undef ALW
#undef CWORD
#undef CBYTE
#undef CLONG
