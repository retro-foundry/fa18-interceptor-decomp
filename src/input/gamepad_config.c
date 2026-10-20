#include "input/gamepad.h"
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
void native_gamepad_defaults(NativeGamepadConfig *c) {
    memset(c,0,sizeof *c);c->enabled=1;c->deadzone=.15f;
    c->camera_deadzone=.65f;c->camera_release=.35f;
    c->pitch_curve=1.6f;c->roll_curve=1.4f;c->rudder_curve=1;
    c->stick_roll_axis=0;c->stick_pitch_axis=1;c->stick_rudder_axis=2;
    c->stick_look_x_axis=c->stick_look_y_axis=-1;
    c->stick_throttle_axis=-1;c->stick_throttle_invert=1;c->stick_hat_camera=1;
    for(int i=0;i<PAD_BUTTON_COUNT;++i) c->stick_buttons[i]=i;
}
typedef struct {const char *key;size_t offset;int kind;float minimum,maximum;} Setting;
#define INT_SETTING(key,field,lo,hi) {key,offsetof(NativeGamepadConfig,field),0,lo,hi}
#define FLOAT_SETTING(key,field,lo,hi) {key,offsetof(NativeGamepadConfig,field),1,lo,hi}
static const Setting settings[]={
    INT_SETTING("gamepad_enabled",enabled,0,1),INT_SETTING("invert_pitch",invert_pitch,0,1),
    INT_SETTING("debug_overlay",debug,0,1),FLOAT_SETTING("deadzone",deadzone,0,.95f),
    FLOAT_SETTING("camera_deadzone",camera_deadzone,.01f,1),FLOAT_SETTING("camera_release",camera_release,0,.99f),
    FLOAT_SETTING("pitch_curve",pitch_curve,.1f,4),FLOAT_SETTING("roll_curve",roll_curve,.1f,4),
    FLOAT_SETTING("rudder_curve",rudder_curve,.1f,4),
    INT_SETTING("stick_roll_axis",stick_roll_axis,0,31),INT_SETTING("stick_pitch_axis",stick_pitch_axis,0,31),
    INT_SETTING("stick_rudder_axis",stick_rudder_axis,-1,31),
    INT_SETTING("stick_throttle_axis",stick_throttle_axis,-1,31),
    INT_SETTING("stick_throttle_invert",stick_throttle_invert,0,1),
    INT_SETTING("stick_hat_camera",stick_hat_camera,0,1),
    INT_SETTING("stick_look_x_axis",stick_look_x_axis,-1,31),INT_SETTING("stick_look_y_axis",stick_look_y_axis,-1,31)
};
static const char *button_names[PAD_BUTTON_COUNT]={"fire","flare","target","weapon","throttle_down","throttle_up",
    "view","pause","gear","hook","radar","brake","chaff","ecm"};
int native_gamepad_config(NativeGamepadConfig *c,const char *path,char *error,size_t capacity) {
    FILE *file=fopen(path,"r");
    if(!file) {snprintf(error,capacity,"Cannot read controller config %s: %s",path,strerror(errno));return 0;}
    char line[256],key[80],value[80],extra;unsigned number=0;int valid=1;
    while(fgets(line,sizeof line,file)) {
        ++number;char *comment=strchr(line,'#');if(comment) *comment=0;
        if(strspn(line," \t\r\n")==strlen(line)) continue;
        if(sscanf(line," %79[^= \t] = %79s %c",key,value,&extra)!=2) {valid=0;break;}
        const Setting *setting=NULL;Setting button={0};
        for(unsigned i=0;i<sizeof settings/sizeof *settings;++i)
            if(!strcmp(key,settings[i].key)) {setting=settings+i;break;}
        if(!setting && !strncmp(key,"stick_button_",13))
            for(unsigned i=0;i<PAD_BUTTON_COUNT;++i) if(!strcmp(key+13,button_names[i])) {
                button=(Setting){key,offsetof(NativeGamepadConfig,stick_buttons)+i*sizeof(int),0,-1,127};setting=&button;break;
            }
        if(!setting) {valid=0;break;}
        char *end;float parsed;
        if(!strcmp(value,"true")) parsed=1;
        else if(!strcmp(value,"false")) parsed=0;
        else {parsed=strtof(value,&end);if(*end || end==value) {valid=0;break;}}
        if(!isfinite(parsed) || parsed<setting->minimum || parsed>setting->maximum ||
           (!setting->kind && parsed!=floorf(parsed))) {valid=0;break;}
        void *destination=(char *)c+setting->offset;
        if(setting->kind) *(float *)destination=parsed;else *(int *)destination=(int)parsed;
    }
    if(ferror(file)) valid=0;
    fclose(file);
    if(c->camera_release>=c->camera_deadzone) valid=0;
    if(!valid) snprintf(error,capacity,"Invalid controller config %s at line %u: expected a documented key/value and release < activation",path,number);
    return valid;
}
