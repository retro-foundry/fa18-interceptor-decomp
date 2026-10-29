#include "render/model_clip.h"
#include "game/game_image.h"
#include <stdlib.h>

static const NativeModelClipPlane *active;
const NativeModelClipPlane *native_model_clip_bind(const NativeModelClipPlane *plane) {
    const NativeModelClipPlane *previous=active;active=plane;return previous;
}
const NativeModelClipPlane *native_model_clip_current(void) {return active;}
static int64_t cofactor_rows(const int64_t column[3][3],int64_t rows[3][3]) {
    for(unsigned axis=0;axis<3;++axis) {
        const int64_t *a=column[(axis+1)%3],*b=column[(axis+2)%3];
        rows[axis][0]=a[1]*b[2]-a[2]*b[1];
        rows[axis][1]=a[2]*b[0]-a[0]*b[2];
        rows[axis][2]=a[0]*b[1]-a[1]*b[0];
    }
    int64_t determinant=0;
    for(unsigned i=0;i<3;++i) determinant+=rows[1][i]*column[1][i];
    return determinant;
}
static void finish_plane(NativeModelClipPlane *plane,int64_t determinant,int shift) {
    if(!determinant || shift<-16 || shift>40) abort();
    if(shift>=0) plane->offset/=(INT64_C(1)<<shift);
    else plane->offset*=INT64_C(1)<<-shift;
    if(determinant<0) {
        for(unsigned i=0;i<3;++i) plane->normal[i]=-plane->normal[i];
        plane->offset=-plane->offset;
    }
}
void native_model_clip_sea(NativeModelClipPlane *plane,int unit_shift) {
    /* View rows include nonuniform pixel-aspect/zoom scales. The cofactor
     * row for world Y inverts those scales as well as pitch/yaw/roll. */
    int64_t columns[3][3],rows[3][3];
    for(unsigned axis=0;axis<3;++axis) for(unsigned row=0;row<3;++row)
        columns[axis][row]=native_game_image.view_angle_matrix.m[row][axis];
    const int64_t determinant=cofactor_rows(columns,rows);
    for(unsigned i=0;i<3;++i) plane->normal[i]=rows[1][i];
    plane->offset=-determinant*native_game_image.projection_y;
    finish_plane(plane,determinant,unit_shift);
}
void native_model_clip_sea_attached(NativeModelClipPlane *plane,const ControlRecord *record,int bound_shift,int view_shift) {
    if(bound_shift<0 || bound_shift>15 || view_shift<0 || view_shift>31) abort();
    int64_t columns[3][3],rows[3][3];
    for(unsigned axis=0;axis<3;++axis) for(unsigned row=0;row<3;++row)
        columns[axis][row]=native_game_image.camera_matrix.m[row][axis];
    const int64_t determinant=cofactor_rows(columns,rows);
    for(unsigned i=0;i<3;++i) {
        plane->normal[i]=0;
        for(unsigned axis=0;axis<3;++axis) plane->normal[i]+=(int64_t)record->inverse.m[1][axis]*rows[axis][i];
    }
    /* C1F158/view_transform subtracts this model-space eye pivot before
     * CAMERA_MATRIX. Reconstruct world height using the record's rotation. */
    const int64_t height=(int64_t)record->height*16384*(INT64_C(1)<<bound_shift)+
        (int64_t)record->inverse.m[1][1]*40+(int64_t)record->inverse.m[1][2]*163;
    plane->offset=determinant*height;
    finish_plane(plane,determinant,8+view_shift);
}
int64_t native_model_clip_distance(const Point3 *point) {
    if(!active) return 0;
    return active->normal[0]*point->x+active->normal[1]*point->y+active->normal[2]*point->z+active->offset;
}
static Point3 crossing(Point3 a,Point3 b,int64_t da,int64_t db) {
    const int64_t denominator=da-db;
    return (Point3){(int16_t)(a.x+((int64_t)b.x-a.x)*da/denominator),
        (int16_t)(a.y+((int64_t)b.y-a.y)*da/denominator),
        (int16_t)(a.z+((int64_t)b.z-a.z)*da/denominator)};
}
unsigned native_model_clip_polygon(Point3 *output,unsigned capacity,const Point3 *input,unsigned count) {
    if(!count) return 0;
    unsigned size=0;Point3 previous=input[count-1];int64_t before=native_model_clip_distance(&previous);
    for(unsigned i=0;i<count;++i) {
        Point3 current=input[i];int64_t after=native_model_clip_distance(&current);
        if((before>=0)!=(after>=0)) {
            if(size==capacity) abort();
            output[size++]=crossing(previous,current,before,after);
        }
        if(after>=0) {if(size==capacity) abort();output[size++]=current;}
        previous=current;before=after;
    }
    return size;
}
int native_model_clip_segment(Point3 *first,Point3 *second) {
    int64_t a=native_model_clip_distance(first),b=native_model_clip_distance(second);
    if(a<0 && b<0) return 0;
    if((a>=0)!=(b>=0)) {
        Point3 point=crossing(*first,*second,a,b);
        if(a<0) *first=point;else *second=point;
    }
    return 1;
}
