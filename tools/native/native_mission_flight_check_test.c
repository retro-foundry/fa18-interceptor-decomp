/* Complete mission diagnostic. The validation pilot publishes ordinary host
 * keys; demo guidance is absent. Optional sink-sub injects controlled
 * damage events to qualify completion after the enhanced sub is removed. */
#include "game/frontend.h"
#include "game/globals.h"
#include "game/game_image.h"
#include "mission_observation.h"
#include "game/clock.h"
#include "platform/runtime_memory.h"
#include "render/presentation.h"
#include "render/chunky.h"
#include "render/widescreen.h"
#include "mission_pilot.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint64_t now;
static unsigned prefix_end;
static int prefix_next;
static unsigned trace_first,trace_last;
#ifdef FA18_AMIGA
static NativeTimeSample read_clock(void *unused) {
    (void)unused;return (NativeTimeSample){(uint32_t)(now/1000000),(uint32_t)(now%1000000)};
}
#else
static uint64_t read_clock(void *unused) {(void)unused;return now;}
#endif
typedef struct {
    FILE *trace;
    unsigned mode, samples, next_sample, stage, phase, contact, stock, gun;
    unsigned hits[3], expiries, active, destroyed, started, result_tick;
    int airborne, landed, gear_up, gear_down, wire;
} Evidence;

static void observe(NativeFrontend *g,enum NativeFrameBoundary boundary,uint16_t saved,void *context) {
    Evidence *e=context;(void)saved;
    if(boundary!=NATIVE_FRAME_BODY_END) return;
    pilot_observe(g);
    const OriginalAddress log=pilot_read_u32(MODE_TABLE);
    unsigned stage=pilot_read_u32(STAGE_CALLBACK),phase=pilot_read_u8(PLAYER_PHASE),contact=pilot_read_u16(CONTROL_RECORDS+2);
    unsigned stock=pilot_read_u8(CONTROL_RECORDS+95),gun=pilot_read_u16(CONTROL_RECORDS+96),expiries=pilot_read_u8(SCENE_DISPATCH_AUX);
    unsigned hits[3]={pilot_read_u16(log+60),pilot_read_u16(log+64),pilot_read_u16(log+68)};
    unsigned active=0,destroyed=0;
    for(unsigned slot=0;slot<16;++slot) {
        OriginalAddress r=CONTROL_RECORDS+512*slot;
        if(pilot_read_u16(r)&0x40) active|=1u<<slot;
        if((pilot_read_u16(r)&0x200) || (pilot_read_u8(r+32)&2)) destroyed|=1u<<slot;
    }
    if(pilot_read_u8(MODE_SELECT)==e->mode && stage==0xc10dae) {
        if(!e->started) e->started=g->ticks;
        if(!(contact&0x80)) {
            e->airborne=1;
            if(pilot_read_u8(COMMAND_BLOCK_FLAGS)&0x80) e->gear_up=1;
            else if(e->gear_up) e->gear_down=1;
        }
        if(e->airborne && (contact&0x80)) e->landed=1;
        if(e->landed && (contact&0x4000)) e->wire=1;
    }
    if(stage!=e->stage || phase!=e->phase || contact!=e->contact || stock!=e->stock || gun!=e->gun ||
       expiries!=e->expiries || active!=e->active || destroyed!=e->destroyed ||
       memcmp(hits,e->hits,sizeof hits) || g->ticks>=e->next_sample ||
       (trace_first && g->simulation_time.steps>=trace_first && g->simulation_time.steps<=trace_last)) {
        fprintf(e->trace,"{\"us\":%llu,\"tick\":%u,\"physics_steps\":%u,\"source_steps\":%u,\"stage\":%u,\"mode\":%u,\"phase\":%u,"
            "\"recorder\":%u,\"demo_guidance\":false,\"contact\":%u,\"stock\":%u,\"gun\":%u,\"hits\":[%u,%u,%u],"
            "\"expiries\":%u,\"admitted\":%u,\"created\":%u,\"completions\":%u,\"gate\":%d,\"records\":[",
            now,g->ticks,g->simulation_time.steps,g->simulation_time.source_steps,stage,pilot_read_u8(MODE_SELECT),phase,
            pilot_read_u8(RECORDER_MODE),contact,stock,gun,hits[0],hits[1],hits[2],expiries,pilot_read_u8(SCENE_DISPATCH_ADMITTED),
            pilot_read_u8(SCENE_DISPATCH_CREATED),pilot_read_u16(log+56),pilot_read_s16(SCENE_DISPATCH_GATE));
        for(unsigned slot=0;slot<16;++slot) {
            fprintf(e->trace,"%s\"",slot?",":"");
            for(unsigned i=0;i<164;++i) fprintf(e->trace,"%02x",pilot_read_u8(CONTROL_RECORDS+512*slot+i));
            fputc('"',e->trace);
        }
        fputs("]}\n",e->trace);++e->samples;e->next_sample=g->ticks+50;
        e->stage=stage;e->phase=phase;e->contact=contact;e->stock=stock;e->gun=gun;
        e->expiries=expiries;e->active=active;e->destroyed=destroyed;memcpy(e->hits,hits,sizeof hits);
    }
}

