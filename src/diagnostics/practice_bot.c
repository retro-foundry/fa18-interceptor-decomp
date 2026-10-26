/* A player for the practice flight (menu option 4, mode 125). The game says: bring thrust to 80%, follow the lead aircraft and
 * perform the same maneuvers, press Return to be re-positioned behind it. The bot does exactly that and nothing of its own: it
 * sets 80% thrust, then every update iteration reads the lead aircraft's record (control record 4) and copies its moves --
 * pitch, roll, heading and altitude -- through the cursor keys (native_frontend_event, SDL1 codes as the replay files use). The
 * lead leaves the runway when it has chosen to; the bot rotates when the lead's pitch says so, and raises the gear once both are
 * airborne. It presses Return when the lead is out of reach. */
#include "diagnostics/practice_bot.h"
#include "game/game_image.h"
#include "game/records.h"
#include "menu/menu.h"
#include "flight/flight.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

enum { KEY_UP=273,KEY_DOWN=274,KEY_RIGHT=275,KEY_LEFT=276,KEY_F8=289,KEY_THROTTLE_UP=61,KEY_THROTTLE_DOWN=45,KEY_TRIGGER=13,KEY_SPACE=32,KEY_GEAR='g' };
enum { MODE_PRACTICE=125,LEAD_RECORD=4,AIRBORNE_FT=30,OUT_OF_REACH=4000,HISTORY=600,REPOSITION_WAIT=60,TRIGGER_WAIT=60,MSG_TRIGGER_FIRST=0x2e,MSG_TRIGGER_LAST=0x34 };

typedef struct { int32_t x,y,z; int pitch,roll,throttle; uint16_t heading; } Track;
static struct { Track track[HISTORY]; int gear_up,started; int my_ground,lead_ground; unsigned last_iteration,decisions,last_return,last_trigger; uint8_t held[6]; int log_started,log_phase,pmin,pmax,rmin,rmax,alt0; uint16_t hd0; unsigned t0; } bot;
static const int held_keys[6]={KEY_UP,KEY_DOWN,KEY_RIGHT,KEY_LEFT,KEY_THROTTLE_UP,KEY_THROTTLE_DOWN};

static int16_t angle(uint16_t a) { return (int16_t)((a+14400)%28800-14400); } /* 28800 to a turn */
static void hold(NativeFrontend *game,int key,int want) {
    for(unsigned i=0;i<6;++i) if(held_keys[i]==key) {
        /* Presses made while the flight is still starting are lost, so a held key is pressed again now and then. */
        if(bot.held[i]==want && !(want && bot.decisions%20==0)) return;
        bot.held[i]=(uint8_t)want;native_frontend_event(game,key,want);return;
    }
}
/* The nose is up when the pitch is negative; DOWN pulls it up. */
static void pitch_to(NativeFrontend *game,const ControlRecord *me,int target) {
    const int err=angle(me->angle_x)-target;
    hold(game,KEY_DOWN,err>100);hold(game,KEY_UP,err<-100);
}
static void roll_to(NativeFrontend *game,const ControlRecord *me,int target) {
    const int err=angle(me->angle_z)-target;
    hold(game,KEY_RIGHT,err>300);hold(game,KEY_LEFT,err<-300);
}

