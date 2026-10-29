/* Host-only wide oracle checks the hardware implementation at overflow edges.
 * This test is not part of an Amiga executable. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "math/integer.h"
#include <assert.h>
#include <stdio.h>
static int sign(int64_t value) {return (value>0)-(value<0);}
static void check(int32_t a,int32_t b) {
    assert(native_add_sign32(a,b)==sign((int64_t)a+b));
    assert(native_sub_sign32(a,b)==sign((int64_t)a-b));
    assert(native_average32(a,b)==((int64_t)a+b)/2);
    for(unsigned shift=0;shift<32;++shift) {
        const int64_t denominator=INT64_C(1)<<shift;
        const int32_t expected=a<0?(int32_t)-((-(int64_t)a+denominator-1)/denominator):(int32_t)((int64_t)a/denominator);
        assert(native_asr32(a,shift)==expected);
    }
    const int16_t divisor=(int16_t)b;
    if(divisor) {
        const int64_t quotient=(int64_t)a/divisor;
        const uint32_t expected=quotient>=-32768 && quotient<=32767?
            ((uint32_t)(uint16_t)((int64_t)a%divisor)<<16)|(uint16_t)quotient:(uint32_t)a;
        assert(native_divs_word(a,divisor)==expected);
    }
}
int main(void) {
    uint32_t wide_random=0x6b719c23u;
    for(unsigned i=0;i<100000;++i) {
        uint32_t words[4];
        for(unsigned j=0;j<4;++j) {wide_random=wide_random*1664525u+1013904223u;words[j]=wide_random;}
        if(i&1u) words[2]&=31u;
        if(!(words[2]|words[3])) words[3]=1;
        if(!words[2] && words[0]>=words[3]) words[0]%=words[3];
        const uint64_t numerator=((uint64_t)words[0]<<32)|words[1];
        const uint64_t divisor=((uint64_t)words[2]<<32)|words[3];
        const unsigned shift=i&63u;
        assert(native_u64_join(words[0],words[1])==numerator);
        assert(native_u64_high(numerator)==words[0]);
        assert(native_u64_left(numerator,shift)==numerator<<shift);
        assert(native_u64_right(numerator,shift)==numerator>>shift);
        assert(native_mulu64_words(numerator,divisor)==numerator*divisor);
        assert(native_divu64_words32(words[0],words[1],words[2],words[3])==numerator/divisor);
    }
    for(unsigned d=1;d<=65535u;++d) {
        const uint32_t values[]={0,1,d-1,d,d+1,65535u,65536u,2147483647u,2147483648u,UINT32_MAX};
        for(unsigned i=0;i<sizeof values/sizeof *values;++i) {
            uint32_t remainder;const uint32_t n=values[i];
            assert(native_divu32_16(n,(uint16_t)d,&remainder)==n/d && remainder==n%d);
            const int32_t signed_n=(int32_t)n;
            assert(native_divs32_16(signed_n,(uint16_t)d)==(int64_t)signed_n/d);
        }
    }
    const uint32_t factors[]={0,1,255,256,65535,65536,65537,65538,81920,8388607,UINT32_MAX};
    for(unsigned i=0;i<sizeof factors/sizeof *factors;++i)
        for(unsigned j=0;j<sizeof factors/sizeof *factors;++j)
            for(unsigned k=1;k<sizeof factors/sizeof *factors;++k) {
                const uint64_t product=(uint64_t)factors[i]*factors[j];uint32_t remainder;
                assert(native_muldiv32(factors[i],factors[j],factors[k],&remainder)==(uint32_t)(product/factors[k]));
                assert(remainder==product%factors[k]);
            }
    for(unsigned divisor=1;divisor<=15;++divisor) for(int value=-32768;value<=32767;++value) {
        const uint32_t expected=((uint32_t)(uint16_t)(value%(int)divisor)<<16)|(uint16_t)(value/(int)divisor);
        assert(native_divs_small_word((int16_t)value,divisor)==expected);
    }
    const int32_t bounds[]={INT32_MIN,INT32_MIN+1,-65536,-32768,-1,0,1,32767,65535,INT32_MAX-1,INT32_MAX};
    for(unsigned a=0;a<sizeof bounds/sizeof *bounds;++a)
        for(unsigned b=0;b<sizeof bounds/sizeof *bounds;++b) check(bounds[a],bounds[b]);
    uint32_t random=0x38402318u;
    for(unsigned i=0;i<100000;++i) {
        random=random*1664525u+1013904223u;const int32_t a=(int32_t)random;
        random=random*1664525u+1013904223u;const uint32_t b=random;check(a,(int32_t)b);
        random=random*1664525u+1013904223u;const uint32_t d=random?random:1;
        const uint64_t product=(uint64_t)(uint32_t)a*b;uint32_t remainder;
        assert(native_mulhi32((uint32_t)a,b)==(uint32_t)(product>>32));
        const uint16_t small=(uint16_t)(d?d:1);
        if(small) {
            assert(native_divu32_16((uint32_t)a,small,&remainder)==(uint32_t)a/small);
            assert(remainder==(uint32_t)a%small);
        }
        assert(native_muldiv32((uint32_t)a,b,d,&remainder)==(uint32_t)(product/d));
        assert(remainder==product%d);
    }
    puts("32-bit source ADD/SUB signs, arithmetic shifts and packed DIVS match wide host oracle");
    return 0;
}
