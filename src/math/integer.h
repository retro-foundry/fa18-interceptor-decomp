#ifndef FA18_INTEGER_H
#define FA18_INTEGER_H
#include <stdint.h>
#include <limits.h>

/* Sign of the mathematical sum, matching ADD.L's N xor V, without widening.
 * The wrapped value still belongs to the original caller's 32-bit register. */
static inline int native_add_sign32(int32_t a,int32_t b) {
    const uint32_t sum=(uint32_t)a+(uint32_t)b;
    if(((uint32_t)a^(uint32_t)b)&0x80000000u) return (int32_t)sum<0?-1:sum!=0;
    return a<0?-1:sum!=0;
}
static inline int native_sub_sign32(int32_t a,int32_t b) {return (a>b)-(a<b);}
static inline int32_t native_average32(int32_t a,int32_t b) {
    const uint32_t x=(uint32_t)a,y=(uint32_t)b,mixed=x^y;
    int32_t half=(int32_t)(mixed>>1);
    if(mixed&0x80000000u) half=(int32_t)((uint32_t)half|0x80000000u);
    const int32_t result=(int32_t)((x&y)+(uint32_t)half);
    return result+(result<0 && (mixed&1u));
}
static inline int32_t native_asr32(int32_t value,unsigned shift) {
    if(shift>=32) return value<0?-1:0;
    return value<0?(int32_t)~(~(uint32_t)value>>shift):(int32_t)((uint32_t)value>>shift);
}
/* DIVS.W packs a signed remainder and a word quotient. Overflow preserves
 * the dividend, including INT32_MIN/-1 which must not overflow host C. */
static inline uint32_t native_divs_word(int32_t value,int16_t divisor) {
    if(!divisor || (value==INT32_MIN && divisor==-1)) return (uint32_t)value;
    const int32_t quotient=value/divisor;
    if(quotient < -32768 || quotient > 32767) return (uint32_t)value;
    const int32_t remainder=value-quotient*divisor;
    return ((uint32_t)(uint16_t)remainder<<16)|(uint16_t)quotient;
}
/* floor(a*b/d), low quotient word and exact remainder, using only 32-bit
 * operations. Normal word-sized raster inputs take one hardware divide.
 * Extreme clipped terrain edges carry the rational product bit by bit. */
static inline uint32_t native_muldiv32(uint32_t a,uint32_t b,uint32_t d,uint32_t *remainder) {
    if((a|b)<=65535u) {
        const uint32_t product=a*b,quotient=product/d;
        *remainder=product-quotient*d;return quotient;
    }
    uint32_t whole=a/d,part=a-whole*d,quotient=0,r=0;
    const uint32_t integral=whole*b;
    uint32_t mask=0x80000000u;
    while(mask && !(b&mask)) mask>>=1;
    for(;mask;mask>>=1) {
        quotient+=quotient;
        if(r>=d-r) {r-=d-r;++quotient;} else r+=r;
        if(b&mask) {
            if(r>=d-part) {r-=d-part;++quotient;} else r+=part;
        }
    }
    *remainder=r;return integral+quotient;
}
#endif
