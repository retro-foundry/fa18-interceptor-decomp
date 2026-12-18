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
/* vbcc lowers even constant long-long shifts to CRT helpers. These views
 * only apply to its big-endian 68k target; host/GCC retain ordinary C. */
static inline uint32_t native_u64_high(uint64_t value) {
#if defined(__VBCC__) && defined(__M68K__)
    union {uint64_t value;uint32_t words[2];} bits;bits.value=value;return bits.words[0];
#else
    return (uint32_t)(value>>32);
#endif
}
static inline uint64_t native_u64_join(uint32_t high,uint32_t low) {
#if defined(__VBCC__) && defined(__M68K__)
    union {uint64_t value;uint32_t words[2];} bits;bits.words[0]=high;bits.words[1]=low;return bits.value;
#else
    return ((uint64_t)high<<32)|low;
#endif
}
static inline uint64_t native_u64_right(uint64_t value,unsigned shift) {
    if(shift>=64) return 0;
    if(!shift) return value;
    const uint32_t high=native_u64_high(value),low=(uint32_t)value;
    if(shift>=32) return native_u64_join(0,high>>(shift-32));
    return native_u64_join(high>>shift,(high<<(32-shift))|(low>>shift));
}
static inline uint64_t native_u64_left(uint64_t value,unsigned shift) {
    if(shift>=64) return 0;
    if(!shift) return value;
    const uint32_t high=native_u64_high(value),low=(uint32_t)value;
    if(shift>=32) return native_u64_join(low<<(shift-32),0);
    return native_u64_join((high<<shift)|(low>>(32-shift)),low<<shift);
}
/* Low 64 product bits using word products, including on a 68060 whose
 * integer multiply does not produce a 64-bit result. */
static inline uint64_t native_mulu64_words(uint64_t a,uint64_t b) {
    const uint32_t al=(uint32_t)a,bl=(uint32_t)b;
    const uint32_t low=(al&65535u)*(bl&65535u);
    const uint32_t first=(al>>16)*(bl&65535u),second=(al&65535u)*(bl>>16);
    const uint32_t carry=(low>>16)+(first&65535u)+(second&65535u);
    const uint32_t high=(al>>16)*(bl>>16)+(first>>16)+(second>>16)+(carry>>16)+
        native_u64_high(a)*bl+al*native_u64_high(b);
    return native_u64_join(high,(carry<<16)|(low&65535u));
}
/* Divide two unsigned word pairs when the quotient fits one long. Geometry
 * ratios need wide intermediates, but the Amiga CRT has no __divdi3. */
static inline uint32_t native_divu64_words32(uint32_t high,uint32_t low,uint32_t divisor_high,uint32_t divisor_low) {
    if(!(divisor_high|divisor_low) || (!divisor_high && high>=divisor_low)) abort();
    uint32_t quotient=0;
    for(unsigned bit=32;bit--;) {
        if(bit && (divisor_high>>(32-bit))) continue;
        const uint32_t upper=bit?(divisor_high<<bit)|(divisor_low>>(32-bit)):divisor_high;
        const uint32_t lower=divisor_low<<bit;
        if(high>upper || (high==upper && low>=lower)) {
            const uint32_t borrow=low<lower;
            low-=lower;high-=upper+borrow;quotient|=UINT32_C(1)<<bit;
        }
    }
    return quotient;
}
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
#if defined(FA18_AMIGA) && defined(__GNUC__) && defined(__m68k__) && (defined(FA18_AMIGA_RTG060) || defined(FA18_AMIGA_AGA060))
/* Normalized base-65536 long division. The leading divisor limb is at
 * least 32768, so each estimated quotient digit needs at most two
 * corrections. The 060 never executes an unimplemented wide divide. */
