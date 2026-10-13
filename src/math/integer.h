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
#endif
