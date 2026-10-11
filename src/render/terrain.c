#include "render/terrain.h"
#include "render/extended.h"
#include "game/globals.h"
#include <stdlib.h>
#include <string.h>

/* map_packet.c reserves 0x12 projection records. Clipping one plane can
 * introduce at most one crossing per input edge, including concave packets.
 * All temporaries have fixed bounds; no presentation allocation is needed. */
enum { MAP_VERTICES=0x12,CLIPPED_VERTICES=2*MAP_VERTICES };
typedef struct { int32_t x,y,z; } Point;
typedef struct { int32_t x,y; } ScreenPoint;

void native_terrain_background(NativeWidescreen *w) {
    int64_t m[9],n[3];
    for(unsigned i=0;i<9;++i) m[i]=rd_s16(VIEW_ANGLE_MATRIX+2*i);
    /* Inverse matrix's world-up row, as in display_records.c. */
    n[0]=m[5]*m[6]-m[3]*m[8];
    n[1]=m[0]*m[8]-m[2]*m[6];
    n[2]=m[2]*m[3]-m[0]*m[5];
    const int64_t determinant=m[0]*(m[4]*m[8]-m[5]*m[7])-
        m[1]*(m[3]*m[8]-m[5]*m[6])+m[2]*(m[3]*m[7]-m[4]*m[6]);
    if(determinant<0) for(unsigned i=0;i<3;++i) n[i]=-n[i];
    const int cx=(int)(w->width-320)/2+159,cy=NATIVE_VERTICAL_EXTRA+89;
    const uint8_t ground=rd_u8(CONDITION_MET_A)?6:4;
    for(unsigned y=0;y<NATIVE_WIDE_HEIGHT;++y) {
        int64_t height=n[0]*90*cx+n[1]*160*(cy-(int)y)+n[2]*160*90;
        for(unsigned x=0;x<w->width;++x,height-=n[0]*90)
            w->terrain[y*w->width+x]=height>0?5:ground;
    }
}
static Point crossing(Point a,Point b) {
    /* z=1 is the first positive source depth. Projection remains in wide
     * integers; a near-plane vertex must never wrap a 68000 screen word. */
    const int64_t denominator=(int64_t)b.z-a.z,factor=1-a.z;
    Point p={(int32_t)(a.x+((int64_t)b.x-a.x)*factor/denominator),
             (int32_t)(a.y+((int64_t)b.y-a.y)*factor/denominator),1};
    return p;
}
static uint8_t operation(uint8_t value) {
    const int given=rd_s16(LINE_COLOUR)>=0;
    /* The original masked copy moves plane 0 into plane 1. */
    if(given && rd_u16(POLY_MASK_BLIT)) return (uint8_t)((value&~4u)|((value&8u)>>1));
    const unsigned colour=given?rd_u16(LINE_COLOUR):rd_u16(CURRENT_COLOUR);
    const unsigned complement=given?rd_u16(POLY_COMPLEMENT):
        (rd_u16(POLY_COMPLEMENT)&1u?15u:0u);
    const unsigned planes=rd_u8(LINE_PLANES)&15u;
    return (uint8_t)(((value&(~planes|complement))|(colour&planes&~complement))^(planes&complement));
}
void native_terrain_polygon(NativeWidescreen *w) {
    const unsigned count=rd_u16(CLIP_INPUT+2),shift=rd_u16(CLIP_INPUT)&63u;
    if(count<3) return; /* The original clip owner rejects these packets. */
    if(count>MAP_VERTICES) abort(); /* Packet capacity is a source invariant. */
    Point input[MAP_VERTICES],clipped[CLIPPED_VERTICES];
    ScreenPoint screen[CLIPPED_VERTICES];
    int32_t intersections[CLIPPED_VERTICES];
    uint8_t colours[16];
    for(unsigned i=0;i<16;++i) colours[i]=operation((uint8_t)i);
    for(unsigned i=0;i<count;++i) {
        const gaddr at=CLIP_INPUT+4+6*i;
        input[i].x=shift>=32?0:(int16_t)((uint32_t)(int32_t)rd_s16(at)<<shift);
        input[i].y=shift>=32?0:(int16_t)((uint32_t)(int32_t)rd_s16(at+2)<<shift);
        input[i].z=shift>=32?0:(int16_t)((uint32_t)(int32_t)rd_s16(at+4)<<shift);
    }
    unsigned size=0;
    Point previous=input[count-1];
    for(unsigned i=0;i<count;++i) {
        const Point current=input[i];
        if((previous.z>0)!=(current.z>0)) clipped[size++]=crossing(previous,current);
        if(current.z>0) clipped[size++]=current;
        previous=current;
    }
    if(size<3) return;
    const int cx=(int)(w->width-320)/2+159,cy=NATIVE_VERTICAL_EXTRA+89;
    for(unsigned i=0;i<size;++i) {
        screen[i].x=cx-160*clipped[i].x/clipped[i].z;
        screen[i].y=cy-90*clipped[i].y/clipped[i].z;
    }
    /* Consistent vertex-row ownership excludes horizontal fill edges.
     * Rasterize once before viewport
     * clipping, so neither the 320-column nor the 90-row joins exist here. */
    for(int y=0;y<NATIVE_WIDE_HEIGHT;++y) {
        unsigned edges=0;
        ScreenPoint a=screen[size-1];
        for(unsigned i=0;i<size;++i) {
            const ScreenPoint b=screen[i];
            if((y>a.y && y<=b.y)||(y>b.y && y<=a.y)) {
                int32_t x=(int32_t)(a.x+((int64_t)b.x-a.x)*(y-a.y)/((int64_t)b.y-a.y));
                unsigned j=edges++;
                while(j && intersections[j-1]>x) {intersections[j]=intersections[j-1];--j;}
                intersections[j]=x;
            }
            a=b;
        }
        for(unsigned i=0;i+1<edges;i+=2) {
            const int first=intersections[i]<0?0:intersections[i];
            const int last=intersections[i+1]>=(int)w->width?(int)w->width-1:intersections[i+1];
            uint8_t *row=w->terrain+y*w->width;
            for(int x=first;x<=last;++x) row[x]=colours[row[x]&15u];
        }
    }
}
void native_terrain_seed_tile(const NativeWidescreen *w,int x,int y) {
    const int left=(int)(w->width-320)/2+x,top=NATIVE_VERTICAL_EXTRA+y;
    uint8_t *planes[4];
    const gaddr table=rd_u32(PAGE_PLANE_TABLE);
    for(unsigned p=0;p<4;++p) {
        planes[p]=native_storage_range(rd_u32(table+4*p),40*200);
        memset(planes[p],0,40*180);
    }
    for(int row=0;row<180;++row) {
        const int sy=top+row;
        if(sy<0 || sy>=NATIVE_WIDE_HEIGHT) continue;
        for(int byte=0;byte<40;++byte) {
            uint32_t bits=0;
            const int sx=left+byte*8;
            const int first=sx<0?-sx:0,last=sx+8>(int)w->width?(int)w->width-sx:8;
            for(int bit=first;bit<last;++bit) {
                const unsigned colour=w->terrain[sy*w->width+sx+bit];
                /* Four byte lanes, in original plane-table order. */
                const uint32_t lanes=((colour&8u)<<28)|((colour&4u)<<21)|
                    ((colour&2u)<<14)|((colour&1u)<<7);
                bits|=lanes>>bit;
            }
            planes[0][row*40+byte]=(uint8_t)(bits>>24);
            planes[1][row*40+byte]=(uint8_t)(bits>>16);
            planes[2][row*40+byte]=(uint8_t)(bits>>8);
            planes[3][row*40+byte]=(uint8_t)bits;
        }
    }
}
