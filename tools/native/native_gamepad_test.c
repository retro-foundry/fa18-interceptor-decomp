#ifdef NDEBUG
#undef NDEBUG
#endif
#include "input/gamepad.h"
#include "input/input.h"
#include "flight/flight_recorder.h"
#include "flight/flight.h"
#include "flight/indexed_record_update.h"
#include "game/globals.h"
#include "game/game_image.h"
#include "platform/runtime_memory.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void buttons(void) {
    NativeGamepadConfig c;native_gamepad_defaults(&c);
    NativeGamepad p={0};PhysicalGamepadState raw={0};raw.connected=1;
    const GameAction normal[PAD_BUTTON_COUNT]={ACTION_FIRE,ACTION_FLARE,ACTION_TARGET_NEXT,ACTION_WEAPON_NEXT,
        ACTION_THROTTLE_DOWN,ACTION_THROTTLE_UP,ACTION_NONE,ACTION_PAUSE,ACTION_GEAR_TOGGLE,ACTION_HOOK_TOGGLE,
        ACTION_RADAR_RANGE,ACTION_BRAKE_TOGGLE,ACTION_CHAFF,ACTION_ECM_TOGGLE};
    for(unsigned b=0;b<PAD_BUTTON_COUNT;++b) if(normal[b]) {
        memset(&p,0,sizeof p);raw.buttons=PAD_BIT(b);
        native_gamepad_update(&p,&c,&raw,0);
        assert((p.held|p.pulses)==ACTION_BIT(normal[b]));
        native_gamepad_update(&p,&c,&raw,349);
        assert(!p.pulses);
        if(b==PAD_A) assert(p.held==ACTION_BIT(ACTION_FIRE));
        native_gamepad_update(&p,&c,&raw,350);
        assert(p.pulses==(b==PAD_LB || b==PAD_RB?ACTION_BIT(normal[b]):0));
        native_gamepad_update(&p,&c,&raw,449);assert(!p.pulses);
        native_gamepad_update(&p,&c,&raw,450);
        assert(p.pulses==(b==PAD_LB || b==PAD_RB?ACTION_BIT(normal[b]):0));
        raw.buttons=0;native_gamepad_update(&p,&c,&raw,451);assert(!p.held && !p.pulses);
    }
    const unsigned combo_buttons[]={PAD_A,PAD_X,PAD_Y,PAD_RB,PAD_LB,PAD_UP,PAD_DOWN,PAD_B,PAD_R3};
    const GameAction combos[]={ACTION_VIEW_EXTERNAL,ACTION_HUD_TOGGLE,ACTION_THROTTLE_MAX,ACTION_AFTERBURNER,
        ACTION_THROTTLE_MIN,ACTION_ZOOM_IN,ACTION_ZOOM_OUT,ACTION_RESCUE_POD,ACTION_EJECT};
    for(unsigned i=0;i<sizeof combos/sizeof *combos;++i) {
        memset(&p,0,sizeof p);raw.buttons=PAD_BIT(PAD_VIEW);native_gamepad_update(&p,&c,&raw,0);
        raw.buttons|=PAD_BIT(combo_buttons[i]);native_gamepad_update(&p,&c,&raw,1);
        assert(p.pulses==ACTION_BIT(combos[i]));assert(!p.held);
        raw.buttons=0;native_gamepad_update(&p,&c,&raw,2);assert(!p.pulses);
    }
    raw.buttons=PAD_BIT(PAD_VIEW);native_gamepad_update(&p,&c,&raw,100);
    raw.buttons=0;native_gamepad_update(&p,&c,&raw,101);assert(p.pulses==ACTION_BIT(ACTION_MAP));
    raw.buttons=PAD_BIT(PAD_R3);native_gamepad_update(&p,&c,&raw,200);assert(p.pulses==ACTION_BIT(ACTION_HOOK_TOGGLE));
    raw.buttons|=PAD_BIT(PAD_VIEW);native_gamepad_update(&p,&c,&raw,201);assert(!p.pulses);
    raw.buttons=0;native_gamepad_update(&p,&c,&raw,202);
    memset(&p,0,sizeof p);raw.buttons=0;raw.right_x=.7f;
    native_gamepad_update(&p,&c,&raw,0);assert(p.pulses==ACTION_BIT(ACTION_VIEW_RIGHT));
    raw.right_x=-.8f;native_gamepad_update(&p,&c,&raw,1);assert(!p.pulses);
    raw.right_x=.4f;native_gamepad_update(&p,&c,&raw,2);assert(!p.pulses);
    raw.right_x=.3f;native_gamepad_update(&p,&c,&raw,3);
    raw.right_x=-.7f;native_gamepad_update(&p,&c,&raw,4);assert(p.pulses==ACTION_BIT(ACTION_VIEW_LEFT));
    raw.connected=0;native_gamepad_update(&p,&c,&raw,5);assert(!p.flight.active && !p.held && !p.previous);
}
static void direct_actions(void) {
    NativeGamepadConfig c;native_gamepad_defaults(&c);
    const GameAction actions[]={ACTION_VIEW_EXTERNAL,ACTION_HUD_TOGGLE,ACTION_THROTTLE_MAX,ACTION_AFTERBURNER,
        ACTION_THROTTLE_MIN,ACTION_ZOOM_IN,ACTION_ZOOM_OUT,ACTION_RESCUE_POD,ACTION_EJECT};
    for(unsigned b=0;b<DIRECT_BUTTON_COUNT;++b) for(unsigned modifier=0;modifier<2;++modifier) {
        NativeGamepad p={0};PhysicalGamepadState raw={0};raw.connected=1;
        raw.buttons=modifier?PAD_BIT(PAD_VIEW):0;native_gamepad_update(&p,&c,&raw,0);
        raw.direct_buttons=PAD_BIT(b);native_gamepad_update(&p,&c,&raw,1);
        assert(p.pulses==ACTION_BIT(actions[b]) && !p.held);
        native_gamepad_update(&p,&c,&raw,350);assert(!p.pulses);
        native_gamepad_update(&p,&c,&raw,351);
        assert(p.pulses==((b==DIRECT_ZOOM_IN || b==DIRECT_ZOOM_OUT)?ACTION_BIT(actions[b]):0));
        native_gamepad_update(&p,&c,&raw,1351);
        assert(p.pulses==((b==DIRECT_ZOOM_IN || b==DIRECT_ZOOM_OUT)?ACTION_BIT(actions[b]):0));
        native_gamepad_update(&p,&c,&raw,1352);assert(!p.pulses);
        raw.buttons=raw.direct_buttons=0;native_gamepad_update(&p,&c,&raw,1353);
        assert(!p.pulses && !p.previous_direct); /* No incidental map on View release. */
        raw.direct_buttons=PAD_BIT(b);native_gamepad_update(&p,&c,&raw,1354);
        assert(p.pulses==ACTION_BIT(actions[b]));
        raw.connected=0;native_gamepad_update(&p,&c,&raw,1355);
        assert(!p.pulses && !p.previous_direct && !p.direct_repeat_at[b]);
    }
    NativeGamepad p={0};PhysicalGamepadState raw={0};raw.connected=1;
    raw.buttons=PAD_BIT(PAD_A);raw.direct_buttons=PAD_BIT(DIRECT_HUD)|PAD_BIT(DIRECT_AFTERBURNER);
    native_gamepad_update(&p,&c,&raw,0);
    assert(p.held==ACTION_BIT(ACTION_FIRE));
    assert(p.pulses==(ACTION_BIT(ACTION_HUD_TOGGLE)|ACTION_BIT(ACTION_AFTERBURNER)));
    raw.buttons|=PAD_BIT(PAD_VIEW);native_gamepad_update(&p,&c,&raw,1);assert(!p.pulses);
    raw.direct_buttons=PAD_BIT(DIRECT_ZOOM_IN);raw.buttons|=PAD_BIT(PAD_UP);
    native_gamepad_update(&p,&c,&raw,2);assert(p.pulses==ACTION_BIT(ACTION_ZOOM_IN));
    c.enabled=0;native_gamepad_update(&p,&c,&raw,3);assert(!p.pulses && !p.previous_direct);
}
static void axes(void) {
    NativeGamepadConfig c;native_gamepad_defaults(&c);NativeGamepad p={0};
    PhysicalGamepadState r={0};r.connected=1;
    r.left_x=.1f;r.left_y=.1f;native_gamepad_update(&p,&c,&r,0);assert(!p.flight.active);
    int previous=-1;
    const float samples[]={.1f,.25f,.5f,1};
    for(unsigned i=0;i<4;++i) {
        r.left_x=samples[i];r.left_y=0;native_gamepad_update(&p,&c,&r,i);
        assert(p.flight.demand[NATIVE_AXIS_ROLL]>previous);previous=p.flight.demand[NATIVE_AXIS_ROLL];
        if(i==3) assert(previous==32767);
        NativeAnalogFlight *old=native_analog_flight_bind(&p.flight);
        int8_t response=0;
        for(unsigned tick=0;tick<30;++tick) native_analog_flight_response(NATIVE_AXIS_ROLL,response,3,60,&response);
        if(i==1) assert(response>0 && response<10);
        if(i==2) assert(response>10 && response<40);
        if(i==3) assert(response==60);
        native_analog_flight_bind(old);
    }
    r.left_x=0;r.left_y=-1;r.right_trigger=.5f;
    native_gamepad_update(&p,&c,&r,0);assert(p.flight.demand[NATIVE_AXIS_PITCH]==32767);
    assert(abs(p.flight.demand[NATIVE_AXIS_RUDDER]-16384)<=1);
    c.invert_pitch=1;native_gamepad_update(&p,&c,&r,0);assert(p.flight.demand[NATIVE_AXIS_PITCH]==-32767);
    r.left_trigger=.5f;native_gamepad_update(&p,&c,&r,0);assert(!p.flight.demand[NATIVE_AXIS_RUDDER]);
    c.enabled=0;native_gamepad_update(&p,&c,&r,0);assert(!p.flight.active);
}
static void start_key(NativeFrontend *g,int key) {
    native_frontend_event(g,key,1);for(int i=0;i<2;++i) native_frontend_tick(g);
    native_frontend_event(g,key,0);for(int i=0;i<12;++i) native_frontend_tick(g);
}
static void stage(NativeFrontend *g,uint32_t address) {
    for(unsigned i=0;i<5000 && native_game_image.stage_callback!=address;++i) native_frontend_tick(g);
    assert(native_game_image.stage_callback==address);
}
static void start_flight(NativeFrontend *g) {
    start_key(g,32);for(unsigned i=0;i<5000 && g->screen!=NATIVE_CREDITS;++i) native_frontend_tick(g);
    assert(g->screen==NATIVE_CREDITS);start_key(g,32);
    for(unsigned i=0;i<5000 && g->screen!=NATIVE_MENU && g->screen!=NATIVE_CALLSIGN;++i) native_frontend_tick(g);
    if(g->screen==NATIVE_CALLSIGN) {
        for(unsigned i=0;i<30;++i) native_frontend_tick(g);
        for(const char *p="ANALOG";*p;++p) start_key(g,*p);
        start_key(g,13);
    }
    for(unsigned i=0;i<5000 && g->screen!=NATIVE_MENU;++i) native_frontend_tick(g);
    assert(g->screen==NATIVE_MENU);for(unsigned i=0;i<1000;++i) native_frontend_tick(g);
    start_key(g,'2');stage(g,0xc10a24);
    for(unsigned i=0;i<1000 && native_game_image.context_state!=5;++i) native_frontend_tick(g);
    start_key(g,'2');stage(g,0xc10ae6);start_key(g,'1');stage(g,0xc10dae);
}
static void original_authority(NativeFrontend *g) {
    const unsigned masks[]={0x10,0x40,4},limits[]={20,20,60};
    for(unsigned axis=0;axis<3;++axis) for(int sign=-1;sign<=1;sign+=2) {
        native_storage_bind(&g->storage);(native_game_image.recorder_mode=0);(native_game_image.schedule_blocked=0);
        (native_game_image.function_key_level=0);(native_game_image.script_record=0);(native_game_image.control[0].command_flags=0);
        (native_game_image.control[0].state=native_game_image.control[0].state&~0x10);
        (native_game_image.post_input_event=0);(native_game_image.control[0].controls=(uint8_t)(sign>0?masks[axis]:masks[axis]<<1));
        for(unsigned i=0;i<3;++i) (((uint8_t *)&native_game_image.control[0].pitch_ramp)[i]=0);
        NativeAnalogFlight analog={0};analog.active=(uint8_t)(1u<<axis);analog.demand[axis]=(int16_t)(sign*32767);
        for(unsigned tick=0;tick<40;++tick) {
            uint8_t before[3],digital[3];
            for(unsigned i=0;i<3;++i) before[i]=((uint8_t *)&native_game_image.control[0].pitch_ramp)[i];
            native_analog_flight_bind(NULL);update_flight_input(player_record(),0);
            for(unsigned i=0;i<3;++i) {digital[i]=((uint8_t *)&native_game_image.control[0].pitch_ramp)[i];(((uint8_t *)&native_game_image.control[0].pitch_ramp)[i]=before[i]);}
            native_analog_flight_bind(&analog);update_flight_input(player_record(),0);native_analog_flight_bind(NULL);
            for(unsigned i=0;i<3;++i) assert(digital[i]==((uint8_t *)&native_game_image.control[0].pitch_ramp)[i]);
        }
        assert((int8_t)((uint8_t *)&native_game_image.control[0].pitch_ramp)[axis]==sign*(int)limits[axis]);
    }
}
static void adapter(NativeFrontend *g) {
    g->input_read=g->input_count=0;g->keyboard_actions=g->controller_actions=0;
    native_actions_keyboard(g,' ',1);assert(g->input_count==1);
    native_actions_controller(g,ACTION_BIT(ACTION_FIRE),0);assert(g->input_count==1);
    native_actions_keyboard(g,' ',0);assert(g->input_count==1);
    native_actions_controller(g,0,0);assert(g->input_count==2);
    g->input_read=g->input_count=0;
    native_actions_controller(g,0,ACTION_BIT(ACTION_RESCUE_POD));
    assert(g->input_count==2 && g->input_keys[0]==0x23 && g->input_modifiers[0]==2);
    g->input_read=g->input_count=0;
    native_actions_controller(g,0,ACTION_BIT(ACTION_EJECT));
    assert(g->input_count==2 && g->input_keys[0]==0x12 && g->input_modifiers[0]==2);
    g->input_read=g->input_count=0;
    native_storage_bind(&g->storage);(native_game_image.recorder_mode=0);(native_game_image.post_input_event=0);
    (native_game_image.function_key_level=0);(native_game_image.control[0].throttle_level=60);
    native_actions_throttle(g,ACTION_THROTTLE_UP);assert(native_game_image.function_key_level==72);
    native_actions_throttle(g,ACTION_THROTTLE_DOWN);assert(native_game_image.function_key_level==60);
    native_actions_throttle(g,ACTION_THROTTLE_MAX);assert(native_game_image.function_key_level==120);
    native_actions_throttle(g,ACTION_THROTTLE_MIN);assert(native_game_image.function_key_level==255);
    native_actions_throttle(g,ACTION_AFTERBURNER);assert(native_game_image.function_key_level==121);
}
static void throttle(NativeFrontend *g) {
    native_storage_bind(&g->storage);(native_game_image.stream_mode=0);(native_game_image.recorder_mode=0);
    (native_game_image.schedule_blocked=0);(native_game_image.post_input_event=0);(native_game_image.script_record=0);
    NativeGamepad p={0};p.raw.connected=1;p.pulses=ACTION_BIT(ACTION_AFTERBURNER);
    for(unsigned i=0;i<150;++i) {
        native_gamepad_apply(&p,g);p.pulses=0;update_flight_input(player_record(),0);
        IndexedRecordWork work;prepare_indexed_record_context(&work);
    }
    assert(native_game_image.control[0].throttle_level==120 && (native_game_image.control[0].f02w&8));
    p.pulses=ACTION_BIT(ACTION_THROTTLE_MAX);
    for(unsigned i=0;i<30;++i) {
        native_gamepad_apply(&p,g);p.pulses=0;update_flight_input(player_record(),0);
        IndexedRecordWork work;prepare_indexed_record_context(&work);
    }
    assert(native_game_image.control[0].throttle_level==120 && !(native_game_image.control[0].f02w&8));
    p.pulses=ACTION_BIT(ACTION_THROTTLE_MIN);
    for(unsigned i=0;i<150;++i) {
        native_gamepad_apply(&p,g);p.pulses=0;update_flight_input(player_record(),0);
        IndexedRecordWork work;prepare_indexed_record_context(&work);
    }
    assert(!native_game_image.control[0].throttle_level && !(native_game_image.control[0].f02w&8));
}
static void throttle_slider(NativeFrontend *g) {
    NativeGamepad p={0};p.raw.connected=p.raw.has_throttle=1;p.raw.throttle=.5f;
    native_storage_bind(&g->storage);(native_game_image.post_input_aux=1);(native_game_image.post_input_event=0);
    native_gamepad_apply(&p,g);assert(native_game_image.function_key_level==60);
    /* One-count slider noise cannot cancel an afterburner shortcut. */
    p.pulses=ACTION_BIT(ACTION_AFTERBURNER);native_gamepad_apply(&p,g);p.pulses=0;
    p.raw.throttle=61.0f/120;native_gamepad_apply(&p,g);
    assert(p.afterburner && native_game_image.function_key_level==121 && p.throttle_position==60);
    p.raw.throttle=.75f;native_gamepad_apply(&p,g);
    assert(!p.afterburner && native_game_image.function_key_level==90);
    (native_game_image.post_input_event=0xff);p.raw.throttle=.25f;
    native_gamepad_apply(&p,g);assert(native_game_image.function_key_level==90 && p.throttle_position==90);
    (native_game_image.post_input_event=0);native_gamepad_apply(&p,g);assert(native_game_image.function_key_level==30);
    p.raw.throttle=1;
    for(unsigned i=0;i<150;++i) {
        native_gamepad_apply(&p,g);update_flight_input(player_record(),0);
        IndexedRecordWork work;prepare_indexed_record_context(&work);
    }
    assert(native_game_image.control[0].throttle_level==120 && !(native_game_image.control[0].f02w&8));
    p.pulses=ACTION_BIT(ACTION_AFTERBURNER);
    for(unsigned i=0;i<150;++i) {
        native_gamepad_apply(&p,g);p.pulses=0;update_flight_input(player_record(),0);
        IndexedRecordWork work;prepare_indexed_record_context(&work);
    }
    assert(native_game_image.control[0].f02w&8);
    (native_game_image.post_input_event=0xff);native_gamepad_apply(&p,g);
    (native_game_image.post_input_event=0);native_gamepad_apply(&p,g);
    assert((native_game_image.control[0].f02w&8) && !p.normal_max);
    /* Establish a previous lever position below maximum, then moving to
     * maximum must explicitly select normal thrust rather than stay burning. */
    p.throttle_position=90;
    for(unsigned i=0;i<30;++i) {
        native_gamepad_apply(&p,g);update_flight_input(player_record(),0);
        IndexedRecordWork work;prepare_indexed_record_context(&work);
    }
    assert(native_game_image.control[0].throttle_level==120 && !(native_game_image.control[0].f02w&8));
    p.raw.throttle=0;
    for(unsigned i=0;i<150;++i) {
        native_gamepad_apply(&p,g);update_flight_input(player_record(),0);
        IndexedRecordWork work;prepare_indexed_record_context(&work);
    }
    assert(!native_game_image.control[0].throttle_level);
    p.raw.connected=p.raw.has_throttle=0;native_gamepad_apply(&p,g);assert(!p.throttle_valid);
}
static void direct_throttle_source(NativeFrontend *g) {
    NativeGamepad p={0};NativeGamepadConfig c;native_gamepad_defaults(&c);
    PhysicalGamepadState r={0};r.connected=r.has_throttle=1;r.throttle=1;
    native_storage_bind(&g->storage);(native_game_image.post_input_aux=1);(native_game_image.post_input_event=0);
    const uint32_t bits[]={0,PAD_BIT(DIRECT_AFTERBURNER),PAD_BIT(DIRECT_MAX),PAD_BIT(DIRECT_IDLE),0};
    const unsigned expected[]={120,120,120,0,60};
    for(unsigned phase=0;phase<5;++phase) {
        r.direct_buttons=bits[phase];if(phase==4) r.throttle=.5f;
        for(unsigned tick=0;tick<200;++tick) {
            native_gamepad_update(&p,&c,&r,(phase*200+tick)*20u);native_gamepad_apply(&p,g);
            update_flight_input(player_record(),0);
            IndexedRecordWork work;prepare_indexed_record_context(&work);
        }
        assert(native_game_image.control[0].throttle_level==expected[phase]);
        assert(!!(native_game_image.control[0].f02w&8)==(phase==1));
    }
}
int main(int argc,char **argv) {
    assert(argc==3);buttons();direct_actions();axes();
    NativeFrontend *g=calloc(1,sizeof *g);assert(g);char error[256];
    assert(native_frontend_open(g,argv[1],argv[2],error,sizeof error));start_flight(g);
    char config_path[4096];snprintf(config_path,sizeof config_path,"%s/controller-test.cfg",argv[2]);
    FILE *config_file=fopen(config_path,"w");assert(config_file);
    fputs("deadzone=0.2\npitch_curve=1.7\ninvert_pitch=true\nstick_button_fire=4\nstick_throttle_axis=3\n",config_file);
    assert(!fclose(config_file));NativeGamepadConfig config;native_gamepad_defaults(&config);
    assert(native_gamepad_config(&config,config_path,error,sizeof error));
    assert(config.invert_pitch && config.stick_buttons[PAD_A]==4 && config.stick_throttle_axis==3);
    config_file=fopen(config_path,"w");assert(config_file);fputs("deadzone=NaN\n",config_file);fclose(config_file);
    assert(!native_gamepad_config(&config,config_path,error,sizeof error));assert(!remove(config_path));
    amiga_runtime_memory_lock(1);original_authority(g);adapter(g);throttle(g);throttle_slider(g);direct_throttle_source(g);
    assert(!amiga_runtime_memory_violations());amiga_runtime_memory_lock(0);
    native_frontend_close(g);free(g);
    puts("Analog authority: C1B27E matches all six full-deflection digital ramps at every source tick; intermediate demand, inversion, trigger cancellation, edge actions, modifier safety, repeat deadlines, camera hysteresis, keyboard OR and throttle requests pass; zero heap violations");
    return 0;
}
