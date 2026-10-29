#include "diagnostics/model_viewer.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <SDL3/SDL_keycode.h>
#include "game/game_image.h"
#include "game/game_vars.h"
#include "render/canvas.h"
#include "render/chunky.h"
#include "render/widescreen.h"

NativeModelViewerState native_model_viewer={.index=-1,.shift=0,.distance=40};
enum {SCENE_ROWS=168,PLANE_ROW_BYTES=40};

int native_model_viewer_parse(const char *text) {
    NativeModelViewerState *v=&native_model_viewer;
    int index=0,distance=v->distance,shift=0;
    double yaw=0,pitch=0,roll=0;
    const int n=sscanf(text,"%d,%d,%d,%lf,%lf,%lf",&index,&distance,&shift,&yaw,&pitch,&roll);
    if(n<1 || index<-1 || index>=NATIVE_MODEL_DESCRIPTORS || distance<1 || shift<0 || shift>15) return 0;
    v->active=1;v->index=index;v->distance=distance;v->shift=shift;v->yaw=yaw;v->pitch=pitch;v->roll=roll;
    return 1;
}
static double wrap(double degrees) {
    degrees=fmod(degrees,360);
    return degrees<0?degrees+360:degrees;
}
int native_model_viewer_key(uint32_t key) {
    NativeModelViewerState *v=&native_model_viewer;
    if(!v->active) return 0;
    switch(key) {
    case SDLK_LEFT: v->yaw=wrap(v->yaw-15);break;
    case SDLK_RIGHT: v->yaw=wrap(v->yaw+15);break;
    case SDLK_UP: v->pitch=wrap(v->pitch+15);break;
    case SDLK_DOWN: v->pitch=wrap(v->pitch-15);break;
    case SDLK_COMMA: v->roll=wrap(v->roll-15);break;
    case SDLK_PERIOD: v->roll=wrap(v->roll+15);break;
    case SDLK_PAGEUP: case SDLK_RIGHTBRACKET: v->index=(v->index+1)%NATIVE_MODEL_DESCRIPTORS;break;
    case SDLK_PAGEDOWN: case SDLK_LEFTBRACKET: v->index=(v->index+NATIVE_MODEL_DESCRIPTORS-1)%NATIVE_MODEL_DESCRIPTORS;break;
    case SDLK_EQUALS: case SDLK_PLUS: case SDLK_KP_PLUS: v->distance=v->distance>1?(v->distance*4+4)/5:1;break; /* closer */
    case SDLK_MINUS: case SDLK_KP_MINUS: v->distance=v->distance<30000?(v->distance*5+3)/4:30000;break;
    case SDLK_S: v->shift=(v->shift+1)&15;break;
    case SDLK_R: v->yaw=v->pitch=v->roll=0;v->shift=0;v->distance=40;break;
    default: return 0;
    }
    return 1;
}
void native_model_viewer_title(char *text,unsigned size) {
    const NativeModelViewerState *v=&native_model_viewer;
    snprintf(text,size,"F/A-18 model viewer - model %d  zoom %d  shift %d  yaw %.0f pitch %.0f roll %.0f  ([ ] model, +/- zoom, arrows/,. turn, S shift, R reset)",
        v->index,v->distance,v->shift,v->yaw,v->pitch,v->roll);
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
int native_model_viewer_begin(PlacementEntry *record,uint16_t *header,NativeModelViewerSaved *saved) {
    const NativeModelViewerState *v=&native_model_viewer;
    const double rad=3.14159265358979323846/180;
    const double cy=cos(v->yaw*rad),sy=sin(v->yaw*rad),cp=cos(v->pitch*rad),sp=sin(v->pitch*rad),cr=cos(v->roll*rad),sr=sin(v->roll*rad);
    const double yaw[3][3]={{cy,0,-sy},{0,1,0},{sy,0,cy}},pitch[3][3]={{1,0,0},{0,cp,-sp},{0,sp,cp}},roll[3][3]={{cr,-sr,0},{sr,cr,0},{0,0,1}};
    double t[3][3],turn[3][3],m[3][3],position[3]={0,0,v->distance},world[3],det;
    int i,j,k;
    if(!v->active || v->index<0) return 0;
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
