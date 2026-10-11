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
    for(unsigned l=0;l<32;++l) for(unsigned c=0;c<256;++c) {
        const unsigned out=atm_fog_map[l][c];
        if(!l || c>=16) assert(out==c);
        else assert(out==c || (out>=ATM_WORLD_FIRST && out<=ATM_WORLD_HAZE));
        if(l==31 && c<16) assert(out==ATM_WORLD_HAZE);
    }
    for(unsigned i=1;i<4096;++i) assert(atm_distance_fog[i]>=atm_distance_fog[i-1]);
    for(unsigned i=1;i<4097;++i) assert(atm_sine_slot[i]>=atm_sine_slot[i-1] && atm_sine_slot[i]<64);
    assert(atm_sine_slot[0]==0 && atm_sine_slot[4096]==63);
    uint32_t previous=UINT32_MAX;
    for(int feet=0;feet<=100000;feet+=100) {
        native_atmosphere_palette(&a,feet,original);
        assert(a.palette[ATM_SKY_FIRST]==a.palette[ATM_WORLD_HAZE]);
        const uint32_t zenith=a.palette[ATM_SKY_FIRST+63];
        assert(zenith<=previous);previous=zenith;
        assert(!native_atmosphere_palette(&a,feet,original));
    }
    assert(previous<0x030303);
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
    assert(a.primitive_level<=31);
    printf("Atmosphere: palette, altitude/density/fog, banked rays, raster guards and 8-plane round trips pass; state %zu bytes\n",sizeof a);
    return 0;
}
