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
static uint8_t pixels[1154*256+2],reference[1154*256+2],fog[1154*256+2];
static uint8_t planar[8][146*256+2];
int main(void) {
    uint16_t original[32]={0};int16_t m[9]={256,0,0,0,256,0,0,0,256};
    uint32_t packet[770];
    a.enabled=1;
    assert(native_atmosphere_metres(1024)==1);
    assert(native_atmosphere_metres(256000)==381);
    assert(native_atmosphere_metres(INT32_MAX)==3196059);
    assert(native_atmosphere_isqrt(UINT64_MAX)==UINT32_MAX);
    assert(native_atmosphere_density(-20)==256);
    assert(native_atmosphere_density(8000)>90 && native_atmosphere_density(8000)<100);
    assert(native_atmosphere_fog(0,0,0)==0);
    assert(native_atmosphere_fog(15000,0,0)>=15 && native_atmosphere_fog(15000,0,0)<=16);
    assert(native_atmosphere_fog(40000,20000,0)>native_atmosphere_fog(40000,20000,20000));
    assert(native_atmosphere_fog(40000,20000,0)<native_atmosphere_fog(40000,0,0));
    /* Halfway between two authored fog colours must cover exactly half a
     * Bayer cell. Endpoints/special colours and negative phase stay exact. */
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
                low+=c==ATM_WORLD_FIRST+material*9+1;
                high+=c==ATM_WORLD_FIRST+material*9+2;
            }
        }
        if(material<16) assert(low==8 && high==8);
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
        const unsigned lower=amount*10/4096,upper=(amount*10+4095)/4096;
        const uint8_t c=native_atmosphere_fog_colour((uint8_t)material,(uint16_t)amount,1,2);
        assert(c==native_atmosphere_ground_colour((uint8_t)material,(uint8_t)lower) ||
            c==native_atmosphere_ground_colour((uint8_t)material,(uint8_t)upper));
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
    /* Uniform test rays between sky samples produce both neighbours,
     * never a world colour. Drawing the same view cannot change its pattern. */
    assert(native_atmosphere_view(&a,320,200,320,160,100,m,35000*1024/5,original));
    const unsigned sample=2896; /* sin(45 degrees), Q12 */
    for(unsigned x=0;x<320;++x) for(unsigned k=0;k<3;++k) a.column_ray[x][k]=0;
    for(unsigned y=0;y<200;++y) {a.row_ray[y][0]=0;a.row_ray[y][1]=256;a.row_ray[y][2]=256;}
    native_atmosphere_sky(&a,pixels,fog,0);
    const unsigned sky_position=atm_sine_slot[sample],sky_lower=ATM_SKY_FIRST+(sky_position>>8);
    unsigned sky_upper=0;
    for(unsigned y=0;y<4;++y) for(unsigned x=0;x<4;++x) {
        const uint8_t c=pixels[y*320+x];assert(c==sky_lower || c==sky_lower+1);sky_upper+=c==sky_lower+1;
    }
    assert(sky_upper>0 && sky_upper<16);
    assert(sky_upper==((sky_position&255u)+7u)/16u);
    native_atmosphere_sky(&a,reference,NULL,1);assert(!memcmp(pixels,reference,320*200));
    /* Restore the real rays before the guarded raster/C2P cases. */
    a.width=0;
    static const unsigned widths[]={320,321,500,658,1002,1152};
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
        for(unsigned y=0;y<h;++y) for(unsigned x=0;x<width;++x) assert(fog[1+y*stride+x]<=10);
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
    printf("Atmosphere: fractional sky/fog, Bayer coverage/phase, palette, density, banked rays, raster guards and 8-plane round trips pass; state %zu bytes\n",sizeof a);
    return 0;
}
