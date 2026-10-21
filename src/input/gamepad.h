#ifndef FA18_GAMEPAD_H
#define FA18_GAMEPAD_H
#include "input/actions.h"
enum NativePadButton {PAD_A,PAD_B,PAD_X,PAD_Y,PAD_LB,PAD_RB,PAD_VIEW,PAD_START,
    PAD_L3,PAD_R3,PAD_UP,PAD_DOWN,PAD_LEFT,PAD_RIGHT,PAD_BUTTON_COUNT};
#define PAD_BIT(button) (1u<<(button))
/* Optional learned HOTAS controls; independent of the View/button modifier. */
enum NativeDirectButton {DIRECT_EXTERNAL,DIRECT_HUD,DIRECT_MAX,DIRECT_AFTERBURNER,
    DIRECT_IDLE,DIRECT_ZOOM_IN,DIRECT_ZOOM_OUT,DIRECT_RESCUE,DIRECT_EJECT,DIRECT_BUTTON_COUNT};
typedef struct {
    float left_x,left_y,right_x,right_y,left_trigger,right_trigger;
    uint32_t buttons,direct_buttons;
    float throttle;
    int connected,has_throttle;
} PhysicalGamepadState;
typedef struct {
    int enabled,invert_pitch,debug;
    float deadzone,camera_deadzone,camera_release,pitch_curve,roll_curve,rudder_curve;
    int stick_roll_axis,stick_pitch_axis,stick_rudder_axis,stick_look_x_axis,stick_look_y_axis;
    int stick_throttle_axis,stick_throttle_invert,stick_hat_camera;
    int stick_buttons[PAD_BUTTON_COUNT];
} NativeGamepadConfig;
typedef struct {
    PhysicalGamepadState raw;
    float dead_x,dead_y,pitch,roll,rudder;
    NativeAnalogFlight flight;
    uint64_t held,pulses;
    uint32_t previous,blocked,previous_direct;
    uint64_t repeat_at[PAD_BUTTON_COUNT];
    uint64_t direct_repeat_at[DIRECT_BUTTON_COUNT];
    int modifier_used,camera_latched,afterburner,normal_max,throttle_valid,throttle_position,piloting;
} NativeGamepad;
void native_gamepad_defaults(NativeGamepadConfig *config);
int native_gamepad_config(NativeGamepadConfig *config,const char *path,char *error,size_t capacity);
void native_gamepad_update(NativeGamepad *pad,const NativeGamepadConfig *config,
                           const PhysicalGamepadState *physical,uint64_t now_ms);
void native_gamepad_apply(NativeGamepad *pad,NativeFrontend *game);
/* Release transient input while retaining lever/afterburner ownership. */
void native_gamepad_release(NativeGamepad *pad,NativeFrontend *game);
#endif