static void inputs(MissionPilot *p,NativeFrontend *g) {
    const unsigned tick=g->ticks-prefix_end;
    if(tick==2100) mission_pilot_event(p,g,32,1);
    if(tick==2102) mission_pilot_event(p,g,32,0);
    const unsigned times[]={1800,3000,4500,6500,8000,14500};
    const int keys[]={32,prefix_next?55:54,282+(int)p->mode-3,13,13,50};
    for(unsigned i=0;i<(p->mode==3?6u:5u);++i) {
        if(prefix_next && i==2) continue; /* Next Mission already selected it. */
        /* Reconstructed briefings can finish before the second historical
         * acknowledgement. ENTER in live flight selects a weapon instead. */
        if((i==3 || i==4) && p->started) continue;
        if(tick==times[i]) mission_pilot_event(p,g,keys[i],1);
        if(tick==times[i]+2) mission_pilot_event(p,g,keys[i],0);
    }
    if(p->target_press && g->ticks==p->target_press+2) mission_pilot_event(p,g,116,0);
    if(p->gear_key_tick && g->ticks==p->gear_key_tick+2) mission_pilot_event(p,g,103,0);
    if(p->weapon_press && g->ticks==p->weapon_press+2) mission_pilot_event(p,g,13,0);
    if(p->defense_tick && g->ticks==p->defense_tick+2) mission_pilot_event(p,g,p->defense_key,0);
    if(p->rescue_drop_tick && g->ticks==p->rescue_drop_tick+6) {
        mission_pilot_event(p,g,304,1);mission_pilot_event(p,g,102,1);
    }
    if(p->rescue_drop_tick && g->ticks==p->rescue_drop_tick+12) mission_pilot_event(p,g,102,0);
    if(p->rescue_drop_tick && g->ticks==p->rescue_drop_tick+14) mission_pilot_event(p,g,304,0);
    if((p->mode==4 || p->mode==5 || p->mode==7 || p->mode==8) && p->started) for(unsigned i=0;i<(p->gun_only?3u:2u);++i) {
        if(g->ticks==p->started+700+20*i) mission_pilot_event(p,g,13,1);
        if(g->ticks==p->started+702+20*i) mission_pilot_event(p,g,13,0);
    }
    if(p->salvo && p->missile_tick && g->ticks>=p->missile_tick+20 && p->target==p->missile_target) {
        const unsigned other=p->target==8?10:8;
        const OriginalAddress record=CONTROL_RECORDS+512*other;
        if((pilot_read_u16(record)&0x1648u)==0x1040u) p->target=other;
    }
    mission_pilot_tick(p,g);
}

