/* Exercise the linked C API through volatile function pointers. Volatile
 * byte stores keep the independent oracle from becoming another memcpy or
 * memset call. No game/media setup is needed for this native CPU check. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void *(*volatile copy_function)(void *,const void *,size_t)=memcpy;
static void *(*volatile fill_function)(void *,int,size_t)=memset;
int main(void) {
    const unsigned lengths[]={0,1,2,3,4,7,15,31,32,33,63,64,65,95,127,319,320,321,63999,64000,64001,
        65535,65536,65537,128000,128001};
    const int values[]={-257,-1,0,1,6,0x123456,255};
    const unsigned capacity=128064;
    uint8_t *source=malloc(capacity),*actual=malloc(capacity),*expected=malloc(capacity);volatile uint8_t *oracle=expected;
    if(!source || !actual || !expected) return 20;
    for(unsigned i=0;i<capacity;++i) source[i]=(uint8_t)(i*37u+(i>>8)*73u);
    unsigned copies=0,fills=0;
    for(unsigned from=0;from<8;++from) for(unsigned to=0;to<8;++to) for(unsigned n=0;n<sizeof lengths/sizeof *lengths;++n) {
        const unsigned count=lengths[n],extent=count+32;
        for(unsigned i=0;i<extent;++i) {actual[i]=0xa5;oracle[i]=0xa5;}
        for(unsigned i=0;i<count;++i) oracle[8+to+i]=source[from+i];
        if(copy_function(actual+8+to,source+from,count)!=actual+8+to || memcmp(actual,expected,extent)) {printf("copy mismatch %u %u %u\n",from,to,count);return 20;}
        ++copies;
    }
    for(unsigned to=0;to<8;++to) for(unsigned n=0;n<sizeof lengths/sizeof *lengths;++n) for(unsigned c=0;c<sizeof values/sizeof *values;++c) {
        const unsigned count=lengths[n],extent=count+32;
        for(unsigned i=0;i<extent;++i) {actual[i]=0xa5;oracle[i]=0xa5;}
        for(unsigned i=0;i<count;++i) oracle[8+to+i]=(uint8_t)values[c];
        if(fill_function(actual+8+to,values[c],count)!=actual+8+to || memcmp(actual,expected,extent)) {printf("fill mismatch %u %u %d\n",to,count,values[c]);return 20;}
        ++fills;
    }
    for(unsigned i=0;i<capacity;++i) if(source[i]!=(uint8_t)(i*37u+(i>>8)*73u)) return 20;
    printf("%u CPU copies and %u fills: return values, byte oracles, guards and alignments passed\n",copies,fills);
    free(expected);free(actual);free(source);return 0;
}
