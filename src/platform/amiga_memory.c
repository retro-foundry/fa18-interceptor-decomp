#include <stddef.h>
#if defined(FA18_AMIGA) && defined(__VBCC__) && defined(__M68K__)
#include "platform/amiga_os.h"
#include "platform/amiga_memory.h"
#include <proto/exec.h>
#include <string.h>
#undef memcpy
#undef memset

/* Supply the native game's C memory routines, including compiler-generated
 * aggregate copies/clears. Exec CopyMem accepts arbitrary byte alignment;
 * the zero-length guard also avoids entering Exec for empty operations. */
void *memcpy(void *destination,const void *source,size_t bytes) {
    if(bytes) CopyMem((APTR)source,destination,(ULONG)bytes);
    return destination;
}

void *memset(void *destination,int value,size_t bytes) {
    uint32_t ink=(uint8_t)value;
    ink|=ink<<8;ink|=ink<<16;
    amiga_fill_span(destination,bytes,ink);
    return destination;
}
#endif
