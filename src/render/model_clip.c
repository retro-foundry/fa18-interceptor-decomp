#include "render/model_clip.h"
#include "game/game_image.h"
#include "math/integer.h"
#include <stdlib.h>

static const NativeModelClipPlane *active;
static int64_t multiply(int64_t a,int64_t b) {
#ifdef FA18_AMIGA
    return (int64_t)native_mulu64_words((uint64_t)a,(uint64_t)b);
#else
    return a*b;
#endif
}
const NativeModelClipPlane *native_model_clip_bind(const NativeModelClipPlane *plane) {
    const NativeModelClipPlane *previous=active;active=plane;return previous;
}
const NativeModelClipPlane *native_model_clip_current(void) {return active;}
static int64_t cofactor_rows(const int64_t column[3][3],int64_t rows[3][3]) {
    for(unsigned axis=0;axis<3;++axis) {
        const int64_t *a=column[(axis+1)%3],*b=column[(axis+2)%3];
        rows[axis][0]=multiply(a[1],b[2])-multiply(a[2],b[1]);
        rows[axis][1]=multiply(a[2],b[0])-multiply(a[0],b[2]);
        rows[axis][2]=multiply(a[0],b[1])-multiply(a[1],b[0]);
    }
    int64_t determinant=0;
    for(unsigned i=0;i<3;++i) determinant+=multiply(rows[1][i],column[1][i]);
    return determinant;
}
static void finish_plane(NativeModelClipPlane *plane,int64_t determinant,int shift) {
    if(!determinant || shift<-16 || shift>40) abort();
    if(shift>=0) {
        const int negative=plane->offset<0;
        const uint64_t magnitude=negative?UINT64_C(0)-(uint64_t)plane->offset:(uint64_t)plane->offset;
        const uint64_t scaled=native_u64_right(magnitude,(unsigned)shift);
        plane->offset=negative?(int64_t)(UINT64_C(0)-scaled):(int64_t)scaled;
    }
    else plane->offset=(int64_t)native_u64_left((uint64_t)plane->offset,(unsigned)-shift);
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
    plane->offset=-multiply(determinant,native_game_image.projection_y);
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
        for(unsigned axis=0;axis<3;++axis) plane->normal[i]+=multiply(record->inverse.m[1][axis],rows[axis][i]);
    }
    /* C1F158/view_transform subtracts this model-space eye pivot before
     * CAMERA_MATRIX. Reconstruct world height using the record's rotation. */
    const int64_t height=(int64_t)native_u64_left((uint64_t)(int64_t)record->height,(unsigned)(14+bound_shift))+
        (int32_t)record->inverse.m[1][1]*40+(int32_t)record->inverse.m[1][2]*163;
    plane->offset=multiply(determinant,height);
    finish_plane(plane,determinant,8+view_shift);
}
int64_t native_model_clip_distance(const Point3 *point) {
    if(!active) return 0;
    return multiply(active->normal[0],point->x)+multiply(active->normal[1],point->y)+multiply(active->normal[2],point->z)+active->offset;
}
static Point3 crossing(Point3 a,Point3 b,int64_t da,int64_t db) {
    const int64_t denominator=da-db;
#ifdef FA18_AMIGA
    const int16_t first[]={a.x,a.y,a.z},second[]={b.x,b.y,b.z};Point3 point;int16_t *out=(int16_t *)&point;
    const uint64_t divisor=denominator<0?UINT64_C(0)-(uint64_t)denominator:(uint64_t)denominator;
    for(unsigned axis=0;axis<3;++axis) {
        const int64_t numerator=multiply((int64_t)second[axis]-first[axis],da);
        const uint64_t magnitude=numerator<0?UINT64_C(0)-(uint64_t)numerator:(uint64_t)numerator;
        const uint32_t quotient=native_divu64_words32(native_u64_high(magnitude),(uint32_t)magnitude,
            native_u64_high(divisor),(uint32_t)divisor);
        const int32_t increment=(numerator<0)!=(denominator<0)?-(int32_t)quotient:(int32_t)quotient;
        out[axis]=(int16_t)(first[axis]+increment);
    }
    return point;
#else
    return (Point3){(int16_t)(a.x+((int64_t)b.x-a.x)*da/denominator),
        (int16_t)(a.y+((int64_t)b.y-a.y)*da/denominator),
        (int16_t)(a.z+((int64_t)b.z-a.z)*da/denominator)};
#endif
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
