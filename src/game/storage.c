#include "game/storage.h"
#include "render/chunky.h"
#include "game/game_image.h"
#include <stdio.h>
#include <stdlib.h>
static NativeStorage *active;
#if defined(NATIVE_GAME_IMAGE_BYTES) && !defined(FA18_EMBEDDED_IMAGE)
GameImage native_game_image __attribute__((aligned(4)));
#endif
/* The Amiga scalar inline path shares this binding; it owns no extra memory. */
uint8_t *native_storage_source;
uint8_t *native_storage_buffers;
uint32_t native_storage_screen_first,native_storage_screen_end;
static int indexed;
void native_storage_bind(NativeStorage *storage) {
#ifdef NATIVE_GAME_IMAGE_BYTES
    if(storage) storage->source=NATIVE_GAME_IMAGE_BYTES;
#endif
    active=storage;native_storage_source=storage?storage->source:NULL;
    native_chunky_storage_bind(storage);
    NativeChunky *owner=native_chunky_current();indexed=owner!=NULL;
    native_storage_buffers=storage?storage->buffers:NULL;
    native_storage_screen_first=owner?owner->first_component:0;
    native_storage_screen_end=owner?owner->end_components:0;
}
const void *native_data_site;
uint8_t *native_storage_span(NativeStorage *storage,uint32_t address,size_t bytes) {
    address=native_address(address);
    uint32_t offset=address;
    uint8_t *base=NULL;
    if(storage) {
        if(address<sizeof storage->buffers) base=storage->buffers;
        else if(address>=0xc00000u && address<0xc80000u) { base=storage->source; offset-=0xc00000u; }
    }
    if(!base || bytes>0x80000u-offset) {
        fprintf(stderr,"native data range invalid: %08X + %zu (from %p, native_storage_span at %p)\n",address,bytes,native_data_site,(void *)native_storage_span); abort();
    }
    return base+offset;
}
uint8_t *native_storage_range(uint32_t address,size_t bytes) {
    address=native_address(address);
    /* Indexed screen components are validated as low buffer addresses at
     * attach. Source data needs one range check, without screen-owner lookup. */
    if(active && address>=0xc00000u && address<0xc80000u && bytes<=0xc80000u-address)
        return active->source+(address-0xc00000u);
    if(indexed && native_chunky_screen_range(active->buffers+address,bytes)) {
        fprintf(stderr,"RTG attempted screen bitplane access: %08X + %zu (from %p)\n",address,bytes,native_data_site);abort();
    }
    return native_storage_span(active,address,bytes);
}
#ifndef FA18_NATIVE_STORAGE_INLINE
static inline uint8_t *scalar(uint32_t address,unsigned bytes) {
    if(active && address>=0xc00000u && address<=0xc80000u-bytes)
        return active->source+(address-0xc00000u);
    uint8_t *buffer=native_storage_cpu_buffer(address,bytes);
    return buffer?buffer:native_storage_range(address,bytes);
}
uint8_t native_data_read8(uint32_t a) { return *scalar(a,1); }
uint16_t native_data_read16(uint32_t a) {return native_storage_load16(scalar(a,2));}
uint32_t native_data_read32(uint32_t a) {
    const uint8_t *p=scalar(a,4);
    return (uint32_t)p[0]<<24|(uint32_t)p[1]<<16|(uint32_t)p[2]<<8|p[3];
}
void native_data_write8(uint32_t a,uint8_t v) { *scalar(a,1)=v; }
void native_data_write16(uint32_t a,uint16_t v) {native_storage_store16(scalar(a,2),v);}
void native_data_write32(uint32_t a,uint32_t v) {
    uint8_t *p=scalar(a,4);
    p[0]=(uint8_t)(v>>24);p[1]=(uint8_t)(v>>16);p[2]=(uint8_t)(v>>8);p[3]=(uint8_t)v;
}
#endif