int main(int argc,char **argv) {
    const char *prefix_path=NULL;int gun_only=0,salvo=0,sink_sub=0,sub_hit=0,sub_sunk=0;unsigned initial_target=0;
    if(argc<7 || argc>13) {
        fputs("mission_flight_check ADF SAVES RATE(legacy|25|30|50|60|x7) MODE(3..8) MAX-SECONDS OUTPUT-PREFIX [gun] [salvo] [sink-sub (controlled damage)] [prefix=FRAMES,E9K] [target=SLOT] [trace=FIRST,LAST-PHYSICS-STEP]\n",stderr);return 2;
    }
    for(int i=7;i<argc;++i) {
        if(!strcmp(argv[i],"gun") && !gun_only) gun_only=1;
        else if(!strcmp(argv[i],"sink-sub") && !sink_sub) sink_sub=1;
        else if(!strcmp(argv[i],"salvo") && !salvo) salvo=1;
        else if(!strncmp(argv[i],"prefix=",7) && !prefix_path) {
            char *end;const unsigned long frames=strtoul(argv[i]+7,&end,10);
            if(!frames || frames>180000 || *end!=',' || !end[1]) return 2;
            prefix_end=(unsigned)frames;prefix_path=end+1;
        } else if(!strncmp(argv[i],"target=",7) && !initial_target) {
            char *end;const unsigned long slot=strtoul(argv[i]+7,&end,10);
            if(!slot || slot>=16 || *end) return 2;
            initial_target=(unsigned)slot;
        } else if(!strncmp(argv[i],"trace=",6) && !trace_first) {
            char *stop;const unsigned long first=strtoul(argv[i]+6,&stop,10);
            if(!first || *stop!=',') return 2;
            const unsigned long last=strtoul(stop+1,&stop,10);
            if(*stop || last<first || last-first>2000 || last>1000000) return 2;
            trace_first=(unsigned)first;trace_last=(unsigned)last;
        } else return 2;
    }
    FILE *prefix=NULL;unsigned prefix_frame=0;int prefix_key=0,prefix_down=0,prefix_ready=0,prefix_finished=0;
    char *end,error[256],path[4096];
    const int legacy=!strcmp(argv[3],"legacy"),x7=!strcmp(argv[3],"x7");
    const unsigned rate=legacy?0:x7?50:(unsigned)strtoul(argv[3],&end,10);
    if(!legacy && !x7 && (*end || (rate!=25 && rate!=30 && rate!=50 && rate!=60))) return 2;
    unsigned mode=(unsigned)strtoul(argv[4],&end,10);if(*end || mode<3 || mode>8) return 2;
    if(sink_sub && mode!=8) return 2;
    if(salvo && (mode!=4 || gun_only)) return 2;
    unsigned seconds=(unsigned)strtoul(argv[5],&end,10);if(*end || seconds<180 || seconds>3600) return 2;
    /* Low flight rates retain every PAL service, matching the Amiga entry. */
    unsigned numerator=rate==30?60:rate==25?50:rate?rate:50,denominator=1;
#ifndef FA18_AMIGA
    if(x7) {numerator=NATIVE_SIMULATION_X7_HZ_NUMERATOR;denominator=NATIVE_SIMULATION_X7_HZ_DENOMINATOR;}
#else
    if(x7) return 2;
#endif
    NativeFrontend *g=calloc(1,sizeof *g);
#ifdef FA18_COMPACT_VIDEO
    NativeChunky *output=calloc(1,sizeof *output);NativeWidescreen *canvas=calloc(1,sizeof *canvas);
#else
    NativePresentation *presentation=calloc(1,sizeof *presentation);
#endif
    MissionPilot p={0};Evidence e={0};int opened=0,result=1;p.gun_only=gun_only;p.salvo=salvo;
    if(!g || snprintf(path,sizeof path,"%s.e9k",argv[6])>=(int)sizeof path) goto done;
#ifdef FA18_COMPACT_VIDEO
    if(!output || !canvas) goto done;
#else
    if(!presentation) goto done;
#endif
    p.keys=fopen(path,"wb");if(!p.keys) goto done;fputs("E9K_INPUT_V1\n",p.keys);
    if(prefix_path) {
        char header[32];prefix=fopen(prefix_path,"r");
        if(!prefix || !fgets(header,sizeof header,prefix) || strcmp(header,"E9K_INPUT_V1\n")) goto done;
        prefix_ready=fscanf(prefix," F %u K %d %*d %*d %d",&prefix_frame,&prefix_key,&prefix_down)==3;
        if(!prefix_ready) goto done;
    }
    if(snprintf(path,sizeof path,"%s.jsonl",argv[6])>=(int)sizeof path) goto done;
    e.trace=fopen(path,"wb");if(!e.trace) goto done;
    if(!native_frontend_open(g,argv[1],argv[2],error,sizeof error)) {fprintf(stderr,"%s\n",error);goto done;}opened=1;
    pilot_observe(g);
    const OriginalAddress log=pilot_read_u32(MODE_TABLE);unsigned before=pilot_read_u16(log+56),grade=pilot_read_u8(log+18+mode);
    if(!pilot_read_u16(log) || (!prefix && mode>3 && !pilot_read_u8(log+18+mode-1))) {fputs("Missing ordinarily earned qualification/availability\n",stderr);goto done;}
    p.mode=e.mode=mode;p.target=initial_target;p.manage_gear=1;p.timed_feedback=1;p.complete_flight=1;p.escort_flight=mode==4;
    p.force_return=mode==5;p.tour_flight=mode==5;p.rescue_flight=mode==6;p.cruise_flight=mode==7;
    p.new_final_flight=p.final_flight=p.final_sequence=mode==8;
    p.avoid_cruise_region=mode==8 && rate==50;
    p.campaign_flight=1;p.patrol_flight=mode==3;
    p.carrier_wire_return=p.wait_for_approach_height=p.mission_check_route=mode!=3;
    p.touchdown_approach=p.approach_at_standoff_height=mode!=3;
    /* The changed missile flight time changes the combat/return handoff.
     * Aim below deck height before the wire, using ordinary pilot controls. */
    p.early_wire_descent=mode!=3?2:0;
    /* The pilot selects combat and return controls from live observations. */
    g->flight_cadence.enabled=1;g->simulation_draw=1;
#ifdef FA18_COMPACT_VIDEO
    native_chunky_attach(g,output,canvas,g);output->defer_publication=1;
#else
    native_presentation_init(presentation);if(rate) g->presentation=presentation;
#endif
    if(rate) native_simulation_time_init(&g->simulation_time,rate);
#ifndef FA18_AMIGA
    if(x7) native_simulation_time_init_source_x7(&g->simulation_time);
#endif
    native_clock_set_source(rate?read_clock:NULL,NULL);g->observe_frame=observe;g->frame_context=&e;
    fprintf(e.trace,"{\"format\":\"FA18_FULL_MISSION_V1\",\"rate\":\"%s\",\"mode\":%u,\"demo_guidance\":false,\"flight_state_seeded\":false,",argv[3],mode);
#ifdef FA18_COMPACT_VIDEO
    fputs("\"indexed\":true,",e.trace);
#else
    fputs("\"indexed\":false,",e.trace);
#endif
#ifdef FA18_AMIGA
    fputs("\"amiga_abi\":true,",e.trace);
#else
    fputs("\"amiga_abi\":false,",e.trace);
#endif
    fputs("\"regions\":[",e.trace);
    for(unsigned i=0;i<4;++i) {
        const OriginalAddress region=pilot_read_u32(0xc29720u+4*i);
        fprintf(e.trace,"%s[%d,%d,%d,%d]",i?",":"",pilot_read_s16(region),pilot_read_s16(region+2),pilot_read_s16(region+4),pilot_read_s16(region+6));
    }
    fputs("]}\n",e.trace);
    unsigned pal_phase=0,flight_phase=0,escape=0,input_tick=~0u;int released=0,earned=0,menu=0;
    const unsigned steps=(unsigned)((uint64_t)seconds*numerator/denominator);
    amiga_runtime_memory_lock(1);
    for(unsigned step=0;step<steps;++step) {
        pal_phase+=50*denominator;const int pal=pal_phase>=numerator;if(pal) pal_phase-=numerator;
        /* E9K's F tick is delivered at the first service with that tick in
         * main.c, including an intervening non-PAL 60 Hz step. Match it so
         * the generated controls can be verified in the actual executable. */
        pilot_observe(g);
        if(g->ticks!=input_tick) {
            input_tick=g->ticks;
            if(g->ticks<prefix_end) {
                while(prefix_ready && prefix_frame<=g->ticks) {
                    mission_pilot_event(&p,g,prefix_key,prefix_down);
                    prefix_ready=fscanf(prefix," F %u K %d %*d %*d %d",&prefix_frame,&prefix_key,&prefix_down)==3;
                }
            } else if(!earned) {
                if(prefix && !prefix_finished) {
                    if(prefix_ready || g->screen!=NATIVE_MENU ||
                       (mode>3 && !pilot_read_u8(pilot_read_u32(MODE_TABLE)+18+mode-1))) {
                        fputs("Prefix did not earn the next mission and return to menu\n",stderr);break;
                    }
                    before=pilot_read_u16(pilot_read_u32(MODE_TABLE)+56);grade=pilot_read_u8(pilot_read_u32(MODE_TABLE)+18+mode);
                    unsigned next=pilot_read_u8(pilot_read_u32(MODE_TABLE)+6)+1;
                    if(next<3 || next>8) next=3;
                    prefix_next=next==mode;
                    prefix_finished=1;
                }
                inputs(&p,g);
            }
            else {
                if(!released) {
                    const int held[]={p.rudder,p.pitch,p.roll,p.throttle,p.fire,p.hook};
                    for(unsigned i=0;i<sizeof held/sizeof held[0];++i) if(held[i]) mission_pilot_event(&p,g,held[i],0);
                    released=1;
                }
                if(!escape && pilot_read_u8(PLAYER_PHASE)==4 && pilot_read_s8(MESSAGE_STATE_C)<0) {
                    escape=g->ticks;mission_pilot_event(&p,g,304,1);mission_pilot_event(&p,g,27,1);
                }
                if(escape && g->ticks==escape+2) {mission_pilot_event(&p,g,27,0);mission_pilot_event(&p,g,304,0);}
            }
        }
        now=(uint64_t)(step+1)*1000000*denominator/numerator;
        int due=1;
        if(rate==25 || rate==30) {flight_phase+=rate;due=flight_phase>=numerator;if(due)flight_phase-=numerator;}
        native_frontend_service(g,pal,due,(NativeCounter)now);if(pal) native_audio_advance(&g->audio,960,48000);
        if(sink_sub && p.started && !sub_hit) {
            NativeCarrierSub *old=native_carrier_sub_bind(&g->carrier_sub);
            ControlRecord *sub=&native_game_image.control[NATIVE_CARRIER_SUB_SLOT];
            sub_hit=native_carrier_sub_hit(sub,&native_game_image.control[0],3);
            native_carrier_sub_bind(old);
            if(sub_hit) fprintf(e.trace,"{\"controlled_sub_damage\":true,\"tick\":%u}\n",g->ticks);
        }
        if(sink_sub && g->carrier_sub.sunk && !sub_sunk) {
            sub_sunk=1;fprintf(e.trace,"{\"sub_sunk\":true,\"tick\":%u,\"expired_aircraft\":%u}\n",g->ticks,native_game_image.scene_dispatch_aux);
        }
        pilot_observe(g);
        if(g->demo_corrections || amiga_runtime_memory_violations() || ferror(e.trace) ||
           ftell(e.trace)>32L*1024*1024 || g->postflight_resets) break;
        if(p.started && !earned) {
            if((pilot_read_u8(CONTROL_RECORDS+32)&2) || (pilot_read_u8(PLAYER_PHASE)==0xfe || pilot_read_u8(PLAYER_PHASE)==2)) break;
            if(pilot_read_u16(pilot_read_u32(MODE_TABLE)+56)!=before) {earned=1;e.result_tick=g->ticks;}
        }
        if(earned && escape && g->ticks>escape+2 && g->screen==NATIVE_MENU && pilot_read_u32(STAGE_CALLBACK)==0xc0fcb4) {menu=1;break;}
    }
    amiga_runtime_memory_lock(0);native_clock_set_source(NULL,NULL);
    if(sink_sub && (!sub_hit || !sub_sunk)) {fputs("Submarine damage/removal did not execute\n",stderr);goto done;}
    uint8_t saved[78];int saved_equal=0,reloaded=0;
    FILE *file=fopen(g->config_path,"rb");
    if(file) {saved_equal=fread(saved,1,sizeof saved,file)==sizeof saved && fgetc(file)==EOF;if(fclose(file)) saved_equal=0;}
    for(unsigned i=0;saved_equal && i<sizeof saved;++i) saved_equal=saved[i]==pilot_read_u8(pilot_read_u32(MODE_TABLE)+i);
    const unsigned completions=pilot_read_u16(pilot_read_u32(MODE_TABLE)+56),new_grade=pilot_read_u8(pilot_read_u32(MODE_TABLE)+18+mode);
    const unsigned damage=pilot_read_u8(CONTROL_RECORDS+32),speed=pilot_read_u16(CONTROL_RECORDS+110);
    result=!(earned && menu && p.objective && e.airborne && e.landed && e.gear_up && e.gear_down &&
        (mode==3 || e.wire) && !speed && !(damage&2) && !g->postflight_resets && !g->input_count &&
        completions==before+1 && new_grade==(grade<3?grade+1:3) && saved_equal && !amiga_runtime_memory_violations());
    fprintf(e.trace,"{\"finished\":true,\"success\":%s,\"us\":%llu,\"tick\":%u,\"mode\":%u,\"stage\":%u,\"phase\":%u,"
        "\"airborne\":%d,\"objective\":%u,\"landed\":%d,\"gear_up\":%d,\"gear_down\":%d,\"wire\":%d,\"menu\":%d,"
        "\"stock\":%u,\"gun\":%u,\"damage_flags\":%u,\"speed\":%u,\"completions_before\":%u,\"completions_after\":%u,"
        "\"result_tick\":%u,\"saved_equal\":%d,\"physics_steps\":%u,\"source_steps\":%u,\"resets\":%u,\"queued\":%u,\"violations\":%u}\n",
        result?"false":"true",now,g->ticks,pilot_read_u8(MODE_SELECT),pilot_read_u32(STAGE_CALLBACK),pilot_read_u8(PLAYER_PHASE),e.airborne,p.objective,
        e.landed,e.gear_up,e.gear_down,e.wire,menu,pilot_read_u8(CONTROL_RECORDS+95),pilot_read_u16(CONTROL_RECORDS+96),damage,speed,before,completions,
        e.result_tick,saved_equal,g->simulation_time.steps,g->simulation_time.source_steps,g->postflight_resets,g->input_count,(unsigned)amiga_runtime_memory_violations());
    if(snprintf(path,sizeof path,"%s.final.dat",argv[6])>=(int)sizeof path) result=1;
    else {
        file=fopen(path,"wb");
        if(!file) result=1;
        else {
            int written=fwrite(g->storage.buffers,1,0x80000,file)==0x80000 &&
                        fwrite(g->storage.source,1,0x80000,file)==0x80000;
            if(fclose(file) || !written) result=1;
        }
    }
    fputs("{\"cold_reload_performed\":false,\"next_mission_check\":\"separate process\"}\n",e.trace);
    printf("mode=%u rate=%s success=%d ticks=%u samples=%u\n",mode,argv[3],!result,e.result_tick,e.samples);

done:
    if(prefix) fclose(prefix);
    amiga_runtime_memory_lock(0);native_clock_set_source(NULL,NULL);
    if(opened) native_frontend_close(g);
    if(p.keys && fclose(p.keys)) result=1;
    if(e.trace && fclose(e.trace)) result=1;
#ifdef FA18_COMPACT_VIDEO
    if(output) {if(output->plane_accesses) result=1;native_chunky_detach(output);}
    free(canvas);free(output);
#else
    free(presentation);
#endif
    free(g);return result;
}
