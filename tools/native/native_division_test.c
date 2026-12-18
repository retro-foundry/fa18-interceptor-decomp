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
/* Independent fixed-width reference for the clipped-edge product, including
 * a quotient that wraps to its low longword and a full-width divisor. */
static uint32_t muldiv_reference(uint32_t a,uint32_t b,uint32_t d,uint32_t *remainder) {
    const uint32_t whole=a/d,part=a%d;
    uint32_t q=0,r=0;
    for(unsigned bit=32;bit--;) {
        q+=q;
        if(r>=d-r) {r-=d-r;++q;} else r+=r;
        if(b&(UINT32_C(1)<<bit)) {
            if(r>=d-part) {r-=d-part;++q;} else r+=part;
        }
    }
    *remainder=r;return whole*b+q;
}
int main(void) {
    const uint32_t shifts[][5]={
        {0,0x12345678u,0x9abcdef1u,0x12345678u,0x9abcdef1u},
        {4,0x12345678u,0x9abcdef1u,0x23456789u,0xabcdef10u},
        {32,0x12345678u,0x9abcdef1u,0x9abcdef1u,0},
        {63,0x12345678u,0x9abcdef1u,0x80000000u,0}};
    for(unsigned i=0;i<sizeof shifts/sizeof *shifts;++i) {
        const uint32_t *p=shifts[i];
        if(native_u64_left(native_u64_join(p[1],p[2]),p[0])!=native_u64_join(p[3],p[4])) return 20;
    }
    if(native_u64_right(native_u64_join(0x12345678u,0x9abcdef1u),4)!=native_u64_join(0x01234567u,0x89abcdefu) ||
       native_u64_right(native_u64_join(0x12345678u,0x9abcdef1u),32)!=0x12345678u ||
       native_u64_right(native_u64_join(0x80000000u,0),63)!=1) return 20;
    const uint32_t products[][6]={
        {0,0,0,1,0,0},{0,0xffffffffu,0,0xffffffffu,0xfffffffeu,1},
        {0xffffffffu,0xffffffffu,0xffffffffu,0xffffffffu,0,1},
        {0x80000000u,0,0,2,0,0},{0x12345678u,0,0,0x10000000u,0x80000000u,0}};
    for(unsigned i=0;i<sizeof products/sizeof *products;++i) {
        const uint32_t *p=products[i];
        const uint64_t actual=native_mulu64_words(native_u64_join(p[0],p[1]),native_u64_join(p[2],p[3]));
        if(native_u64_high(actual)!=p[4] || (uint32_t)actual!=p[5]) {
            printf("Word-pair multiply failure %u\n",i);return 20;
        }
    }
    const uint32_t wide[][5]={
        {0,0,0,1,0},{0,0xffffffffu,0,1,0xffffffffu},
        {1,0,0,2,0x80000000u},{1,0,1,0,1},
        {0xffffffffu,0xffffffffu,0xffffffffu,0xffffffffu,1},
        {0x80000000u,0,0,0xffffffffu,0x80000000u},
        {0x7fffffffu,0xffffffffu,1,1,0x7fffffffu}};
    for(unsigned i=0;i<sizeof wide/sizeof *wide;++i)
        if(native_divu64_words32(wide[i][0],wide[i][1],wide[i][2],wide[i][3])!=wide[i][4]) {
            printf("Word-pair division failure %u\n",i);return 20;
        }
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
    uint32_t wide_random=0x13579bdfu;
    for(unsigned i=0;i<4096;++i) {
        wide_random=wide_random*1664525u+1013904223u;const uint32_t a=wide_random;
        wide_random=wide_random*1664525u+1013904223u;const uint32_t b=wide_random>>(i&7u);
        wide_random=wide_random*1664525u+1013904223u;const uint32_t d=(wide_random>>(i&15u))|1u;
        uint32_t expected_r,actual_r;
        const uint32_t expected=muldiv_reference(a,b,d,&expected_r);
        if(native_muldiv32(a,b,d,&actual_r)!=expected || actual_r!=expected_r) {
            printf("Wide raster product failure %u\n",i);return 20;
        }
    }
    puts("Arithmetic: 7 wide shifts, 5 wide products, 7 wide quotients, 4096 wide raster products and 262140 reciprocal, shift, signed and packed-word cases passed");
    return 0;
}
