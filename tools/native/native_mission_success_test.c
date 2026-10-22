/* Validation pilot for normally reached mission objectives and landing.
 * Only keyboard events are delivered; all flight and outcome RAM is read-only. */
#include "game/frontend.h"
#include "game/globals.h"
#include "mission_pilot.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game/game_image.h"
#include "tool_memory.h"

typedef struct {
    const char *prefix;
    uint8_t *before, *entry_before;
    unsigned body, captures, entries, first_tick, entry_tick, iteration, window, combat_window, formation_window, rescue_window;
    unsigned entry_keys[256], key_count;
    unsigned mode, formation_length;
    unsigned capture_from, capture_until;
    int force_return, sequence, following_result, restarted, wrap_probe, tour_flight;
    uint16_t saved_tick, contact, completions, speed;
    uint16_t radar_hits, gun_hits, infrared_hits, pod_offset, pod_flags;
    int16_t pod_lifetime;
    int16_t proximity_gate;
    uint8_t enemy_expiries, admitted;
    uint8_t phase, region, confirmation, message_b, message_c, entry_phase, previous_entry_phase, entry_modifier, entry_control;
    gaddr stage, previous_stage, entry_stage, previous_entry_stage;
    int begun, keep_entry, airborne, landed;
} Observation;

static void copy_ram(uint8_t *destination,const NativeFrontend *game) {
    memcpy(destination,game->storage.buffers,0x80000);
    memcpy(destination+0x80000,game->storage.source,0x80000);
}
static void snapshot(const Observation *run,const char *tag,unsigned index,
                     const char *suffix,const uint8_t *data) {
    char path[4096];
    int size=snprintf(path,sizeof path,"%s.%s.%u.%s.dat",run->prefix,tag,index,suffix);
    if(size<0 || size>=(int)sizeof path) abort();
    FILE *file=fopen(path,"wb");
    if(!file) {perror(path);abort();}
    int written=fwrite(data,1,0x100000,file)==0x100000;
    if(fclose(file) || !written) {fprintf(stderr,"Cannot write %s\n",path);abort();}
}
static void capture_budget(const Observation *run) {
    /* At most 480 MiB before comparison; passing cases are then removed. */
    if(run->captures+run->entries>=240) {
        fputs("Mission capture budget exhausted\n",stderr);abort();
    }
}
static int capture_tick(const Observation *run,unsigned tick) {
    return tick>=run->capture_from && (!run->capture_until || tick<=run->capture_until);
}
static void observe(NativeFrontend *game,enum NativeFrameBoundary boundary,
                    uint16_t saved_tick,void *context) {
    Observation *run=context;
    if(boundary==NATIVE_FRAME_INPUT_BEGIN) {
        run->entry_stage=native_game_image.page.c1.vars.stage_callback;run->entry_phase=native_game_image.page.c4.vars.player_phase;
        run->entry_tick=game->ticks;run->key_count=game->input_count;
        int objective_key=0;
        if(run->mode==6 || run->mode==8) for(unsigned i=0;i<run->key_count;++i) {
            const uint8_t key=game->input_keys[(game->input_read+i)&255u]&0x7fu;
            if(run->mode==6 && (key==0x60 || key==0x23)) objective_key=1;
            if(run->mode==8 && (key==0x23 || key==0x33)) objective_key=1;
        }
        run->keep_entry=capture_tick(run,game->ticks) && (run->entry_stage!=run->previous_entry_stage ||
            run->entry_phase!=run->previous_entry_phase || run->entry_stage==ROUTINE_AFTER_EVENT || objective_key ||
            (run->following_result && (run->key_count ||
             (run->entry_phase==0xfc && native_game_image.page.c4.vars.message_state_b && native_game_image.page.c4.vars.message_state_c))));
        if(run->keep_entry) {
            copy_ram(run->entry_before,game);
            run->entry_modifier=native_game_image.page.c4.vars.key_state;run->entry_control=native_game_image.page.c4.vars.command_block_flags;
            for(unsigned i=0;i<run->key_count;++i)
                run->entry_keys[i]=game->input_keys[(game->input_read+i)&255u];
        }
        run->previous_entry_stage=run->entry_stage;
        run->previous_entry_phase=run->entry_phase;
        return;
    }
    if(boundary==NATIVE_FRAME_BODY_BEGIN) {
        if(run->begun) abort();
        run->begun=1;++run->body;
        run->first_tick=game->ticks;run->saved_tick=saved_tick;
        run->iteration=game->update_iterations;run->stage=native_game_image.page.c1.vars.stage_callback;
        run->phase=native_game_image.page.c4.vars.player_phase;run->contact=CONTROL_RECORD(CONTROL_RECORDS)->u00.s00.u02.f02w;
        run->region=CONTROL_RECORD(CONTROL_RECORDS)->u04.s04.u04.s04.state;run->speed=CONTROL_RECORD(CONTROL_RECORDS)->f6E;
        run->confirmation=native_game_image.page.c4.vars.player_flags_f;
        run->message_b=native_game_image.page.c4.vars.message_state_b;run->message_c=native_game_image.page.c4.vars.message_state_c;
        run->completions=GAME_REF(Shape_b0_w4_b6_and_5_more_fb4583, native_game_image.page.c1.vars.mode_table)->w38;
        run->radar_hits=GAME_REF(Shape_b0_w4_b6_and_5_more_fb4583, native_game_image.page.c1.vars.mode_table)->w44;
        run->gun_hits=GAME_REF(Shape_b0_w4_b6_and_5_more_fb4583, native_game_image.page.c1.vars.mode_table)->w3C;
        run->infrared_hits=GAME_REF(Shape_b0_w4_b6_and_5_more_fb4583, native_game_image.page.c1.vars.mode_table)->w40;
        run->pod_offset=run->mode==6?native_game_image.page.c4.vars.mission_counter:0;
        run->pod_flags=run->pod_offset?rd_u16(GAME_ADDR(ControlRecord, CONTROL_RECORDS, u00.s00.u00.head) + run->pod_offset):0;
        run->pod_lifetime=run->pod_offset?rd_s16(GAME_ADDR(ControlRecord, CONTROL_RECORDS, u00.s00.u00.head) + run->pod_offset + 76):0;
        run->enemy_expiries=native_game_image.page.c4.vars.scene_dispatch_aux;
        run->admitted=native_game_image.page.c4.vars.scene_dispatch_admitted;
        run->proximity_gate=native_game_image.page.c4.vars.scene_dispatch_gate;
        copy_ram(run->before,game);
        if(run->keep_entry) {
            capture_budget(run);
            snapshot(run,"entry",run->entries,"before",run->entry_before);
            snapshot(run,"entry",run->entries,"after",run->before);
            printf("{\"entry\":%u,\"iteration\":%u,\"stage\":\"%06X\",\"tick\":%u,\"keys\":[",
                run->entries++,run->iteration,run->entry_stage,run->entry_tick);
            for(unsigned i=0;i<run->key_count;++i) printf("%s%u",i?",":"",run->entry_keys[i]);
            printf("],\"phase_before\":%u,\"phase_after\":%u,\"completions\":%u,\"wrap_probe\":%s,"
                   "\"modifier_before\":%u,\"modifier_after\":%u,\"control_before\":%u,\"control_after\":%u}\n",
                run->entry_phase,run->phase,run->completions,run->wrap_probe?"true":"false",
                run->entry_modifier,native_game_image.page.c4.vars.key_state,run->entry_control,native_game_image.page.c4.vars.command_block_flags);
            run->keep_entry=0;
        }
        if(run->following_result && run->entry_stage==ROUTINE_AFTER_VIEWPORT && run->stage==STAGE_C0FCB4) run->restarted=1;
        return;
    }
    /* Menu ticks can publish BODY_END without entering a flight body. */
    if(!run->begun) return;
    run->begun=0;
    const uint16_t contact=CONTROL_RECORD(CONTROL_RECORDS)->u00.s00.u02.f02w,speed=CONTROL_RECORD(CONTROL_RECORDS)->f6E;
    const uint8_t phase=native_game_image.page.c4.vars.player_phase,region=CONTROL_RECORD(CONTROL_RECORDS)->u04.s04.u04.s04.state;
    const uint8_t confirmation=native_game_image.page.c4.vars.player_flags_f;
    const uint8_t message_b=native_game_image.page.c4.vars.message_state_b,message_c=native_game_image.page.c4.vars.message_state_c;
    const uint16_t completions=GAME_REF(Shape_b0_w4_b6_and_5_more_fb4583, native_game_image.page.c1.vars.mode_table)->w38;
    const uint16_t radar_hits=GAME_REF(Shape_b0_w4_b6_and_5_more_fb4583, native_game_image.page.c1.vars.mode_table)->w44;
    const uint16_t gun_hits=GAME_REF(Shape_b0_w4_b6_and_5_more_fb4583, native_game_image.page.c1.vars.mode_table)->w3C;
    const uint8_t enemy_expiries=native_game_image.page.c4.vars.scene_dispatch_aux;
    const int16_t proximity_gate=native_game_image.page.c4.vars.scene_dispatch_gate;
    if(run->force_return && run->proximity_gate>=0 && proximity_gate<run->proximity_gate) {
        const int limit=((int8_t)native_game_image.page.c4.vars.scene_dispatch_limit);
        printf("{\"proximity\":true,\"body\":%u,\"before_tick\":%u,\"after_tick\":%u,"
               "\"gate_before\":%d,\"gate_after\":%d,\"distance_limit\":%u,"
               "\"player_fixed\":[%d,%d,%d],\"stolen_fixed\":[%d,%d,%d]}\n",
               run->body,run->first_tick,game->ticks,run->proximity_gate,proximity_gate,
               limit>=3?0x18000u:limit>=2?0x24000u:0x30000u,
               ((int32_t)CONTROL_RECORD(CONTROL_RECORDS)->u14.position_x),CONTROL_RECORD(CONTROL_RECORDS)->position_y,((int32_t)CONTROL_RECORD(CONTROL_RECORDS)->position_z),
               rd_s32(GAME_ADDR(ControlRecord, CONTROL_RECORDS, u14.position_x) + 2048),rd_s32(GAME_ADDR(ControlRecord, CONTROL_RECORDS, position_y) + 2048),rd_s32(GAME_ADDR(ControlRecord, CONTROL_RECORDS, position_z) + 2048));
    }
    if(run->force_return && ((run->proximity_gate==200 && proximity_gate<200 && proximity_gate>=0) ||
                            (run->proximity_gate>=0 && proximity_gate<0)))
        run->formation_window=run->formation_length;
    const uint16_t infrared_hits=GAME_REF(Shape_b0_w4_b6_and_5_more_fb4583, native_game_image.page.c1.vars.mode_table)->w40;
    const int final_hit=run->mode==8 && infrared_hits!=run->infrared_hits;
    const gaddr cruise=CONTROL_RECORDS+0x800u;
    const uint8_t *cruise_before=run->before+0x80000+cruise-0xc00000;
    const int cruise_hit=run->mode==7 && !(cruise_before[32]&2u) && (GAME_REF(Shape_w0_b1_w6_and_7_more_fb1652, cruise)->b20&2u);
    if(run->mode==7 && (GAME_REF(Shape_w0_b1_w6_and_7_more_fb1652, cruise)->b62==0x15 || cruise_before[98]==0x15) &&
       (cruise_hit || cruise_before[1]!=GAME_REF(Shape_w0_b1_w6_and_7_more_fb1652, cruise)->u00.s00.b1 || phase!=run->phase)) {
        printf("{\"cruise_event\":true,\"body\":%u,\"tick\":%u,\"phase_before\":%u,\"phase_after\":%u,"
               "\"sequence_phase\":%u,\"kind\":%u,\"flags_before\":%u,\"flags_after\":%u,"
               "\"cause_before\":%u,\"cause_after\":%u,\"intercept\":%s,\"cell\":[%u,%u],"
               "\"timer\":%d,\"position_fixed\":[%d,%d,%d]}\n",
            run->body,game->ticks,run->phase,phase,native_game_image.page.c4.vars.sequence_phase,GAME_REF(Shape_w0_b1_w6_and_7_more_fb1652, cruise)->b62,
            cruise_before[0]*256u+cruise_before[1],GAME_REF(Shape_w0_b1_w6_and_7_more_fb1652, cruise)->u00.w0,cruise_before[32],GAME_REF(Shape_w0_b1_w6_and_7_more_fb1652, cruise)->b20,
            cruise_hit?"true":"false",GAME_REF(Shape_w0_b1_w6_and_7_more_fb1652, cruise)->w6,GAME_REF(Shape_w0_b1_w6_and_7_more_fb1652, cruise)->wC,GAME_REF(Shape_w0_b1_w6_and_7_more_fb1652, cruise)->w4C,
            GAME_REF(Shape_w0_b1_w6_and_7_more_fb1652, cruise)->l14,GAME_REF(Shape_w0_b1_w6_and_7_more_fb1652, cruise)->l18,GAME_REF(Shape_w0_b1_w6_and_7_more_fb1652, cruise)->l1C);
    }
    const uint16_t pod_offset=run->mode==6?native_game_image.page.c4.vars.mission_counter:0;
    const gaddr pod=CONTROL_RECORDS+pod_offset,site=CONTROL_RECORDS+0x1600u;
    const uint16_t pod_flags=pod_offset?GAME_REF(Shape_w0_l14_l18_l1C_w4C_b62, pod)->w0:0;
    const int16_t pod_lifetime=pod_offset?GAME_REF(Shape_w0_l14_l18_l1C_w4C_b62, pod)->w4C:0;
    const int pod_launch=pod_offset && !run->pod_offset;
    const int pod_contact=pod_offset && (pod_flags&0x8000u) && !(run->pod_flags&0x8000u);
    if(pod_launch || pod_contact) run->rescue_window=20;
    if(run->mode==6 && pod_offset && (pod_launch || pod_contact || phase!=run->phase ||
       (pod_offset && pod_lifetime<=0 && run->pod_lifetime>0))) {
        printf("{\"rescue_event\":true,\"body\":%u,\"tick\":%u,\"phase_before\":%u,\"phase_after\":%u,"
               "\"sequence_phase\":%u,\"pod_offset\":%u,\"launch\":%s,\"contact\":%s,"
               "\"flags_before\":%u,\"flags_after\":%u,\"kind\":%u,\"timer_before\":%d,\"timer_after\":%d,"
               "\"pod_fixed\":[%d,%d,%d],\"site_fixed\":[%d,%d,%d]}\n",
            run->body,game->ticks,run->phase,phase,native_game_image.page.c4.vars.sequence_phase,pod_offset,
            pod_launch?"true":"false",pod_contact?"true":"false",run->pod_flags,pod_flags,
            pod_offset?GAME_REF(Shape_w0_l14_l18_l1C_w4C_b62, pod)->b62:0,run->pod_lifetime,pod_lifetime,
            GAME_REF(Shape_w0_l14_l18_l1C_w4C_b62, pod)->l14,GAME_REF(Shape_w0_l14_l18_l1C_w4C_b62, pod)->l18,GAME_REF(Shape_w0_l14_l18_l1C_w4C_b62, pod)->l1C,
            GAME_REF(Shape_l14_l18_l1C, site)->l14,GAME_REF(Shape_l14_l18_l1C, site)->l18,GAME_REF(Shape_l14_l18_l1C, site)->l1C);
    }
    if((run->mode==4 || run->mode==5 || run->mode==7 || run->mode==8) &&
       (radar_hits!=run->radar_hits || gun_hits!=run->gun_hits || final_hit || cruise_hit))
        run->combat_window=20; /* Include the original 15-tick expiry and its boundary. */
    if(native_game_image.page.c4.vars.mode_select==run->mode && run->stage==STAGE_AFTER_EXPIRY && !(contact&0x80)) run->airborne=1;
    const int touchdown=run->airborne && !run->landed && (contact&0x80);
    /* These approaches touch the deck before crossing the wire; cover the save
     * as well as the contact transition, inside the unchanged capture cap. */
    if(touchdown) {run->landed=1;run->window=run->sequence?(run->mode==6 || run->mode==7?80u:64u):96u;}
    /* C0A3EA admits carrier contact for pose three, runway contact otherwise. */
    const unsigned region_mask=native_game_image.page.c4.vars.scene_pose_entry==3?0xc0u:4u;
    const int ready=run->landed && (region&region_mask) && !speed;
    const int ready_before=run->landed && (run->region&region_mask) && !run->speed;
    const int keep=capture_tick(run,run->first_tick) && (run->stage!=run->previous_stage || run->body%(run->mode==3?512:1024)==0 ||
        run->window || run->combat_window || run->formation_window || run->rescue_window || phase!=run->phase || completions!=run->completions ||
        ((contact^run->contact)&(run->force_return?0x84:0x80)) || confirmation!=run->confirmation ||
        (run->landed && ((region^run->region)&region_mask)) || (ready && !ready_before) ||
        radar_hits!=run->radar_hits || gun_hits!=run->gun_hits || final_hit ||
        (run->following_result && (message_b!=run->message_b || message_c!=run->message_c)) ||
        ((run->mode==4 || run->mode==5 || run->mode==8) && enemy_expiries!=run->enemy_expiries) ||
        (run->mode==8 && native_game_image.page.c4.vars.scene_dispatch_admitted!=run->admitted));
    if(run->mode==8 && (run->stage!=run->previous_stage || phase!=run->phase ||
       enemy_expiries!=run->enemy_expiries || native_game_image.page.c4.vars.scene_dispatch_admitted!=run->admitted)) {
        printf("{\"final_mission_counter\":true,\"body\":%u,\"tick\":%u,\"stage\":\"%06X\","
               "\"phase_before\":%u,\"phase_after\":%u,\"sequence_phase\":%u,"
               "\"admitted_before\":%u,\"admitted_after\":%u,\"expiries_before\":%u,\"expiries_after\":%u,\"wrap_probe\":%s,\"records\":[",
            run->body,game->ticks,run->stage,run->phase,phase,native_game_image.page.c4.vars.sequence_phase,run->admitted,
            native_game_image.page.c4.vars.scene_dispatch_admitted,run->enemy_expiries,enemy_expiries,run->wrap_probe?"true":"false");
        for(unsigned slot=4;slot<=14;slot+=2) {
            const gaddr record=CONTROL_RECORDS+512*slot;
            const uint8_t *before=run->before+0x80000+record-0xc00000;
            printf("%s{\"slot\":%u,\"kind\":%u,\"flags_before\":%u,\"flags_after\":%u,"
                   "\"contact\":%u,\"lifetime_before\":%d,\"lifetime_after\":%d}",
                slot==4?"":",",slot,GAME_REF(Shape_w0_w2_w4C_b62, record)->b62,before[0]*256u+before[1],GAME_REF(Shape_w0_w2_w4C_b62, record)->w0,
                GAME_REF(Shape_w0_w2_w4C_b62, record)->w2,(int16_t)(before[76]*256u+before[77]),GAME_REF(Shape_w0_w2_w4C_b62, record)->w4C);
        }
        puts("]}");
    }
    if(run->mode==4 && !run->phase && phase==0xff) {
        const gaddr escort=CONTROL_RECORDS+512*4;
        printf("{\"escort_objective\":true,\"body\":%u,\"tick\":%u,\"flags\":%u,\"contact\":%u,"
               "\"cell\":[%u,%u],\"speed\":%u,\"enemy_flags\":[%u,%u]}\n",
            run->body,game->ticks,GAME_REF(Shape_w0_w2_w6_wC_w6C, escort)->w0,GAME_REF(Shape_w0_w2_w6_wC_w6C, escort)->w2,GAME_REF(Shape_w0_w2_w6_wC_w6C, escort)->w6,GAME_REF(Shape_w0_w2_w6_wC_w6C, escort)->wC,
            GAME_REF(Shape_w0_w2_w6_wC_w6C, escort)->w6C,rd_u16(GAME_ADDR(ControlRecord, CONTROL_RECORDS, u00.s00.u00.head) + 512*8),rd_u16(GAME_ADDR(ControlRecord, CONTROL_RECORDS, u00.s00.u00.head) + 512*10));
    }
    if(radar_hits!=run->radar_hits || gun_hits!=run->gun_hits || final_hit) {
        printf("{\"weapon_hit\":true,\"body\":%u,\"gun_before\":%u,\"gun_after\":%u,"
               "\"radar_before\":%u,\"radar_after\":%u,\"infrared_before\":%u,\"infrared_after\":%u,\"records\":[",
            run->body,run->gun_hits,gun_hits,run->radar_hits,radar_hits,run->infrared_hits,infrared_hits);
        for(unsigned slot=4;slot<=(run->mode==8?14u:run->tour_flight?12u:10u);slot+=2) {
            const gaddr record=CONTROL_RECORDS+512*slot;
            const uint8_t *before=run->before+0x80000+record-0xc00000;
            printf("%s{\"slot\":%u,\"flags_before\":%u,\"flags_after\":%u,\"lifetime\":%d}",
                slot==4?"":",",slot,before[0]*256u+before[1],GAME_REF(Shape_w0_w2_w4C_b62, record)->w0,GAME_REF(Shape_w0_w2_w4C_b62, record)->w4C);
        }
        puts("]}");
    }
    if(keep) {
        capture_budget(run);
        snapshot(run,"body",run->captures,"before",run->before);
        /* The entry buffer is free until the next INPUT_BEGIN. */
        copy_ram(run->entry_before,game);
        snapshot(run,"body",run->captures,"after",run->entry_before);
        printf("{\"capture\":%u,\"body\":%u,\"iteration\":%u,\"stage\":\"%06X\","
               "\"before_tick\":%u,\"after_tick\":%u,\"saved_tick\":%u,\"owner_exit\":%s,"
               "\"phase_before\":%u,\"phase_after\":%u,\"contact_before\":%u,\"contact_after\":%u,"
               "\"confirmation_before\":%u,\"confirmation_after\":%u,\"selected\":%d,"
               "\"view_record\":%u,\"region_before\":%u,\"region_after\":%u,\"speed\":%u,"
               "\"completions_before\":%u,\"completions_after\":%u,"
               "\"touchdown\":%s,\"landing_window\":%s,\"ready\":%s,"
               "\"combat_window\":%s,\"enemy_expiries_before\":%u,\"enemy_expiries_after\":%u,"
               "\"proximity_gate_before\":%d,\"proximity_gate_after\":%d,\"formation_window\":%s,\"rescue_window\":%s,"
               "\"message_b_before\":%u,\"message_b_after\":%u,\"message_c_before\":%u,\"message_c_after\":%u,\"wrap_probe\":%s}\n",
               run->captures++,run->body,run->iteration,run->stage,run->first_tick,game->ticks,
               run->saved_tick,boundary==NATIVE_FRAME_OWNER_EXIT?"true":"false",
               run->phase,phase,run->contact,contact,run->confirmation,confirmation,
               native_game_image.page.c4.vars.selected_record,((uint16_t)native_game_image.page.c4.vars.view_record),run->region,region,speed,
               run->completions,completions,touchdown?"true":"false",
               run->window?"true":"false",ready?"true":"false",run->combat_window?"true":"false",
               run->enemy_expiries,enemy_expiries,run->proximity_gate,proximity_gate,
               run->formation_window?"true":"false",run->rescue_window?"true":"false",run->message_b,message_b,run->message_c,message_c,run->wrap_probe?"true":"false");
    }
    if(run->window) --run->window;
    if(run->combat_window) --run->combat_window;
    if(run->formation_window) --run->formation_window;
    if(run->rescue_window) --run->rescue_window;
    run->previous_stage=run->stage;
}

