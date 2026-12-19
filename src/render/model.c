#include "render/storage_view.h"
/* Source C1EE14: distance/LOD selection, bound vertices and model commands.
 * C1ED48 is the source alias. C07846 extends flat geometry with paired edges.
 * The existing draw_stream.c owns command geometry and host raster submission.
 * C1ED4C selects aircraft/cockpit streams; C1F000 transforms record hulls.
 * C22AC0/C22ADE starts destroyed-aircraft expiry before its descriptor draw.
 * Reached missing children fail explicitly, never substitute geometry. */
#include "render/model.h"
#include "render/model_clip.h"
#include "render/m68k_memory.h"
#include "render/frame_layouts.h"
#include "flight/simulation_time.h"
#include "game/frontend.h"
#include "game/globals.h"
#include "render/draw_stream.h"
#include "math/fixed_math.h"
#include "render/plane_tests.h"
#include "render/view_transform.h"
#include "game/stages.h"
#include "render/polygon_clip.h"
#include "render/projection.h"
#include "render/projection_readouts.h"
#include "game/fault.h"
#include "render/vertex_tail.h"
#include "render/model_strips.h"
#include "render/history_projection.h"
#include "cockpit/cockpit_script.h"
#include "render/faces.h"
#include "render/render_line.h"
#include "game/context_publication.h"
#include "game/messages.h"
#include "game/main_loop_timers.h"
#include "render/canvas.h"
#include "render/widescreen.h"
#include "game/records.h"
#include "game/shapes.h"
#include "render/render_layouts.h"
#include "game/game_vars.h"
#include <stdio.h>
#include <stdlib.h>
#include "game/game_image.h"
#include "game/stream.h"

#define MODEL_FRAME (((uint8_t *)(native_storage_buffers + NATIVE_SCENE_MODEL_FRAME)))
static int clip_sinking_sub;
#if (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
/* C1F000's remaining hull rotations have no callbacks after the first
 * vertex/marker gate. Retain that first vertex and all source writes, then
 * reuse only exact remaining inputs, matrices, shift and placement values.
 * Live input/output/frame aliases keep the original per-vertex calculation. */
