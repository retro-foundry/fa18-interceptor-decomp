#include "menu/countercode.h"
#include "game/memory.h"
#include "game/globals.h"

/* Word variables and tables of the code wheel (original addresses). */
#define WHEEL_A 0xc11c32u
#define WHEEL_B 0xc11c34u
#define WHEEL_C 0xc11c36u
#define WHEEL_D 0xc11c38u
#define WHEEL_LENGTH 0xc11c3au
#define WHEEL_TABLE_1 0xc080bcu
#define WHEEL_TABLE_2 0xc080dcu
#define WHEEL_TABLE_3 0xc080fcu
#define CHALLENGE 0xc457c7u
#define CHALLENGE_TEXT 0xc3efd5u
#define SAMPLE_CLOCK 0xc45af6u
#define EXPECTED_LENGTH_BYTE 0xc457f5u

/* C0D444: a 16-step shift register seeded from the wheel position. */
static uint16_t wheel_mix(uint16_t position, uint16_t mode, uint16_t d, uint16_t a) {
    uint16_t value=(uint16_t)((uint16_t)(position-a)<<4);
    value=(uint16_t)(value+rd_u16(WHEEL_TABLE_1+2u*d)+mode);
    const uint16_t seed=value&0xffu;
    uint16_t state=(uint16_t)((seed<<8)+seed);
    for(unsigned step=0;step<15;++step) {
        const uint16_t bit=state&1u;
        state=(uint16_t)((state>>1)&0x7fffu);
        if(bit) state=(uint16_t)(state+0xb400u);
    }
    wr_u16(WHEEL_LENGTH,(uint16_t)((seed>>1)&3u));
    return state;
}
/* C0D4D0: the answer for the challenge nibbles in the wheel variables. */
static uint16_t wheel_answer(void) {
    const uint16_t d=rd_u16(WHEEL_D),a=rd_u16(WHEEL_A);
    const uint16_t slot=rd_u16(WHEEL_TABLE_1+2u*d),b=slot&7u,c=(uint16_t)((int16_t)slot>>4);
    if((d^a)&1u) {
        const uint16_t index=(uint16_t)((b<<1)+(rd_u16(WHEEL_B)&1u));
        wr_u16(WHEEL_B,(uint16_t)((rd_u16(WHEEL_TABLE_2+2u*index)+a-c)&0xfu));
    }
    const uint16_t index=(uint16_t)(b<<1),e=(uint16_t)((rd_u16(WHEEL_B)-a+c)&0xfu);
    uint16_t result;
    if(rd_u16(WHEEL_TABLE_2+2u*index)==e || rd_u16(WHEEL_TABLE_2+2u*(index+1u))==e)
        result=wheel_mix(rd_u16(WHEEL_C),8,d,a);
    else result=wheel_mix(rd_u16(WHEEL_B),0,d,a);
    return (uint16_t)(rd_u16(WHEEL_TABLE_3+2u*rd_u16(WHEEL_LENGTH))&result);
}
static uint8_t digit(uint8_t value) { return (uint8_t)((int8_t)value>9?value+7+0x30:value+0x30); }
void generate_countercode(void) {
    int32_t clock=(int32_t)rd_u32(SAMPLE_CLOCK);
    gaddr at=CHALLENGE;
    const gaddr variable[4]={WHEEL_A,WHEEL_B,WHEEL_C,WHEEL_D};
    for(unsigned i=0;i<4;++i) {
        const uint16_t nibble=(uint16_t)(clock&0xf);
        wr_u16(variable[i],nibble); wr_u8(at++,(uint8_t)nibble);
        clock>>=1;
    }
    const uint16_t answer=wheel_answer();
    wr_u8(EXPECTED_LENGTH_BYTE,(uint8_t)(rd_u16(WHEEL_LENGTH)+3u));
    wr_u8(CHALLENGE+1,rd_u8(WHEEL_B+1)); /* the wheel may have changed the second nibble */
    for(unsigned i=0;i<4;++i) wr_u8(CHALLENGE_TEXT+i,digit(rd_u8(CHALLENGE+i)));
    gaddr out=EXPECTED_CODE;
    for(int count=(int)rd_u16(WHEEL_LENGTH)+2;count>=0;--count)
        wr_u8(out++,digit((uint8_t)((answer>>(3*count))&7u)));
    wr_u8(out,0);
}