int main(int argc,char **argv) {
    /* Mission success gates and bounded normal-input diagnostics. */
    if(argc!=5 && argc!=6) {
        fputs("Usage: mission_success_test ADF fresh-save keys capture-prefix [3|4-mission|4-success|4-sequence|5|5-formation|5-mission|5-success|3-sequence|5-sequence|5-tour|6-rescue|6-sequence|7-success|7-sequence|8-success|8-sequence|8-tour]\n",stderr);
        return 1;
    }
    NativeFrontend *game=calloc(1,sizeof *game);MissionPilot pilot={.mode=3};Observation run={0};
    char error[256];int result=1;
    if(argc==6) {
        pilot.tour_flight=!strcmp(argv[5],"5-tour");
        pilot.new_final_flight=!strcmp(argv[5],"8-tour");
        pilot.escort_flight=!strcmp(argv[5],"4-success") || !strcmp(argv[5],"4-sequence");
        pilot.final_flight=pilot.new_final_flight || !strcmp(argv[5],"8-success") || !strcmp(argv[5],"8-sequence");
        pilot.final_sequence=pilot.new_final_flight || !strcmp(argv[5],"8-sequence");
        pilot.rescue_flight=!strcmp(argv[5],"6-rescue") || !strcmp(argv[5],"6-sequence");
        pilot.cruise_flight=!strcmp(argv[5],"7-success") || !strcmp(argv[5],"7-sequence");
        run.sequence=pilot.tour_flight || pilot.new_final_flight || !strcmp(argv[5],"3-sequence") || !strcmp(argv[5],"5-sequence") || !strcmp(argv[5],"4-sequence") || !strcmp(argv[5],"6-sequence") || !strcmp(argv[5],"7-sequence") || !strcmp(argv[5],"8-sequence");
        pilot.complete_flight=pilot.tour_flight || pilot.escort_flight || pilot.final_flight || pilot.rescue_flight || pilot.cruise_flight || !strcmp(argv[5],"4-mission") || !strcmp(argv[5],"5-mission") || !strcmp(argv[5],"5-success") || !strcmp(argv[5],"5-sequence");
        pilot.force_return=!strcmp(argv[5],"5-formation") || !strcmp(argv[5],"5-mission") ||
            !strcmp(argv[5],"5-success") || !strcmp(argv[5],"5-sequence") || pilot.tour_flight;
        pilot.mode=pilot.force_return?5u:(unsigned)atoi(argv[5]);
    }
    if(pilot.mode!=3 && pilot.mode!=4 && pilot.mode!=5 && !(pilot.mode==6 && pilot.rescue_flight) && !(pilot.mode==7 && pilot.cruise_flight) && !(pilot.mode==8 && pilot.final_flight)) {
        fprintf(stderr,"Unsupported mission mode: %s\n",argv[5]);
        goto done;
    }
    run.mode=pilot.mode;
    run.tour_flight=pilot.tour_flight;
    run.force_return=pilot.force_return;
    const char *capture_from=getenv("FA18_MISSION_CAPTURE_FROM_TICK"),*capture_until=getenv("FA18_MISSION_CAPTURE_UNTIL_TICK");
    run.capture_from=capture_from?(unsigned)strtoul(capture_from,NULL,10):0;
    run.capture_until=capture_until?(unsigned)strtoul(capture_until,NULL,10):0;
    /* Sequence coverage reserves 64 landing bodies and the later callbacks
     * inside the same 480 MiB cap; success gates retain their longer windows. */
    run.formation_length=pilot.complete_flight?16u:32u;
    if(argc==6 && (!strcmp(argv[5],"5-success") || !strcmp(argv[5],"5-sequence") || pilot.tour_flight)) run.formation_length=4;
    run.prefix=argv[4];run.before=malloc(0x100000);run.entry_before=malloc(0x100000);
    if(!game || !run.before || !run.entry_before) goto done;
    pilot.keys=fopen(argv[3],"w");
    if(!pilot.keys) goto done;
    fputs("E9K_INPUT_V1\n",pilot.keys);
    if(!native_frontend_open(game,argv[1],argv[2],error,sizeof error)) {fprintf(stderr,"%s\n",error);goto done;}
    if((pilot.final_flight || pilot.cruise_flight) && !rd_u8(GAME_ADDR(Shape_b0_w4_b6_and_5_more_fb4583, native_game_image.page.c1.vars.mode_table, b12) + pilot.mode - 1)) {
        fputs("Mission requires a saved pilot with original availability already loaded\n",stderr);goto done;
    }
    game->observe_frame=observe;game->frame_context=&run;
    const unsigned times[]={1800,3000,4500,6500,8000,14500};
    const int keys[]={32,54,282+(int)pilot.mode-3,13,13,50};
    const char *end=getenv("FA18_MISSION_END_TICK");
    const unsigned end_tick=end?(unsigned)strtoul(end,NULL,10):pilot.mode==3?32000u:60000u;
    while(game->ticks<end_tick) {
        for(unsigned i=0;i<(pilot.mode==3?6u:5u);++i) {
            if(game->ticks==times[i]) mission_pilot_event(&pilot,game,keys[i],1);
            if(game->ticks==times[i]+2) mission_pilot_event(&pilot,game,keys[i],0);
        }
        if(pilot.target_press && game->ticks==pilot.target_press+2) mission_pilot_event(&pilot,game,116,0);
        if(pilot.weapon_press && game->ticks==pilot.weapon_press+2) mission_pilot_event(&pilot,game,13,0);
        if(pilot.defense_tick && game->ticks==pilot.defense_tick+2) mission_pilot_event(&pilot,game,pilot.defense_key,0);
        if(pilot.rescue_drop_tick && game->ticks==pilot.rescue_drop_tick+6) mission_pilot_event(&pilot,game,304,1);
        if(pilot.rescue_drop_tick && game->ticks==pilot.rescue_drop_tick+6) mission_pilot_event(&pilot,game,102,1);
        if(pilot.rescue_drop_tick && game->ticks==pilot.rescue_drop_tick+12) mission_pilot_event(&pilot,game,102,0);
        if(pilot.rescue_drop_tick && game->ticks==pilot.rescue_drop_tick+14) mission_pilot_event(&pilot,game,304,0);
        if((pilot.mode==4 || pilot.mode==5 || pilot.final_flight || pilot.cruise_flight) && pilot.started) for(unsigned i=0;i<(pilot.complete_flight?2u:3u);++i) {
            if(game->ticks==pilot.started+700+20*i) mission_pilot_event(&pilot,game,13,1);
            if(game->ticks==pilot.started+702+20*i) mission_pilot_event(&pilot,game,13,0);
        }
        mission_pilot_tick(&pilot,game);native_frontend_tick(game);
        if(game->postflight_resets) break;
        if(pilot.started && GAME_REF(Shape_b0_w4_b6_and_5_more_fb4583, native_game_image.page.c1.vars.mode_table)->w38!=pilot.completions) break;
    }
    const unsigned mode=native_game_image.page.c4.vars.mode_select,phase=native_game_image.page.c4.vars.player_phase,ticks=game->ticks;
    const unsigned resets=game->postflight_resets,region=CONTROL_RECORD(CONTROL_RECORDS)->u04.s04.u04.s04.state;
    const unsigned speed=CONTROL_RECORD(CONTROL_RECORDS)->f6E,contact=CONTROL_RECORD(CONTROL_RECORDS)->u00.s00.u02.f02w;
    const gaddr log=native_game_image.page.c1.vars.mode_table,stage=native_game_image.page.c1.vars.stage_callback;
    const unsigned completions=GAME_REF(Shape_b0_b6_b7_b12_w38, log)->w38,grade=rd_u8(GAME_ADDR(Shape_b0_b6_b7_b12_w38, log, b12) + pilot.mode);
    if(pilot.mode==4 || pilot.mode==5 || pilot.final_flight || pilot.rescue_flight || pilot.cruise_flight)
        printf("{\"diagnostic_end\":true,\"mode\":%u,\"phase\":%u,\"tick\":%u,\"crash_resets\":%u,"
               "\"completions_before\":%u,\"completions_after\":%u,\"stage\":\"%06X\"}\n",
            mode,phase,ticks,resets,pilot.completions,completions,stage);
    if(pilot.final_flight)
        printf("{\"final_mission_status\":true,\"admitted\":%u,\"expiries\":%u,\"objective\":%s,"
               "\"record_14_kind\":%u,\"record_14_flags\":%u}\n",
            native_game_image.page.c4.vars.scene_dispatch_admitted,native_game_image.page.c4.vars.scene_dispatch_aux,pilot.objective?"true":"false",
            rd_u8(GAME_ADDR(ControlRecord, CONTROL_RECORDS, u00.s00.u00.s00.f00b) + 512*14 + 98),rd_u16(GAME_ADDR(ControlRecord, CONTROL_RECORDS, u00.s00.u00.head) + 512*14));
    const unsigned region_mask=native_game_image.page.c4.vars.scene_pose_entry==3?0xc0u:4u;
    if(!run.airborne || !run.landed || !pilot.objective || !pilot.started || resets ||
       mode!=pilot.mode || phase!=0xfc || !(contact&0x80) || !(region&region_mask) || speed ||
       completions!=pilot.completions+1 || GAME_REF(Shape_b0_b6_b7_b12_w38, log)->b6!=mode || GAME_REF(Shape_b0_b6_b7_b12_w38, log)->b7!=pilot.grade ||
       grade!=(pilot.grade<3?pilot.grade+1:3)) {
        fprintf(stderr,"Mission incomplete: tick %u, mode %u, phase %u, completions %u -> %u, resets %u\n",
            ticks,mode,phase,pilot.completions,completions,resets);goto done;
    }
    uint8_t saved[78];char path[4096];
    if(snprintf(path,sizeof path,"%s/config",argv[2])>=(int)sizeof path) goto done;
    FILE *file=fopen(path,"rb");
    if(!file) {perror(path);goto done;}
    int read=fread(saved,1,sizeof saved,file)==sizeof saved && fgetc(file)==EOF;
    if(fclose(file) || !read) goto done;
    for(unsigned i=0;i<sizeof saved;++i) if(saved[i]!=rd_u8(GAME_ADDR(Shape_b0_b6_b7_b12_w38, log, b0) + i)) goto done;
    if(run.sequence) {
        /* Flight is complete. Release the pilot's held keys through the same
         * host input path before the result messages and C0F992 restart. */
        const int held[]={pilot.rudder,pilot.pitch,pilot.roll,pilot.throttle,pilot.fire,pilot.hook};
        unsigned restart_key_tick=0;int restart_key_released=0;
        run.following_result=1;
        for(unsigned i=0;i<sizeof held/sizeof held[0];++i)
            if(held[i]) mission_pilot_event(&pilot,game,held[i],0);
        while(game->ticks<ticks+5000u && !game->postflight_resets) {
            /* Successful mission messages return FC to phase four, leaving
             * the aircraft parked. Normal Escape (C1C224, phase one) requests
             * the viewport/bootstrap restart through C0F5F8. */
            if(!restart_key_tick && native_game_image.page.c4.vars.player_phase==4 && ((int8_t)native_game_image.page.c4.vars.message_state_c)<0) {
                restart_key_tick=game->ticks;
                printf("{\"result_messages_finished\":true,\"tick\":%u,\"phase\":4,"
                       "\"message_state\":%d,\"restart_key\":27}\n",game->ticks,((int8_t)native_game_image.page.c4.vars.message_state_c));
                mission_pilot_event(&pilot,game,27,1);
            }
            if(restart_key_tick && !restart_key_released && game->ticks>=restart_key_tick+2) {
                mission_pilot_event(&pilot,game,27,0);restart_key_released=1;
            }
            native_frontend_tick(game);
            if(run.restarted && native_game_image.page.c1.vars.stage_callback==STAGE_C0FCB4) break;
        }
        if(!run.restarted || !restart_key_released || game->postflight_resets || game->input_count ||
           game->screen!=NATIVE_MENU || native_game_image.page.c1.vars.stage_callback!=STAGE_C0FCB4 ||
           native_game_image.page.c4.vars.player_phase || native_game_image.page.c4.vars.recorder_mode) {
            fprintf(stderr,"Mission result restart incomplete: tick %u, stage %06X, phase %u\n",
                game->ticks,native_game_image.page.c1.vars.stage_callback,native_game_image.page.c4.vars.player_phase);goto done;
        }
        for(unsigned i=0;i<sizeof saved;++i) if(saved[i]!=rd_u8(GAME_ADDR(Shape_b0_w4_b6_and_5_more_fb4583, native_game_image.page.c1.vars.mode_table, b0) + i)) {
            fprintf(stderr,"Mission log changed during restart at byte %u\n",i);goto done;
        }
        printf("{\"sequence\":true,\"restarted\":%s,\"ticks\":%u,\"stage\":\"%06X\","
               "\"mode\":%u,\"phase\":%u,\"queued\":%u,\"crash_resets\":%u,"
               "\"completions\":%u,\"grade\":%u,\"menu\":true,\"log_unchanged\":true}\n",
               run.restarted?"true":"false",game->ticks,native_game_image.page.c1.vars.stage_callback,native_game_image.page.c4.vars.mode_select,
               native_game_image.page.c4.vars.player_phase,game->input_count,game->postflight_resets,
               GAME_REF(Shape_b0_w4_b6_and_5_more_fb4583, native_game_image.page.c1.vars.mode_table)->w38,rd_u8(GAME_ADDR(Shape_b0_w4_b6_and_5_more_fb4583, native_game_image.page.c1.vars.mode_table, b12) + pilot.mode));
    }
    native_frontend_close(game);
    if(!native_frontend_open(game,argv[1],argv[2],error,sizeof error)) {
        fprintf(stderr,"Reload failed: %s\n",error);goto done;
    }
    const gaddr loaded=native_game_image.page.c1.vars.mode_table;
    for(unsigned i=0;i<sizeof saved;++i) if(saved[i]!=rd_u8(GAME_ADDR(Shape_b0, loaded, b0) + i)) goto done;
    if(pilot.final_sequence) {
        /* A separate cold session selects Next Mission through normal keys.
         * C1BC50 reads the saved final mode eight and wraps its successor to
         * mode three. Keep its replay clock separate from the completed flight. */
        if(fclose(pilot.keys)) {pilot.keys=NULL;goto done;}
        pilot.keys=NULL;
        char wrap_keys[4096];
        if(snprintf(wrap_keys,sizeof wrap_keys,"%s.wrap.e9k",argv[3])>=(int)sizeof wrap_keys) goto done;
        pilot.keys=fopen(wrap_keys,"w");if(!pilot.keys) goto done;
        fputs("E9K_INPUT_V1\n",pilot.keys);
        run.wrap_probe=1;run.following_result=0;run.previous_stage=0;
        /* Early capture partitions omit this cold session. The final partition
         * compares it once, inside the same 480 MiB capture budget. */
        run.capture_from=run.capture_until?0xffffffffu:0;run.capture_until=0;
        game->observe_frame=observe;game->frame_context=&run;
        while(game->ticks<3004) {
            if(game->ticks==1800) mission_pilot_event(&pilot,game,32,1);
            if(game->ticks==1802) mission_pilot_event(&pilot,game,32,0);
            if(game->ticks==3000) mission_pilot_event(&pilot,game,55,1);
            if(game->ticks==3002) mission_pilot_event(&pilot,game,55,0);
            native_frontend_tick(game);
        }
        if(native_game_image.page.c4.vars.mode_select!=3 || game->input_count || game->postflight_resets) {
            fprintf(stderr,"Final next-mission wrap failed: mode %u, queued %u\n",native_game_image.page.c4.vars.mode_select,game->input_count);goto done;
        }
        const uint16_t visits=(uint16_t)(saved[4]*256u+saved[5]);
        if(GAME_REF(Shape_b0_w4_b6_and_5_more_fb4583, native_game_image.page.c1.vars.mode_table)->w4!=(uint16_t)(visits+1u)) goto done;
        /* Entering the menu acknowledges enlistment and increments word +4.
         * All saved result fields were checked on cold load before these keys. */
        for(unsigned i=0;i<sizeof saved;++i) if(i!=4 && i!=5 && saved[i]!=rd_u8(GAME_ADDR(Shape_b0_w4_b6_and_5_more_fb4583, native_game_image.page.c1.vars.mode_table, b0) + i)) {
            fprintf(stderr,"Next-mission selection changed loaded log byte %u: %u -> %u\n",
                i,saved[i],rd_u8(GAME_ADDR(Shape_b0_w4_b6_and_5_more_fb4583, native_game_image.page.c1.vars.mode_table, b0) + i));goto done;
        }
        printf("{\"next_mission_wrap\":true,\"ticks\":%u,\"mode\":%u,\"saved_mode\":%u,"
               "\"stage\":\"%06X\",\"screen\":\"%s\",\"queued\":%u,\"result_fields_unchanged\":true,"
               "\"enlistment_before\":%u,\"enlistment_after\":%u}\n",
            game->ticks,native_game_image.page.c4.vars.mode_select,GAME_REF(Shape_b0_w4_b6_and_5_more_fb4583, native_game_image.page.c1.vars.mode_table)->b6,native_game_image.page.c1.vars.stage_callback,
            native_frontend_screen(game),game->input_count,visits,GAME_REF(Shape_b0_w4_b6_and_5_more_fb4583, native_game_image.page.c1.vars.mode_table)->w4);
    }
    printf("{\"finished\":true,\"airborne\":true,\"landed\":true,\"objective\":true,"
           "\"mode\":%u,\"stage\":\"%06X\",\"phase\":%u,\"ticks\":%u,\"target\":%u,"
           "\"completions_before\":%u,\"completions_after\":%u,\"grade_before\":%u,\"grade_after\":%u,"
           "\"region\":%u,\"speed\":%u,\"crash_resets\":%u,\"reloaded\":true}\n",
           mode,stage,phase,ticks,pilot.target,pilot.completions,completions,pilot.grade,grade,
           region,speed,resets);
    result=0;
done:
    if(pilot.keys) fclose(pilot.keys);
    if(game) native_frontend_close(game);
    free(run.entry_before);free(run.before);free(game);return result;
}
