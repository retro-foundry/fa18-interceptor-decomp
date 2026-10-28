#include "input/actions.h"
#include "input/input.h"
#include "flight/flight.h"
#include "menu/menu.h"
#include "game/globals.h"
#include "game/game_image.h"
typedef struct {const char *name;int key;int shifted;} ActionBinding;
/* Physical key identities match host_keys.c and C1AE28/C1AEF4/C1B77C.
 * Keypad 8/2/4/6/Enter are forward/rear/left/right/external view. */
static const ActionBinding bindings[ACTION_COUNT]={
    [ACTION_FIRE]={"FIRE",' ',0},[ACTION_TARGET_NEXT]={"TARGET",'T',0},
    [ACTION_WEAPON_NEXT]={"WEAPON",13,0},[ACTION_THROTTLE_UP]={"THROTTLE UP",'=',0},
    [ACTION_THROTTLE_DOWN]={"THROTTLE DOWN",'-',0},[ACTION_THROTTLE_MAX]={"MAX THROTTLE",0,0},
    [ACTION_THROTTLE_MIN]={"IDLE",0,0},[ACTION_AFTERBURNER]={"AFTERBURNER",0,0},
    [ACTION_GEAR_TOGGLE]={"GEAR",'G',0},[ACTION_HOOK_TOGGLE]={"HOOK",'A',0},
    [ACTION_BRAKE_TOGGLE]={"BRAKE",8,0},[ACTION_RADAR_RANGE]={"RADAR",'R',0},
    [ACTION_ECM_TOGGLE]={"ECM",'J',0},[ACTION_CHAFF]={"CHAFF",'C',0},
    [ACTION_FLARE]={"FLARE",'F',0},[ACTION_MAP]={"MAP",'M',0},[ACTION_PAUSE]={"PAUSE",'P',0},
    [ACTION_HUD_TOGGLE]={"HUD",'H',0},[ACTION_VIEW_FORWARD]={"FORWARD",264,0},
    [ACTION_VIEW_REAR]={"REAR",258,0},[ACTION_VIEW_LEFT]={"LEFT",260,0},
    [ACTION_VIEW_RIGHT]={"RIGHT",262,0},[ACTION_VIEW_EXTERNAL]={"EXTERNAL",271,0},
    [ACTION_ZOOM_IN]={"ZOOM IN",'[',0},[ACTION_ZOOM_OUT]={"ZOOM OUT",']',0},
    [ACTION_RESCUE_POD]={"RESCUE POD",'F',1},[ACTION_EJECT]={"EJECT",'E',1}
};
const char *native_action_name(GameAction action) {
    return action>0 && action<ACTION_COUNT?bindings[action].name:"NONE";
}
static void command(NativeFrontend *game,GameAction action,int down) {
    const ActionBinding *binding=bindings+action;
    if(!binding->key) return;
    if(native_flight_enabled(game)) {
        const unsigned raw=native_menu_raw_key(binding->key,down);
        if(raw!=0xff) native_input_enqueue_command(game,(uint8_t)raw,binding->shifted);
    } else native_frontend_event(game,binding->key,down);
}
void native_actions_keyboard(NativeFrontend *game,int key,int down) {
    for(unsigned a=1;a<ACTION_COUNT;++a) if(bindings[a].key==key && !bindings[a].shifted) {
        const uint64_t bit=ACTION_BIT(a),old=game->keyboard_actions|game->controller_actions;
        if(down) game->keyboard_actions|=bit;else game->keyboard_actions&=~bit;
        if((old^ (game->keyboard_actions|game->controller_actions))&bit)
            native_frontend_event(game,key,down);
        return;
    }
    native_frontend_event(game,key,down);
}
void native_actions_controller(NativeFrontend *game,uint64_t held,uint64_t pulses) {
    const uint64_t old=game->controller_actions|game->keyboard_actions;
    game->controller_actions=held;
    const uint64_t current=held|game->keyboard_actions;
    for(unsigned a=1;a<ACTION_COUNT;++a) {
        const uint64_t bit=ACTION_BIT(a);
        if((old^current)&bit) command(game,(GameAction)a,(current&bit)!=0);
        if((pulses&bit) && !(current&bit)) {command(game,(GameAction)a,1);command(game,(GameAction)a,0);}
    }
}
void native_actions_release_keyboard(NativeFrontend *game) {
    const uint64_t old=game->keyboard_actions;game->keyboard_actions=0;
    for(unsigned a=1;a<ACTION_COUNT;++a)
        if((old&ACTION_BIT(a)) && !(game->controller_actions&ACTION_BIT(a)))
            native_frontend_event(game,bindings[a].key,0);
    const int directions[]={273,274,275,276,',','.',303,304};
    for(unsigned i=0;i<sizeof directions/sizeof *directions;++i) native_frontend_event(game,directions[i],0);
    native_storage_bind(&game->storage);game->shift_keys=0;native_game_image.key_state=0;
}
void native_actions_throttle(NativeFrontend *game,GameAction action) {
    native_storage_bind(&game->storage);
    if(!native_flight_enabled(game) || native_game_image.recorder_mode || native_game_image.post_input_event) return;
    /* C1B35A consumes this request through the source throttle ramp. F1..F9
     * request multiples of 12; F10 requests 121 (normal maximum then burner).
     * Request 120 explicitly selects normal maximum, $FF selects idle. */
    int target=(int8_t)native_game_image.function_key_level;
    if(target<=0) target=native_game_image.control[0].throttle_level;
    if(action==ACTION_THROTTLE_UP) target+=12;
    else if(action==ACTION_THROTTLE_DOWN) target-=12;
    else if(action==ACTION_THROTTLE_MAX) target=120;
    else if(action==ACTION_THROTTLE_MIN) target=0;
    else if(action==ACTION_AFTERBURNER) target=121;
    if(target<0) target=0;
    if(target>120 && action!=ACTION_AFTERBURNER) target=120;
    native_game_image.function_key_level=(uint8_t)(target?target:255);
}
