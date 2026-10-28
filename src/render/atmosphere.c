#include "render/atmosphere.h"
#include "platform/cooperative.h"
#include <string.h>
#include <limits.h>
#include "math/integer.h"
#include "math/view_matrix32.h"

uint32_t native_atmosphere_isqrt(NativeAtmosphereUnsigned n) {
    /* Most visible primitives have a 32-bit squared distance. Keep the exact
     * restoring square root, but avoid paired-register arithmetic and the
     * sixteen empty high-bit iterations on the 68k path. */
#ifndef FA18_AMIGA
    if(n<=UINT32_MAX) {
#endif
        uint32_t value=(uint32_t)n,result=0,bit=UINT32_C(1)<<30;
        while(bit>value) bit>>=2;
        while(bit) {
            if(value>=result+bit) {value-=result+bit;result=(result>>1)+bit;}
            else result>>=1;
            bit>>=2;
        }
        return result;
#ifndef FA18_AMIGA
    }
#endif
#ifndef FA18_AMIGA
    uint64_t result=0,bit=UINT64_C(1)<<62;
    while(bit>n) bit>>=2;
    while(bit) {
        if(n>=result+bit) {n-=result+bit;result=(result>>1)+bit;}
        else result>>=1;
        bit>>=2;
    }
    return (uint32_t)result;
#endif
}
int32_t native_atmosphere_metres(int32_t units) {
    /* C3201A: (position >> 10) * 5 feet. 5 ft = 1.524 metres. */
    if(units>=INT32_MIN/381 && units<=INT32_MAX/381) return units*381/256000;
    return (units/256000)*381+((units%256000)*381)/256000;
}
uint16_t native_atmosphere_density(int32_t h) {
    if(h<=0) return atm_density[0];
    if(h>=256*(ATM_DENSITY_SAMPLES-1)) return atm_density[ATM_DENSITY_SAMPLES-1];
    const unsigned i=(unsigned)h/256,f=(unsigned)h&255;
    return (uint16_t)((atm_density[i]*(256-f)+atm_density[i+1]*f+128)/256);
}
static unsigned path_density(int32_t a,int32_t b) {
    const int32_t mid=native_average32(a,b);
    return (native_atmosphere_density(a)+4u*native_atmosphere_density(mid)+
        native_atmosphere_density(b)+3)/6;
}
static uint16_t fog_at_distance(NativeAtmosphereUnsigned optical_m) {
    const NativeAtmosphereUnsigned bin=optical_m>>6;
    if(bin>=ATM_DISTANCE_BINS-1) return atm_distance_fog[ATM_DISTANCE_BINS-1];
    const unsigned fraction=(unsigned)optical_m&63;
    return (uint16_t)((atm_distance_fog[bin]*(64-fraction)+atm_distance_fog[bin+1]*fraction+32)>>6);
}
uint16_t native_atmosphere_fog_q12(uint32_t distance,int32_t observer,int32_t target) {
    const unsigned density=path_density(observer,target);
    return fog_at_distance((distance>>8)*density+(((distance&255u)*density)>>8));
}
uint8_t native_atmosphere_fog(uint32_t distance,int32_t observer,int32_t target) {
    return (uint8_t)((native_atmosphere_fog_q12(distance,observer,target)*31u+2048)>>12);
}
static unsigned threshold(int x,int y) {
    static const uint8_t bayer[4][4]={{0,8,2,10},{12,4,14,6},{3,11,1,9},{15,7,13,5}};
    /* Unsigned conversion makes negative phase coordinates portable, too. */
    return bayer[(unsigned)y&3u][(unsigned)x&3u]*16u+8u;
}
static uint8_t fog_step(uint16_t fog,int x,int y) {
    if(fog>=4096) return ATM_FOG_STEPS;
    const unsigned position=fog*ATM_FOG_STEPS;
    if(!ATM_ORDERED_DITHER) return (uint8_t)((position+2048u)>>12);
    return (uint8_t)((position>>12)+((position&4095u)>threshold(x,y)*16u));
}
uint8_t native_atmosphere_fog_colour(uint8_t material,uint16_t fog,int x,int y) {
    return native_atmosphere_ground_colour(material,fog_step(fog,x,y));
}
uint8_t native_atmosphere_model_colour(uint8_t material,uint16_t fog,uint8_t code,int x,int y) {
    return native_atmosphere_ground_colour(material,(uint8_t)(fog_step(fog,x,y)|(code&ATM_SUN_BIT)));
}
static unsigned sun_threshold(int x,int y) {
    if(!ATM_ORDERED_DITHER) return 128;
    /* Independent ranks over a 32x32 cell: density retains its 4x4 phase,
     * sunlight has all 64 thresholds for each density rank. Scrambling the
     * coordinates distributes the warm pixels rather than making blocks. */
    return atm_sun_threshold[(unsigned)y&31u][(unsigned)x&31u];
}
int native_atmosphere_palette(NativeAtmosphere *a,int32_t feet,const uint16_t original[32]) {
    uint32_t rgb[ATM_SKY_SLOTS];
    if(feet<0) feet=0;if(feet>100000) feet=100000;
    unsigned row=(unsigned)feet/1000,f=(unsigned)feet%1000;
    for(unsigned s=0;s<ATM_SKY_SLOTS;++s) {
        rgb[s]=0;
        for(unsigned c=0;c<3;++c) {
            unsigned v=atm_sky_rgb[row][s][c];
            if(row+1<ATM_ALT_ROWS) v=(v*(1000-f)+atm_sky_rgb[row+1][s][c]*f+500)/1000;
            rgb[s]=(rgb[s]<<8)|v;
        }
    }
    if(!a->palette_valid) memcpy(a->palette,atm_fixed_rgb,sizeof a->palette);
    int changed=!a->palette_valid || memcmp(a->palette+ATM_SKY_FIRST,rgb,sizeof rgb)!=0;
    if(changed) {memcpy(a->palette+ATM_SKY_FIRST,rgb,sizeof rgb);++a->palette_changes;}
    for(unsigned i=0;i<32;++i) {
        const uint16_t v=original[i];
        a->palette[i]=(((v>>8)&15)*17u<<16)|(((v>>4)&15)*17u<<8)|((v&15)*17u);
    }
    a->altitude_ft=feet;a->palette_valid=1;return changed;
}
int native_atmosphere_view(NativeAtmosphere *a,unsigned width,unsigned height,unsigned stride,
    int cx,int cy,const int16_t matrix[9],int32_t camera_asl,const uint16_t original[32]) {
    a->active=0;
    if(!a->enabled || !width || width>ATM_MAX_WIDTH || !height || height>ATM_MAX_HEIGHT ||
       stride<width || stride>UINT_MAX/height)
        return 0;
#ifdef FA18_AMIGA
    int32_t adj[9];unsigned shift;
    const int32_t det=native_view_cofactors32(matrix,adj,&shift);
    if(!det) return 0;
    NativeAtmosphereValue inverse[9];
    const uint32_t denominator=det<0?0u-(uint32_t)det:(uint32_t)det;
    for(unsigned i=0;i<9;++i) {
        const uint32_t numerator=(adj[i]<0?0u-(uint32_t)adj[i]:(uint32_t)adj[i])*256u;
        if(numerator/denominator>(16u<<shift)) return 0;
        uint32_t remainder;
        const uint32_t quotient=native_muldiv32(numerator,65536u,denominator,&remainder)>>shift;
        if(quotient>16u*65536u) return 0;
        inverse[i]=(adj[i]<0)!=(det<0)?-(int32_t)quotient:(int32_t)quotient;
    }
#else
    int64_t m[9],adj[9];for(unsigned i=0;i<9;++i) m[i]=matrix[i];
    adj[0]=m[4]*m[8]-m[5]*m[7];adj[1]=m[2]*m[7]-m[1]*m[8];adj[2]=m[1]*m[5]-m[2]*m[4];
    adj[3]=m[5]*m[6]-m[3]*m[8];adj[4]=m[0]*m[8]-m[2]*m[6];adj[5]=m[2]*m[3]-m[0]*m[5];
    adj[6]=m[3]*m[7]-m[4]*m[6];adj[7]=m[1]*m[6]-m[0]*m[7];adj[8]=m[0]*m[4]-m[1]*m[3];
    const int64_t det=m[0]*adj[0]+m[1]*adj[3]+m[2]*adj[6];
    if(!det) return 0;
    NativeAtmosphereValue inverse[9];
    for(unsigned i=0;i<9;++i) {
        inverse[i]=adj[i]*256*65536/det;
        if(inverse[i]<-16*65536 || inverse[i]>16*65536) return 0;
    }
#endif
    if(a->width!=width || a->height!=height || a->cx!=cx || a->cy!=cy ||
       memcmp(a->inverse_q16,inverse,sizeof inverse)) {
        memcpy(a->inverse_q16,inverse,sizeof inverse);
        /* Cancel the common 256 before division. Normal view centres and the
         * checked +/-16 Q16 inverse keep these products within int32_t.
         * For rows, trunc((trunc(A*256/90)+B*256)/65536) ==
         * trunc((A+90*B)/23040): a nonzero final remainder is at least
         * 1/23040, greater than the inner rounding error 1/65536. */
#ifdef FA18_AMIGA
        const int narrow_x=cx>=0 && cx<=(int)width,narrow_y=cy>=0 && cy<=(int)height;
        for(unsigned x=0;x<width;++x) for(unsigned k=0;k<3;++k) {
            const int distance=cx-(int)x;
            a->column_ray[x][k]=narrow_x?((int32_t)inverse[3*k]*distance)/40960:
                (int32_t)(inverse[3*k]*distance/40960);
        }
        for(unsigned y=0;y<height;++y) for(unsigned k=0;k<3;++k) {
            const int distance=cy-(int)y;
            a->row_ray[y][k]=narrow_y?((int32_t)inverse[3*k+1]*distance+(int32_t)inverse[3*k+2]*90)/23040:
                (int32_t)((inverse[3*k+1]*distance+inverse[3*k+2]*90)/23040);
        }
#else
        /* The host's inverse is 64-bit and its widths reach ATM_MAX_WIDTH: the products need 64 bits. */
        for(unsigned x=0;x<width;++x) for(unsigned k=0;k<3;++k)
            a->column_ray[x][k]=(int32_t)((int64_t)inverse[3*k]*(cx-(int)x)/40960);
        for(unsigned y=0;y<height;++y) for(unsigned k=0;k<3;++k)
            a->row_ray[y][k]=(int32_t)(((int64_t)inverse[3*k+1]*(cy-(int)y)+(int64_t)inverse[3*k+2]*90)/23040);
#endif
        if(ATM_DIRECTIONAL_FOG) for(unsigned x=0;x<width;++x) {
            int32_t dot=0;for(unsigned k=0;k<3;++k) dot+=a->column_ray[x][k]*atm_sun_direction[k];
            a->column_sun[x]=dot;
        }
        if(ATM_DIRECTIONAL_FOG) for(unsigned y=0;y<height;++y) {
            int32_t dot=0;for(unsigned k=0;k<3;++k) dot+=a->row_ray[y][k]*atm_sun_direction[k];
            a->row_sun[y]=dot;
        }
    }
    a->width=width;a->height=height;a->stride=stride;a->cx=cx;a->cy=cy;
    a->altitude_m=native_atmosphere_metres(camera_asl);
    native_atmosphere_palette(a,(camera_asl/1024)*5+((camera_asl%1024)*5)/1024,original);
    if(!a->ground_valid || a->ground_altitude_m!=a->altitude_m) {
        const unsigned density=path_density(a->altitude_m,0);
        /* floor(N/(i*256)) == floor(floor(N/256)/i). Factor the common
         * 256 out before the 4096-entry loop. Ordinary flight altitudes then
         * need hardware 32-bit division, rather than a software 64-bit divide
         * for every entry whenever altitude changes. */
#ifdef FA18_AMIGA
        const uint32_t optical=(uint32_t)(a->altitude_m>0?a->altitude_m:0)*16u*density;
        static const uint16_t fog_values[7]={0,683,1365,2048,2731,3413,4096};
        unsigned last=0;a->ground_fog_by_sine[0]=4096;
        for(unsigned level=6;level;--level) {
            unsigned end=optical/atm_ground_distance_threshold[level-1];
            if(end>4096) end=4096;
            while(last<end) a->ground_fog_by_sine[++last]=fog_values[level];
        }
        while(last<4096) a->ground_fog_by_sine[++last]=0;
#else
        const uint64_t optical=(uint64_t)(a->altitude_m>0?a->altitude_m:0)*16*density;
        a->ground_fog_by_sine[0]=4096;
        if(optical<=UINT_MAX) {
            const unsigned distance=(unsigned)optical;
            for(unsigned i=1;i<=4096;++i) {
                if(!(i&255u)) native_cooperative_poll();
                a->ground_fog_by_sine[i]=fog_at_distance(distance/i);
            }
        } else for(unsigned i=1;i<=4096;++i) {
            if(!(i&255u)) native_cooperative_poll();
            a->ground_fog_by_sine[i]=fog_at_distance(optical/i);
        }
#endif
        a->ground_altitude_m=a->altitude_m;a->ground_valid=1;
    }
    a->ground_mode=0;a->object_fog_only=0;a->primitive_fog_q12=0;a->active=1;return 1;
}
static int elevation(const NativeAtmosphere *a,unsigned x,unsigned y,unsigned *sun) {
    int32_t r[3];
#ifndef FA18_AMIGA
    uint64_t squared=0;
#endif
    int32_t dot=ATM_DIRECTIONAL_FOG?a->column_sun[x]+a->row_sun[y]:0;
    for(unsigned k=0;k<3;++k) r[k]=a->column_ray[x][k]+a->row_ray[y][k];
#ifdef FA18_AMIGA
    while(r[0]<-32767 || r[0]>32767 || r[1]<-32767 || r[1]>32767 || r[2]<-32767 || r[2]>32767) {
        for(unsigned k=0;k<3;++k) r[k]/=2;dot/=2;
    }
#endif
    /* Three signed 15-bit squares fit uint32_t. Normal viewport rays satisfy
     * this bound: avoid software long-long multiply/divide on 68020 while
     * retaining the exact norm/LUT reduction, including short zoomed rays. */
    const int narrow=r[0]>=-32767 && r[0]<=32767 && r[1]>=-32767 && r[1]<=32767 &&
        r[2]>=-32767 && r[2]<=32767;
    uint32_t inverse;
    if(narrow) {
        uint32_t square=0;
        for(unsigned k=0;k<3;++k) square+=(uint32_t)(r[k]*r[k]);
        if(!square) {*sun=0;return 0;}
        while(square<65536) {square<<=2;r[1]*=2;dot*=2;}
        unsigned shifts=0;uint32_t n=square>>8;
        while(n>1023) {n>>=2;++shifts;}
        inverse=atm_inverse_norm[n]>>shifts;
    }
#ifndef FA18_AMIGA
    else {
        for(unsigned k=0;k<3;++k) squared+=(uint64_t)((int64_t)r[k]*r[k]);
        if(!squared) {*sun=0;return 0;}
        /* Preserve small zoomed rays before reducing the square to a LUT bin.
         * Otherwise a valid ray shorter than 16 Q8 units rounds to zero. */
        while(squared<65536) {squared<<=2;r[1]*=2;dot*=2;}
        unsigned shifts=0;uint64_t n=squared>>8;
        while(n>1023) {n>>=2;++shifts;}
        inverse=atm_inverse_norm[(unsigned)n]>>shifts;
    }
#endif
    *sun=0;
    if(ATM_DIRECTIONAL_FOG && dot>0) {
        /* Drop four fractional dot bits before multiplying. The normalised
         * product is at most about 2^28, so this stays a 32-bit multiply even
         * on 68020; no extra 64-bit division/multiply per pixel is required. */
        const unsigned sunlight=(((uint32_t)dot>>4)*inverse)>>20;
        *sun=atm_sun_strength[sunlight>256?256:sunlight];
    }
#ifdef FA18_AMIGA
    int value=(r[1]*(int32_t)inverse)/4096;
#else
    int value=narrow?(r[1]*(int32_t)inverse)/4096:(int)((int64_t)r[1]*inverse/4096);
#endif
    return value<-4096?-4096:value>4096?4096:value;
}
int native_atmosphere_sky(const NativeAtmosphere *a,uint8_t *pixels,uint8_t *fog,int runs) {
    if(!a->active || !pixels) return 0;
    for(unsigned y=0;y<a->height;++y) {
        if(!(y&7u)) native_cooperative_poll();
        unsigned start=0;uint8_t last=0;
        for(unsigned x=0;x<a->width;++x) {
            if(!runs && !native_atmosphere_visible(a,x,y)) continue;
            unsigned sun;const int e=elevation(a,x,y,&sun);
            const int phase_x=(int)x-a->cx,phase_y=(int)y-a->cy;
            const unsigned position=e>0?atm_sine_slot[e]:0;
            uint8_t sun_bank=0;
            const unsigned sky_slot=ATM_ORDERED_DITHER?(position>>8)+
                ((position&255u)>threshold(phase_x,phase_y)):(position+128u)>>8;
            uint8_t index=e>0?(uint8_t)(ATM_SKY_FIRST+sky_slot):ATM_WORLD_HAZE;
            if(ATM_DIRECTIONAL_FOG && sun) {
                const unsigned sun_limit=sun_threshold(phase_x,phase_y);
                if(sun>sun_limit) {
                    sun_bank=ATM_SUN_BIT;
                    if(e<=0 || ((sun*atm_horizon_sun[e]+128u)>>8)>sun_limit) index=ATM_SUN_HAZE;
                }
            }
            if(fog) fog[y*a->stride+x]=(uint8_t)(fog_step(e<0?a->ground_fog_by_sine[-e]:4096,phase_x,phase_y)|
                sun_bank);
            if(!runs) pixels[y*a->stride+x]=index;
            else if(x==0) last=index;
            else if(index!=last) {memset(pixels+y*a->stride+start,last,x-start);start=x;last=index;}
        }
        if(runs) memset(pixels+y*a->stride+start,last,a->width-start);
    }
    return 1;
}
#ifdef FA18_AMIGA
static uint32_t distance32(int32_t v[3]) {
    unsigned shift=0;
    for(;;) {
        int large=0;for(unsigned k=0;k<3;++k) large|=v[k]<-32767 || v[k]>32767;
        if(!large) break;
        for(unsigned k=0;k<3;++k) v[k]/=2;++shift;
    }
    uint32_t square=0;for(unsigned k=0;k<3;++k) square+=(uint32_t)(v[k]*v[k]);
    return native_atmosphere_isqrt(square)<<shift;
}
void native_atmosphere_world_primitive(NativeAtmosphere *a,int32_t x,int32_t y,int32_t z) {
    int32_t p[3]={native_atmosphere_metres(x),native_atmosphere_metres(y),native_atmosphere_metres(z)};
    const int32_t target=a->altitude_m+p[1];
    a->primitive_fog_q12=native_atmosphere_fog_q12(distance32(p),a->altitude_m,target);
}
void native_atmosphere_primitive(NativeAtmosphere *a,int32_t x,int32_t y,int32_t z) {
    if(!a->active || a->ground_mode || a->object_fog_only) return;
    if(a->unit_shift<-8 || a->unit_shift>30) {a->primitive_fog_q12=0;return;}
    const int32_t point[3]={x,y,z};int32_t world[3];
    for(unsigned row=0;row<3;++row) {
        int32_t v=0;for(unsigned k=0;k<3;++k) v+=(a->inverse_q16[3*row+k]/256)*point[k];
        v/=256;
        if(a->unit_shift>=0) {
            if(v>(INT32_MAX>>a->unit_shift)) v=INT32_MAX;
            else if(v<native_asr32(INT32_MIN,(unsigned)a->unit_shift)) v=INT32_MIN;
            else v=(int32_t)((uint32_t)v<<a->unit_shift);
        } else v/=(int32_t)(1u<<-a->unit_shift);
        world[row]=native_atmosphere_metres(v);
    }
    const int32_t target=a->altitude_m+world[1];
    a->primitive_fog_q12=native_atmosphere_fog_q12(distance32(world),a->altitude_m,target);
}
#else
void native_atmosphere_primitive(NativeAtmosphere *a,int32_t x,int32_t y,int32_t z) {
    if(!a->active || a->ground_mode || a->object_fog_only) return;
    int64_t world[3];const int32_t point[3]={x,y,z};
    if(a->unit_shift<-8 || a->unit_shift>30) {a->primitive_fog_q12=0;return;}
    for(unsigned row=0;row<3;++row) {
        int64_t v=0;for(unsigned k=0;k<3;++k) v+=a->inverse_q16[3*row+k]*point[k];
        v/=65536;
        if(a->unit_shift>=0) {
            const int64_t factor=INT64_C(1)<<a->unit_shift;
            if(v>INT32_MAX/factor) v=INT32_MAX;
            else if(v<INT32_MIN/factor) v=INT32_MIN;
            else v*=factor;
        } else v/=INT64_C(1)<<-a->unit_shift;
        /* Game world coordinates are signed 32-bit; bound before squaring. */
        if(v>INT32_MAX) v=INT32_MAX;if(v<INT32_MIN) v=INT32_MIN;
        world[row]=native_atmosphere_metres((int32_t)v);
    }
    uint64_t square=0;for(unsigned k=0;k<3;++k) square+=(uint64_t)(world[k]*world[k]);
    const int32_t target=(int32_t)(a->altitude_m+world[1]);
    a->primitive_fog_q12=native_atmosphere_fog_q12(native_atmosphere_isqrt(square),a->altitude_m,target);
}
void native_atmosphere_world_primitive(NativeAtmosphere *a,int32_t x,int32_t y,int32_t z) {
    const int64_t position[3]={native_atmosphere_metres(x),native_atmosphere_metres(y),native_atmosphere_metres(z)};
    uint64_t square=0;for(unsigned k=0;k<3;++k) square+=(uint64_t)(position[k]*position[k]);
    a->primitive_fog_q12=native_atmosphere_fog_q12(native_atmosphere_isqrt(square),a->altitude_m,
        a->altitude_m+(int32_t)position[1]);
}

#endif
