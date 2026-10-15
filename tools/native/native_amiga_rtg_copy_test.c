#include "platform/amiga_rtg_copy.h"
#include <stdio.h>
#include <stdlib.h>
int main(void) {
    const unsigned lengths[]={0,1,2,3,4,7,15,31,32,33,63,64,65,95,127,319,320,321,63999,64000,64001};
    const unsigned capacity=64033;
    uint8_t *source=malloc(capacity),*actual=malloc(capacity),*expected=malloc(capacity);
    if(!source || !actual || !expected) return 20;
    for(unsigned i=0;i<capacity;++i) source[i]=(uint8_t)(i*37u+(i>>8)*73u);
    unsigned cases=0;
    for(unsigned from=0;from<8;++from) for(unsigned to=0;to<8;++to)
        for(unsigned n=0;n<sizeof lengths/sizeof *lengths;++n) {
            const unsigned count=lengths[n],extent=count+32;
            memset(actual,0xa5,extent);memset(expected,0xa5,extent);
            memcpy(expected+8+to,source+from,count);
            native_rtg_copy_bytes(actual+8+to,source+from,count);
            if(memcmp(actual,expected,extent)) {
                printf("RTG copy mismatch source %u destination %u bytes %u\n",from,to,count);return 20;
            }
            ++cases;
        }
    for(unsigned i=0;i<capacity;++i) if(source[i]!=(uint8_t)(i*37u+(i>>8)*73u)) return 20;
    free(expected);free(actual);free(source);
    printf("RTG CPU copy: %u independent guarded comparisons passed\n",cases);return 0;
}
