/* The actual Amiga C16D04 clock boundary, including 32-bit PAL wrap and the
 * eight-byte callback result. No wall clock or seeded flight is involved. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "game/clock.h"
#include "game/game_image.h"
#include "world/placement_records.h"
#include <assert.h>
#include <stdio.h>
static unsigned calls,cases;
static uint32_t token=0x91a2b3c4u;
static NativeTimeSample provider(void *context) {
    assert(context==&token && *(uint32_t *)context==0x91a2b3c4u);
    ++calls;return (NativeTimeSample){123,456789};
}
static void check(uint32_t seconds,uint32_t micros) {
    assert(native_game_image.menu_time_request_20==seconds);
    assert(native_game_image.menu_time_request_24==micros);++cases;
}
int main(void) {
    static const uint32_t vectors[][5]={
        {0,0,0,0,0},{0,0,1,0,20000},{0,0,49,0,980000},
        {0,0,50,1,0},{0,0,UINT32_MAX,85899345,900000},
        {7,990000,1,8,10000},{7,990000,49,8,970000},{7,990000,50,8,990000},
        {12,UINT32_MAX,49,4307,947295},{UINT32_MAX,999999,1,0,19999}
    };
    native_clock_set_source(NULL,NULL);
    for(unsigned i=0;i<sizeof vectors/sizeof *vectors;++i) {
        native_clock_set_base(vectors[i][0],vectors[i][1]);native_clock_set(vectors[i][2]);
        native_clock_request();check(vectors[i][3],vectors[i][4]);
    }
    native_clock_set_source(provider,&token);native_clock_request();check(123,456789);
    assert(calls==1 && native_clock_stats().requests==1);
    native_clock_set_now(10,20);native_clock_request();check(10,20);assert(calls==1);
    native_clock_set_begin(30,40);native_clock_sample_begin();check(30,40);
    native_clock_request();check(10,20);
    assert(calls==1 && native_clock_stats().requests==4);
    /* Packing a game record must not leak into the caller's ordinary ABI. */
    struct Ordinary { uint8_t byte; uint32_t word; };
    assert(offsetof(struct Ordinary,word)>1);
    assert(sizeof(GameImage)==0x80000 && offsetof(GameImage,control)==0x46184);
    const unsigned descriptors=sizeof native_game_image.model_descriptors/sizeof native_game_image.model_descriptors[0];
    for(unsigned i=0;i<descriptors;++i) {
        ModelDescriptor *descriptor=&native_game_image.model_descriptors[i];
        const uint32_t encoded=placement_model_address(descriptor);
        assert(encoded==0xc22048u+20u*i);
        for(unsigned flags=0;flags<4;++flags)
            assert(placement_model_descriptor(encoded|(uint32_t)flags<<30)==descriptor);
    }
    printf("Amiga clock: %u carry/wrap, callback and NOW/BEGIN cases; %u packed descriptor round trips; record/outer layouts pass\n",cases,4*descriptors);
    return 0;
}
