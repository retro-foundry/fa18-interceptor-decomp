/* Complete original main-loop control records and message-sequence owner.
 * Actual sound, record-update, code-check and glyph children remain distinct. */
#include "game/main_loop_control_messages.h"
#include "flight/simulation_time.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <stdlib.h>
#include "game/game_image.h"
#include "game/stream.h"
#define CONTROL_SELECTED_RECORD 0xc18214u
#undef CONTROL_RECORDS /* this file's table, not globals.h's control records */
#define CONTROL_RECORDS 0xc45c72u
#define CONTROL_REQUEST 0xc46201u
#define CONTROL_COOLDOWN ((uint8_t *)&native_game_image.page.c4.vars.at_C461BF)
#define CONTROL_BUDGET 0xc461e4u
#define PLAYER_RECORD 0xc1ab74u
#define MESSAGE_SELECTORS ((uint8_t *)&native_game_image.page.c4.vars.u574A.s574A.message_queue_word)
#define MESSAGE_CURSOR 0xc457c6u
#define MESSAGE_ACTIVE 0xc457c3u
#define MESSAGE_MODE 0xc457e0u
#define MESSAGE_DELAY 0xc45744u
#define MESSAGE_WAIT ((uint8_t *)&native_game_image.page.c4.vars.at_C45746)
#define MESSAGE_REPEAT ((uint8_t *)&native_game_image.page.c4.vars.at_C45748)
#undef MESSAGE_FLAGS
#define MESSAGE_FLAGS 0xc457dcu
#define MESSAGE_PACE ((uint8_t *)&native_game_image.page.c4.vars.at_C457DB)
#define MESSAGE_READY 0xc457deu
#define MESSAGE_SEGMENT_DELAY ((uint8_t *)&native_game_image.page.c4.vars.at_C457DF)
#define MESSAGE_EVENTS 0xc457e1u
#define MESSAGE_BUFFER 0xc457ebu
#define MESSAGE_BUFFER_SPACE 0xc457f5u
#define MESSAGE_BUFFER_SIZE 0xc457f6u
#define MESSAGE_EVENT_CURSOR 0xc457f8u
#define MESSAGE_EVENT_COUNT 0xc457f9u
#define MESSAGE_RESTART_STRIDE 0xc4573eu
#define MESSAGE_RESTART_CURSOR ((uint8_t *)&native_game_image.page.c4.vars.at_C4570A)
#define MESSAGE_LIVE_CURSOR ((uint8_t *)&native_game_image.page.c4.vars.at_C456FE)
#define MESSAGE_COLOUR 0xc45952u
static MessageWorking consume(const MainControlHooks *h,enum MainControlChild child) {
    if(h && h->consume) return h->consume(h->context,child);
    abort();
}
static MessageWorking consume_message(const MainControlHooks *h,enum MainControlChild child,MessageWorking work) {
    if(h && h->consume_values) return h->consume_values(h->context,child,work);
    return consume(h,child);
}
static void byte(const MainControlHooks *h,void *a,uint8_t v) { *(uint8_t *)a = v; }
static void word(const MainControlHooks *h,void *a,uint16_t v) { *(uint16_t *)a = v; }
static uint8_t primary_byte(const MainControlHooks *h,const void *a) { return *(const uint8_t *)a; }
static uint16_t primary_word(const MainControlHooks *h,const void *a) { return *(const uint16_t *)a; }
static void add_byte(const MainControlHooks *h,uint8_t *a,unsigned amount) { *a = (uint8_t)(*a+amount); }
static uint8_t subtract_byte(const MainControlHooks *h,uint8_t *a,unsigned amount) { uint8_t old=*a; *a=(uint8_t)(old-amount); return old; }
static uint16_t subtract_word(const MainControlHooks *h,void *a,unsigned amount) { uint16_t old=*(uint16_t *)a; *(uint16_t *)a=(uint16_t)(old-amount); return old; }
/* The record children take the loop index the original passed in its frame slot. */
static void consume_record(const MainControlHooks *h,enum MainControlChild child,uint16_t index) {
    MessageWorking work={0}; work.offset=index;
    consume_message(h,child,work);
}
static int bit(const MainControlHooks *h,uint32_t v,unsigned index) { return (v&(1u<<index))!=0; }
void advance_main_loop_control_records(const MainControlHooks *h) {
    uint8_t *record;
    uint8_t *flags;
    uint8_t *request;
    uint8_t *cooldown;
    uint8_t *player; uint8_t packed,remaining,mode; uint16_t index,value;
    /* The original kept these in its frame: two counters (-3 bursts taken, -1 any activity; the -2 counter was never read), the loop index
     * (-16), the request, cooldown and flag-word pointers (-8, -12, -20) and the request byte it saved (-22). */
    uint8_t burst=0,activity=0,saved_request; uint8_t *flag_word;
    uint8_t *const request_pointer=((uint8_t *)&native_game_image.page.c4.vars.control_request), *const cooldown_pointer=CONTROL_COOLDOWN;
    uint16_t loop_index;
    consume(h,MC_RESET_FACE_STATE);
    cooldown=cooldown_pointer; remaining=primary_byte(h,cooldown);
    if(native_simulation_source_due()) byte(h,cooldown,(uint8_t)(remaining-1));
    loop_index=0;
    for(;;) {
        index=loop_index; if((int16_t)index>=20) break;

        record=((uint8_t *)&native_game_image.page.c4.vars.slot_table)+((uint32_t)(int32_t)(int16_t)index<<6); native_game_image.page.c1.vars.selected_control = record;
        if(native_simulation_source_due() && !(native_game_image.page.c4.vars.pair_override_01 != 0) && !(native_game_image.page.c4.vars.post_input_event != 0)) {
            value=primary_word(h,record+40);
            record=native_game_image.page.c1.vars.selected_control; word(h,record+40,(uint16_t)(value-1));
        }
        flags=native_game_image.page.c1.vars.selected_control; flags=flags+38; packed=((uint8_t)native_game_image.page.c4.vars.post_input_event); flag_word=flags;

        if(!packed) { value=((uint16_t)native_game_image.page.c4.vars.command_word); if(bit(h,value,3)) goto consider_request; }
        if(!(native_game_image.page.c4.vars.mission_flags_a != 0)) goto update_record;
consider_request:
        /* C1518C admits one burst round per source quantum. Motion and
         * collision still run every fine step; ammunition is not a rate. */
        if(!native_simulation_source_due()) goto update_record;
        flags=flag_word; value=primary_word(h,flags); if(bit(h,value,0)) goto update_record;
        if(burst) goto wait_for_cooldown;
        request=request_pointer; packed=primary_byte(h,request); packed&=0xf0;
        if(!packed) goto wait_for_cooldown;
        value=((uint16_t)player_record()->f60); if((int16_t)value<1) goto wait_for_cooldown;
        burst=(uint8_t)(burst+1); packed=primary_byte(h,request); saved_request=packed;
remaining=(uint8_t)((packed&0xf0)-0x10);
        packed=saved_request; 
        byte(h,request,(uint8_t)((packed&0x0f)|remaining)); activity=(uint8_t)(activity+1);
        player=native_game_image.page.c1.vars.mode_table; value=*(uint16_t *)(player+58); 
        player=native_game_image.page.c1.vars.mode_table; word(h,player+58,(uint16_t)(value+3)); native_game_image.page.c4.vars.mode_table_changed = (uint8_t)(1);
        flags=flag_word; word(h,flags,0x401); record=native_game_image.page.c1.vars.selected_control; word(h,record+46,0);
        if((native_game_image.page.c4.vars.mission_flags_a != 0)) {
            packed=((uint8_t)native_game_image.page.c4.vars.pause_a); if(!packed) consume(h,MC_CONTROL_TONE);
            mode=((uint8_t)native_game_image.page.c4.vars.mission_flags_a);
            flags=flag_word; value=primary_word(h,flags);
word(h,flags,(uint16_t)(value|(mode==1?0x2000:0x1000)));
            index=loop_index; 
            byte(h,(mode==1?((uint8_t *)((uint8_t *)&native_game_image.at_C4588D.at[0])):((uint8_t *)&native_game_image.page.c4.vars.mission_flags_b)),(uint8_t)(index+1)); native_game_image.page.c4.vars.mission_flags_a = (uint8_t)(0);
        } else {
            packed=((uint8_t)native_game_image.page.c4.vars.pause_a);
            if(!packed) {
                if(bit(h,native_game_image.page.c4.vars.u5B58.s5B58.sound_flags,5)) {
                    if((native_game_image.page.c4.vars.context_select != 0)) consume(h,MC_CONTROL_ALERT_FIRST); else consume(h,MC_CONTROL_ALERT_SECOND);
                } else consume(h,MC_CONTROL_FALLBACK_TONE);
            }
            value=((uint16_t)player_record()->f60); player_record()->f60 = (uint16_t)((uint16_t)(value-3));
            if((int16_t)(value-3)<0) player_record()->f60 = (uint16_t)(0);
            native_game_image.page.c4.vars.stores_redraws = (uint8_t)(3); cooldown=cooldown_pointer; byte(h,cooldown,20);
        }
        index=loop_index; consume_record(h,MC_BEGIN_RECORD,index); goto update_record;
wait_for_cooldown:
        cooldown=cooldown_pointer; packed=primary_byte(h,cooldown);
        if((int8_t)packed>0) activity=(uint8_t)(activity+1);
update_record:
        flags=flag_word; value=primary_word(h,flags);
        if(bit(h,value,0)) { index=loop_index; consume_record(h,MC_ADVANCE_RECORD,index); }
        loop_index=(uint16_t)(loop_index+2);
    }
    if(native_simulation_source_due() && !activity) {
        cooldown=cooldown_pointer; byte(h,cooldown,0); request=request_pointer; packed=primary_byte(h,request);
byte(h,request,(uint8_t)((packed&0x0f)|0x50));
    }
}
static MessageWorking load_cursor(const MainControlHooks *h,MessageWorking w,const uint32_t *cursor) {
    w.positions=((uint8_t *)(uintptr_t)(cursor[0])); w.text=((uint8_t *)(uintptr_t)(cursor[1])); w.origin=cursor[2]; return w;
}
static void store_cursor(const MainControlHooks *h,MessageWorking w,uint32_t *cursor) {
    cursor[0]=(uint32_t)(uintptr_t)(w.positions); cursor[1]=(uint32_t)(uintptr_t)(w.text); cursor[2]=(uint32_t)(w.origin);
}
static uint8_t secondary_byte(const MainControlHooks *h,const uint8_t *a) { return *a; }
static void set_origin(const MainControlHooks *h,MessageWorking *w,uint32_t a) { w->origin=a; }
static void set_glyph(const MainControlHooks *h,MessageWorking *w,const uint8_t *a) { w->glyph=a; }
static void refresh_colour(const MainControlHooks *h,MessageWorking *w) {
    w->colour=(w->control&0xf0u)>>4; native_game_image.page.c4.vars.message_colour = (uint16_t)((uint16_t)w->colour);
}
static MessageSequenceResult message_result(MessageWorking w,int assigned) {
    return (MessageSequenceResult){(uint8_t)w.character,assigned};
}
MessageSequenceResult advance_main_loop_message_sequence(MessageWorking w,const MainControlHooks *h) {
    int assigned=0;
    uint16_t selector,value,relative; uint8_t mode,event,cursor,flags,previous; unsigned i;
    if((native_game_image.page.c4.vars.message_state_d != 0)) return message_result(w,assigned);
    w.lookup=MESSAGE_SELECTORS; w.control=((uint8_t)native_game_image.page.c4.vars.message_state_a);

    selector=primary_word(h,w.lookup+(uint32_t)(int32_t)(int8_t)w.control); if(!selector) goto count_delay;
if(!(uint8_t)w.control) native_game_image.page.c4.vars.u574A.words[20] = (uint16_t)(selector);
    if((native_game_image.page.c4.vars.message_state_b != 0)) goto active_sequence;
    native_game_image.page.c4.vars.key_translated_write = (uint8_t)(0); w.positions=((uint8_t *)&native_game_image.page.c4.vars.at_C41066); w.lookup=((uint8_t *)&native_game_image.page.c3.vars.at_C3ED0A);

    if((int16_t)selector<0) { set_origin(h,&w,native_game_image.page.c4.vars.message_live_cursor_08); set_origin(h,&w,w.origin+440); }
    value=(int16_t)selector<0?(selector&0x3fff):selector;
--value; value=(uint16_t)(value*2);
    relative=primary_word(h,w.lookup+(int32_t)(int16_t)value); w.text=w.lookup+(int32_t)(int16_t)relative;

    if((int16_t)selector<0) w.text+=2;
    else {
value=primary_byte(h,w.text); w.text+=1;
value=(uint16_t)(value*8);
value=(uint16_t)(value*5);
        w.control=secondary_byte(h,w.text); w.text+=1;
value=(uint16_t)(value+(int16_t)(int8_t)w.control);
set_origin(h,&w,(uint32_t)(int32_t)(int16_t)value);
    }
    native_game_image.page.c4.vars.message_delay = (uint16_t)(0); word(h,MESSAGE_WAIT,0); word(h,MESSAGE_REPEAT,0);
    mode=native_game_image.page.c4.vars.message_state_c;
    if((int8_t)mode<2) { native_game_image.page.c4.vars.message_state_c = (uint8_t)(0); native_game_image.page.c4.vars.message_ready = (uint8_t)(1); byte(h,MESSAGE_SEGMENT_DELAY,1); }
    else {
        native_game_image.page.c4.vars.key_count = (uint8_t)(0); native_game_image.page.c4.vars.message_event_cursor = (uint8_t)(0); native_game_image.page.c4.vars.key_write = (uint8_t)(0);

        for(i=0;i<10;++i) { native_game_image.page.c4.vars.key_raw[i] = 0; native_game_image.page.c4.vars.key_translated[i] = 0; }
w.character=0; assigned=1; native_game_image.page.c4.vars.message_ready = (uint8_t)(0);
    }
    native_game_image.page.c4.vars.message_state_b = (uint8_t)(1); native_game_image.page.c4.vars.message_flags = (uint8_t)(*w.text); w.text+=1;
    w.control=secondary_byte(h,w.text); w.text+=1; refresh_colour(h,&w);
    if(bit(h,selector,14)) { byte(h,MESSAGE_PACE,2); goto emit_character; }
w.control&=15; byte(h,MESSAGE_PACE,(uint8_t)w.control); store_cursor(h,w,((uint32_t *)MESSAGE_RESTART_CURSOR)); goto emit_character;
active_sequence:
    value=native_game_image.page.c4.vars.message_delay; if((int16_t)value>0) goto count_delay;
    mode=native_game_image.page.c4.vars.message_state_c; if((int8_t)mode>=2) goto command_event;
    value=subtract_word(h,MESSAGE_WAIT,1); if((int16_t)value>1) return message_result(w,assigned);
    if(!bit(h,native_game_image.page.c4.vars.message_flags,0)) { w=load_cursor(h,w,((uint32_t *)MESSAGE_RESTART_CURSOR)); goto reset_repeat; }
    value=subtract_word(h,MESSAGE_REPEAT,1); if((int16_t)value<=1) goto reset_repeat;
    goto advance_ready;
command_event:
    flags=native_game_image.page.c4.vars.message_buffer_space; if((int8_t)flags<0) goto finish_sequence;
    w.lookup=((uint8_t *)&native_game_image.page.c4.vars.key_raw); cursor=native_game_image.page.c4.vars.message_event_cursor; 
    event=(*(uint8_t *)(w.lookup + ((uint32_t)(int32_t)(int8_t)cursor))); w.character=event; assigned=1; if(!event) return message_result(w,assigned);
if(event==0x44) goto finish_sequence;
    flags=native_game_image.page.c4.vars.message_ready; if((int8_t)flags<=0) goto reset_repeat;
    subtract_byte(h,((uint8_t *)&native_game_image.page.c4.vars.message_ready),1); subtract_byte(h,((uint8_t *)&native_game_image.page.c4.vars.key_count),1);
    byte(h,w.lookup+(uint32_t)(int32_t)(int8_t)cursor,0); cursor=(uint8_t)(cursor+1);
if((int8_t)cursor>=10) { cursor=0; }
    native_game_image.page.c4.vars.message_event_cursor = (uint8_t)(cursor); goto restore_live;
finish_sequence:
    mode=native_game_image.page.c4.vars.message_state_c;
    if(mode==3) { w=consume_message(h,MC_ACCEPT_TYPED_CODE,w); native_game_image.page.c4.vars.message_state_c = (uint8_t)((uint8_t)(native_game_image.page.c4.vars.message_state_c|0x80)); return message_result(w,assigned); }
    native_game_image.page.c4.vars.message_state_c = (uint8_t)((uint8_t)(mode&0xfd)); w=consume_message(h,MC_FINISH_SEQUENCE,w); native_game_image.page.c4.vars.command_event_counter = (uint8_t)(0xff); return message_result(w,assigned);
advance_ready:
    flags=native_game_image.page.c4.vars.message_ready; if((int8_t)flags<=0) return message_result(w,assigned);
    subtract_byte(h,((uint8_t *)&native_game_image.page.c4.vars.message_ready),1); goto restore_live;
reset_repeat:
    w.control=secondary_byte(h,MESSAGE_PACE); word(h,MESSAGE_REPEAT,(uint16_t)(int16_t)(int8_t)w.control);
    native_game_image.page.c4.vars.message_ready = (uint8_t)(1); if((uint8_t)w.character!=0x41) goto restore_live;
    flags=native_game_image.page.c4.vars.key_translated_write; if((int8_t)flags<=0) goto restore_live;
    subtract_byte(h,((uint8_t *)&native_game_image.page.c4.vars.key_translated_write),1); add_byte(h,((uint8_t *)&native_game_image.page.c4.vars.message_buffer_space),1);
    w.lookup=native_game_image.page.c1.vars.mode_table; w.lookup+=30; cursor=native_game_image.page.c4.vars.key_translated_write;
byte(h,w.lookup+(uint32_t)(int32_t)(int8_t)cursor,0);
    w.lookup=((uint8_t *)&native_game_image.page.c4.vars.key_translated); w.lookup+=(int32_t)(int8_t)cursor;
    byte(h,w.lookup,0); w.lookup+=1; byte(h,w.lookup,0);
    w=load_cursor(h,w,((uint32_t *)MESSAGE_LIVE_CURSOR)); w.positions-=4; goto emit_character;
restore_live:
    w=load_cursor(h,w,((uint32_t *)MESSAGE_LIVE_CURSOR));
emit_character:
    set_glyph(h,&w,((uint8_t *)((uint8_t *)&native_game_image.at_C3D8FC.at[0]))); w.planes=((GameLong *)native_game_image.page.c4.vars.page_plane_table); 
    mode=native_game_image.page.c4.vars.message_state_c;
    if((int8_t)mode>=2) {
if(!(uint8_t)w.character) goto publish_live;
w.character&=255; w.lookup=((uint8_t *)&native_game_image.page.c3.vars.key_table);
        w.character=(*(uint8_t *)(w.lookup + (w.character))); assigned=1; if(!w.character) goto publish_live;
if((int8_t)w.character<32) goto prepare_character;
        flags=native_game_image.page.c4.vars.message_ready; if((int8_t)flags<=0) goto prepare_character;

        if(native_game_image.page.c4.vars.message_state_c!=3) {
            w.lookup=native_game_image.page.c1.vars.mode_table; w.lookup+=30; cursor=native_game_image.page.c4.vars.key_translated_write;
byte(h,w.lookup+(uint32_t)(int32_t)(int8_t)cursor,(uint8_t)w.character);
        }
        add_byte(h,((uint8_t *)&native_game_image.page.c4.vars.key_translated_write),1); previous=subtract_byte(h,((uint8_t *)&native_game_image.page.c4.vars.message_buffer_space),1);
        if((int8_t)previous<1) { w.character=32; assigned=1; }
    } else {
        w.character=*w.text; assigned=1;
        if((int8_t)w.character<0) goto next_selector;
        if(!w.character) goto next_segment;
    }
prepare_character:
    value=((uint16_t)((int16_t)(*(int16_t *)w.positions))); 
    w.offset=(uint32_t)(int32_t)(int16_t)value+w.origin;
    w.style=((uint16_t)((int16_t)(*(int16_t *)(w.positions + 2)))); w.colour=native_game_image.page.c4.vars.message_colour;
    w.character&=255; 
    if((uint8_t)w.character==8) {
        flags=native_game_image.page.c4.vars.message_ready; if((int8_t)flags<=0) w.positions-=4;
        w.character=92; assigned=1; w.colour=0;
    }
w.character=(uint16_t)(w.character-32);
    if(bit(h,native_game_image.page.c4.vars.message_flags,0)) {

        if(!w.character) {

            if(native_game_image.page.c4.vars.message_state_c!=2) {
                flags=((uint8_t)native_game_image.page.c4.vars.message_flags);
                if(flags&2) { w.positions+=4; w.text+=1; store_cursor(h,w,((uint32_t *)MESSAGE_LIVE_CURSOR)); goto reset_repeat; }
                goto draw_character;
            }
        }
        if((native_game_image.page.c4.vars.message_ready != 0)) {
            w.control=((uint8_t)native_game_image.page.c4.vars.volume_fading);
            if(!w.control) { w=consume_message(h,MC_SEQUENCE_TONE,w); }
            else { if((uint8_t)(w.control-1)==0) { w=consume_message(h,MC_SEQUENCE_TONE,w); } }
        }
    }
draw_character:
    ((void)0); value=(uint16_t)(w.character*2);
    w.glyph+=(int32_t)(*(const GameWord *)(w.glyph + ((uint32_t)(int32_t)(int16_t)value))); w.character=native_address((uint32_t)(uintptr_t)(w.glyph));
    for(i=0;i<4;++i) {
        if(i==0) { bit(h,w.colour,3); }
        else { bit(h,w.colour,3-i); }
        w=consume_message(h,(enum MainControlChild)(MC_GLYPH_FIRST+i),w);
    }
    if(!bit(h,native_game_image.page.c4.vars.message_flags,0)) { w.positions+=4; w.text+=1; store_cursor(h,w,((uint32_t *)MESSAGE_LIVE_CURSOR)); goto reset_repeat; }
    flags=native_game_image.page.c4.vars.message_ready; if((int8_t)flags<=0) { w.positions+=4; w.text+=1; }
publish_live:
    store_cursor(h,w,((uint32_t *)MESSAGE_LIVE_CURSOR)); return message_result(w,assigned);
next_selector:
    w.lookup=MESSAGE_SELECTORS; cursor=((uint8_t)native_game_image.page.c4.vars.message_state_a);
    value=((uint16_t)*(GameWord *)((uint8_t *)&((Shape_b0_w2 *)w.lookup)->w2 + ((uint32_t)(int32_t)(int8_t)cursor)));
    if(value) { add_byte(h,((uint8_t *)&native_game_image.page.c4.vars.message_state_a),2); goto reset_active; }
    native_game_image.page.c4.vars.message_state_c = (uint8_t)(1); native_game_image.page.c4.vars.message_delay = (uint16_t)(50); native_game_image.page.c4.vars.message_state_a = (uint8_t)(0); native_game_image.page.c4.vars.u574A.message_queue = (uint32_t)(0); return message_result(w,assigned);
next_segment:
    if(!bit(h,native_game_image.page.c4.vars.message_flags,0)) {
        previous=subtract_byte(h,MESSAGE_SEGMENT_DELAY,1);
        if((int8_t)previous>=1) {
            w=load_cursor(h,w,((uint32_t *)MESSAGE_RESTART_CURSOR)); store_cursor(h,w,((uint32_t *)MESSAGE_LIVE_CURSOR)); w.control=((uint8_t)native_game_image.page.c4.vars.volume_fading);
            if(w.control) { if((uint8_t)(w.control-1)!=0) return message_result(w,assigned); }
consume_message(h,MC_SEQUENCE_RESTART_TONE,w); return message_result(w,assigned);
        }
    }
    w.text+=1; value=primary_byte(h,w.text); w.text+=1;
word(h,MESSAGE_WAIT,(uint16_t)((int16_t)(int8_t)value*4)); flags=*w.text; native_game_image.page.c4.vars.message_flags = (uint8_t)(flags);
    if((int8_t)flags>=0) { w.text+=1; byte(h,MESSAGE_SEGMENT_DELAY,1); w.control=secondary_byte(h,w.text); w.text+=1; refresh_colour(h,&w); }
    word(h,MESSAGE_REPEAT,0xffff); set_origin(h,&w,w.origin+native_game_image.page.c4.vars.message_timer); w.control&=15;
    w.lookup=MESSAGE_SELECTORS; cursor=((uint8_t)native_game_image.page.c4.vars.message_state_a);
    selector=primary_word(h,w.lookup+(uint32_t)(int32_t)(int8_t)cursor);
    if(bit(h,selector,14)) byte(h,MESSAGE_PACE,2); else byte(h,MESSAGE_PACE,(uint8_t)w.control);
    w.positions=((uint8_t *)&native_game_image.page.c4.vars.at_C41066); store_cursor(h,w,((uint32_t *)MESSAGE_RESTART_CURSOR)); goto publish_live;
count_delay:
    native_game_image.page.c4.vars.message_timer = (uint32_t)(440); value=native_game_image.page.c4.vars.message_delay;
    if((int16_t)value>0) { value=subtract_word(h,((uint8_t *)&native_game_image.page.c4.vars.message_delay),1); if((int16_t)value<=1) native_game_image.page.c4.vars.message_state_c = (uint8_t)((uint8_t)(native_game_image.page.c4.vars.message_state_c|0x80)); }
reset_active:
    native_game_image.page.c4.vars.message_state_b = (uint8_t)(0);
    return message_result(w,assigned);
}
