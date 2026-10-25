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

enum { KEY_UP=273,KEY_DOWN=274,KEY_RIGHT=275,KEY_LEFT=276,KEY_F8=289,KEY_TRIGGER=13,KEY_GEAR='g' };
enum { MODE_PRACTICE=125,LEAD_RECORD=4,AIRBORNE_FT=30,OUT_OF_REACH=4000,REPOSITION_WAIT=60 };

static struct { int gear_up,started; int my_ground,lead_ground; unsigned last_iteration,decisions,last_return; uint8_t held[4]; } bot;
static const int held_keys[4]={KEY_UP,KEY_DOWN,KEY_RIGHT,KEY_LEFT};

static int16_t angle(uint16_t a) { return (int16_t)((a+14400)%28800-14400); } /* 28800 to a turn */
static void hold(NativeFrontend *game,int key,int want) {
    for(unsigned i=0;i<4;++i) if(held_keys[i]==key) {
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
    if(bot.decisions%100==1) fprintf(stderr,"bot: me alt %d pitch %d speed %d | lead alt %d pitch %d speed %d\n",alt,angle(me->angle_x),me->speed,lead_alt,angle(lead->angle_x),lead->speed);
    /* thrust: F8 is level 80%; presses while the flight starts are lost, so repeat until the aircraft moves */
    if(me->speed<500 && bot.decisions%20==1) { native_frontend_event(game,KEY_F8,1);native_frontend_event(game,KEY_F8,0); }
    /* copy the lead's moves: its pitch and roll, corrected by the drift in altitude and heading */
    const int herr=angle((uint16_t)(lead->heading-me->heading));
    const int aerr=(alt-lead_alt)*6;
    const int bank=angle(lead->angle_z)+(herr>2400?2400:herr<-2400?-2400:abs(herr)>300?herr:0);
    const int nose=angle(lead->angle_x)+(aerr>600?600:aerr<-600?-600:aerr);
    roll_to(game,me,bank);pitch_to(game,me,nose);
    /* gear up once the lead and the bot are both off the ground */
    if(!bot.gear_up && lead_alt>bot.lead_ground+AIRBORNE_FT && alt>bot.my_ground+AIRBORNE_FT) { native_frontend_event(game,KEY_GEAR,1);native_frontend_event(game,KEY_GEAR,0);bot.gear_up=1; }
    /* out of reach of the lead: Return re-positions behind it (each further Return would skip a maneuver) */
    const int64_t dx=(int64_t)((int32_t)lead->position_x-(int32_t)me->position_x)>>8,dz=(int64_t)((int32_t)lead->position_z-(int32_t)me->position_z)>>8;
    if(dx*dx+dz*dz>(int64_t)OUT_OF_REACH*OUT_OF_REACH && lead->speed>0 && bot.decisions-bot.last_return>REPOSITION_WAIT) {
        bot.last_return=bot.decisions;native_frontend_event(game,KEY_TRIGGER,1);native_frontend_event(game,KEY_TRIGGER,0);
    }
}
