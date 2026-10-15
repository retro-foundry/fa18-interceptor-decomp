#ifdef NDEBUG
#undef NDEBUG
#endif
#include "platform/amiga_audio_buffers.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(void) {
    static const unsigned sizes[]={0,2,4,6,8,10,14,16,30,32,62,64,960,2048,17118,131070};
    uint8_t *left=malloc(131080),*right=malloc(131080);unsigned cases=0;
    assert(left && right);
    for(unsigned n=0;n<sizeof sizes/sizeof *sizes;++n)
        for(unsigned ao=0;ao<4;++ao) for(unsigned bo=0;bo<4;++bo) {
            const unsigned bytes=sizes[n];uint8_t *a=left+ao,*b=right+bo;
            for(unsigned i=0;i<bytes;++i) a[i]=b[i]=(uint8_t)(i*73u+n*31u);
            assert(native_amiga_audio_equal(a,b,bytes)==!memcmp(a,b,bytes));++cases;
            const unsigned edges[]={0,1,2,3,bytes/2,bytes-4,bytes-2,bytes-1};
            const unsigned mutations=bytes<=64?bytes:sizeof edges/sizeof *edges;
            for(unsigned test=0;test<mutations;++test) {
                const unsigned at=bytes<=64?test:edges[test];
                b[at]^=0x80u;
                assert(native_amiga_audio_equal(a,b,bytes)==!memcmp(a,b,bytes));++cases;
                b[at]^=0x80u;
                assert(native_amiga_audio_equal(a,b,bytes));++cases;
            }
        }
    free(right);free(left);
    printf("Paula buffers: %u exact byte comparisons, word/tail boundaries, source edits and unaligned views passed\n",cases);
    return 0;
}
