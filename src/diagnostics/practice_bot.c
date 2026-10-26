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
enum { MANEUVERS=7,MAX_MOVES=400,LEAD_IN=3,MODE_PRACTICE=125,LEAD_RECORD=4,AIRBORNE_FT=30,OUT_OF_REACH=4000,HISTORY=600,REPOSITION_WAIT=60,TRIGGER_WAIT=60,MSG_TRIGGER_FIRST=0x2e,MSG_TRIGGER_LAST=0x34 };

typedef struct { int32_t x,y,z; int pitch,roll,throttle; uint16_t heading; } Track;
/* one sample of what the lead does in a maneuver, relative to where it started it */
typedef struct { int pitch,roll,heading,altitude; } Move;
enum Mode { FOLLOW,OBSERVE,REPEAT };
static struct { Track track[HISTORY]; Move moves[MANEUVERS][MAX_MOVES]; unsigned move_count[MANEUVERS]; enum Mode mode; unsigned maneuver,step,trigger_message; int start_alt; uint16_t start_heading,lead_start_heading; int lead_start_alt; int gear_up,started; int my_ground,lead_ground; unsigned last_iteration,decisions,last_return,last_trigger; uint8_t held[6]; int log_started,log_phase,pmin,pmax,rmin,rmax,alt0; uint16_t hd0; unsigned t0; } bot;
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
    const int alt=(int)(me->position[1]>>8),lead_alt=(int)(lead->position[1]>>8);
    ++bot.decisions;
    if(!bot.started) { bot.started=1;bot.my_ground=alt;bot.lead_ground=lead_alt; }
    if(bot.decisions%100==1 || getenv("BOTV")) fprintf(stderr,"bot: me alt %d pitch %d speed %d thr %d | lead thr %d alt %d pitch %d speed %d heading %d roll %d | status %02x phase %d\n",alt,angle(me->angle_x),me->speed,me->throttle_level,lead->throttle_level,lead_alt,angle(lead->angle_x),lead->speed,lead->heading,angle(lead->angle_z),native_game_image.command_status_byte,native_game_image.player_phase_01);
    /* thrust: F8 is level 80%; presses while the flight starts are lost, so repeat until the aircraft moves */
    if(me->speed<500 && bot.decisions%20==1) { native_frontend_event(game,KEY_F8,1);native_frontend_event(game,KEY_F8,0); }
    /* The bot is behind the lead, so it copies a move when it reaches the place where the lead made it: the lead's states of the last
     * HISTORY iterations are kept, and the bot takes the one nearest to its own position (the newest on a tie), its pitch, roll and
     * heading corrected by the drift in altitude and heading. */
    Track *now=&bot.track[bot.decisions%HISTORY];
    now->x=(int32_t)lead->position[0]>>8;now->y=lead_alt;now->z=(int32_t)lead->position[2]>>8;
    now->throttle=lead->throttle_level;now->pitch=angle(lead->angle_x);now->roll=angle(lead->angle_z);now->heading=(uint16_t)lead->heading;
    const int32_t mx=(int32_t)me->position[0]>>8,mz=(int32_t)me->position[2]>>8;
    const Track *copy=now;int64_t best=-1;
    for(unsigned age=bot.decisions<HISTORY?bot.decisions-1:HISTORY-1;;--age) {
        const Track *t=&bot.track[(bot.decisions-age)%HISTORY];
        const int64_t ex=t->x-mx,ey=t->y-alt,ez=t->z-mz,d=ex*ex+ey*ey+ez*ez;
        if(best<0 || d<=best) { best=d;copy=t; }
        if(!age) break;
    }
    int bank,nose;
    if(bot.mode==REPEAT) {
        /* repeat what the lead did in this maneuver, from the place the bot started it: the recorded attitude, a few iterations ahead
         * for the keys' lag, corrected by the heading and altitude the lead had gained at that moment */
        const Move *m=&bot.moves[bot.maneuver][bot.step+LEAD_IN<bot.move_count[bot.maneuver]?bot.step+LEAD_IN:bot.move_count[bot.maneuver]-1];
        const int herr=angle((uint16_t)(bot.start_heading+m->heading-me->heading)),aerr=(alt-(bot.start_alt+m->altitude))*6;
        bank=m->roll+(herr>2400?2400:herr<-2400?-2400:abs(herr)>300?herr:0);
        nose=m->pitch+(aerr>600?600:aerr<-600?-600:aerr);
    } else if(bot.mode==OBSERVE) {
        /* wait for the lead to fly the maneuver: straight and level where the bot is */
        const int aerr=(alt-bot.start_alt)*6;
        bank=0;nose=aerr>600?600:aerr<-600?-600:aerr;
    } else {
        const int herr=angle((uint16_t)(copy->heading-me->heading));
        const int aerr=(alt-copy->y)*6;
        bank=copy->roll+(herr>2400?2400:herr<-2400?-2400:abs(herr)>300?herr:0);
        nose=copy->pitch+(aerr>600?600:aerr<-600?-600:aerr);
    }
    roll_to(game,me,bank);pitch_to(game,me,nose);
    /* throttle: once rolling (F8 got the aircraft moving, which is what starts the lead), copy the lead's throttle setting where it set it;
     * '=' raises and '-' lowers it */
    if(me->speed>=500 && bot.mode==FOLLOW) { const int terr=copy->throttle-(int)me->throttle_level;hold(game,KEY_THROTTLE_UP,terr>2);hold(game,KEY_THROTTLE_DOWN,terr<-2); }
    /* gear up once the lead and the bot are both off the ground */
    if(!bot.gear_up && lead_alt>bot.lead_ground+AIRBORNE_FT && alt>bot.my_ground+AIRBORNE_FT) { native_frontend_event(game,KEY_GEAR,1);native_frontend_event(game,KEY_GEAR,0);bot.gear_up=1; }
    /* The game prompts "TRIGGER FOR: <maneuver>" (messages $2E..$34, one per maneuver): the bot answers with the trigger, Space,
     * once it is flying with the lead. The trigger does not wait for the lead to be near. */
    const int64_t dx=(int64_t)((int32_t)lead->position[0]-(int32_t)me->position[0])>>8,dz=(int64_t)((int32_t)lead->position[2]-(int32_t)me->position[2])>>8;
    const int near_lead=dx*dx+dz*dz<=(int64_t)OUT_OF_REACH*OUT_OF_REACH;
    const unsigned message=(uint8_t)native_game_image.message_shown;
    const int prompted=message>=MSG_TRIGGER_FIRST && message<=MSG_TRIGGER_LAST;
    const int signalled=native_game_image.command_status_byte==0xff;
    /* record the lead while it flies the maneuver: its attitude, and heading and altitude gained since the trigger */
    if(bot.mode==OBSERVE) {
        Move *m=&bot.moves[bot.maneuver][bot.step];
        const int finished=bot.step>5 && ((signalled) || (prompted && message!=bot.trigger_message));
        if(!finished && bot.step<MAX_MOVES-1) {
            m->pitch=angle(lead->angle_x);m->roll=angle(lead->angle_z);m->heading=angle((uint16_t)(lead->heading-bot.lead_start_heading));m->altitude=lead_alt-bot.lead_start_alt;
            ++bot.step;
        } else if(finished) {
            bot.move_count[bot.maneuver]=bot.step;bot.mode=FOLLOW;
            fprintf(stderr,"bot: recorded maneuver %u (%u iterations); the lead is %d away\n",bot.maneuver,bot.step,(int)sqrt((double)(dx*dx+dz*dz)));
        }
    } else if(bot.mode==REPEAT) {
        if(++bot.step>=bot.move_count[bot.maneuver]) {
            bot.mode=FOLLOW;
            { const Move *last=&bot.moves[bot.maneuver][bot.move_count[bot.maneuver]-1];
              fprintf(stderr,"bot: repeated maneuver %u: ended %d ft off the recorded altitude, %d off the recorded heading change (%d), pitch %d vs %d, roll %d vs %d\n",bot.maneuver,alt-(bot.start_alt+last->altitude),angle((uint16_t)(me->heading-(bot.start_heading+last->heading))),last->heading,angle(me->angle_x),last->pitch,angle(me->angle_z),last->roll); }
        }
    } else if(bot.decisions-bot.last_trigger>TRIGGER_WAIT && lead->speed>0 && bot.gear_up && prompted) {
        /* The game prompts "TRIGGER FOR: <maneuver>": when the bot is with the lead, Space starts it; the lead flies it and the bot either
         * records it (the first time) or repeats the recording (later cycles). Out of reach, Return re-positions behind the lead first. */
        if(!near_lead) {
            if(!getenv("BOT_NO_RETURN") && bot.decisions-bot.last_return>REPOSITION_WAIT) { bot.last_return=bot.decisions;native_frontend_event(game,KEY_TRIGGER,1);native_frontend_event(game,KEY_TRIGGER,0);fprintf(stderr,"bot: Return, out of reach\n"); }
        } else {
            bot.last_trigger=bot.decisions;native_frontend_event(game,KEY_SPACE,1);native_frontend_event(game,KEY_SPACE,0);
            bot.trigger_message=message;bot.maneuver=message-MSG_TRIGGER_FIRST;bot.step=0;bot.start_alt=alt;bot.start_heading=(uint16_t)me->heading;
            bot.lead_start_alt=lead_alt;bot.lead_start_heading=(uint16_t)lead->heading;
            bot.mode=bot.move_count[bot.maneuver]?REPEAT:OBSERVE;
            fprintf(stderr,"bot: trigger for message %02x: %s\n",message,bot.mode==REPEAT?"repeating the recording":"waiting and recording");
        }
    }
}
