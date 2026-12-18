#ifndef FA18_RENDER_M68K_MEMORY_H
#define FA18_RENDER_M68K_MEMORY_H
#include <stdint.h>

#if defined(FA18_AMIGA) && defined(__GNUC__) && defined(__m68k__)
/* Native CPU memory. These callers have bounded, disjoint ranges and at
 * most 65536 longwords. 020+ permits the original odd-address records. */
static inline int native_m68k_equal_longs(const void *left,const void *right,unsigned count) {
    if(!count)return 1;
    --count;unsigned equal;
    __asm__ volatile("1: cmpm.l (%[left])+,(%[right])+\n\t"
        "dbne %[count],1b\n\tseq %[equal]"
        : [left] "+&a"(left),[right] "+&a"(right),[count] "+&d"(count),[equal] "=&d"(equal)
        : : "cc","memory");
    return (uint8_t)equal!=0;
}

static inline void native_m68k_copy_longs(void *destination,const void *source,unsigned count) {
    unsigned groups=count>>2;
    if(groups) {
        --groups;
        __asm__ volatile("1:\n\t.rept 4\n\tmove.l (%[source])+,(%[destination])+\n\t.endr\n\t"
            "dbra %[groups],1b"
            : [source] "+&a"(source),[destination] "+&a"(destination),[groups] "+&d"(groups)
            : : "cc","memory");
    }
    count&=3u;
    if(count) {
        --count;
        __asm__ volatile("1: move.l (%[source])+,(%[destination])+\n\tdbra %[count],1b"
            : [source] "+&a"(source),[destination] "+&a"(destination),[count] "+&d"(count)
            : : "cc","memory");
    }
}
#endif

#endif