void native_practice_bot_update(NativeFrontend *game) {
    if(!native_flight_enabled(game) || native_menu_selected_mode(game)!=MODE_PRACTICE) { memset(&bot,0,sizeof bot);return; }
    if(game->update_iterations==bot.last_iteration) return;
    bot.last_iteration=game->update_iterations;
    const ControlRecord *me=&native_game_image.control[0],*lead=&native_game_image.control[LEAD_RECORD];
    const int alt=(int)(me->position_y>>8),lead_alt=(int)(lead->position_y>>8);
    ++bot.decisions;
    if(!bot.started) { bot.started=1;bot.my_ground=alt;bot.lead_ground=lead_alt; }
    if(bot.decisions%100==1 || getenv("BOTV")) fprintf(stderr,"bot: me alt %d pitch %d speed %d thr %d | lead thr %d alt %d pitch %d speed %d heading %d roll %d | status %02x phase %d\n",alt,angle(me->angle_x),me->speed,me->phase_byte,lead->phase_byte,lead_alt,angle(lead->angle_x),lead->speed,lead->heading,angle(lead->angle_z),native_game_image.command_status_byte,native_game_image.player_phase_01);
    /* thrust: F8 is level 80%; presses while the flight starts are lost, so repeat until the aircraft moves */
    if(me->speed<500 && bot.decisions%20==1) { native_frontend_event(game,KEY_F8,1);native_frontend_event(game,KEY_F8,0); }
    /* The bot is behind the lead, so it copies a move when it reaches the place where the lead made it: the lead's states of the last
     * HISTORY iterations are kept, and the bot takes the one nearest to its own position (the newest on a tie), its pitch, roll and
     * heading corrected by the drift in altitude and heading. */
    Track *now=&bot.track[bot.decisions%HISTORY];
    now->x=(int32_t)lead->position_x>>8;now->y=lead_alt;now->z=(int32_t)lead->position_z>>8;
    now->throttle=lead->phase_byte;now->pitch=angle(lead->angle_x);now->roll=angle(lead->angle_z);now->heading=(uint16_t)lead->heading;
    const int32_t mx=(int32_t)me->position_x>>8,mz=(int32_t)me->position_z>>8;
    const Track *copy=now;int64_t best=-1;
    for(unsigned age=bot.decisions<HISTORY?bot.decisions-1:HISTORY-1;;--age) {
        const Track *t=&bot.track[(bot.decisions-age)%HISTORY];
        const int64_t ex=t->x-mx,ey=t->y-alt,ez=t->z-mz,d=ex*ex+ey*ey+ez*ez;
        if(best<0 || d<=best) { best=d;copy=t; }
        if(!age) break;
    }
    const int herr=angle((uint16_t)(copy->heading-me->heading));
    const int aerr=(alt-copy->y)*6;
    const int bank=copy->roll+(herr>2400?2400:herr<-2400?-2400:abs(herr)>300?herr:0);
    const int nose=copy->pitch+(aerr>600?600:aerr<-600?-600:aerr);
    roll_to(game,me,bank);pitch_to(game,me,nose);
    /* throttle: once rolling (F8 got the aircraft moving, which is what starts the lead), copy the lead's throttle setting where it set it;
     * '=' raises and '-' lowers it */
    if(me->speed>=500) { const int terr=copy->throttle-(int)me->phase_byte;hold(game,KEY_THROTTLE_UP,terr>2);hold(game,KEY_THROTTLE_DOWN,terr<-2); }
    /* gear up once the lead and the bot are both off the ground */
    if(!bot.gear_up && lead_alt>bot.lead_ground+AIRBORNE_FT && alt>bot.my_ground+AIRBORNE_FT) { native_frontend_event(game,KEY_GEAR,1);native_frontend_event(game,KEY_GEAR,0);bot.gear_up=1; }
    /* The game prompts "TRIGGER FOR: <maneuver>" (messages $2E..$34, one per maneuver): the bot answers with the trigger, Space,
     * once it is flying with the lead. The trigger does not wait for the lead to be near. */
    const int64_t dx=(int64_t)((int32_t)lead->position_x-(int32_t)me->position_x)>>8,dz=(int64_t)((int32_t)lead->position_z-(int32_t)me->position_z)>>8;
    const int near_lead=dx*dx+dz*dz<=(int64_t)OUT_OF_REACH*OUT_OF_REACH;
    /* log what the lead does between two prompts: the extremes of its pitch and roll and its heading change, per maneuver */
    if(bot.log_phase!=native_game_image.player_phase_01 || !bot.log_started) {
        if(bot.log_started) fprintf(stderr,"bot: maneuver %d done: lead pitch %d..%d, roll %d..%d, heading change %d, altitude change %d, %u iterations; the bot is %d ft off in altitude, %d away\n",bot.log_phase,bot.pmin,bot.pmax,bot.rmin,bot.rmax,angle((uint16_t)(lead->heading-bot.hd0)),lead_alt-bot.alt0,bot.decisions-bot.t0,alt-lead_alt,(int)llround(sqrt((double)(((int64_t)((int32_t)lead->position_x-(int32_t)me->position_x)>>8)*(((int32_t)lead->position_x-(int32_t)me->position_x)>>8)+((int64_t)((int32_t)lead->position_z-(int32_t)me->position_z)>>8)*(((int32_t)lead->position_z-(int32_t)me->position_z)>>8)))));
        bot.log_started=1;bot.log_phase=native_game_image.player_phase_01;bot.pmin=bot.rmin=30000;bot.pmax=bot.rmax=-30000;bot.hd0=(uint16_t)lead->heading;bot.alt0=lead_alt;bot.t0=bot.decisions;
    }
    { const int lp=angle(lead->angle_x),lr=angle(lead->angle_z); if(lp<bot.pmin) bot.pmin=lp; if(lp>bot.pmax) bot.pmax=lp; if(lr<bot.rmin) bot.rmin=lr; if(lr>bot.rmax) bot.rmax=lr; }
    const unsigned message=(uint8_t)native_game_image.message_shown;
    const int prompted=message>=MSG_TRIGGER_FIRST && message<=MSG_TRIGGER_LAST;
    if(bot.decisions-bot.last_trigger>TRIGGER_WAIT && lead->speed>0 && bot.gear_up && prompted) {
        bot.last_trigger=bot.decisions;native_frontend_event(game,KEY_SPACE,1);native_frontend_event(game,KEY_SPACE,0);
        fprintf(stderr,"bot: trigger for message %02x (phase %d status %02x)\n",message,native_game_image.player_phase_01,native_game_image.command_status_byte);
    } else if(!near_lead && lead->speed>0 && !getenv("BOT_NO_RETURN") && bot.decisions-bot.last_return>REPOSITION_WAIT) {
        /* lost the lead: Return re-positions behind it (BOT_NO_RETURN=1 leaves it out, to see every maneuver) */
        bot.last_return=bot.decisions;native_frontend_event(game,KEY_TRIGGER,1);native_frontend_event(game,KEY_TRIGGER,0);
        fprintf(stderr,"bot: Return, out of reach\n");
    }
}
