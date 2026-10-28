#ifdef NDEBUG
#undef NDEBUG
#endif
#include "game/game_image.h"
#include "game/storage.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

/* On WASM native image addresses overlap original low-buffer numbers. An
 * already converted pointer must never pass through native_address twice. */
int main(void) {
    NativeStorage *storage=calloc(1,sizeof *storage);assert(storage);
    native_storage_bind(storage);
    const uint32_t offsets[]={0,1,0x2000,0x8000,0x12345,0x34000,0x40000,
                              0x55000,0x68000,0x7d000,0x7fffc};
    for(unsigned i=0;i<sizeof offsets/sizeof *offsets;++i) {
        const uint32_t offset=offsets[i];
        uint8_t *low=storage->buffers+offset,*source=NATIVE_GAME_IMAGE_BYTES+offset;
        assert(native_storage_span(storage,offset,4)==low);
        assert(native_storage_range(offset,4)==low);
        assert(native_storage_span(storage,0xc00000u+offset,4)==source);
        assert(native_storage_range(0xc00000u+offset,4)==source);
        const uint32_t low_address=native_address((uint32_t)(uintptr_t)low);
        const uint32_t source_address=native_address((uint32_t)(uintptr_t)source);
        assert(low_address==offset && source_address==0xc00000u+offset);
        assert(native_storage_range(low_address,4)==low);
        assert(native_storage_range(source_address,4)==source);
        assert(game_ptr_checked((uint32_t)(uintptr_t)source)==source);
        assert(game_ptr_checked((uint32_t)(uintptr_t)low)==low);
        /* Simulate a sample write into the final bank, with a source guard. */
        const uint8_t old=*source;
        *native_storage_range(low_address,1)=(uint8_t)(old^0xff);
        assert(*source==old);
    }
    native_storage_bind(NULL);free(storage);
    puts("Original-address and native-pointer storage boundaries pass");
    return 0;
}