static inline uint32_t native_divide_digit(uint32_t upper,uint32_t next,
    uint32_t divisor_high,uint32_t divisor_low) {
    uint32_t quotient=upper/divisor_high;
    uint32_t remainder=upper-quotient*divisor_high;
    while(quotient>=65536u || quotient*divisor_low>(remainder<<16)+next) {
        --quotient;remainder+=divisor_high;
        if(remainder>=65536u)break;
    }
    return quotient;
}
static __attribute__((noinline)) uint32_t native_muldiv64_060(uint32_t a,uint32_t b,uint32_t d,uint32_t *remainder) {
    if(!d)abort();
    const uint32_t p0=(a&65535u)*(b&65535u);
    const uint32_t p1=(a>>16)*(b&65535u),p2=(a&65535u)*(b>>16);
    const uint32_t middle=(p0>>16)+(p1&65535u)+(p2&65535u);
    const uint32_t low=(p0&65535u)|(middle<<16);
    uint32_t high=(a>>16)*(b>>16)+(p1>>16)+(p2>>16)+(middle>>16);
    /* A discarded high quotient contributes a multiple of 2^32. */
    if(high>=d)high%=d;
    const unsigned shift=(unsigned)__builtin_clz(d);
    const uint32_t divisor=d<<shift,divisor_high=divisor>>16,divisor_low=divisor&65535u;
    const uint32_t upper=shift?(high<<shift)|(low>>(32u-shift)):high;
    const uint32_t lower=low<<shift,limb1=lower>>16,limb0=lower&65535u;
    const uint32_t q1=native_divide_digit(upper,limb1,divisor_high,divisor_low);
    const uint32_t partial=(upper<<16)+limb1-q1*divisor;
    const uint32_t q0=native_divide_digit(partial,limb0,divisor_high,divisor_low);
    *remainder=((partial<<16)+limb0-q0*divisor)>>shift;
    return (q1<<16)|q0;
}
#endif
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
#if defined(FA18_AMIGA) && defined(__GNUC__) && defined(__m68k__) && (defined(FA18_AMIGA_RTG060) || defined(FA18_AMIGA_AGA060))
    return native_muldiv64_060(a,b,d,remainder);
#else
    uint32_t part;
    const uint32_t whole=native_quotient32(a,d,&part);
    uint32_t quotient=0,r=0;
    const uint32_t integral=whole*b;
#if defined(FA18_AMIGA) && defined(__GNUC__) && defined(__m68k__)
    if(b) {
        const unsigned leading=(unsigned)__builtin_clz(b);
        uint32_t bits=b<<leading;
        unsigned remaining=31u-leading;
        /* The partial remainder is below d. After doubling or adding part,
         * one conditional subtraction is sufficient. The carry flag catches
         * overflowing unsigned sums without a second magnitude calculation. */
        __asm__ volatile(
            "1: add.l %[quotient],%[quotient]\n\tadd.l %[r],%[r]\n\tbcs.s 2f\n\t"
            "cmp.l %[d],%[r]\n\tbcs.s 3f\n"
            "2: sub.l %[d],%[r]\n\taddq.l #1,%[quotient]\n"
            "3: add.l %[bits],%[bits]\n\tbcc.s 5f\n\t"
            "add.l %[part],%[r]\n\tbcs.s 4f\n\tcmp.l %[d],%[r]\n\tbcs.s 5f\n"
            "4: sub.l %[d],%[r]\n\taddq.l #1,%[quotient]\n"
            "5: dbra %[remaining],1b"
            : [quotient] "+&d"(quotient),[r] "+&d"(r),[bits] "+&d"(bits),[remaining] "+&d"(remaining)
            : [d] "d"(d),[part] "d"(part) : "cc");
    }
#else
    uint32_t mask=0x80000000u;
    while(mask && !(b&mask)) mask>>=1;
    for(;mask;mask>>=1) {
        quotient+=quotient;
        if(r>=d-r) {r-=d-r;++quotient;} else r+=r;
        if(b&mask) {
            if(r>=d-part) {r-=d-part;++quotient;} else r+=part;
        }
    }
#endif
    *remainder=r;return integral+quotient;
#endif
}
#endif
