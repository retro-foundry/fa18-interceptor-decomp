#include "diagnostics/model_viewer.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <SDL3/SDL_keycode.h>
#include <SDL3/SDL_mouse.h>
#include "game/frontend.h"
#include "game/game_image.h"
#include "render/view.h"
#include "game/game_vars.h"
#include "render/canvas.h"
#include "render/chunky.h"
#include "render/widescreen.h"
#include "world/placement_routines.h"

NativeModelViewerState native_model_viewer={.index=-1,.shift=0,.distance=40};
enum {SCENE_ROWS=168,PLANE_ROW_BYTES=40};
#define PAN_PER_DISTANCE 1.0 /* measured: a view unit moves the model 160/distance picture pixels across */
#define PAN_Y_ASPECT 1.6 /* and 1.6 times fewer up (the picture is 200 rows for 320 columns) */
#define ORBIT_DEGREES_PER_PIXEL 0.4

int native_model_viewer_parse(const char *text) {
    NativeModelViewerState *v=&native_model_viewer;
    int index=0,distance=v->distance,shift=0;
    double yaw=0,pitch=0,roll=0,pan_x=0,pan_y=0;
    const int n=sscanf(text,"%d,%d,%d,%lf,%lf,%lf,%lf,%lf",&index,&distance,&shift,&yaw,&pitch,&roll,&pan_x,&pan_y);
    if(n<1 || index<-1 || index>=NATIVE_MODEL_DESCRIPTORS || distance<1 || shift<0 || shift>15) return 0;
    v->active=1;v->index=index;v->distance=distance;v->shift=shift;v->yaw=yaw;v->pitch=pitch;v->roll=roll;v->pan_x=pan_x;v->pan_y=pan_y;
    return 1;
}
static double wrap(double degrees) {
    degrees=fmod(degrees,360);
    return degrees<0?degrees+360:degrees;
}
enum {DISTANCE_MAX=30000,DEFAULT_DISTANCE=40};
static void zoom(NativeModelViewerState *v,int closer) {
    if(closer) v->distance=v->distance>1?(v->distance*4+4)/5:1;
    else v->distance=v->distance<DISTANCE_MAX?(v->distance*5+3)/4:DISTANCE_MAX;
}
/* The view units covered by one pixel of the 320 pixel wide picture at the current distance. */
static double pixel_units(const NativeModelViewerState *v) {return v->distance*PAN_PER_DISTANCE/160.0;}
static void pan(NativeModelViewerState *v,double right,double up) {v->pan_x+=right;v->pan_y+=up*PAN_Y_ASPECT;}
static void view(NativeModelViewerState *v,double yaw,double pitch,double roll) {v->yaw=wrap(yaw);v->pitch=wrap(pitch);v->roll=wrap(roll);}
int native_model_viewer_key(uint32_t key,uint16_t modifiers) {
    NativeModelViewerState *v=&native_model_viewer;
    const int ctrl=(modifiers&SDL_KMOD_CTRL)!=0;
    const double step=pixel_units(v)*20;
    if(!v->active) return 0;
    switch(key) {
    /* Axis views of the viewer's own frame (x right, y up, z away), as turned in the world: the unturned model is "front". */
    case SDLK_KP_1: view(v,ctrl?180:0,0,0);break;     /* front, back */
    case SDLK_KP_3: view(v,ctrl?-90:90,0,0);break;    /* right, left */
    case SDLK_KP_7: view(v,0,ctrl?90:-90,0);break;    /* top (its +y toward the viewer), bottom */
    case SDLK_KP_4: if(ctrl) pan(v,-step,0);else v->yaw=wrap(v->yaw+15);break;  /* orbit left: the model turns right */
    case SDLK_KP_6: if(ctrl) pan(v,step,0);else v->yaw=wrap(v->yaw-15);break;
    case SDLK_KP_8: if(ctrl) pan(v,0,step);else v->pitch=wrap(v->pitch-15);break; /* orbit up: its top turns toward the viewer */
    case SDLK_KP_2: if(ctrl) pan(v,0,-step);else v->pitch=wrap(v->pitch+15);break;
    case SDLK_KP_9: v->yaw=wrap(v->yaw+180);break;
    case SDLK_HOME: case SDLK_KP_PERIOD: v->pan_x=v->pan_y=0;v->distance=DEFAULT_DISTANCE;break;
    case SDLK_COMMA: v->roll=wrap(v->roll-15);break;
    case SDLK_PERIOD: v->roll=wrap(v->roll+15);break;
    case SDLK_PAGEUP: case SDLK_RIGHTBRACKET: v->index=(v->index+1)%NATIVE_MODEL_DESCRIPTORS;break;
    case SDLK_PAGEDOWN: case SDLK_LEFTBRACKET: v->index=(v->index+NATIVE_MODEL_DESCRIPTORS-1)%NATIVE_MODEL_DESCRIPTORS;break;
    case SDLK_EQUALS: case SDLK_PLUS: case SDLK_KP_PLUS: zoom(v,1);break;
    case SDLK_MINUS: case SDLK_KP_MINUS: zoom(v,0);break;
    case SDLK_S: v->shift=(v->shift+1)&15;break;
    default: return 0;
    }
    return 1;
}
int native_model_viewer_drag(float dx,float dy,uint32_t buttons,uint16_t modifiers,float picture_per_pixel) {
    NativeModelViewerState *v=&native_model_viewer;
    /* The middle button is Blender's; the left button does the same, since Alt with it (Blender's "emulate 3 button mouse") is
     * often taken by the window manager and a touchpad has no middle button. */
    const int navigate=(buttons&(SDL_BUTTON_MASK(SDL_BUTTON_MIDDLE)|SDL_BUTTON_MASK(SDL_BUTTON_LEFT)))!=0;
    if(!v->active || !navigate || (!dx && !dy)) return 0;
    if(modifiers&SDL_KMOD_CTRL) {
        int steps=(int)fabsf(dy)+1;
        while(steps--) zoom(v,dy<0); /* dragging up zooms in */
    } else if(modifiers&SDL_KMOD_SHIFT) pan(v,dx*picture_per_pixel*pixel_units(v),-dy*picture_per_pixel*pixel_units(v));
    else {v->yaw=wrap(v->yaw+dx*ORBIT_DEGREES_PER_PIXEL);v->pitch=wrap(v->pitch-dy*ORBIT_DEGREES_PER_PIXEL);} /* the surface under the cursor follows it */
    return 1;
}
int native_model_viewer_wheel(float y,uint16_t modifiers) {
    NativeModelViewerState *v=&native_model_viewer;
    int notches=(int)fabsf(y);
    if(!v->active || y==0) return 0;
    if(notches<1) notches=1;
    if(modifiers&SDL_KMOD_CTRL) pan(v,(y>0?1:-1)*notches*pixel_units(v)*20,0);
    else if(modifiers&SDL_KMOD_SHIFT) pan(v,0,(y>0?1:-1)*notches*pixel_units(v)*20);
    else while(notches--) zoom(v,y>0); /* wheel up zooms in */
    return 1;
}
void native_model_viewer_title(char *text,unsigned size) {
    const NativeModelViewerState *v=&native_model_viewer;
    snprintf(text,size,"F/A-18 model viewer - model %d  distance %d  shift %d  yaw %.0f pitch %.0f roll %.0f  (MMB orbit, Shift pan, Ctrl zoom, wheel zoom, numpad views, [ ] model, S shift, Home frame)",
        v->index,v->distance,v->shift,v->yaw,v->pitch,v->roll);
}
void native_model_viewer_prepare(NativeFrontend *game) {
    unsigned i;
    /* The flight palette is the first (full brightness) row of the fade table, as the viewport loads it into the long table. */
    for(i=0;i<16;++i) game->palette[i]=native_game_image.fade_palettes[i];
    native_game_image.script_record=0; /* the player's record: the aircraft models' pose */
    native_game_image.view_pan=0;native_game_image.view_rotate=0;
    set_observer_position(0,0,0);
    native_game_image.position_level=0;
    /* The viewpoint: no turn (8 fraction bits), at the origin. */
    memset(&native_game_image.view_angle_matrix,0,sizeof native_game_image.view_angle_matrix);
    for(i=0;i<3;++i) native_game_image.view_angle_matrix.m[i][i]=256;
    memset(&native_game_image.target_point,0,sizeof native_game_image.target_point);
    native_game_image.projection_y=0;
    memset(native_game_image.projection_words,0,sizeof native_game_image.projection_words);
}
int native_model_viewer_active(void) {return native_model_viewer.active;}
/* The renderer draws into one of the two pages; the other one is on screen and holds the previous finished frame. */
void native_model_viewer_clear(void) {
    NativeChunky *chunky=native_chunky_current();
    NativeWidescreen *canvas=native_canvas_current();
    if(!native_model_viewer.active) return;
    if(canvas) {
        memset(native_canvas_pixels(canvas),0,(size_t)canvas->width*SCENE_ROWS);
        memset(native_canvas_materials(canvas),0,(size_t)canvas->width*SCENE_ROWS);
    }
    if(chunky) {
        unsigned page;
        for(page=0;page<2;++page) {
            memset(chunky->pages[page],0,320*SCENE_ROWS);memset(chunky->materials[page],0,320*SCENE_ROWS);
            native_chunky_changed(chunky,page);
        }
    }
    if(!chunky && !canvas) {
        const int page=native_game_image.draw_page?1:0;
        int plane;
        for(plane=0;plane<4;++plane) memset((void *)native_game_image.plane_table[page][plane],0,PLANE_ROW_BYTES*SCENE_ROWS);
    }
}
static double det3(double t[3][3]) {
    return t[0][0]*(t[1][1]*t[2][2]-t[1][2]*t[2][1])-t[0][1]*(t[1][0]*t[2][2]-t[1][2]*t[2][0])+t[0][2]*(t[1][0]*t[2][1]-t[1][1]*t[2][0]);
}
/* Descriptors 16-20 and others the game fills in at run time hold no routine; the renderer aborts on them. */
static int drawable(const ModelDescriptor *descriptor) {
    switch((enum PlacementRoutine)descriptor->routine) {
    case PLACEMENT_GROUND_HIGH: case PLACEMENT_GROUND_LOW: case PLACEMENT_MODEL_BELOW_CEILING: case PLACEMENT_MODEL_NEAR:
    case PLACEMENT_AIRCRAFT_MODEL: case PLACEMENT_MODEL: case PLACEMENT_RECORD_MODEL: case PLACEMENT_RECORD_LIFETIME_MODEL:
    case PLACEMENT_RECORD_STREAM_MODEL: return 1;
    }
    return 0;
}
int native_model_viewer_begin(PlacementEntry *record,uint16_t *header,NativeModelViewerSaved *saved) {
    const NativeModelViewerState *v=&native_model_viewer;
    const double rad=3.14159265358979323846/180;
    const double cy=cos(v->yaw*rad),sy=sin(v->yaw*rad),cp=cos(v->pitch*rad),sp=sin(v->pitch*rad),cr=cos(v->roll*rad),sr=sin(v->roll*rad);
    const double yaw[3][3]={{cy,0,-sy},{0,1,0},{sy,0,cy}},pitch[3][3]={{1,0,0},{0,cp,-sp},{0,sp,cp}},roll[3][3]={{cr,-sr,0},{sr,cr,0},{0,0,1}};
    double t[3][3],turn[3][3],m[3][3],position[3]={-v->pan_x,v->pan_y,v->distance},world[3],det;
    int i,j,k;
    if(!v->active || v->index<0 || !drawable(&native_game_image.model_descriptors[v->index])) return 0;
    saved->matrix=native_game_image.view_angle_matrix;
    for(i=0;i<3;++i) for(j=0;j<3;++j) {t[i][j]=0;for(k=0;k<3;++k) t[i][j]+=pitch[i][k]*yaw[k][j];}
    for(i=0;i<3;++i) for(j=0;j<3;++j) {turn[i][j]=0;for(k=0;k<3;++k) turn[i][j]+=roll[i][k]*t[k][j];}
    /* The model turns in the world: view matrix times the rotation, so whatever the scene derived from its own matrix stays valid. */
    for(i=0;i<3;++i) for(j=0;j<3;++j) {
        double sum=0;
        for(k=0;k<3;++k) sum+=saved->matrix.m[i][k]*turn[k][j];
        native_game_image.view_angle_matrix.m[i][j]=(int16_t)floor(sum+0.5);
        m[i][j]=sum/256.0;
    }
    /* The world offset whose view position is straight ahead (Cramer's rule), relative to the scene's target point. */
    det=det3(m);if(det==0) det=1;
    for(j=0;j<3;++j) {
        double c[3][3];
        for(i=0;i<3;++i) for(k=0;k<3;++k) c[i][k]=k==j?position[i]:m[i][k];
        world[j]=det3(c)/det;
    }
    record->descriptor=placement_model_address(&native_game_image.model_descriptors[v->index]);
    record->x=(int16_t)((int32_t)world[0]-((int32_t)native_game_image.target_point.l[0]>>8));
    record->y=(int16_t)((int32_t)world[1]-((int32_t)native_game_image.target_point.l[1]>>8));
    record->z=(int16_t)((int32_t)world[2]-((int32_t)native_game_image.target_point.l[2]>>8));
    /* The renderer takes a model's height from position_level, in the units of the shadow offsets (the point times 256). */
    native_game_image.position_level=(int32_t)record->y*256;
    *header=(uint16_t)((*header&~15u)|((unsigned)v->shift&15u));
    /* Models are drawn only when the scene's own gates (the zoom state and the alternate list) allow it. */
    saved->zoom_scale=native_game_image.zoom_scale;
    saved->alternate_list=*(GameWord *)&native_game_image.alternate_list;
    native_game_image.zoom_scale=0;
    *(GameWord *)&native_game_image.alternate_list=-1;
    return 1;
}
void native_model_viewer_end(const NativeModelViewerSaved *saved) {
    native_game_image.view_angle_matrix=saved->matrix;
    native_game_image.zoom_scale=saved->zoom_scale;
    *(GameWord *)&native_game_image.alternate_list=saved->alternate_list;
}
