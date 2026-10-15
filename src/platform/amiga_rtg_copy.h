#ifndef FA18_RTG_COPY_H
#define FA18_RTG_COPY_H
#include "game/storage.h"
#include <string.h>
#if defined(FA18_AMIGA) && defined(__VBCC__) && defined(__M68K__)
/* Both pointers are word aligned, blocks>0, and the ranges are disjoint.
 * Save every nonvolatile data/address register used by the 32-byte copy. */
__regsused("d0/d1/a0/a1") static void rtg_copy_blocks(__reg("a1") uint8_t *to,
    __reg("a0") const uint8_t *from,__reg("d0") unsigned blocks) =
    "\tinline\n"
    "\tmovem.l\td2-d7/a2,-(sp)\n"
    ".loop\n"
    "\tmovem.l\t(a0)+,d1-d7/a2\n"
    "\tmovem.l\td1-d7/a2,(a1)\n"
    "\tlea\t32(a1),a1\n"
    "\tsubq.l\t#1,d0\n"
    "\tbne.s\t.loop\n"
    "\tmovem.l\t(sp)+,d2-d7/a2\n"
    "\teinline\n";
#endif
static void native_rtg_copy_bytes(uint8_t *to,const uint8_t *from,unsigned count) {
#if defined(FA18_AMIGA) && defined(__VBCC__) && defined(__M68K__)
    while(count && ((uintptr_t)to&3u)) {*to++=*from++;--count;}
    if(!((uintptr_t)from&1u)) {
        const unsigned blocks=count>>5;
        if(blocks) {rtg_copy_blocks(to,from,blocks);to+=blocks<<5;from+=blocks<<5;count&=31u;}
    }
    while(count>=4) {
        native_storage_store32(to,native_storage_load32(from));to+=4;from+=4;count-=4;
    }
    while(count) {*to++=*from++;--count;}
#else
    memcpy(to,from,count);
#endif
}
#endif
