#ifdef NDEBUG
#undef NDEBUG
#endif
#include "render/model_clip.h"
#include "game/game_image.h"
#include "math/matrix.h"
#include <assert.h>
#include <stdio.h>

static Point3 view_point(int x,int y,int z,int down) {
    Point3 point;
    int16_t *out=(int16_t *)&point;
    for(unsigned row=0;row<3;++row) {
        int32_t value=native_game_image.view_angle_matrix.m[row][0]*x+
            native_game_image.view_angle_matrix.m[row][1]*y+
            native_game_image.view_angle_matrix.m[row][2]*z;
        out[row]=(int16_t)((value>>8)>>down);
    }
    return point;
}
int main(void) {
    NativeModelClipPlane sea={{0,1,0},0};
    assert(!native_model_clip_bind(&sea));
    const Point3 input[]={{-10,-10,100},{10,-10,100},{10,10,100},{-10,10,100}};
    Point3 output[8];unsigned count=native_model_clip_polygon(output,8,input,4);
    assert(count==4);
    unsigned waterline=0;
    for(unsigned i=0;i<count;++i) {assert(output[i].y>=0);waterline+=output[i].y==0;}
    assert(waterline==2);
    Point3 a={0,-10,100},b={20,10,200};
    assert(native_model_clip_segment(&a,&b) && a.x==10 && a.y==0 && a.z==150);
    a=(Point3){0,-5,100};b=(Point3){0,-1,200};assert(!native_model_clip_segment(&a,&b));
    native_model_clip_bind(NULL);
    assert(native_model_clip_polygon(output,8,input,4)==4);
    for(unsigned i=0;i<4;++i) assert(output[i].x==input[i].x && output[i].y==input[i].y && output[i].z==input[i].z);
    /* Independent above/below-water world points, projected through the
     * real camera with pitch, yaw, bank, row scales and model LOD shifts. */
    const uint16_t angles[][3]={{0,0,0},{0,21600,0},{800,3600,2400},{28000,17000,26000}};
    for(unsigned pose=0;pose<4;++pose) for(int down=0;down<=3;++down) {
        Matrix3 matrix;rotation_matrix8(angles[pose][0],angles[pose][1],angles[pose][2],&matrix);
        const int scales[]={168,252,128};
        for(unsigned row=0;row<3;++row) for(unsigned col=0;col<3;++col)
            native_game_image.view_angle_matrix.m[row][col]=matrix.m[row][col]*scales[row]/256;
        native_game_image.projection_y=-256;
        native_model_clip_sea(&sea,8+down);native_model_clip_bind(&sea);
        for(int height=-128;height<=128;height+=256) {
            Point3 point=view_point(128,height-256,2048,down);
            assert((native_model_clip_distance(&point)>0)==(height>0));
        }
        native_model_clip_bind(NULL);
    }
    /* Mirrored view rows must preserve which half-space is above water. */
    native_game_image.view_angle_matrix.m[0][0]=-256;native_game_image.view_angle_matrix.m[0][1]=0;native_game_image.view_angle_matrix.m[0][2]=0;
    native_game_image.view_angle_matrix.m[1][0]=0;native_game_image.view_angle_matrix.m[1][1]=256;native_game_image.view_angle_matrix.m[1][2]=0;
    native_game_image.view_angle_matrix.m[2][0]=0;native_game_image.view_angle_matrix.m[2][1]=0;native_game_image.view_angle_matrix.m[2][2]=256;
    native_model_clip_sea(&sea,8);native_model_clip_bind(&sea);
    a=(Point3){0,-128,100};b=(Point3){0,-384,100};
    assert(native_model_clip_distance(&a)>0 && native_model_clip_distance(&b)<0);
    native_model_clip_bind(NULL);
    ControlRecord record={0};record.height=-64;
    set_record_orientation(&record,1600,3600,800);
    for(unsigned pose=0;pose<4;++pose) for(int down=0;down<=2;++down) {
        Matrix3 matrix;rotation_matrix8(angles[pose][0],angles[pose][1],angles[pose][2],&matrix);
        const int scales[]={168,252,128};
        for(unsigned row=0;row<3;++row) for(unsigned col=0;col<3;++col)
            native_game_image.camera_matrix.m[row][col]=(int16_t)(matrix.m[row][col]*scales[row]/256);
        native_model_clip_sea_attached(&sea,&record,3,3+down);native_model_clip_bind(&sea);
        for(int height=-4096;height<=4096;height+=8192) {
            const int source[]={128,height,2048},pivot[]={0,40,163};Point3 point;
            int16_t *out=(int16_t *)&point;
            for(unsigned row=0;row<3;++row) {
                int32_t value=0;
                for(unsigned axis=0;axis<3;++axis) value+=native_game_image.camera_matrix.m[row][axis]*((source[axis]-pivot[axis])>>(3+down));
                out[row]=(int16_t)(value>>8);
            }
            int64_t world_height=(int64_t)record.height*16384*8;
            for(unsigned axis=0;axis<3;++axis) world_height+=(int64_t)record.inverse.m[1][axis]*source[axis];
            assert((native_model_clip_distance(&point)>0)==(world_height>0));
        }
        native_model_clip_bind(NULL);
    }
    puts("Sea clipping preserves above-water geometry across pitch, yaw, bank, scale, LOD and reflected views");
    return 0;
}
