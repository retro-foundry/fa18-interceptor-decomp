#ifndef FA18_AMIGA_MEMORY_H
#define FA18_AMIGA_MEMORY_H
#include <stddef.h>
#include <stdint.h>

/* Run game work on a Fast RAM stack even when the launching Shell supplied
 * a large Chip RAM stack. Restores the original task stack before returning. */
int native_amiga_fast_main(int (*entry)(int,char **),int argc,char **argv);

#if defined(FA18_AMIGA) && defined(__VBCC__) && defined(__M68K__)
/* Ordinary CPU memory, aligned to four bytes, blocks>0. Preserve every
 * nonvolatile register used for the eight identical longword lanes. */
__regsused("d0/a0") static void amiga_fill_blocks(__reg("a0") uint8_t *p,
    __reg("d0") unsigned blocks,__reg("d1") uint32_t ink) =
    "\tinline\n"
    "\tmovem.l\td2-d7/a1,-(sp)\n"
    "\tmove.l\td1,d2\n"
    "\tmove.l\td1,d3\n"
    "\tmove.l\td1,d4\n"
    "\tmove.l\td1,d5\n"
    "\tmove.l\td1,d6\n"
    "\tmove.l\td1,d7\n"
    "\tmovea.l\td1,a1\n"
    ".loop\n"
    "\tmovem.l\td1-d7/a1,(a0)\n"
    "\tlea\t32(a0),a0\n"
    "\tsubq.l\t#1,d0\n"
    "\tbne.s\t.loop\n"
    "\tmovem.l\t(sp)+,d2-d7/a1\n"
    "\teinline\n";
__regsused("") static void amiga_fill_long(__reg("a0") uint8_t *p,
    __reg("d0") uint32_t ink) = "\tmove.l\td0,(a0)";

/* Byte prefixes/tails use ink's low byte; complete longs retain its full
 * pattern. Canvas callers supply repeated byte lanes, as does memset. */
static inline void amiga_fill_span(uint8_t *p,size_t count,uint32_t ink) {
    while(count && ((uintptr_t)p&3u)) {*p++=(uint8_t)ink;--count;}
    const unsigned blocks=(unsigned)(count>>5);
    if(blocks) {amiga_fill_blocks(p,blocks,ink);p+=(size_t)blocks<<5;count&=31u;}
    while(count>=4) {amiga_fill_long(p,ink);p+=4;count-=4;}
    while(count) {*p++=(uint8_t)ink;--count;}
}
#endif
#endif
