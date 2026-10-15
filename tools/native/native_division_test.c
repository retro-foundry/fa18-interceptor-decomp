/* Run on the target too: compare the actual 020/040 intrinsics or 060 word
 * products with independent C division, including packed-word overflow. */
#include "math/integer.h"
#include <stdio.h>

static uint32_t signed_reference(int32_t n,int16_t d) {
    if(!d || (n==INT32_MIN && d==-1)) return (uint32_t)n;
    const int32_t q=n/d;
    return q < -32768 || q > 32767?(uint32_t)n:
        ((uint32_t)(uint16_t)(n-q*d)<<16)|(uint16_t)q;
}
int main(void) {
    uint32_t random=0x5912387au;
    for(unsigned d=1;d<=65535u;++d) {
        random=random*1664525u+1013904223u;
        const uint32_t values[]={random,UINT32_MAX,d*65535u,d-1u};
        for(unsigned i=0;i<4;++i) {
            const uint32_t n=values[i],q=n/d;uint32_t remainder;
            const uint32_t actual_q=native_divu32_16(n,(uint16_t)d,&remainder);
            if(actual_q!=q || remainder!=n-q*d) {
                printf("Unsigned failure n=%lu d=%u q=%lu expected=%lu r=%lu\n",(unsigned long)n,d,(unsigned long)actual_q,(unsigned long)q,(unsigned long)remainder);return 20;
            }
            const int32_t actual_signed=native_divs32_16((int32_t)n,(uint16_t)d);
            const int32_t expected_signed=(int32_t)n/(int32_t)d;
            if(actual_signed!=expected_signed) {
                printf("Signed failure n=%ld d=%u q=%ld expected=%ld\n",(long)(int32_t)n,d,(long)actual_signed,(long)expected_signed);return 20;
            }
            const uint32_t packed=q>65535u?n:((n-q*d)<<16)|q;
            if(native_divu_word(n,(uint16_t)d)!=packed ||
               native_divs_word((int32_t)n,(int16_t)d)!=signed_reference((int32_t)n,(int16_t)d)) {
                printf("Packed failure n=%lu d=%u\n",(unsigned long)n,d);return 20;
            }
        }
    }
    puts("Division: 262140 reciprocal, shift, signed and packed-word cases passed");
    return 0;
}
