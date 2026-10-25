/* A player for the practice flight (menu option 4, mode 125). It watches the control records the way the pilot reads the
 * instruments and presses keys through native_frontend_event: it takes off by itself, pulls the gear up, climbs, and then
 * follows the lead aircraft (control record 4) in altitude, heading and speed, answering the "TRIGGER FOR:" prompts with the
 * trigger. It decides once per update iteration. Keys are SDL1 codes, as the replay files use. */
#include "diagnostics/practice_bot.h"
#include "game/game_image.h"
#include "game/records.h"
#include "menu/menu.h"
#include "flight/flight.h"
#include <stdio.h>
#include <stdlib.h>

enum { KEY_UP=273,KEY_DOWN=274,KEY_RIGHT=275,KEY_LEFT=276,KEY_F8=289,KEY_TRIGGER=13,KEY_GEAR='g' };
enum { MODE_PRACTICE=125,LEAD_RECORD=4,CLIMB_ALT=12000 };
enum Phase { TAKEOFF,CLIMB,FOLLOW };

static struct { enum Phase phase; int gear_up; unsigned last_iteration,decisions,followed; uint8_t held[4]; } bot;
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
    hold(game,KEY_DOWN,err>250);hold(game,KEY_UP,err<-250);
}
static void roll_to(NativeFrontend *game,const ControlRecord *me,int target) {
    const int err=angle(me->angle_z)-target;
    hold(game,KEY_RIGHT,err>300);hold(game,KEY_LEFT,err<-300);
}

void native_practice_bot_update(NativeFrontend *game) {
    if(!native_flight_enabled(game) || native_menu_selected_mode(game)!=MODE_PRACTICE) { bot.phase=TAKEOFF;bot.gear_up=0;return; }
    if(game->update_iterations==bot.last_iteration) return;
    bot.last_iteration=game->update_iterations;
    const ControlRecord *me=&native_game_image.control[0],*lead=&native_game_image.control[LEAD_RECORD];
    const int alt=(int)(me->position_y>>8),speed=me->speed;
    ++bot.decisions;
    if(bot.decisions%100==1) fprintf(stderr,"bot: phase %d speed %d altitude %d ft pitch %d heading %d\n",bot.phase,speed,alt,angle(me->angle_x),me->heading);
    /* The instruction is to fly at 80% thrust: F8 sets the throttle level to 8 tenths ($60 of $78). Pressed again every 20
     * decisions until the aircraft moves, as presses during the flight's start are lost. */
    if(speed<500 && bot.decisions%20==1) { native_frontend_event(game,KEY_F8,1);native_frontend_event(game,KEY_F8,0); }
    switch(bot.phase) {
    case TAKEOFF:
        roll_to(game,me,0);pitch_to(game,me,speed>2000?-1200:0);
        if(alt>150) bot.phase=CLIMB;
        break;
    case CLIMB:
        if(!bot.gear_up) { native_frontend_event(game,KEY_GEAR,1);native_frontend_event(game,KEY_GEAR,0);bot.gear_up=1; }
        roll_to(game,me,0);pitch_to(game,me,alt<CLIMB_ALT-800?-1200:-300);
        if(alt>=CLIMB_ALT-200) { bot.phase=FOLLOW;bot.followed=bot.decisions; }
        break;
    case FOLLOW: {
        /* The game's instructions: bring thrust to 80%, follow the lead aircraft and perform the same maneuvers, press Return to be
         * re-positioned behind it. The bot takes the lead's pitch and roll, and corrects only the drift in heading and altitude. */
        const int herr=angle((uint16_t)(lead->heading-me->heading));
        const int aerr=(alt-(int)(lead->position_y>>8))*2;
        const int bank=angle(lead->angle_z)+(herr>2400?2400:herr<-2400?-2400:abs(herr)>300?herr:0);
        const int nose=angle(lead->angle_x)+(aerr>600?600:aerr<-600?-600:aerr);
        roll_to(game,me,bank);pitch_to(game,me,nose);
        if(bot.decisions-bot.followed==1) { native_frontend_event(game,KEY_TRIGGER,1);native_frontend_event(game,KEY_TRIGGER,0); } /* once: be placed behind the lead */
        break; }
    }
}
