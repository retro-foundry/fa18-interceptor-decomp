#ifndef FA18_RENDER_STORAGE_VIEW_H
#define FA18_RENDER_STORAGE_VIEW_H
#include "game/storage.h"

#if (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
extern uint8_t *native_storage_source;
/* Keep live byte views of complete source or ordinary CPU ranges in the
 * caller. Empty, invalid and indexed-owner ranges retain the checked owner. */
static inline uint8_t *native_storage_view(uint32_t address,size_t bytes) {
    if(bytes && bytes<=0x80000u && native_storage_source && address-0xc00000u<=0x80000u-bytes)
        return native_storage_source+(address-0xc00000u);
    uint8_t *buffer=bytes<=0x80000u?native_storage_cpu_buffer(address,(unsigned)bytes):NULL;
    return buffer?buffer:native_storage_range(address,bytes);
}
#else
#define native_storage_view native_storage_range
#endif
#endif
