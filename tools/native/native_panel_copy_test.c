#ifdef NDEBUG
#undef NDEBUG
#endif
#include "game/storage.h"
#include "render/raster.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void run(NativeStorage *storage,unsigned rows,unsigned words,int stride,int overlap) {
    uint8_t *source=storage->buffers+0x10000+(stride<0?rows*(unsigned)-stride:0);
    uint8_t *dest=overlap?source+2:storage->buffers+0x30000+(stride<0?rows*(unsigned)-stride:0);
    uint8_t *expected=malloc(sizeof storage->buffers);assert(expected);
    for(unsigned i=0;i<sizeof storage->buffers;++i) storage->buffers[i]=(uint8_t)(i*37u+i/67u);
    memcpy(expected,storage->buffers,sizeof storage->buffers);
    const ptrdiff_t from=source-storage->buffers,to=dest-storage->buffers;
    for(unsigned row=0;row<rows;++row) for(unsigned word=0;word<words;++word) {
        const ptrdiff_t offset=(ptrdiff_t)row*stride+2*word;
        const uint8_t a=expected[from+offset],b=expected[from+offset+1];
        expected[to+offset]=a;expected[to+offset+1]=b;
    }
    native_raster_panel_copy(source,dest,(uint16_t)((rows==1024?0:rows)*64+words),(int16_t)(stride-(int)words*2));
    assert(!memcmp(expected,storage->buffers,sizeof storage->buffers));
    free(expected);
}
int main(void) {
    NativeStorage *storage=calloc(1,sizeof *storage);assert(storage);native_storage_bind(storage);
    run(storage,55,20,40,0);run(storage,12,3,-8,0);
    run(storage,3,8,20,1);run(storage,1024,20,40,0);
    native_storage_bind(NULL);free(storage);
    puts("Planar panel copy preserves word order, overlap, signed stride, hardware zero height and surrounding bytes");
    return 0;
}
