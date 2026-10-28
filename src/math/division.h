#ifndef FA18_DIVISION_H
#define FA18_DIVISION_H
#include <stdint.h>
#include <stdlib.h>

extern const uint32_t native_reciprocal16[65536];

#if defined(FA18_AMIGA) && defined(__VBCC__) && defined(__M68K__) && !defined(FA18_AMIGA_AGA060) && !defined(FA18_AMIGA_RTG060)
/* 020/040 support the full multiply. 060 uses the word-product implementation
 * below, avoiding its unimplemented 64-bit-result multiply instruction. */
__regsused("d0/d1") static uint32_t native_mulhi32(__reg("d0") uint32_t a,__reg("d1") uint32_t b) =
    "\tmulu.l\td1,d1:d0\n\tmove.l\td1,d0";
/* Keep the signed projection kernel in registers. The C equivalent causes
 * vbcc to spill its sign, quotient and correction through the stack. d>1. */
__regsused("d0/d1/a1") static int32_t native_divs_reciprocal(
    __reg("d0") int32_t n,__reg("d1") uint16_t d,__reg("a0") const uint32_t *reciprocal) =
    "\tmovem.l\td2/d3,-(sp)\n\tmove.l\td0,a1\n"
    "\ttst.l\td0\n\tbpl.s\t*+4\n\tneg.l\td0\n\tmove.l\td0,d2\n"
    "\tand.l\t#65535,d1\n\tmove.l\t(a0,d1.l*4),d3\n"
    "\tmulu.l\td3,d3:d0\n\tmove.l\td3,d0\n\tmulu.l\td1,d0\n"
    "\tsub.l\td0,d2\n\tcmp.l\td1,d2\n\tbcs.s\t*+4\n\taddq.l\t#1,d3\n"
    "\tmove.l\td3,d0\n\tmove.l\ta1,d1\n\ttst.l\td1\n\tbpl.s\t*+4\n\tneg.l\td0\n"
    "\tmovem.l\t(sp)+,d2/d3";
#elif defined(FA18_AMIGA) && defined(__GNUC__) && defined(__m68k__) && !defined(FA18_AMIGA_AGA060) && !defined(FA18_AMIGA_RTG060)
static inline uint32_t native_mulhi32(uint32_t a,uint32_t b) {
    uint32_t high;
    __asm__("mulu.l %2,%0:%1":"=&d"(high),"+d"(a):"d"(b):"cc");
    return high;
}

#else
static inline uint32_t native_mulhi32(uint32_t a,uint32_t b) {
    const uint32_t low=(a&65535u)*(b&65535u);
    const uint32_t ab=(a>>16)*(b&65535u),ba=(a&65535u)*(b>>16);
    const uint32_t middle=(low>>16)+(ab&65535u)+(ba&65535u);
    return (a>>16)*(b>>16)+(ab>>16)+(ba>>16)+(middle>>16);
}
#endif

/* Exact full 32-bit quotient/remainder by a nonzero word denominator. The
 * reciprocal rounds down, so its quotient is at most one below floor(n/d).
 * This is an arithmetic replacement, not an approximate projection policy. */
static inline uint32_t native_divu32_16(uint32_t n,uint16_t d,uint32_t *remainder) {
#if defined(FA18_CANVAS_NATIVE_DIVIDE) && (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
    if(!d)abort();
    const uint32_t q=n/(uint32_t)d;*remainder=n%(uint32_t)d;return q;
#else
    if(!d) abort();
    if(!(d&(d-1u))) {
        static const uint8_t shift4[16]={0,0,1,0,2,0,0,0,3,0,0,0,0,0,0,0};
        unsigned word=d,shift=0;
        if(word>=256u) {word>>=8;shift=8;}
        if(word>=16u) {word>>=4;shift+=4;}
        *remainder=n&(d-1u);return n>>(shift+shift4[word]);
    }
    uint32_t q=native_mulhi32(n,native_reciprocal16[d]);
    uint32_t r=n-q*d;
    if(r>=d) {++q;r-=d;}
    *remainder=r;return q;
#endif
}
static inline int32_t native_divs32_16(int32_t n,uint16_t positive_d) {
#if defined(FA18_CANVAS_NATIVE_DIVIDE) && (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
    if(!positive_d)abort();return n/(int32_t)positive_d;
#else
#if defined(FA18_AMIGA) && defined(__VBCC__) && defined(__M68K__) && !defined(FA18_AMIGA_AGA060) && !defined(FA18_AMIGA_RTG060)
    if(!positive_d) abort();
    return positive_d==1?n:native_divs_reciprocal(n,positive_d,native_reciprocal16);
#else
    uint32_t remainder;
    const uint32_t magnitude=n<0?0u-(uint32_t)n:(uint32_t)n;
    const uint32_t q=native_divu32_16(magnitude,positive_d,&remainder);
    return (int32_t)(n<0?0u-q:q);
#endif
#endif
}
#endif