enum { RECORD_TRANSFORM_POINTS=128,RECORD_TRANSFORM_RECORDS=16 };
typedef struct {
    unsigned valid,count,visible,local_count,shift,attached;
    int16_t origin[3];
    uint8_t matrices[36],input[RECORD_TRANSFORM_POINTS*6];
#if defined(FA18_AMIGA_RTG060)
    /* Retain the complete local rotation independently of camera motion. */
    uint8_t local[RECORD_TRANSFORM_POINTS*6];
#else
    uint8_t local[58*6];
#endif
    uint8_t shown[RECORD_TRANSFORM_POINTS*6];
} RecordTransformCache;
static RecordTransformCache record_transforms[RECORD_TRANSFORM_RECORDS];
static int record_transform_overlap(const void *a,unsigned an,const void *b,unsigned bn) {
    const uintptr_t x=(uintptr_t)a,y=(uintptr_t)b;
    return an && bn && (x>=y?x-y<bn:y-x<an);
}
static int record_transform_equal(const uint8_t *a,const uint8_t *b,unsigned words) {
#if defined(__m68k__)
    const unsigned longs=words>>1;
    if(!native_m68k_equal_longs(a,b,longs))return 0;
    a+=4*longs;b+=4*longs;words&=1u;
#else
    while(words>=2) {
        if(native_storage_load32(a)!=native_storage_load32(b))return 0;
        a+=4;b+=4;words-=2;
    }
#endif
    return !words || native_storage_load16(a)==native_storage_load16(b);
}
static void record_transform_copy(uint8_t *to,const uint8_t *from,unsigned words) {
#if defined(__m68k__)
    const unsigned longs=words>>1;
    native_m68k_copy_longs(to,from,longs);
    to+=4*longs;from+=4*longs;words&=1u;
#else
    while(words>=2) {native_storage_store32(to,native_storage_load32(from));to+=4;from+=4;words-=2;}
#endif
    if(words)native_storage_store16(to,native_storage_load16(from));
}
static int record_transform_begin(const uint8_t *input,uint8_t *output,uint8_t *local,const ControlRecord *record,uint8_t *frame,
    unsigned cached,int visible,int extra,int shift,const int16_t origin[3],
    const uint8_t *bound_before,const uint8_t *view_before,const uint8_t *frame_before,RecordTransformCache **prepared) {
    const unsigned offset=(unsigned)((const uint8_t *)record-(const uint8_t *)native_game_image.control);
    if(offset>=RECORD_TRANSFORM_RECORDS*512u || (offset&511u) || cached!=1 || visible<0)return 0;
    const unsigned count=(unsigned)visible+(unsigned)(extra>0?extra:1);
    if(!count || count>RECORD_TRANSFORM_POINTS || (size_t)(input-NATIVE_GAME_IMAGE_BYTES)>0x80000u-count*6u)return 0;
    const unsigned local_count=count<58u-cached?count:58u-cached;
    const unsigned input_bytes=count*6u,local_bytes=local_count*6u,shown_bytes=(unsigned)visible*6u;
    const uint8_t *source=input;
    const uint8_t *bound=bound_before;
    const uint8_t *frame_bytes=frame-0x96;
    if(frame!=frame_before || local!=(const uint8_t *)record+0xa4+6*cached)return 0;
    const unsigned attached=frame[DRAW_FRAME_AT(camera_flags)+1]&1u;   /* the low byte of the big-endian camera_flags word */
    const uint8_t *view=attached?((uint8_t *)&native_game_image.camera_matrix):view_before;
    uint8_t *shown=output;
    if(record_transform_overlap(local,local_bytes,shown,shown_bytes) ||
       record_transform_overlap(local,local_bytes,source,input_bytes) ||
       record_transform_overlap(shown,shown_bytes,source,input_bytes) ||
       record_transform_overlap(local,local_bytes,bound,18) || record_transform_overlap(shown,shown_bytes,bound,18) ||
       record_transform_overlap(local,local_bytes,view,18) || record_transform_overlap(shown,shown_bytes,view,18) ||
       record_transform_overlap(local,local_bytes,frame_bytes,0x96) ||
       record_transform_overlap(shown,shown_bytes,frame_bytes,0x96))return 0;
    RecordTransformCache *entry=&record_transforms[offset>>9];
#if defined(FA18_AMIGA_RTG060)
    const int same_local=entry->valid && entry->count==count && entry->visible==(unsigned)visible &&
        entry->local_count==local_count && record_transform_equal(entry->matrices,bound,9) &&
        record_transform_equal(entry->input,source,3u*count);
    const int reuse_local=same_local && !entry->attached && !attached;
    if(same_local && entry->shift==(unsigned)(uint16_t)shift && entry->attached==attached &&
       entry->origin[0]==origin[0] && entry->origin[1]==origin[1] && entry->origin[2]==origin[2] &&
       record_transform_equal(entry->matrices+18,view,9)) {
#else
    if(entry->valid && entry->count==count && entry->visible==(unsigned)visible &&
       entry->local_count==local_count && entry->shift==(unsigned)(uint16_t)shift && entry->attached==attached &&
       entry->origin[0]==origin[0] && entry->origin[1]==origin[1] && entry->origin[2]==origin[2] &&
       record_transform_equal(entry->matrices,bound,9) && record_transform_equal(entry->matrices+18,view,9) &&
       record_transform_equal(entry->input,source,3u*count)) {
#endif
        /* The range checks above prove these destinations independent.
         * Copy the two retained prefixes in bulk, preserving their suffixes. */
        record_transform_copy(local,entry->local,3u*local_count);
        record_transform_copy(shown,entry->shown,3u*(unsigned)visible);
        return 1;
    }
    entry->valid=0;entry->count=count;entry->visible=(unsigned)visible;entry->local_count=local_count;
    entry->shift=(unsigned)(uint16_t)shift;entry->attached=attached;
    for(unsigned k=0;k<3;++k)entry->origin[k]=origin[k];
#if defined(FA18_AMIGA_RTG060)
    if(!same_local) {
        record_transform_copy(entry->matrices,bound,9);
        record_transform_copy(entry->input,source,3u*count);
    }
    record_transform_copy(entry->matrices+18,view,9);
#else
    record_transform_copy(entry->matrices,bound,9);record_transform_copy(entry->matrices+18,view,9);
    record_transform_copy(entry->input,source,3u*count);
#endif
#if defined(FA18_AMIGA) && defined(__m68k__)
    if(!attached) {
        /* A cache miss has the same independent ranges as a hit. The
         * remaining local rotations and visible projections can therefore
         * use two complete 68k walks, including the original extra local
         * point and the 58-point record cache limit. */
        const int16_t zero[3]={0,0,0};
        const unsigned rotated_count=local_count>(unsigned)visible?local_count:(unsigned)visible;
#if defined(FA18_AMIGA_RTG060)
        if(!reuse_local)native_transform_xyz_points((const Point3 *)source,rotated_count,0,zero,
            (const Matrix3 *)bound,(GameWord *)entry->local);
        if(visible)native_transform_xyz_points((const Point3 *)entry->local,(unsigned)visible,
            (unsigned)shift&63u,origin,(const Matrix3 *)view,(GameWord *)entry->shown);
#else
        Point3 rotated[RECORD_TRANSFORM_POINTS];
        native_transform_xyz_points((const Point3 *)source,rotated_count,0,zero,
            (const Matrix3 *)bound,(GameWord *)rotated);
        record_transform_copy(entry->local,(const uint8_t *)rotated,3u*local_count);
        if(visible)native_transform_xyz_points(rotated,(unsigned)visible,(unsigned)shift&63u,origin,
            (const Matrix3 *)view,(GameWord *)entry->shown);
#endif
        record_transform_copy(local,entry->local,3u*local_count);
        record_transform_copy(shown,entry->shown,3u*(unsigned)visible);
        entry->valid=1;return 1;
    }
#endif
    *prepared=entry;
    return 0;
}
#if defined(FA18_AMIGA_RTG060) && defined(__m68k__)
int native_record_local_rotation_check(void) {
    uint32_t random=0x2aa53e91u;
    uint8_t frame_bytes[0x96]={0};
    uint8_t *frame=frame_bytes+sizeof frame_bytes;
    ControlRecord *record=&native_game_image.control[15];
    Point3 *source=native_game_image.clip_input.vertex;
    uint8_t *local=(uint8_t *)&record->points[1],*shown=native_game_image.view_vertex_bytes+6;
    record_transforms[15].valid=0;
    for(unsigned trial=0;trial<64;++trial) {
        static const unsigned visible_counts[]={0,1,5,57,96};
        const unsigned visible=visible_counts[trial%5u],extra=1u+trial%3u,count=visible+extra;
        const unsigned local_count=count<57?count:57;
        Matrix3 bound,view;
        for(unsigned i=0;i<count;++i) {
            random=random*1664525u+1013904223u;source[i].x=(int16_t)(random>>16);
            random=random*1664525u+1013904223u;source[i].y=(int16_t)(random>>16);
            random=random*1664525u+1013904223u;source[i].z=(int16_t)(random>>16);
        }
        for(unsigned row=0;row<3;++row)for(unsigned col=0;col<3;++col) {
            random=random*1664525u+1013904223u;bound.m[row][col]=(int16_t)(random>>16);
            random=random*1664525u+1013904223u;view.m[row][col]=(int16_t)(random>>16);
        }
        int16_t origin[3]={0x2345,-0x3800,0x4100};
        unsigned shift=trial&63u;
        for(unsigned pass=0;pass<4;++pass) {
            if(pass==1) {
                origin[0]=(int16_t)(origin[0]+111);
                view.m[1][2]^=3;shift=(shift+5u)&63u;
            }
            if(pass==3) {bound.m[0][0]^=7;source[count-1].x^=11;}
            memset(local,0x35,57*6);memset(shown,0x69,RECORD_TRANSFORM_POINTS*6);
            RecordTransformCache *prepared=NULL;
            if(!record_transform_begin((const uint8_t *)source,shown,local,record,frame,1,(int)visible,
                (int)extra,(int)shift,origin,(const uint8_t *)&bound,(const uint8_t *)&view,frame,&prepared))return 0;
            const unsigned rotated=local_count>visible?local_count:visible;
            for(unsigned i=0;i<rotated;++i) {
                const int16_t original[3]={source[i].x,source[i].y,source[i].z};
                int16_t point[3];
                for(unsigned row=0;row<3;++row) {
                    uint32_t sum=0;
                    for(unsigned k=0;k<3;++k)sum+=(uint32_t)((int32_t)original[k]*bound.m[row][k]);
                    point[row]=(int16_t)((int32_t)sum>>8);
                    if(i<local_count && (int16_t)native_storage_load16(local+6*i+2*row)!=point[row])return 0;
                }
                if(i<visible) {
                    for(unsigned k=0;k<3;++k)point[k]=(int16_t)(origin[k]+
                        (shift>=16?(point[k]<0?-1:0):point[k]>>shift));
                    for(unsigned row=0;row<3;++row) {
                        uint32_t sum=0;
                        for(unsigned k=0;k<3;++k)sum+=(uint32_t)((int32_t)point[k]*view.m[row][k]);
                        if((int16_t)native_storage_load16(shown+6*i+2*row)!=(int16_t)((int32_t)sum>>8))return 0;
                    }
                }
            }
            for(unsigned at=local_count*6;at<57*6;++at)if(local[at]!=0x35)return 0;
            for(unsigned at=visible*6;at<RECORD_TRANSFORM_POINTS*6;++at)if(shown[at]!=0x69)return 0;
        }
    }
    record_transforms[15].valid=0;
    return 1;
}
#endif
static void record_transform_finish(RecordTransformCache *entry,const ControlRecord *record) {
    if(!entry)return;
    record_transform_copy(entry->local,(const uint8_t *)record+0xaa,3u*entry->local_count);
    if(entry->visible)record_transform_copy(entry->shown,(native_game_image.view_vertex_bytes + 6),3u*entry->visible);
    entry->valid=1;
}
#endif

enum { CONTROL_STREAM=0xC45A36, HEADER_BYTE=0xC4585B,
    DISTANCE_GATE=0xC45ABA, VISIT_CLOCK=0xC458BD };
static MainTimerBounds ground_bounds_scale(void *context,enum MainTimerChild child,MainTimerBounds bounds) {
    (void)context;
    if(child!=MT_SCALE_BOUNDS) abort();
    /* C25298-C252A8 supply the endpoint delta as (D5,0,D7), with
     * D0=46, to the existing C2574A register-entry normalization. */
    NormalizedVectorState vector={.scale=46,.x=(uint32_t)(int32_t)bounds.width,
        .z=(uint32_t)(int32_t)bounds.height};
    vector=normalize_record_vector(vector);
    bounds.width=(int16_t)vector.x; bounds.height=(int16_t)vector.z;
    return bounds;
}
void native_model_prepare_ground_bounds(void) {
    /* C0F50E executes this after hunk relocation, before the first scene.
     * The hunk leaves the six derived corner words zero in every record. */
    const MainTimerHooks hooks={.consume=ground_bounds_scale};
    prepare_setup_bounds(&hooks);
}
static void missing(const char *part,uint32_t at) {
    fprintf(stderr,"native model missing %s at %06X\n",part,at);
    fprintf(stderr,"native model player position in source units x=%ld y=%ld z=%ld; pose_index=%u mode=%u stage=%06X\n",
        (long)((int32_t)player_record()->position[0]),(long)player_record()->position[1],
        (long)((int32_t)player_record()->position[2]),native_game_image.scene_pose_entry,native_game_image.mode_select,native_game_image.stage_callback);
    fflush(stderr);abort();
}
static int16_t word(StreamPtr *p) { int16_t n=*(const GameWord *)*p; *p+=2; return n; }
static int16_t word_at(const uint8_t **p) { int16_t n=*(const GameWord *)*p; *p+=2; return n; }
static ReadoutState projection_child(void *context,enum ReadoutChild child) {
    if(child!=PR_FAULT) abort();
    fault_hook();return *(const ReadoutState *)context;
}
static int16_t shift_word(int16_t n,int count) {
    count&=63; return count>=16?(n<0?-1:0):(int16_t)(n>>count);
}
static int32_t shift_long(int32_t n,int count) {
    count&=63; return count>=32?(n<0?-1:0):n>>count;
}
static int16_t scaled_range(void) {
    uint32_t range=((uint16_t)native_game_image.magnitude);
    if(!native_game_image.zoom_flags) {
        uint32_t zoom=(uint32_t)(int32_t)((int16_t)native_game_image.zoom_scale)<<8;
        uint32_t quotient=zoom/0x80u;
        if(quotient>0xffffu) missing("zoom division overflow",ZOOM_SCALE);
        range=(range*quotient)>>8;
    }
    return (int16_t)range;
}
static int16_t dot_view(const uint8_t *matrix,const int16_t point[3]) {
    uint32_t sum=0;
    for(int k=0;k<3;++k) sum+=(uint32_t)((int32_t)point[k]*(int16_t)native_storage_load16(matrix+2*k));
    return (int16_t)((int32_t)sum>>8);
}
/* C1EE14 allocates $98 bytes. Resolve its used -$96..-1 field area once
 * per entry; children continue to share live bytes, without field snapshots. */
static void transform_vertex(const uint8_t *input_words,uint8_t *output_words,uint8_t *frame_bytes,int flat) {
    const uint8_t *matrix=native_storage_view(VIEW_ANGLE_MATRIX,18);
    int16_t point[3]; int down=8-(int16_t)native_storage_load16(frame_bytes-6),shift=(int16_t)native_storage_load16(frame_bytes-8);
    for(int k=0;k<3;++k) {
        int32_t origin=(int32_t)(native_storage_load32(frame_bytes+DRAW_FRAME_AT(origin)+4*k)+(uint32_t)native_game_image.shadow_offset[k]);
        point[k]=(int16_t)shift_long(origin,down);
    }
    point[0]=(int16_t)(point[0]+shift_word((int16_t)native_storage_load16(input_words),shift));
    if(flat) point[2]=(int16_t)(point[2]+shift_word((int16_t)native_storage_load16(input_words+2),shift));
    else {
        point[1]=(int16_t)(point[1]+shift_word((int16_t)native_storage_load16(input_words+2),shift));
        point[2]=(int16_t)(point[2]+shift_word((int16_t)native_storage_load16(input_words+4),shift));
    }
    for(int row=0;row<3;++row) {
        int16_t value;
        if(flat) {
            int16_t horizontal[3]={point[0],0,point[2]};
            value=(int16_t)(dot_view(matrix+6*row,horizontal)+(int16_t)native_storage_load16(frame_bytes+DRAW_FRAME_AT(horizontal)+2*row));
        } else value=dot_view(matrix+6*row,point);
        native_storage_store16(output_words+2*row,(uint16_t)value);
    }
}
#if defined(FA18_AMIGA) && defined(__GNUC__) && defined(__m68k__) && (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE))
static int transform_remaining_vertices(const uint8_t *input,uint8_t *output,
                                        uint8_t *frame,unsigned count,int flat) {
    const uint8_t *matrix=native_storage_view(VIEW_ANGLE_MATRIX,18);
    const unsigned bytes=count*6;
    /* The first vertex has already passed the source's visibility gate.
     * With no callbacks left, keep its origin and shift in the kernel.
     * Aliased source/frame/matrix writes still use the live vertex routine. */
    if(record_transform_overlap(output,bytes,input,count*(flat?4:6)) ||
       record_transform_overlap(output,bytes,frame-sizeof(DrawFrame),sizeof(DrawFrame)) ||
       record_transform_overlap(output,bytes,matrix,18) ||
       record_transform_overlap(output,bytes,(const uint8_t *)native_game_image.shadow_offset,
                                sizeof native_game_image.shadow_offset)) return 0;
    int16_t origin[3];
    const int down=8-(int16_t)native_storage_load16(frame-6);
    const unsigned shift=(uint16_t)native_storage_load16(frame-8)&63u;
    for(int k=0;k<3;++k) {
        const int32_t value=(int32_t)(native_storage_load32(frame+DRAW_FRAME_AT(origin)+4*k)+
                                      (uint32_t)native_game_image.shadow_offset[k]);
        origin[k]=(int16_t)shift_long(value,down);
    }
    if(flat) {
        native_transform_xz_points((const GroundPoint *)input,count,shift,origin[0],origin[2],
            (const Matrix3 *)matrix,(const int16_t *)(frame+DRAW_FRAME_AT(horizontal)),(GameWord *)output);
        return 1;
    }
    native_transform_xyz_points((const Point3 *)input,count,shift,origin,(const Matrix3 *)matrix,(GameWord *)output);
    return 1;
}
#endif
static int first_visible(Point3 *p) {
    int16_t z=p->z,x=p->x,y=p->y;
    /* The source's +/-1.5z first-point gate is tied to the old viewport.
     * Canonical host drawing keeps positive-depth/range/LOD decisions and
     * clips each actual primitive against the final viewport instead. */
    if(native_canvas_current()) return z>0;
    int16_t extent=(int16_t)(z+(z>>1));
    return z>0 && x<=extent && (int16_t)-x<=extent && y<=extent && (int16_t)-y<=extent;
}
static void record_finish(ControlRecord *record, int16_t timer) {
    /* C1F87A -> C2D082: expiry shape layers, then C0D04C history points. */
    int scale=15-timer;
    if(scale<=15) {
        int32_t world[3]={record->x_fraction,record->height,record->z_fraction};
        world[0]=(int32_t)((uint32_t)world[0]+((uint32_t)(int32_t)(int16_t)(((int16_t)record->cell_x)-((int16_t)native_game_image.grid_origin_x))<<14));
        world[2]=(int32_t)((uint32_t)world[2]+((uint32_t)(int32_t)(int16_t)(((int16_t)record->cell_z)-((int16_t)native_game_image.grid_origin_z))<<14));
        int kind=record->object_type==0x15?3:(record->state&2)?2:1;
        reset_line_style();native_game_image.poly_complement = 0;
        int32_t vertical=(int32_t)((uint32_t)world[1]+((uint32_t)native_game_image.projection_y));
        int32_t absolute=vertical<0?(int32_t)(0u-(uint32_t)vertical):vertical;
        if(absolute<=0x8000) {
            int16_t radius=0;
            if(kind==3) {
                int32_t distance[3];int32_t maximum=0;
                for(int k=0;k<3;++k) {
                    distance[k]=(int32_t)((uint32_t)world[k]+(uint32_t)(int32_t)native_game_image.projection_words[k]);
                    if(distance[k]<0) distance[k]=(int32_t)(0u-(uint32_t)distance[k]);
                    if(distance[k]>maximum) maximum=distance[k];
                }
                int down=maximum<=0x4000?0:maximum<=0x40000?4:8;
                int16_t length=(int16_t)magnitude3((int16_t)(distance[0]>>down),(int16_t)(distance[1]>>down),(int16_t)(distance[2]>>down));
                radius=native_expiry_circle_radius((uint16_t)scale,length);
            }
            int16_t point[3];int shift=native_game_image.bound_shift;
            world[0]=(int32_t)((uint32_t)world[0]+(uint32_t)(int32_t)native_game_image.projection_words[0]);
            world[1]=vertical;
            world[2]=(int32_t)((uint32_t)world[2]+(uint32_t)(int32_t)native_game_image.projection_words[2]);
            for(int k=0;k<3;++k) point[k]=(int16_t)shift_long(world[k],shift);
            draw_shape(point[0],point[1],point[2],(uint16_t)scale,(int8_t)kind,radius,(int16_t)shift);
            if(kind>=3) {
                ++kind;if(--scale<0) scale=0;
                draw_shape(point[0],point[1],point[2],(uint16_t)scale,(int8_t)kind,radius,(int16_t)shift);
                if(kind>=4) {
                    ++kind;if(--scale<0) scale=0;
                    draw_shape((int16_t)(point[0]+20),(int16_t)(point[1]+10),(int16_t)(point[2]+20),
                        (uint16_t)scale,(int8_t)kind,radius,(int16_t)shift);
                }
            }
        }
    }
    HistoryProjectionWork history={0};draw_history_projection(&history);
}
static int record_vertices(ModelBound *bound, uint8_t *frame_bytes) {
#if (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
    RecordTransformCache *prepared=NULL;
#endif
    /* C1F000-C1F2EA: rotate the hull into the record's cached local points,
     * then shift and place the visible subset through the view matrix. The
     * source consumes one extra cached point when the visible subset is full. */
    ControlRecord *record = control_record_at((int32_t)((int32_t)((int16_t)native_game_image.script_record)));
    if(!(record->head&0x40)) return 0;
    record->model_flags = *(frame_bytes+DRAW_FRAME_AT(model_flags));
    if(record->head&0x400) {
        int16_t timer=((int16_t)record->maneuver_timer);
        /* C1F02E arms the impact sound once when the expiry reaches stage
         * 14. A fine simulation can render that same integer stage several
         * times without progressing the original countdown. */
        if(timer==14 && native_simulation_applied((uint8_t *)record+76,-1)<0) {
            unsigned count=((uint16_t)native_game_image.bound_shift)&63;
            uint32_t scaled=count>=32?0:(uint32_t)(int32_t)(int16_t)native_storage_load16(frame_bytes+DRAW_FRAME_AT(range))<<count;
            int32_t denominator=shift_long((int32_t)scaled,1);
            int16_t radius=120;
            if((int16_t)denominator>0) {
                uint32_t d=(uint16_t)denominator;
                uint32_t packed=((0x10000u%d)<<16)|(0x10000u/d);
                if((int32_t)packed<=120) radius=(int16_t)packed;
            }
            native_game_image.selection_active_01 = (uint8_t)radius;native_game_image.selection_active_02 = (uint8_t)(radius>>1);
            native_game_image.fire_record_pending_01 = (uint8_t)(4-((radius>>1)>>4));
        }
        if(timer<=12) {record_finish(record, timer);return -1;}
    }
    int16_t origin[3];int down=8-(int16_t)native_storage_load16(frame_bytes-6),shift=(int16_t)native_storage_load16(frame_bytes-8);
    for(int k=0;k<3;++k) {
        int32_t offset=k==1?native_game_image.position_level:
            (int32_t)(native_storage_load32(frame_bytes+DRAW_FRAME_AT(origin)+4*k)+(uint32_t)native_game_image.shadow_offset[k]);
        origin[k]=(int16_t)shift_long(offset,down);native_storage_store16(frame_bytes+DRAW_FRAME_AT(screen_origin)+2*k,origin[k]);
    }
    for(int i=0;i<9;++i) native_game_image.bound_matrix[i] = (int16_t)(((int16_t *)&record->inverse)[i]>>6);
    int visible=bound->visible_count-1,extra=bound->hull_count-bound->visible_count;
    if(extra<0) missing("invalid hull counts C1F2D4",(uint32_t)(uintptr_t)(bound));
    const uint8_t *input=(const uint8_t *)bound+10;
    uint8_t *cache_words=(uint8_t *)record+0xa4;
    uint8_t *output=native_game_image.view_vertex_bytes;
    /* Both matrices remain live byte views: resolve their owned storage once,
     * then retain the original per-vertex reads and word-wrap arithmetic. */
    const uint8_t *bound_matrix=native_storage_view(BOUND_MATRIX,18);
    const uint8_t *view_matrix=native_storage_view(VIEW_ANGLE_MATRIX,18);
    unsigned cached=0;int first=1;
    for(;;) {
        int16_t point[3],local[3];
        const uint8_t *input_words=input;
        for(int k=0;k<3;++k) point[k]=(int16_t)native_storage_load16(input_words+2*k);
        input+=6;
        for(int row=0;row<3;++row) local[row]=dot_view(bound_matrix+6*row,point);
        if(cached<58) {
            for(int k=0;k<3;++k) native_storage_store16(cache_words+6*cached+2*k,(uint16_t)local[k]);
            ++cached;
        }
        if(!first) --visible;
        if(visible>=0) {
            if(native_storage_load16(frame_bytes+DRAW_FRAME_AT(camera_flags))&1) {
                /* C1F158 -> C1F2EE reloads the original vertex at A1-6.
                 * An attached camera uses model coordinates; the rotated
                 * cache is for the world-space branch below. */
                view_transform((const Point3 *)(input-6), (int16_t)shift, (int16_t *)output);
            } else {
                for(int k=0;k<3;++k) point[k]=(int16_t)(shift_word(local[k],shift)+origin[k]);
                uint8_t *output_words=output;
                for(int row=0;row<3;++row)
                    native_storage_store16(output_words+2*row,(uint16_t)dot_view(view_matrix+6*row,point));
            }
            if(first && !(native_storage_load16(frame_bytes+DRAW_FRAME_AT(camera_flags))&1) && native_game_image.selected_record>=0 && ((uint16_t)native_game_image.selected_record)==native_game_image.script_record) {
                const Point3 *output_ref=(const Point3 *)output;
                ReadoutState point={.x=(uint32_t)(int32_t)output_ref->x,.y=(uint32_t)(int32_t)output_ref->y,
                    .value=(uint32_t)(int32_t)output_ref->z};
                const ReadoutHooks hooks={.consume=projection_child,.context=&point};
                point=project_and_plot_point_result(point,-5,&hooks); /* C1F1D0 uses returned D0/D1, including rejection. */
                native_game_image.target_mark.x = (int16_t)(point.x-((uint16_t)native_game_image.span_origin_y));
                native_game_image.target_mark.y = (int16_t)(point.y-((uint16_t)native_game_image.redraw_state_word));
            }
            if(first && (int16_t)native_storage_load16(frame_bytes+DRAW_FRAME_AT(reject_first))>1 && !first_visible((Point3 *)output)) return 0;
#if (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
            if(first && record_transform_begin(input,output+6,cache_words+6*cached,record,frame_bytes,
                cached,visible,extra,shift,origin,bound_matrix,view_matrix,frame_bytes,&prepared))return 1;
#endif
            output+=6;
        } else if(--extra<=0) {
#if (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
            record_transform_finish(prepared,record);
#endif
            return 1;
        }
        first=0;
    }
}
static void flat_extensions(const uint8_t **input,uint8_t **output,uint8_t *frame_bytes) {
    /* C07846 pairs each new point with the last initial edge's displacement.
     * Nonnegative separator supplies two new edge endpoints, then repeats. */
    for(;;) {
        int16_t count=word_at(input),edge[3];
        if(count<0) return;
        for(int k=0;k<3;++k) edge[k]=(int16_t)(*(const GameWord *)(*output-6+2*k)-*(const GameWord *)(*output-12+2*k));
        do {
            transform_vertex(*input,*output,frame_bytes,1); *input+=4;
            for(int k=0;k<3;++k) *(GameWord *)(*output+6+2*k)=(int16_t)(*(const GameWord *)(*output+2*k)+edge[k]);
            *output+=12;
        } while(--count>0);
        if(word_at(input)<0) return;
        for(int i=0;i<2;++i) {
            transform_vertex(*input,*output,frame_bytes,1); *input+=4; *output+=6;
        }
    }
}
static Point3 *workspace_point(int32_t offset) { return (Point3 *)(native_game_image.view_vertex_bytes+offset); }
static int ground_face(StreamPtr *stream, unsigned variant) {
    int count=word(stream);int32_t input=0;
    if(variant==0x68) input+=(int32_t)word(stream);
    native_game_image.clip_input.shift = 0;native_game_image.clip_input.count = (int16_t)count;
    uint16_t depths=0xffff;
    int copied=variant==0x68?count+1:count;
    for(int i=0;i<copied;++i) {
        Point3 *point = workspace_point(variant==0x60?(int32_t)word(stream):input+6*i);
        native_game_image.clip_input.vertex[i].x = point->x; native_game_image.clip_input.vertex[i].y = point->y;native_game_image.clip_input.vertex[i].z = point->z;
        depths&=((uint16_t)point->z);
    }
    if(variant!=0x68) native_game_image.current_colour = word(stream);
    if((int16_t)depths<0) return 0;
    if(variant==0x68) {
        native_game_image.current_colour = 7;native_game_image.line_style = (native_game_image.line_style & 0xFFFFu) | ((uint32_t)(uint16_t)(3) << 16);native_game_image.line_style = (native_game_image.line_style & 0xFFFF0000u) | (uint16_t)(3);
    }
    int drawn=clip_and_draw_polygon();
    if(variant==0x68) {native_game_image.line_style = (native_game_image.line_style & 0xFFFFu) | ((uint32_t)(uint16_t)(15) << 16);native_game_image.line_style = (native_game_image.line_style & 0xFFFF0000u) | (uint16_t)(0xffff);}
    return drawn;
}
static int command(uint16_t code, StreamPtr *stream, uint8_t *frame_bytes) {
    unsigned index=code&0x3fffu;
    int16_t eye_x=(int16_t)native_storage_load16(frame_bytes+DRAW_FRAME_AT(eye)),eye_z=(int16_t)native_storage_load16(frame_bytes+DRAW_FRAME_AT(eye)+4);
    /* Source command directory C1FCE8; IDs are data offsets, not CPU opcodes. */
    switch(index) {
    case 0x000: return 0;
    case 0x004: case 0x0e8: {
        Point3 *point = workspace_point((int32_t)word(stream));
        native_game_image.current_colour = word(stream);
        return project_view_point_mode_flags(point->x,point->y,point->z,
            index==4?native_game_image.bound_shift:-2,(int16_t)native_storage_load16(frame_bytes+DRAW_FRAME_AT(range)),0);
    }
    case 0x008: return draw_selected_segment_clipped(stream);
    case 0x00c: return draw_tested_face(stream,frame_bytes);
    case 0x010: return draw_record_shadow(stream,frame_bytes);
    case 0x014: return draw_tested_segment_pairs(stream,frame_bytes); /* C20656. */
    case 0x018: return draw_interpolated_segments(stream,frame_bytes); /* C206E4. */
    case 0x01c: return draw_side_face(stream);
    case 0x020: return draw_side_triangle(stream);
    case 0x024: return draw_parallelogram_face_near(stream);
    case 0x028: return draw_block_face(stream);
    case 0x02c: return draw_segment_run(stream);
    case 0x030: return draw_offset_run(stream);
    case 0x034: return draw_segment_pairs(stream);
    case 0x038: return draw_offset_segments(stream);
    case 0x03c: return draw_offset_face(stream);
    case 0x040: return draw_mixed_face(stream);
    case 0x044: case 0x048: return draw_quad_list(stream);
    case 0x04c: return draw_segment_lattice(stream);
    case 0x050: return draw_face_lattice(stream);
    case 0x054: return draw_face_grid(stream);
    case 0x058: return draw_segment_grid(stream);
    case 0x05c: return draw_quad_strip(stream);
    case 0x060: case 0x064: case 0x068: return ground_face(stream,index);
    case 0x06c: return draw_parallelogram_face_2(stream);
    case 0x070: case 0x074: return 0; /* C0D70C/C0D710: MOVEQ 0; RTS. */
    case 0x078: return draw_parallelogram_face(stream);
    case 0x07c: return edge_alignment_test(stream,eye_x,eye_z,(int16_t)native_storage_load16(frame_bytes+DRAW_FRAME_AT(range)));
    case 0x080: return draw_face_lattice_plain(stream);
    case 0x084:
        /* C207FE: carrier hull latches the current model's flagged-view
         * shadow state. It consumes no stream words and returns zero. */
        if(!native_game_image.context_select && viewed_record_flagged()) native_storage_store16(frame_bytes+DRAW_FRAME_AT(flagged_view_latch),1);
        return 0;
    case 0x088: extend_parallelograms_scaled(stream); return 0;
    case 0x08c: extend_parallelograms(stream); return 0;
    case 0x090: extend_six_point_block_scaled(stream); return 0; /* C20F78. */
    case 0x094: extend_six_point_block(stream); return 0; /* C20FC4. */
    case 0x098: case 0x0b8: derive_workspace_extensions(); return 0; /* C21E08 alias. */
    case 0x09c: return draw_square_faces(stream);
    case 0x0a0: return draw_split_square(stream);
    case 0x0a4: extend_block_scaled(stream); return 0;
    case 0x0a8: *stream=derive_extended_shown_vertices(*stream); return 0;
    case 0x0ac: *stream=derive_compact_shown_vertices(*stream); return 0;
    case 0x0b0: split_record_and_stream_edges(stream); return 0;
    case 0x0b4: case 0x0bc: derive_workspace_midpoint_extensions(); return 0; /* C21EF8 alias. */
    case 0x0c0: return draw_selected_segment(stream);
    case 0x0c4: {
        /* C1FF46: project the first face vertex when its side test rejects. */
        for(int i=0;i<3;++i) {
            Point3 *point = workspace_point((int32_t)word(stream));
            native_game_image.clip_input.vertex[i].x = point->x; native_game_image.clip_input.vertex[i].y = point->y;
            native_game_image.clip_input.vertex[i].z = point->z;
        }
        uint16_t kind=(uint16_t)word(stream);int16_t eye[3];
        for(int k=0;k<3;++k) eye[k]=(int16_t)native_storage_load16(frame_bytes+DRAW_FRAME_AT(eye)+2*k);
        if(face_test_passes(kind,((uint8_t *)(uintptr_t)(native_storage_load32(frame_bytes+DRAW_FRAME_AT(test_table)))),stream,eye)) return 0;
        native_game_image.current_colour = kind;
        return project_view_point_mode_flags(native_game_image.clip_input.vertex[0].x,native_game_image.clip_input.vertex[0].y,
            native_game_image.clip_input.vertex[0].z,native_game_image.bound_shift,(int16_t)native_storage_load16(frame_bytes+DRAW_FRAME_AT(range)),0);
    }
    case 0x0c8: *stream=skip_to_type_block(*stream); return 0;
    case 0x0cc: *stream=skip_if_shown_record_flag(*stream); return 0;
    case 0x0d0: *stream=derive_edge_vertices(*stream); return 0;
    case 0x0d4: offset_block_copies(stream); return 0;
    case 0x0d8: *stream=skip_for_low_class(*stream); return 0;
    case 0x0dc: return draw_indexed_face_list(stream,frame_bytes);
    case 0x0e0: derive_shown_reflected_vertices(); return 0;
    case 0x0e4: return draw_face_grid_plain(stream);
    case 0x0ec: case 0x0f0: case 0x0f4: *stream=derive_shown_vertices(*stream); return 0;
    case 0x0f8: {
        draw_scaled_stream_circle(*stream,(int16_t)native_storage_load16(frame_bytes-8));*stream+=6;
        /* C2EC82 clears its result but sets N with the -1 pair store.
         * C1F944 consequently ends this command sequence on rejection. */
        return (native_game_image.projected_pair.x==-1 && native_game_image.projected_pair.y==-1)?-1:1;
    }
    case 0x0fc: derive_shown_parallelogram_vertices(); return 0;
    case 0x100: derive_shown_midpoint_vertices(); return 0;
    case 0x104: derive_shown_translated_vertices(); return 0;
    case 0x108: *stream=skip_for_type_3_to_6(*stream); return 0;
    case 0x10c: return test_stream_face_accumulation(stream,frame_bytes);
    case 0x110: *stream=skip_stream_records(*stream); return 0;
    case 0x114: return draw_tested_parallelogram(stream,frame_bytes);
    case 0x118: *stream=select_workspace_script_block(*stream); return 0;
    case 0x11c: return draw_stream_circles(stream,frame_bytes);
    case 0x120:
        /* C1FEE4: skip 18-byte entries using the source clock's low nibble.
         * The initial DBRA tests before advancing, so zero skips nothing. */
        *stream+=18u*(native_game_image.stream_skip&15u); return 0;
    case 0x124: *stream=skip_word_for_mode_57(*stream); return 0;
    case 0x128: return draw_selected_segment_near(stream);
    case 0x12c: return draw_segment_pairs_near(stream);
    case 0x130: *stream+=2; return 0;
    case 0x134: *stream=skip_counted_entries(*stream); return 0;
    default:
        fprintf(stderr,"native model stream %06X parameters %06X record %04X code %04X\n",
            (uint32_t)(uintptr_t)(*stream)-2,native_storage_load32(frame_bytes+DRAW_FRAME_AT(test_table)),native_game_image.script_record,code);
        missing("draw command",index); return 0;
    }
}
static int sequence(const uint8_t *commands,uint8_t *frame_bytes) {
    StreamPtr stream=commands;
    int drawn=0;
    for(;;) {
        int16_t code=word(&stream);
        if(code>=0) {
            if(code!=0x7fff) {
                if(shift_word(code,native_game_image.bound_shift)<(int16_t)native_storage_load16(frame_bytes+DRAW_FRAME_AT(range))) {
                    code=word(&stream);
                    if(code<0 || shift_word(code,native_game_image.bound_shift)<(int16_t)native_storage_load16(frame_bytes+DRAW_FRAME_AT(range))) return drawn;
                } else if(word(&stream)>=0) return drawn;
            }
            int16_t count=word(&stream);
            if(count>0) {
                int16_t first=word(&stream); transform_bound_points(count,first,frame_bytes);
            }
            code=word(&stream);
        } else if(code==-1) missing("source invalid-command trap",(uint32_t)(uintptr_t)(stream)-2);
        int result=command((uint16_t)code,&stream,frame_bytes);
        if(result<0) return drawn;
        drawn|=result;
        native_storage_store16(frame_bytes+DRAW_FRAME_AT(drawn),(uint16_t)(native_storage_load16(frame_bytes+DRAW_FRAME_AT(drawn))|result));
        if(code&0x4000) return drawn;
    }
}
static int control(uint8_t *parameters,uint8_t *frame_bytes) {
    StreamPtr stream=((uint8_t *)native_game_image.control_stream);
    int drawn=0;
    native_storage_store16(frame_bytes+DRAW_FRAME_AT(drawn),0); /* C1F712; early expiry retains the preceding value. */
    native_game_image.line_style = 0x000fffffu; native_game_image.poly_complement = 0;
    for(;;) {
        uint16_t code=(uint16_t)word(&stream);
        if(!(code&0x8000)) {
            uint16_t kind=(uint16_t)word(&stream);
            int toward=0; int16_t eye[3];
            for(int k=0;k<3;++k) eye[k]=(int16_t)native_storage_load16(frame_bytes+DRAW_FRAME_AT(eye)+2*k);
            if((kind&0xfc00u)!=0xfc00u) {
                if(kind&0x0c00) toward=component_beyond_bound(kind,(int16_t)code);
                else if(kind&0x2000) {
                    int16_t point[3],normal[3];
                    for(int k=0;k<3;++k) point[k]=word(&stream);
                    for(int k=0;k<3;++k) normal[k]=word(&stream);
                    toward=point_toward_eye(point,normal,eye);
                } else {
                    int16_t offsets[3]={(int16_t)code,word(&stream),word(&stream)};
                    for(int i=0;i<3;++i) for(int k=0;k<3;++k)
                        ((int16_t *)&native_game_image.clip_input.vertex[i])[k] = (int16_t)(*(uint16_t *)(native_game_image.view_vertex_bytes + (int32_t)offsets[i] + 2*k));
                    toward=face_toward_eye(kind,parameters,&stream,eye);
                }
            }
            stream=parameters+(int32_t)*(const GameWord *)(stream + (toward?2:0));
            continue;
        }
        if(code==0xffff) return 0;
        native_storage_store16(frame_bytes+DRAW_FRAME_AT(flagged_view_latch),0); /* C1F7AA: per-surface flagged-view latch. */
        if(code&0x2000) {
            const uint8_t *commands;
            if(code&0x1000) {commands=((uint8_t *)*(const GamePointer *)stream);stream+=4;}
            else commands=parameters+(code&0xfff);
            drawn|=sequence(commands,frame_bytes);
            /* C1F7FA tests this before the single-stream completion gate.
             * C207FE continues with the next carrier/cockpit surface. */
            if(native_storage_load16(frame_bytes+DRAW_FRAME_AT(flagged_view_latch))) continue;
            break;
        }
        StreamPtr list;
        if(code&0x1000) {list=((uint8_t *)*(const GamePointer *)stream);stream+=4;}
        else list=parameters+(code&0xfff);
        for(;;) {
            uint16_t entry=(uint16_t)word(&list); const uint8_t *commands;
            if(entry&0x1000) {commands=((uint8_t *)*(const GamePointer *)list);list+=4;}
            else commands=parameters+(entry&0xfff);
            drawn|=sequence(commands,frame_bytes);
            if(native_storage_load16(frame_bytes+DRAW_FRAME_AT(flagged_view_latch))) break;
            if(entry&0x8000) break;
        }
        /* C1F838 returns to C1F716, whose whole-list completion latch
         * remains set by C1F7DA even when C207FE ends the current surface. */
        if(native_storage_load16(frame_bytes+DRAW_FRAME_AT(flagged_view_latch)) && !(code&0x4000)) continue;
        if(code&0x4000) break;
    }
    if(!(native_game_image.header_byte&0x40) && (native_game_image.header_byte&0x10)) {
        ControlRecord *record = control_record_at((int32_t)((int32_t)((int16_t)native_game_image.script_record)));
        if((record->head&0x400) && ((int16_t)record->maneuver_timer)>=0 && ((int16_t)record->maneuver_timer)<16)
            record_finish(record, ((int16_t)record->maneuver_timer));
        else {HistoryProjectionWork history={0};draw_history_projection(&history);}
    }
    return (int16_t)drawn;
}
static int draw_model(uint8_t *parameters, uint8_t *frame_bytes, uint16_t camera_flags) {
    int16_t range=scaled_range(); StreamPtr stream=((uint8_t *)native_game_image.control_stream);
 ModelBound *bound;
    uint16_t code; int bound_shift=native_game_image.bound_shift;
    native_storage_store16(frame_bytes+DRAW_FRAME_AT(camera_flags),camera_flags); native_storage_store16(frame_bytes+DRAW_FRAME_AT(magnitude),((uint16_t)native_game_image.magnitude));
    native_storage_store16(frame_bytes+DRAW_FRAME_AT(range),range); native_storage_store32(frame_bytes+DRAW_FRAME_AT(test_table),(uint32_t)(uintptr_t)(parameters));
    for(;;) {
        code=(uint16_t)word(&stream);
        if(code&0x8000) break;
        if(shift_word((int16_t)(code&0x3fff),bound_shift)<=range) {
            if(code&0x4000) {stream+=4;continue;}
            int16_t offset=*(const GameWord *)stream; if(offset<0) return 0;
            stream=parameters+offset;
        } else {
            if(!(code&0x4000)) stream+=2;
            code=(uint16_t)word(&stream); break;
        }
    }
    if(code==0xffff) return 0;
    if(code&0x2000) {if(native_game_image.cell_checks) return 1;}
    else if(!native_game_image.cell_checks) {
        if(((int16_t)native_game_image.zoom_scale)>=0x80) return 1;
        for(const uint8_t *p=((uint8_t *)&native_game_image.alternate_list);*(const GameWord *)p>=0;p+=24)
            if(((uint16_t)*(const GameWord *)p>>8)==native_game_image.stream_mode) return 1;
    }
    int reject_first=!(code&0x4000);
    if(reject_first && native_game_image.command_status_byte_04 && !(native_game_image.stream_skip&1)) return 0;
    native_storage_store16(frame_bytes+DRAW_FRAME_AT(reject_first),(int16_t)reject_first);
    bound = (ModelBound *)(parameters+(code&0xfff)); native_game_image.bound_record = (uint8_t *)bound;native_game_image.control_stream = stream;
    frame_bytes[DRAW_FRAME_AT(model_flags)]=(uint8_t)bound->model_flags;
    for(int k=0;k<3;++k) {
        int32_t origin=shift_long(native_game_image.target_point.l[k],bound_shift);
        native_storage_store32(frame_bytes+DRAW_FRAME_AT(origin)+4*k,origin);native_storage_store16(frame_bytes+DRAW_FRAME_AT(origin_words)+2*k,(int16_t)(origin>>8));
        native_storage_store16(frame_bytes+DRAW_FRAME_AT(eye)+2*k,(int16_t)-(int16_t)(origin>>8));
    }
    int low=bound->detail_levels&15,high=bound->detail_levels>>4,extra=0,difference=low;
    if(shift_word(bound->far_distance,bound_shift)<native_game_image.magnitude) {extra=low;difference=0;}
    else if(shift_word(bound->mid_distance,bound_shift)<native_game_image.magnitude) {extra=high;difference=low-high;}
    native_storage_store16(frame_bytes-4,(int16_t)low);native_storage_store16(frame_bytes-6,(int16_t)difference);
    native_storage_store16(frame_bytes+DRAW_FRAME_AT(view_shift),(int16_t)(extra+bound_shift));
    uint8_t flags=bound->draw_flags;frame_bytes[DRAW_FRAME_AT(draw_flags)]=flags;
    NativeWidescreen *canvas=native_canvas_current();
    if(canvas && canvas->atmosphere.active) {
        NativeAtmosphere *a=&canvas->atmosphere;
        a->unit_shift=bound_shift+8-difference;a->ground_mode=0;
        /* Attached-view hull points use CAMERA_MATRIX/local coordinates
         * (C1F158), so their world distance comes from the placement itself. */
        a->object_fog_only=(flags&1) && (native_storage_load16(frame_bytes+DRAW_FRAME_AT(camera_flags))&1);
        const int32_t target_y=a->altitude_m+native_atmosphere_metres(native_game_image.target_point.l[1]);
        if((flags&2) && target_y>=-2 && target_y<=2) a->ground_mode=1;
        native_atmosphere_world_primitive(a,native_game_image.target_point.l[0],native_game_image.target_point.l[1],((int32_t)native_game_image.target_point.l[2]));
    }
    if(native_game_image.projection_y>-0x140 && !native_game_image.attitude_near && (flags&0x42)==0x42 &&
       (((int16_t)native_game_image.distance_gate)<=0 || !(native_game_image.visit_clock&3)) &&
       edge_alignment((const uint8_t *)bound+10,(int16_t)native_storage_load16(frame_bytes+DRAW_FRAME_AT(eye)),(int16_t)native_storage_load16(frame_bytes+DRAW_FRAME_AT(eye)+4),range)<0) return 0;
    native_game_image.clip_input.shift = 0;
    if(flags&1) {
        int vertices=record_vertices(bound, frame_bytes);
        if(vertices<=0) return vertices<0?(int16_t)native_storage_load16(frame_bytes+DRAW_FRAME_AT(drawn)):0;
        NativeModelClipPlane sea;
        const NativeModelClipPlane *previous=native_model_clip_current();
        if(clip_sinking_sub) {
            if(camera_flags&1) native_model_clip_sea_attached(&sea,control_record_at(native_game_image.script_record),bound_shift,extra+bound_shift);
            else native_model_clip_sea(&sea,bound_shift+8-difference);
            native_model_clip_bind(&sea);
        }
        const int result=control(parameters,frame_bytes);
        native_model_clip_bind(previous);
        return result;
    }
    int flat=!!(flags&2),count=bound->hull_count;
    const uint8_t *input=(const uint8_t *)bound+10;
    uint8_t *const workspaces=native_game_image.view_vertex_bytes,*output=workspaces;
    if(flat) {
        if(native_game_image.projection_y>=-0x20 && shift_word((int16_t)((flags&4)?0x170:0x60),bound_shift)<range) return 0;
        int32_t y=(int32_t)(native_storage_load32(frame_bytes+DRAW_FRAME_AT(origin)+4)+((uint32_t)native_game_image.shadow_offset[1]));
        int16_t height=(int16_t)shift_long(y,8-difference);
        for(int row=0;row<3;++row) native_storage_store16(frame_bytes+DRAW_FRAME_AT(horizontal)+2*row,(int16_t)(((int32_t)height*native_game_image.view_angle_matrix.m[row][1])>>8));
    }
    transform_vertex(input,output,frame_bytes,flat);input+=flat?4:6;output+=6;
    if(reject_first && !first_visible((Point3 *)workspaces)) return 0;
    if(--count>0) {
#if defined(FA18_AMIGA) && defined(__GNUC__) && defined(__m68k__) && (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE))
        if(transform_remaining_vertices(input,output,frame_bytes,(unsigned)count,flat)) {
            input+=count*(flat?4:6);output+=count*6;
        } else
#endif
        do {
            transform_vertex(input,output,frame_bytes,flat);input+=flat?4:6;output+=6;
        } while(--count>0);
    }
    if(flat && (flags&4) && bound->hull_count>1) flat_extensions(&input,&output,frame_bytes);
    if(!flat && (flags&8)) {
        int16_t origin[3];
        for(int k=0;k<3;++k) {
            int32_t displacement=(int32_t)(native_storage_load32(frame_bytes+DRAW_FRAME_AT(origin)+4*k)+(uint32_t)native_game_image.shadow_offset[k]);
            origin[k]=(int16_t)shift_long(displacement,8-difference);
        }
        transform_model_strips(input,output,origin,(int16_t)native_storage_load16(frame_bytes-8));
    }
    return control(parameters,frame_bytes);
}
int native_model_draw(uint8_t *parameters,uint8_t *frame) {return draw_model(parameters,frame,0);}
static int aircraft_descriptor(uint8_t *parameters,uint8_t *frame) {
    /* C1ED4C: selected-view and alternate stream gates, including cockpit view. */
    if(native_game_image.header_byte&0x40) return 0;
    if(!native_game_image.context_select && native_game_image.script_record==((uint16_t)native_game_image.view_record)) {
        int camera=((int8_t)native_game_image.view_mode);
        if(camera>=3 && camera<=9) return draw_model(parameters,frame,1);
        if(native_game_image.aux!=native_game_image.control_stream) {
            native_game_image.control_stream = native_game_image.aux;
            if(!native_game_image.menu_context_saved_select_01) {
                unsigned mode=native_game_image.attitude_band;
                if(!mode || (mode<3 && shift_long(native_game_image.projection_y,native_game_image.bound_shift)<-0x20)) {
                    StreamPtr stream=((uint8_t *)native_game_image.control_stream);
                    const GameWord *words=(const GameWord *)stream;
                    int16_t selection=words[0];
                    if(selection<0) {if(selection==-1) return 0;stream+=4;}
                    else if(selection&0x4000) stream+=6;
                    else {int16_t offset=words[1];if(offset<0) return 0;stream+=offset;}
                    native_game_image.control_stream = stream;
                }
            }
        }
    }
    return native_model_draw(parameters,frame);
}

static int ground_draw(uint8_t *frame_bytes,int32_t minimum_height) {
    /* C096CA: separate absolute ground descriptor and command stream. */
    if(native_game_image.target_point.l[1]<minimum_height) return 0;
    native_game_image.line_style = 0x000fffffu;native_storage_store16(frame_bytes+DRAW_FRAME_AT(magnitude),native_game_image.magnitude);
    native_storage_store16(frame_bytes+DRAW_FRAME_AT(range),scaled_range());
    StreamPtr stream=((uint8_t *)native_game_image.control_stream);int16_t code;
    for(;;) {
        code=word(&stream);if(code<0) break;
        if(shift_word(code,native_game_image.bound_shift)>=(int16_t)native_storage_load16(frame_bytes+DRAW_FRAME_AT(range))) {stream+=4;break;}
        const uint8_t *const next=*(const GamePointer *)stream;native_game_image.control_stream = next;
        if((int32_t)(intptr_t)next<0) return 0;stream=next;
    }
    if(code==-1) return 0;
    uint8_t *const bound=((uint8_t *)*(const GamePointer *)stream);stream+=4;
    native_game_image.bound_record = bound;native_game_image.control_stream = stream;
    int shift=native_game_image.header_byte&15;native_storage_store16(frame_bytes+DRAW_FRAME_AT(view_shift),(int16_t)shift);
    NativeWidescreen *canvas=native_canvas_current();
    if(canvas && canvas->atmosphere.active) {
        canvas->atmosphere.unit_shift=8+shift;canvas->atmosphere.ground_mode=1;
    }
    int16_t origin[3]={shift_word(((int16_t)native_game_image.projection_words[0]),shift),
        (int16_t)shift_long(native_game_image.target_point.l[1]>>8,shift),shift_word(((int16_t)native_game_image.projection_words[2]),shift)};
    for(int k=0;k<3;++k) native_storage_store16(frame_bytes+DRAW_FRAME_AT(origin_words)+2*k,origin[k]);
    native_game_image.clip_input.shift = 0;
    for(int row=0;row<3;++row) native_storage_store16(frame_bytes+DRAW_FRAME_AT(horizontal)+2*row,(int16_t)(((int32_t)origin[1]*native_game_image.view_angle_matrix.m[row][1])>>8));
    int16_t offset[6]={origin[0],origin[1],origin[2],
        (int16_t)native_storage_load16(frame_bytes+DRAW_FRAME_AT(horizontal)),(int16_t)native_storage_load16(frame_bytes+DRAW_FRAME_AT(horizontal)+2),(int16_t)native_storage_load16(frame_bytes+DRAW_FRAME_AT(horizontal)+4)};
    /* transform_ground_points adds the placement displacement itself. */
    transform_ground_points((GroundPoint *)(bound+6),(int16_t)*(const GameWord *)bound,(int16_t)shift,offset,((GameWord *)native_game_image.view_vertex_bytes));
    /* C09812/C09850 share the later model's retained -$7C word.
     * C1F074 expiry can consume it before C1F712 initializes a model. */
    native_storage_store16(frame_bytes+DRAW_FRAME_AT(drawn),0);
    int drawn=0;
    for(;;) {
        code=word(&stream);if(code==-1) return drawn;
        if(code>=0) {
            if(code!=0x7fff) {
                if(shift_word(code,native_game_image.bound_shift)<(int16_t)native_storage_load16(frame_bytes+DRAW_FRAME_AT(range))) {
                    code=word(&stream);
                    if(code<0 || shift_word(code,native_game_image.bound_shift)<(int16_t)native_storage_load16(frame_bytes+DRAW_FRAME_AT(range))) return drawn;
                    stream=((uint8_t *)*(const GamePointer *)stream);
                }
                if(code!=0x7fff && word(&stream)>=0) stream+=2;
            }
            int16_t count=word(&stream);
            if(count) {
                int16_t first=word(&stream);
                transform_ground_points((GroundPoint *)(bound+6+(int32_t)first),count,(int16_t)shift,offset,
                    ((GameWord *)((uint8_t *)native_game_image.view_vertex_bytes + (uint32_t)(int32_t)(int16_t)(first+(first>>1)))));
            }
            code=word(&stream);
        }
        int result=command((uint16_t)code,&stream,frame_bytes);if(result<0) return 0;
        drawn|=result;
        native_storage_store16(frame_bytes+DRAW_FRAME_AT(drawn),(uint16_t)(native_storage_load16(frame_bytes+DRAW_FRAME_AT(drawn))|result));
        if(code&0x4000) return drawn;
    }
}
static ContextPublicationResult expiry_selection_child(void *context,enum ContextPublicationChild child) {
    (void)context;
    if(child!=CONTEXT_PUBLISH_SELECTION_TONE) {
        fprintf(stderr,"native expiry selection child unavailable: %u\n",(unsigned)child); abort();
    }
    /* Despite the old hook name, C09DEA calls C25704: post TARGET DESTROYED,
     * not an audio tone. C11BFC later owns the message's sound and timing. */
    post_message(0x4016);
    return (ContextPublicationResult){0};
}
static int32_t scene_placement(void *context,const ScenePlacementCall *call) {
    NativeFrontend *game=context;
    if(game && game->enhanced && !game->flight_cadence.external && game->carrier_sub.sunk &&
       native_game_image.mode_select==8 && native_game_image.script_record==NATIVE_CARRIER_SUB_SLOT*512u &&
       (call->routine==PLACEMENT_AIRCRAFT_MODEL || call->routine==PLACEMENT_RECORD_MODEL ||
        call->routine==PLACEMENT_RECORD_LIFETIME_MODEL || call->routine==PLACEMENT_RECORD_STREAM_MODEL)) return call->prior_result;
    if(game && game->render_hidden_records &&
       (call->routine==PLACEMENT_AIRCRAFT_MODEL || call->routine==PLACEMENT_RECORD_MODEL ||
        call->routine==PLACEMENT_RECORD_LIFETIME_MODEL || call->routine==PLACEMENT_RECORD_STREAM_MODEL)) {
        /* C1ED4C also draws control records directly from template placements.
         * The demo missile reaches that route before the delayed launch pose;
         * hiding only C22xxx leaves its future position visible near the tail. */
        const uint16_t offset=native_game_image.script_record;
        if(offset<16*512u && !(offset%512u) &&
           (game->render_hidden_records&(1u<<(offset/512u)))) return call->prior_result;
    }
    if(game) ++game->model_calls;
    if(call->routine==PLACEMENT_MODEL || call->routine==PLACEMENT_MODEL_NEAR) return native_model_draw(call->parameters,MODEL_FRAME);
    if(call->routine==PLACEMENT_AIRCRAFT_MODEL) return aircraft_descriptor(call->parameters,MODEL_FRAME);
    if(call->routine==PLACEMENT_RECORD_LIFETIME_MODEL) {
        /* C22B1A selects the action record's model by its source lifetime;
         * every arm joins C22AFE/C1ED4C with A0 fixed at C3C6E0. */
        ControlRecord *const record = control_record_at((int32_t)((int32_t)((int16_t)native_game_image.script_record)));
        const int16_t lifetime=((int16_t)record->maneuver_timer);
        const uint8_t *const stream=(MODEL_AT(0xC3C6E0)+(lifetime<0?0x3c:lifetime==0?0x40:lifetime<=2?0x2e:lifetime<5?0x20:0));
        native_game_image.control_stream = stream;native_game_image.aux = stream;
        return aircraft_descriptor(MODEL_AT(0xC3C6E0),MODEL_FRAME);
    }
    if(call->routine==PLACEMENT_RECORD_STREAM_MODEL) {
        /* C22BBA-C22C6C: the released record's lifetime and action nibble
         * choose the original disk-backed stream before C22AFE/C1ED4C. */
        ControlRecord *const record = control_record_at((int32_t)((int32_t)((int16_t)native_game_image.script_record)));
        const int16_t lifetime=((int16_t)record->maneuver_timer);
        const uint8_t *stream;
        if(lifetime>0) {
            record->command_flags = record->command_flags|1;
            stream=(MODEL_AT(0xC3C982)+(lifetime>=5?0x4:lifetime<=2?0x32:0x24));
        } else stream=(MODEL_AT(0xC3C982)+(lifetime==0 && (record->command_flags&15)?0:0x40));
        native_game_image.control_stream = stream;native_game_image.aux = stream;
        return aircraft_descriptor(MODEL_AT(0xC3C986),MODEL_FRAME);
    }
    if(call->routine==PLACEMENT_RECORD_MODEL) {
        ControlRecord *record = control_record_at((int32_t)((int32_t)((int16_t)native_game_image.script_record)));
        uint16_t flags=record->head;
        if(flags&0x40) {
            if(flags&0x200) {
                /* C22ADE-C22AFC. C22C70 is an empty render hook. Preserve
                 * the parameters while C09DD0 clears only this selection. */
                const ContextPublicationHooks hooks={.consume=expiry_selection_child};
                record->maneuver_timer = 15;
                native_simulation_time_reset((uint8_t *)record+76,2);
                record->head = (flags&0xfdffu)|0x400u;
                clear_matching_record_selection(&hooks);
            }
            return aircraft_descriptor(call->parameters,MODEL_FRAME);
        }
        if(record->region_state!=5 && ((int16_t)record->maneuver_timer)<0) record->head = flags|0x40;
        /* C22B04-C22B18 touches only flags: retain the caller's actual
         * shift/refresh phase (or selected-position calculation). */
        return call->prior_result;
    }
    if(call->routine==PLACEMENT_MODEL_BELOW_CEILING) {
        if(native_game_image.target_point.l[1]>=-0x280000) return 0;
        return native_model_draw(call->parameters,MODEL_FRAME);
    }
    if(call->routine==PLACEMENT_GROUND_LOW) return ground_draw(MODEL_FRAME,-0x800000);
    if(call->routine==PLACEMENT_GROUND_HIGH) return ground_draw(MODEL_FRAME,-0x380000);
    missing("placement descriptor",call->routine);return 0;
}

int32_t native_scene_placement(void *context,const ScenePlacementCall *call) {
    /* Only an actual model caller materialises the retained value in its
     * ordinary native scratch frame. Startup updates publish host state. */
    *(GameWord *)(MODEL_FRAME - 124) = (int16_t)native_model_retained_result();
    const NativeFrontend *game=context;
    const int previous=clip_sinking_sub;
    clip_sinking_sub=game && game->enhanced && !game->flight_cadence.external &&
        game->carrier_sub.sinking && native_game_image.mode_select==8 &&
        native_game_image.script_record==NATIVE_CARRIER_SUB_SLOT*512u;
    const int32_t result=scene_placement(context,call);
    clip_sinking_sub=previous;
    native_model_retain_result((uint16_t)*(const GameWord *)(MODEL_FRAME - 124));
    return result;
}
