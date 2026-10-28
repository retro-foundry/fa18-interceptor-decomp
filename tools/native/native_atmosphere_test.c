#ifdef NDEBUG
#undef NDEBUG
#endif
#include "render/atmosphere.h"
#include "platform/aga_video.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <limits.h>
static NativeAtmosphere a;
static uint8_t pixels[(ATM_MAX_WIDTH+2)*256+2],reference[(ATM_MAX_WIDTH+2)*256+2],fog[(ATM_MAX_WIDTH+2)*256+2];
static uint8_t planar[8][((ATM_MAX_WIDTH+15)/16)*2*256+2];
static void camera_rays(void) {
    static NativeAtmosphere probe;probe.enabled=1;
    uint16_t original[32]={0};uint32_t random=0x47352a87;unsigned checked=0;
    for(unsigned sample=0;sample<200;++sample) {
        int16_t matrix[9];
        for(unsigned i=0;i<9;++i) {
            random=random*1664525u+1013904223u;matrix[i]=(int16_t)((int)(random%1024)-512);
        }
        const unsigned width=sample%3==0?17:sample%3==1?320:ATM_MAX_WIDTH,height=256;
        const int cx=sample%4==0?-1000:sample%4==1?(int)width+1000:(int)width/2;
        const int cy=sample%5==0?-1000:sample%5==1?(int)height+1000:(int)height/2;
        if(!native_atmosphere_view(&probe,width,height,width,cx,cy,matrix,0,original)) continue;
        for(unsigned x=0;x<width;++x) for(unsigned k=0;k<3;++k)
            assert(probe.column_ray[x][k]==(int32_t)((int64_t)probe.inverse_q16[3*k]*(cx-(int)x)*256/(65536*160)));   /* the reference in 64 bits: the product overflows an int */
        for(unsigned y=0;y<height;++y) for(unsigned k=0;k<3;++k)
            assert(probe.row_ray[y][k]==(int32_t)(((int64_t)probe.inverse_q16[3*k+1]*(cy-(int)y)*256/90+
                (int64_t)probe.inverse_q16[3*k+2]*256)/65536));
        ++checked;
    }
    assert(checked>100);
}
static void uniform_ray(int32_t x,int32_t y,int32_t z) {
    for(unsigned col=0;col<a.width;++col) {
        memset(a.column_ray[col],0,sizeof a.column_ray[col]);a.column_sun[col]=0;
    }
    for(unsigned row=0;row<a.height;++row) {
        a.row_ray[row][0]=x;a.row_ray[row][1]=y;a.row_ray[row][2]=z;
        a.row_sun[row]=x*atm_sun_direction[0]+y*atm_sun_direction[1]+z*atm_sun_direction[2];
    }
}
int main(void) {
    camera_rays();
    uint16_t original[32]={0};int16_t m[9]={256,0,0,0,256,0,0,0,256};
    uint32_t packet[770];
    a.enabled=1;
    assert(native_atmosphere_metres(1024)==1);
    assert(native_atmosphere_metres(256000)==381);
    assert(native_atmosphere_metres(INT32_MAX)==3196059);
    assert(native_atmosphere_isqrt(UINT64_MAX)==UINT32_MAX);
    uint32_t random=0x4837a541;
    for(unsigned i=0;i<10000;++i) {
        random=random*1664525u+1013904223u;
        const int32_t units=(int32_t)random;
        assert(native_atmosphere_metres(units)==(int32_t)((int64_t)units*381/256000));
        const uint32_t root=native_atmosphere_isqrt(random);
        assert((uint64_t)root*root<=random && (uint64_t)(root+1)*(root+1)>random);
    }
    assert(native_atmosphere_isqrt(UINT32_MAX)==65535);
    assert(native_atmosphere_isqrt(UINT64_C(1)<<32)==65536);
    assert(native_atmosphere_density(-20)==256);
    assert(native_atmosphere_density(8000)>90 && native_atmosphere_density(8000)<100);
    assert(native_atmosphere_fog(0,0,0)==0);
    assert(native_atmosphere_fog(15000,0,0)>=15 && native_atmosphere_fog(15000,0,0)<=16);
    assert(native_atmosphere_fog(40000,20000,0)>native_atmosphere_fog(40000,20000,20000));
    assert(native_atmosphere_fog(40000,20000,0)<native_atmosphere_fog(40000,0,0));
    /* A halfway fog sample splits a Bayer cell when dithering is enabled;
     * otherwise every pixel rounds upwards. Endpoints/phase stay exact. */
    for(unsigned material=0;material<256;++material) {
        unsigned low=0,high=0;
        for(int y=0;y<4;++y) for(int x=0;x<4;++x) {
            assert(native_atmosphere_fog_colour((uint8_t)material,0,x,y)==material);
            assert(native_atmosphere_fog_colour((uint8_t)material,4096,x,y)==
                (material<16?ATM_WORLD_HAZE:material));
            const uint8_t c=native_atmosphere_fog_colour((uint8_t)material,1024,x,y);
            assert(c==native_atmosphere_fog_colour((uint8_t)material,1024,x-8,y-4));
            if(material>=16) assert(c==material);
            else {
                low+=c==atm_world_colour[material][1];
                high+=c==atm_world_colour[material][2];
            }
        }
        if(material<16) {
            if(ATM_ORDERED_DITHER) assert(low==8 && high==8);
            else assert(!low && high==16);
        }
    }
    for(unsigned l=0;l<32;++l) for(unsigned c=0;c<256;++c) {
        const unsigned out=atm_fog_map[l][c];
        if(!l || c>=16) assert(out==c);
        else assert(out==c || (out>=ATM_WORLD_FIRST && out<=ATM_WORLD_HAZE));
        if(l==31 && c<16) assert(out==ATM_WORLD_HAZE);
    }
    for(unsigned i=1;i<4096;++i) assert(atm_distance_fog[i]>=atm_distance_fog[i-1]);
    for(unsigned i=1;i<4097;++i) assert(atm_sine_slot[i]>=atm_sine_slot[i-1] && atm_sine_slot[i]<=63*256);
    assert(atm_sine_slot[0]==0 && atm_sine_slot[4096]==63*256);
    assert(atm_distance_fog[0]==0 && atm_distance_fog[4095]==4096);
    /* Every fog amount quantises only to its bracketing colour-family steps. */
    for(unsigned amount=0;amount<=4096;++amount) for(unsigned material=0;material<16;++material) {
        const unsigned lower=amount*ATM_FOG_STEPS/4096,upper=(amount*ATM_FOG_STEPS+4095)/4096;
        const uint8_t c=native_atmosphere_fog_colour((uint8_t)material,(uint16_t)amount,1,2);
        assert(c==native_atmosphere_ground_colour((uint8_t)material,(uint8_t)lower) ||
            c==native_atmosphere_ground_colour((uint8_t)material,(uint8_t)upper));
    }
    assert(atm_world_colour[13][1]==atm_world_colour[14][1]);
    assert(atm_world_colour[12][9]==atm_world_colour[15][9]);
    assert(atm_sun_strength[0]==0 && atm_sun_strength[256]==256);
    assert(atm_sun_strength[128]==1 && atm_sun_strength[192]==26);
    for(unsigned i=1;i<=256;++i) assert(atm_sun_strength[i]>=atm_sun_strength[i-1]);
    for(unsigned i=1;i<=4096;++i) assert(atm_horizon_sun[i]<=atm_horizon_sun[i-1]);
    assert(atm_horizon_sun[0]==256 && atm_horizon_sun[4096]==0);
    /* Every sun threshold occurs once for each of the sixteen density ranks;
     * correlated patterns would bias both the fog amount and its tint. */
    unsigned pairs[16][64]={{0}};
    static const unsigned bayer[4][4]={{0,8,2,10},{12,4,14,6},{3,11,1,9},{15,7,13,5}};
    for(unsigned y=0;y<32;++y) for(unsigned x=0;x<32;++x) {
        const unsigned t=atm_sun_threshold[y][x];assert(t>=2 && t<=254 && (t&3)==2);
        ++pairs[bayer[y&3][x&3]][(t-2)/4];
    }
    for(unsigned d=0;d<16;++d) for(unsigned s=0;s<64;++s) assert(pairs[d][s]==1);
    for(unsigned material=0;material<256;++material) {
        assert(native_atmosphere_model_colour((uint8_t)material,0,ATM_SUN_BIT,0,0)==material);
        assert(native_atmosphere_model_colour((uint8_t)material,4096,ATM_SUN_BIT,0,0)==
            (material<16?(ATM_DIRECTIONAL_FOG?ATM_SUN_HAZE:ATM_WORLD_HAZE):material));
    }
    /* Disabling dithering makes every held material/fog sample independent
     * of screen phase, including a stale warm-bank bit from a previous view. */
    if(!ATM_ORDERED_DITHER && !ATM_DIRECTIONAL_FOG) {
        for(unsigned material=0;material<16;++material) for(unsigned amount=0;amount<=4096;amount+=64) {
            const uint8_t expected=native_atmosphere_fog_colour((uint8_t)material,(uint16_t)amount,0,0);
            for(int y=-4;y<4;++y) for(int x=-4;x<4;++x)
                assert(native_atmosphere_model_colour((uint8_t)material,(uint16_t)amount,ATM_SUN_BIT,x,y)==expected);
        }
    }
    uint32_t previous=UINT32_MAX;
    for(int feet=0;feet<=100000;feet+=100) {
        native_atmosphere_palette(&a,feet,original);
        assert(a.palette[ATM_SKY_FIRST]==a.palette[ATM_WORLD_HAZE]);
        const uint32_t zenith=a.palette[ATM_SKY_FIRST+63];
        assert(zenith<=previous);previous=zenith;
        assert(!native_atmosphere_palette(&a,feet,original));
    }
    assert(previous<0x030303);
    /* Uniform test rays use bracketing sky slots with dithering, or one nearest
     * slot without it. Drawing the same view cannot change the result. */
    assert(native_atmosphere_view(&a,320,200,320,160,100,m,35000*1024/5,original));
    const unsigned sample=2896; /* sin(45 degrees), Q12 */
    uniform_ray(0,256,256);
    native_atmosphere_sky(&a,pixels,fog,0);
    const unsigned sky_position=atm_sine_slot[sample],sky_lower=ATM_SKY_FIRST+(sky_position>>8);
    unsigned sky_upper=0;
    for(unsigned y=0;y<4;++y) for(unsigned x=0;x<4;++x) {
        const uint8_t c=pixels[y*320+x];assert(c==sky_lower || c==sky_lower+1);sky_upper+=c==sky_lower+1;
    }
    if(ATM_ORDERED_DITHER) {
        assert(sky_upper>0 && sky_upper<16);
        assert(sky_upper==((sky_position&255u)+7u)/16u);
    } else assert(sky_upper==((sky_position&255u)>=128?16u:0u));
    native_atmosphere_sky(&a,reference,NULL,1);assert(!memcmp(pixels,reference,320*200));
    /* Directional fog warms towards the sun only when enabled. Disabled
     * output stays cool in every direction at the same camera altitude. */
    for(unsigned direction=0;direction<3;++direction) {
        if(direction==0) uniform_ray(atm_sun_direction[0],atm_sun_direction[1],atm_sun_direction[2]);
        if(direction==1) uniform_ray(-atm_sun_direction[0],-atm_sun_direction[1],-atm_sun_direction[2]);
        if(direction==2) uniform_ray(atm_sun_direction[2],0,-atm_sun_direction[0]);
        native_atmosphere_sky(&a,pixels,fog,0);
        unsigned warm=0;
        for(unsigned y=0;y<32;++y) for(unsigned x=0;x<32;++x) warm+=(fog[y*320+x]&ATM_SUN_BIT)!=0;
        if(ATM_DIRECTIONAL_FOG && !direction) assert(warm>1000);else assert(!warm);
    }
    /* Sky and fully fogged ground use exactly the same directional haze at
     * the horizon. A shallow ground ray also has unbiased density/sun ranks. */
    uniform_ray(-256,0,-256);native_atmosphere_sky(&a,pixels,fog,0);
    unsigned horizon_warm=0;
    for(unsigned y=0;y<32;++y) for(unsigned x=0;x<32;++x) {
        const unsigned at=y*320+x;horizon_warm+=pixels[at]==ATM_SUN_HAZE;
        assert(pixels[at]==native_atmosphere_ground_colour(6,fog[at]));
        assert(pixels[at]==native_atmosphere_model_colour(6,4096,fog[at],(int)x-160,(int)y-100));
    }
    if(ATM_DIRECTIONAL_FOG && ATM_ORDERED_DITHER) assert(horizon_warm>0 && horizon_warm<64);
    else assert(!horizon_warm);
    uniform_ray(-256,-1,-256);
    for(unsigned i=0;i<=4096;++i) a.ground_fog_by_sine[i]=1024;
    native_atmosphere_sky(&a,pixels,fog,0);
    unsigned warm_low=0,warm_high=0;
    for(unsigned y=0;y<32;++y) for(unsigned x=0;x<32;++x) {
        const uint8_t code=fog[y*320+x];assert((code&7)==1 || (code&7)==2);
        if(code&ATM_SUN_BIT) {warm_low+=(code&7)==1;warm_high+=(code&7)==2;}
    }
    if(ATM_DIRECTIONAL_FOG && ATM_ORDERED_DITHER) assert(warm_low && warm_low==warm_high);
    else assert(!warm_low && !warm_high);
    a.ground_valid=0;
    /* Exercise the actual matrix-derived sun caches, including a 90-degree
     * bank and a reversed heading. The sun is fixed in the world, not pinned
     * to a screen side or polygon centre. */
    int16_t towards[9]={-181,0,181,141,161,141,-114,199,-114};
    for(unsigned view=0;view<5;++view) {
        int16_t camera[9];memcpy(camera,towards,sizeof camera);
        if(view==1) for(unsigned k=0;k<3;++k) {camera[k]=towards[3+k];camera[3+k]=-towards[k];}
        if(view==2) for(unsigned k=0;k<3;++k) {camera[k]=-towards[k];camera[6+k]=-towards[6+k];}
        if(view==3) for(unsigned k=0;k<9;++k) camera[k]*=16;
        if(view==4) for(unsigned k=0;k<9;++k) camera[k]/=8;
        assert(native_atmosphere_view(&a,320,200,320,160,100,camera,1000*1024/5,original));
        native_atmosphere_sky(&a,pixels,fog,0);
        assert((fog[100*320+160]&ATM_SUN_BIT)==(!ATM_DIRECTIONAL_FOG || view==2?0:ATM_SUN_BIT));
    }
    /* Restore the real rays before the guarded raster/C2P cases. */
    a.width=0;
    static const unsigned widths[]={320,321,500,658,1002,1152,1502,ATM_MAX_WIDTH};
    for(unsigned w=0;w<sizeof widths/sizeof widths[0];++w) for(unsigned h=200;h<=256;h+=56) {
        const unsigned width=widths[w],stride=width+2;
        memset(pixels,0xa5,sizeof pixels);memset(reference,0xa5,sizeof reference);memset(fog,0xa5,sizeof fog);
        assert(native_atmosphere_view(&a,width,h,stride,(int)width/2,100,m,35000*1024/5,original));
        assert(native_atmosphere_sky(&a,pixels+1,fog+1,1));
        assert(native_atmosphere_sky(&a,reference+1,NULL,0));
        assert(!memcmp(pixels,reference,sizeof pixels));
        assert(pixels[0]==0xa5 && pixels[stride*h+1]==0xa5 && fog[0]==0xa5 && fog[stride*h+1]==0xa5);
        for(unsigned y=0;y<h;++y) assert(pixels[1+y*stride+width]==0xa5);
        assert(pixels[1+50*stride+width/2]>=ATM_SKY_FIRST && pixels[1+50*stride+width/2]<ATM_WORLD_FIRST);
        assert(pixels[1+150*stride+width/2]==ATM_WORLD_HAZE);
        for(unsigned y=0;y<h;++y) for(unsigned x=0;x<width;++x) assert((fog[1+y*stride+x]&7)<=ATM_FOG_STEPS);
        if(width>=500) {
            memcpy(reference,pixels,sizeof pixels);
            const unsigned left=(width-320)/2;
            assert(native_atmosphere_view(&a,320,h,320,160,100,m,35000*1024/5,original));
            native_atmosphere_sky(&a,pixels+1,fog+1,0);
            for(unsigned y=0;y<h;++y)
                assert(!memcmp(reference+1+y*stride+left,pixels+1+y*320,320));
        }
        for(unsigned y=0;y<h;++y) for(unsigned x=0;x<width;++x) pixels[1+y*stride+x]=(uint8_t)(x+y*7);
        const size_t ps=(((size_t)width+15)/16)*2;
        NativeAgaPlane planes[8];
        memset(planar,0xa5,sizeof planar);
        for(unsigned p=0;p<8;++p) planes[p]=(NativeAgaPlane){planar[p]+1,ps*h,ps};
        assert(native_aga_c2p(pixels+1,stride*h,width,h,stride,planes));
        for(unsigned y=0;y<h;++y) for(unsigned x=0;x<width;++x) {
            unsigned value=0;
            for(unsigned p=0;p<8;++p) value|=((planes[p].data[y*ps+x/8]>>(7-x%8))&1u)<<p;
            assert(value==pixels[1+y*stride+x]);
        }
        for(unsigned p=0;p<8;++p) assert(planar[p][0]==0xa5 && planar[p][ps*h+1]==0xa5);
        planes[0].row_stride=2;assert(!native_aga_c2p(pixels+1,stride*h,width,h,stride,planes));
    }
    m[0]=181;m[1]=181;m[3]=-181;m[4]=181;
    assert(native_atmosphere_view(&a,320,200,320,160,100,m,35000*1024/5,original));
    native_atmosphere_sky(&a,pixels,NULL,1);
    assert(pixels[100*320+100]>=ATM_SKY_FIRST && pixels[100*320+100]<ATM_WORLD_FIRST);
    assert(pixels[100*320+220]==ATM_WORLD_HAZE);
    assert(native_aga_palette_packet(a.palette,0,256,packet,770)==770);
    assert(packet[0]==(256u<<16) && packet[769]==0);
    assert(packet[1+3*ATM_WORLD_HAZE]==0xc2c2c2c2u);
    assert(native_aga_palette_packet(a.palette,32,64,packet,194)==194);
    assert(packet[0]==((64u<<16)|32u) && packet[193]==0);
    assert(!native_aga_palette_packet(a.palette,255,2,packet,770));
    assert(!native_aga_palette_packet(a.palette,32,64,packet,193));
    memset(m,0,sizeof m);assert(!native_atmosphere_view(&a,320,200,320,160,100,m,0,original));
    m[0]=m[4]=m[8]=256;
    assert(!native_atmosphere_view(&a,320,200,UINT_MAX,160,100,m,0,original));
    assert(native_atmosphere_view(&a,320,200,320,160,100,m,0,original));
    a.unit_shift=30;native_atmosphere_primitive(&a,INT32_MAX,INT32_MIN,INT32_MAX);
    assert(a.primitive_fog_q12<=4096);
    printf("Atmosphere: dither %s, directional fog %s; phase, horizon, protected palette, density, banked/zoomed rays, raster guards and 8-plane round trips pass; state %zu bytes\n",
        ATM_ORDERED_DITHER?"on":"off",ATM_DIRECTIONAL_FOG?"on":"off",sizeof a);
    return 0;
}
