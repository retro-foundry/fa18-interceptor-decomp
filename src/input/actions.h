#ifndef FA18_INPUT_ACTIONS_H
#define FA18_INPUT_ACTIONS_H
#include "game/frontend.h"
typedef enum {
    ACTION_NONE,ACTION_FIRE,ACTION_TARGET_NEXT,ACTION_WEAPON_NEXT,
    ACTION_THROTTLE_UP,ACTION_THROTTLE_DOWN,ACTION_THROTTLE_MAX,ACTION_THROTTLE_MIN,ACTION_AFTERBURNER,
    ACTION_GEAR_TOGGLE,ACTION_HOOK_TOGGLE,ACTION_BRAKE_TOGGLE,ACTION_RADAR_RANGE,
    ACTION_ECM_TOGGLE,ACTION_CHAFF,ACTION_FLARE,ACTION_MAP,ACTION_PAUSE,ACTION_HUD_TOGGLE,
    ACTION_VIEW_FORWARD,ACTION_VIEW_REAR,ACTION_VIEW_LEFT,ACTION_VIEW_RIGHT,ACTION_VIEW_EXTERNAL,
    ACTION_ZOOM_IN,ACTION_ZOOM_OUT,ACTION_RESCUE_POD,ACTION_EJECT,ACTION_COUNT
} GameAction;
#define ACTION_BIT(action) (UINT64_C(1)<<(action))
const char *native_action_name(GameAction action);
/* Keyboard and controller are independent sources of each logical action. */
void native_actions_keyboard(NativeFrontend *game,int key,int down);
void native_actions_controller(NativeFrontend *game,uint64_t held,uint64_t pulses);
void native_actions_release_keyboard(NativeFrontend *game);
void native_actions_throttle(NativeFrontend *game,GameAction action);
#endif
