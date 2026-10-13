/* Host test of the actual Amiga compilation, against independent wide
 * distance interpolation and cofactor division. No game physics is mocked. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "render/atmosphere.h"
#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
static NativeAtmosphere a;
static uint16_t original[32];
static uint16_t reference_fog(uint64_t distance) {
    const uint64_t bin=distance>>6;
    if(bin>=ATM_DISTANCE_BINS-1) return atm_distance_fog[ATM_DISTANCE_BINS-1];
    const unsigned part=(unsigned)distance&63u;
    return (uint16_t)((atm_distance_fog[bin]*(64-part)+atm_distance_fog[bin+1]*part+32)>>6);
}
int main(void) {
    uint32_t random=0x713429a1u;
    for(unsigned i=0;i<100000;++i) {
        random=random*1664525u+1013904223u;
        assert(native_atmosphere_metres((int32_t)random)==(int64_t)(int32_t)random*381/256000);
    }
    const int16_t matrices[][9]={{256,0,0,0,256,0,0,0,256},
        {180,0,180,0,256,0,-180,0,180},{256,0,0,0,180,-180,0,180,180},
        {512,0,0,0,512,0,0,0,512},{1024,0,0,0,1024,0,0,0,1024}};
    const int32_t heights[]={0,1,1024,100000,1000000,6000000,INT32_MAX};
    unsigned checks=0;
    a.enabled=1;
    for(unsigned pose=0;pose<sizeof matrices/sizeof *matrices;++pose) {
        const int16_t *m=matrices[pose];
        const int64_t adj[9]={m[4]*(int64_t)m[8]-m[5]*(int64_t)m[7],m[2]*(int64_t)m[7]-m[1]*(int64_t)m[8],m[1]*(int64_t)m[5]-m[2]*(int64_t)m[4],
            m[5]*(int64_t)m[6]-m[3]*(int64_t)m[8],m[0]*(int64_t)m[8]-m[2]*(int64_t)m[6],m[2]*(int64_t)m[3]-m[0]*(int64_t)m[5],
            m[3]*(int64_t)m[7]-m[4]*(int64_t)m[6],m[1]*(int64_t)m[6]-m[0]*(int64_t)m[7],m[0]*(int64_t)m[4]-m[1]*(int64_t)m[3]};
        const int64_t det=m[0]*adj[0]+m[1]*adj[3]+m[2]*adj[6];
        for(unsigned h=0;h<sizeof heights/sizeof *heights;++h) {
            assert(native_atmosphere_view(&a,320,200,320,159,89,m,heights[h],original));
            for(unsigned k=0;k<9;++k) assert(a.inverse_q16[k]==adj[k]*256*65536/det);
            const unsigned density=(native_atmosphere_density(a.altitude_m)+
                4u*native_atmosphere_density(a.altitude_m/2)+native_atmosphere_density(0)+3)/6;
            const uint64_t optical=(uint64_t)a.altitude_m*16*density;
            assert(optical<=UINT32_MAX);
            for(unsigned sine=1;sine<=4096;++sine) {
                const uint16_t expected=reference_fog(optical/sine);
                assert(native_atmosphere_fog_colour(4,a.ground_fog_by_sine[sine],0,0)==
                       native_atmosphere_fog_colour(4,expected,0,0));++checks;
            }
        }
    }
    assert(native_atmosphere_isqrt(UINT32_MAX)==65535);
    assert(native_atmosphere_fog_q12(UINT32_MAX,0,0)==4096);
    printf("Amiga atmosphere: %u exact displayed ground-fog levels, exact normal/zoom inverses and 100000 metre conversions; state %u bytes\n",
           checks,(unsigned)sizeof a);
    return 0;
}
