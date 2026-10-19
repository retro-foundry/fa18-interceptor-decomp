/* Controlled source postflight conditions after normal mission startup.
 * Only this validation entry seeds terminal flags/positions. The frame body
 * and subsequent callbacks use the playable runner's shared runtime objects. */
#include "game/frontend.h"
#include "diagnostics/frame_capture.h"
#include "game/globals.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    NativeFrameCapture capture;
    NativeFrameCapture entry;
    NativeReplay clock;
    const char *prefix,*kind;
    char path[4096];
    char entry_path[4096];
    unsigned seeded,captures,mode,stages[32],stage_count;
    unsigned entry_stages[32],entry_count,entry_exports;
    unsigned phase,event,restored;
} ScheduleFixture;
static void terminal_conditions(ScheduleFixture *fixture) {
    const gaddr first=CONTROL_RECORDS+4*512,second=CONTROL_RECORDS+6*512;
    GAME_VAR_SET(Vars_C4, schedule_status, GAME_VAR_GET(Vars_C4, schedule_status)|0x40);
    GAME_VAR_SET(Vars_C4, schedule_blocked, 0);GAME_VAR_SET(Vars_C4, player_phase, 0);GAME_VAR_SET(Vars_C4, sequence_phase, 0);
    /* C22C80/C23A7E suspend motion while C09E06's terminal countdown runs. */
    GAME_VAR_SET(Vars_C4, post_input_event, 1);
    if(!strcmp(fixture->kind,"four")) {
        GAME_SET(Shape_b1_b3_l14_w6C, first, b1, GAME_GET(Shape_b1_b3_l14_w6C, first, b1)|0x40);
        GAME_SET(Shape_b1_b3_l14_w6C, first, b3, GAME_GET(Shape_b1_b3_l14_w6C, first, b3)|0x80);GAME_SET(Shape_b1_b3_l14_w6C, first, w6C, 0);
        GAME_SET_OFF(u8, ControlRecord, CONTROL_RECORDS, f00b, 8*512 + 1, GAME_GET_OFF(u8, ControlRecord, CONTROL_RECORDS, f00b, 8*512 + 1)&~0x40u);
        GAME_SET_OFF(u8, ControlRecord, CONTROL_RECORDS, f00b, 10*512 + 1, GAME_GET_OFF(u8, ControlRecord, CONTROL_RECORDS, f00b, 10*512 + 1)&~0x40u);
    } else if(!strcmp(fixture->kind,"five")) {
        /* C0A002's close escort condition uses these actual world positions.
         * The fixture copies the captured escort position to the player and
         * expires the source proximity gate; it supplies no replacement AI. */
        GAME_SET(Shape_b1_b3_l14_w6C, first, b1, GAME_GET(Shape_b1_b3_l14_w6C, first, b1)|0x48);GAME_SET(Shape_b1, second, b1, GAME_GET(Shape_b1, second, b1)|0x40);
        for(unsigned i=0;i<3;++i) GAME_SET_OFF(u32, ControlRecord, CONTROL_RECORDS, position_x, 4*i, GAME_GET_OFF(u32, Shape_b1_b3_l14_w6C, first, l14, 4*i));
        GAME_VAR_SET(Vars_C4, scene_dispatch_gate, 0xffff);
    } else {
        /* C0A3EA: ready player, gear/status flags and zero final speed. */
        GAME_VAR_SET(Vars_C4, player_phase, 1);GAME_SET(ControlRecord, CONTROL_RECORDS, f21, GAME_GET(ControlRecord, CONTROL_RECORDS, f21)|1);
        GAME_SET(ControlRecord, CONTROL_RECORDS, f03, GAME_GET(ControlRecord, CONTROL_RECORDS, f03)|0x80);
        GAME_SET(ControlRecord, CONTROL_RECORDS, state, GAME_GET(ControlRecord, CONTROL_RECORDS, state)|4);
        GAME_VAR_SET(Vars_C4, scene_pose_entry, 0);GAME_SET(ControlRecord, CONTROL_RECORDS, f6E, 0);
    }
}
static void observe(NativeFrontend *game,enum NativeFrameBoundary boundary,
                    uint16_t saved_tick,void *context) {
    ScheduleFixture *fixture=context;
    fixture->clock.iteration=game->update_iterations;
    if(boundary==NATIVE_FRAME_INPUT_BEGIN && fixture->seeded) {
        const unsigned stage=GAME_VAR_GET(Vars_C1, stage_callback);
        const unsigned key=stage|((GAME_VAR_GET_AS(s16, Vars_C4, post_input_countdown)<=0)?0x1000000u:0);
        unsigned found=0;
        while(found<fixture->entry_count && fixture->entry_stages[found]!=key) ++found;
        if(found==fixture->entry_count || game->input_count) {
            if(found==fixture->entry_count) {
                if(found==32) abort();fixture->entry_stages[fixture->entry_count++]=key;
            }
            snprintf(fixture->entry_path,sizeof fixture->entry_path,"%s.entry.%u",fixture->prefix,fixture->entry_exports);
            fixture->entry=(NativeFrameCapture){.replay=&fixture->clock,.prefix=fixture->entry_path,
                .iteration=game->update_iterations,.count=1};
            native_frame_capture(game,NATIVE_FRAME_BODY_BEGIN,saved_tick,&fixture->entry);
            printf("{\"entry\":%u,\"stage\":\"%06X\",\"tick\":%u,\"keys\":[",fixture->entry_exports++,stage,game->ticks);
            for(unsigned i=0;i<game->input_count;++i)
                printf("%s%u",i?",":"",game->input_keys[(game->input_read+i)%256]);
            puts("]}");
        }
    }
    if(boundary==NATIVE_FRAME_BODY_BEGIN && fixture->entry.begun)
        native_frame_capture(game,NATIVE_FRAME_BODY_END,saved_tick,&fixture->entry);
    if(boundary==NATIVE_FRAME_BODY_BEGIN && GAME_VAR_GET(Vars_C4, mode_select)==fixture->mode && game->ticks>=10000) {
        const unsigned stage=GAME_VAR_GET(Vars_C1, stage_callback);
        if(!fixture->seeded && stage==0xc10dae) {
            terminal_conditions(fixture);fixture->seeded=1;
        }
        if(fixture->seeded) {
            unsigned found=0;
            while(found<fixture->stage_count && fixture->stages[found]!=stage) ++found;
            if(found==fixture->stage_count || fixture->captures<8) {
                if(found==fixture->stage_count) {
                    if(found==32) abort();fixture->stages[fixture->stage_count++]=stage;
                }
                snprintf(fixture->path,sizeof fixture->path,"%s.%u",fixture->prefix,fixture->captures);
                fixture->capture=(NativeFrameCapture){.replay=&fixture->clock,.prefix=fixture->path,
                    .iteration=game->update_iterations,.count=1};
                printf("{\"capture\":%u,\"stage\":\"%06X\",",fixture->captures,stage);
            }
        }
    }
    if(!fixture->capture.prefix || fixture->capture.complete) return;
    native_frame_capture(game,boundary,saved_tick,&fixture->capture);
    if(fixture->capture.complete) {
        printf("\"before_tick\":%u,\"after_tick\":%u,\"saved_tick\":%u,\"owner_exit\":%s}\n",
            fixture->capture.before_tick,fixture->capture.after_tick,fixture->capture.saved_tick,
            fixture->capture.owner_exit?"true":"false");
        ++fixture->captures;
        if(!fixture->phase && GAME_VAR_GET(Vars_C4, sequence_phase)==3) {
            fixture->phase=GAME_VAR_GET(Vars_C4, player_phase);fixture->event=GAME_VAR_GET(Vars_C4, phase_word);
        }
        if(!strcmp(fixture->kind,"five") && GAME_VAR_GET(Vars_C4, scene_dispatch_gate)<0) {
            const gaddr first=CONTROL_RECORDS+4*512,second=CONTROL_RECORDS+6*512;
            /* C0A12E reloads each five-word view entry; compare its source table. */
            for(unsigned i=0;i<2;++i) {
                const gaddr record=i?second:first;
                gaddr table=VIEW_PARAMETER_TABLE+(gaddr)(int32_t)GAME_VAR_GET_OFF(s16, Vars_C2, view_parameter_table, 2*GAME_GET(Shape_w2C_l34_b3A, record, b3A));
                int equal=1;
                for(unsigned k=0;k<4;++k) equal&=GAME_GET_OFF(u16, Shape_w2C_l34_b3A, record, w2C, 2*k)==GAME_GET_OFF(u16, Shape_w0_w8, table, w0, 2*k);
                equal&=GAME_GET(Shape_w2C_l34_b3A, record, l34)==(uint32_t)(int32_t)GAME_GET_AS(s16, Shape_w0_w8, table, w8);
                if(equal) fixture->restored|=1u<<i;
            }
        }
    }
}
int main(int argc,char **argv) {
    if(argc!=5) return 1;
    ScheduleFixture fixture={.prefix=argv[3],.kind=argv[4],.mode=!strcmp(argv[4],"five")?5:4};
    if(strcmp(fixture.kind,"four") && strcmp(fixture.kind,"five") && strcmp(fixture.kind,"ready")) return 1;
    NativeFrontend *game=calloc(1,sizeof *game);char error[256];int result=1;
    if(!game) return 1;
    if(!native_frontend_open(game,argv[1],argv[2],error,sizeof error)) {fprintf(stderr,"%s\n",error);goto done;}
    game->observe_frame=observe;game->frame_context=&fixture;
    const unsigned times[]={1800,3000,4500,6500,8000};
    const int keys[]={32,54,282+(int)fixture.mode-3,13,13};
    while(game->ticks<16000) {
        for(unsigned i=0;i<5;++i) {
            if(game->ticks==times[i]) native_frontend_event(game,keys[i],1);
            if(game->ticks==times[i]+2) native_frontend_event(game,keys[i],0);
        }
        native_frontend_tick(game);
    }
    if(!fixture.seeded || fixture.captures<8 || (!strcmp(fixture.kind,"five")?
       fixture.restored!=3:fixture.phase!=(!strcmp(fixture.kind,"four")?0xffu:0xfcu)) ||
       (!strcmp(fixture.kind,"four") && fixture.event!=4)) {
        fprintf(stderr,"Postflight %s failed: seeded=%u captures=%u phase=%X event=%X restored=%u\n",
            fixture.kind,fixture.seeded,fixture.captures,fixture.phase,fixture.event,fixture.restored);goto done;
    }
    result=0;
    if(!strcmp(fixture.kind,"ready")) {
        uint8_t saved[78];FILE *file=fopen(game->config_path,"rb");
        if(!file) {fprintf(stderr,"Postflight log was not saved\n");result=1;}
        else {
            int valid=fread(saved,1,78,file)==78 && fgetc(file)==EOF;
            if(fclose(file)) valid=0;
            if(!valid || memcmp(saved,native_storage_range(GAME_VAR_GET(Vars_C1, mode_table),78),78)) {
                fprintf(stderr,"Postflight saved log differs from the result table\n");result=1;
            }
        }
    }
done:
    if(game) {native_frontend_close(game);free(game);}return result;
}
