#ifndef FA18_INTEGER_H
#define FA18_INTEGER_H
#include <stdint.h>
#include <limits.h>
#include "math/division.h"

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
#if defined(FA18_AMIGA) && defined(__VBCC__) && defined(__M68K__)
__regsused("d0") static uint32_t native_divs_packed(__reg("d0") int32_t value,__reg("d1") int16_t divisor) =
    "\tdivs.w\td1,d0";
__regsused("d0") static uint32_t native_divu_packed(__reg("d0") uint32_t value,__reg("d1") uint16_t divisor) =
    "\tdivu.w\td1,d0";
#elif defined(FA18_AMIGA) && defined(__GNUC__) && defined(__m68k__)
static inline uint32_t native_divs_packed(int32_t value,int16_t divisor) {
    __asm__("divs.w %1,%0":"+d"(value):"dm"(divisor):"cc");return (uint32_t)value;
}
static inline uint32_t native_divu_packed(uint32_t value,uint16_t divisor) {
    __asm__("divu.w %1,%0":"+d"(value):"dm"(divisor):"cc");return value;
}

#endif
static inline uint32_t native_divs_word(int32_t value,int16_t divisor) {
    if(!divisor || (value==INT32_MIN && divisor==-1)) return (uint32_t)value;
#if defined(FA18_AMIGA) && ((defined(__VBCC__) && defined(__M68K__)) || (defined(__GNUC__) && defined(__m68k__)))
    return native_divs_packed(value,divisor);
#else
    const int32_t quotient=value/divisor;
    if(quotient < -32768 || quotient > 32767) return (uint32_t)value;
    const int32_t remainder=value-quotient*divisor;
    return ((uint32_t)(uint16_t)remainder<<16)|(uint16_t)quotient;
#endif
}
static inline uint32_t native_divu_word(uint32_t value,uint16_t divisor) {
    if(!divisor) abort();
#if defined(FA18_AMIGA) && ((defined(__VBCC__) && defined(__M68K__)) || (defined(__GNUC__) && defined(__m68k__)))
    return native_divu_packed(value,divisor);
#else
    const uint32_t q=value/divisor;
    return q>65535u?value:((value-q*divisor)<<16)|q;
#endif
}
/* C2D496's response numerator is a sign-extended word and its guarded
 * positive divisor is 1..15. A reciprocal plus one correction gives the
 * exact DIVS.W quotient/remainder across that whole domain, without DIV. */
static inline uint32_t native_divs_small_word(int16_t value,unsigned divisor) {
    static const uint16_t reciprocal[16]={0,0,32768,21846,16384,13108,10923,9363,
        8192,7282,6554,5958,5462,5042,4682,4370};
    if(divisor==1) return (uint16_t)value;
    const unsigned magnitude=value<0?0u-(unsigned)(int)value:(unsigned)value;
    unsigned quotient=(magnitude*reciprocal[divisor])>>16;
    unsigned product=quotient*divisor;
    if(product>magnitude) {--quotient;product-=divisor;}
    int remainder=(int)(magnitude-product);
    int result=(int)quotient;
    if(value<0) {remainder=-remainder;result=-result;}
    return ((uint32_t)(uint16_t)remainder<<16)|(uint16_t)result;
}
/* floor(a*b/d), low quotient word and exact remainder, using only 32-bit
 * operations. Normal raster inputs use an exact reciprocal on Amiga.
 * Extreme clipped terrain edges carry the rational product bit by bit. */
static inline uint32_t native_quotient32(uint32_t n,uint32_t d,uint32_t *remainder) {
#ifdef FA18_AMIGA
    if(d<=65535u) return native_divu32_16(n,(uint16_t)d,remainder);
#endif
    const uint32_t q=n/d;*remainder=n-q*d;return q;
}
static inline uint32_t native_muldiv32(uint32_t a,uint32_t b,uint32_t d,uint32_t *remainder) {
    if((a|b)<=65535u) {
        return native_quotient32(a*b,d,remainder);
    }
    /* Fractional screen edges often exceed 16 bits although their product
     * still fits 32. Prove that using two word products, avoiding both an
     * overflow-check divide and the bit-serial wide-product path. */
    const uint32_t ah=a>>16,bh=b>>16;
    if(!ah || !bh) {
        const uint32_t low=(a&65535u)*(b&65535u);
        const uint32_t cross=ah?ah*(b&65535u):bh*(a&65535u);
        if(cross<=65535u && low<=UINT32_MAX-(cross<<16)) {
            return native_quotient32(low+(cross<<16),d,remainder);
        }
    }
    uint32_t part;
    const uint32_t whole=native_quotient32(a,d,&part);
    uint32_t quotient=0,r=0;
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
