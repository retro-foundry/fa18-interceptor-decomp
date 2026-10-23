#include "menu/countercode.h"
#include "game/memory.h"
#include "game/globals.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include "game/game_image.h"

/* Word variables and tables of the code wheel (original addresses). */
#define WHEEL_A 0xc11c32u
#define WHEEL_B ((uint8_t *)&native_game_image.page.c1.vars.u1C34.wheel_b)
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
    value=(uint16_t)(value+native_game_image.page.c0.vars.wheel_table_1[d]+mode);
    const uint16_t seed=value&0xffu;
    uint16_t state=(uint16_t)((seed<<8)+seed);
    for(unsigned step=0;step<15;++step) {
        const uint16_t bit=state&1u;
        state=(uint16_t)((state>>1)&0x7fffu);
        if(bit) state=(uint16_t)(state+0xb400u);
    }
    native_game_image.page.c1.vars.wheel_length = (uint16_t)((seed>>1)&3u);
    return state;
}
/* C0D4D0: the answer for the challenge nibbles in the wheel variables. */
static uint16_t wheel_answer(void) {
    const uint16_t d=native_game_image.page.c1.vars.wheel_d,a=native_game_image.page.c1.vars.wheel_a;
    const uint16_t slot=native_game_image.page.c0.vars.wheel_table_1[d],b=slot&7u,c=(uint16_t)((int16_t)slot>>4);
    if((d^a)&1u) {
        const uint16_t index=(uint16_t)((b<<1)+(native_game_image.page.c1.vars.u1C34.wheel_b&1u));
        native_game_image.page.c1.vars.u1C34.wheel_b = (uint16_t)((native_game_image.page.c0.vars.wheel_table_2[index]+a-c)&0xfu);
    }
    const uint16_t index=(uint16_t)(b<<1),e=(uint16_t)((native_game_image.page.c1.vars.u1C34.wheel_b-a+c)&0xfu);
    uint16_t result;
    if(native_game_image.page.c0.vars.wheel_table_2[index]==e || native_game_image.page.c0.vars.wheel_table_2[(index+1u)]==e)
        result=wheel_mix(native_game_image.page.c1.vars.wheel_c,8,d,a);
    else result=wheel_mix(native_game_image.page.c1.vars.u1C34.wheel_b,0,d,a);
    return (uint16_t)(native_game_image.page.c0.vars.wheel_table_3[native_game_image.page.c1.vars.wheel_length]&result);
}
static uint8_t digit(uint8_t value) { return (uint8_t)((int8_t)value>9?value+7+0x30:value+0x30); }
void generate_countercode(void) {
    int32_t clock=(int32_t)native_game_image.page.c4.vars.u5AF6.sample_fraction;
    uint8_t *at=((uint8_t *)&native_game_image.page.c4.vars.challenge);
    GameWord *const variable[4]={((GameWord *)&native_game_image.page.c1.vars.wheel_a),((GameWord *)WHEEL_B),((GameWord *)&native_game_image.page.c1.vars.wheel_c),((GameWord *)&native_game_image.page.c1.vars.wheel_d)};
    for(unsigned i=0;i<4;++i) {
        const uint16_t nibble=(uint16_t)(clock&0xf);
        *variable[i] = nibble; *at++ = (uint8_t)nibble;
        clock>>=1;
    }
    const uint16_t answer=wheel_answer();
    native_game_image.page.c4.vars.message_buffer_space = (uint8_t)(native_game_image.page.c1.vars.wheel_length+3u);
    native_game_image.page.c4.vars.challenge[1] = native_game_image.page.c1.vars.u1C34.s1C34.wheel_b_01; /* the wheel may have changed the second nibble */
    for(unsigned i=0;i<4;++i) native_game_image.page.c3.vars.challenge_text[i] = digit(native_game_image.page.c4.vars.challenge[i]);
    uint8_t *out = ((uint8_t *)&native_game_image.page.c4.vars.expected_code);
    for(int count=(int)native_game_image.page.c1.vars.wheel_length+2;count>=0;--count)
        ((Shape_b0 *)out++)->b0 = digit((uint8_t)((answer>>(3*count))&7u));
    ((Shape_b0 *)out)->b0 = 0;
}
