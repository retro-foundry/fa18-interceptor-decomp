#include <stddef.h>
#include "game/storage.h"
/* CPU-only byte buffers on our 020+ targets permit unaligned word accesses.
 * Big-endian loads also preserve unsigned-byte lexicographic ordering. Read
 * complete longs only; the remaining bytes never cross the caller's extent. */
static int amiga_compare_bytes(const void *left,const void *right,size_t bytes) {
    const uint8_t *a=left,*b=right;
    while(bytes>=4) {
        const uint32_t x=native_storage_load32(a),y=native_storage_load32(b);
        if(x!=y) return x<y?-1:1;
        a+=4;b+=4;bytes-=4;
    }
    while(bytes--) {
        const unsigned x=*a++,y=*b++;
        if(x!=y) return (int)x-(int)y;
    }
    return 0;
}
#if defined(FA18_AMIGA) && defined(__VBCC__) && defined(__M68K__)
#include "platform/amiga_os.h"
#include "platform/amiga_memory.h"
#include <proto/exec.h>
#include <exec/memory.h>
#include <exec/tasks.h>
#include <stdio.h>
#include <string.h>
#undef memcpy
#undef memset

/* StackSwap changes SP inside Exec. Keep all state in preserved registers;
 * no compiler-generated stack accesses may straddle either swap. */
__regsused("d0/d1/a0/a1") static int fast_stack_call(
    __reg("a0") struct StackSwapStruct *swap,__reg("a1") int (*entry)(int,char **),
    __reg("d0") int argc,__reg("d1") char **argv,__reg("a6") struct ExecBase *exec) =
    "\tmovem.l\td2-d3/a2-a3,-(sp)\n"
    "\tmovea.l\ta0,a2\n"
    "\tmovea.l\ta1,a3\n"
    "\tmove.l\td0,d2\n"
    "\tmove.l\td1,d3\n"
    "\tjsr\t-732(a6)\n"
    "\tmove.l\td3,-(sp)\n"
    "\tmove.l\td2,-(sp)\n"
    "\tjsr\t(a3)\n"
    "\taddq.l\t#8,sp\n"
    "\tmove.l\td0,d2\n"
    "\tmovea.l\ta2,a0\n"
    "\tjsr\t-732(a6)\n"
    "\tmove.l\td2,d0\n"
    "\tmovem.l\t(sp)+,d2-d3/a2-a3";

int native_amiga_fast_main(int (*entry)(int,char **),int argc,char **argv) {
    const struct Task *task=FindTask(NULL);
    if((TypeOfMem(task->tc_SPLower)&MEMF_FAST) &&
       (TypeOfMem((char *)task->tc_SPUpper-1)&MEMF_FAST)) return entry(argc,argv);
    const ULONG bytes=262144;
    UBYTE *memory=AllocVec(bytes,MEMF_FAST);
    if(!memory) {fputs("Cannot reserve game stack in Fast RAM\n",stderr);return 20;}
    struct StackSwapStruct swap;
    swap.stk_Lower=memory;swap.stk_Upper=(ULONG)(memory+bytes);
    swap.stk_Pointer=memory+bytes;
    const int result=fast_stack_call(&swap,entry,argc,argv,SysBase);
    FreeVec(memory);return result;
}

/* Supply the native game's C memory routines, including compiler-generated
 * aggregate copies/clears. Exec CopyMem accepts arbitrary byte alignment;
 * the zero-length guard also avoids entering Exec for empty operations. */
void *memcpy(void *destination,const void *source,size_t bytes) {
    if(bytes) CopyMem((APTR)source,destination,(ULONG)bytes);
    return destination;
}

int memcmp(const void *left,const void *right,size_t bytes) {
    return amiga_compare_bytes(left,right,bytes);
}

void *memset(void *destination,int value,size_t bytes) {
    uint32_t ink=(uint8_t)value;
    ink|=ink<<8;ink|=ink<<16;
    amiga_fill_span(destination,bytes,ink);
    return destination;
}
#elif defined(FA18_AMIGA) && defined(__GNUC__) && defined(__mc68000__)
#include "platform/amiga_memory.h"

/* The CRT startup already runs main() on the stack that amiga_main.c sizes
 * through __stack, so the entry point needs no stack swap of its own. */
int native_amiga_fast_main(int (*entry)(int,char **),int argc,char **argv) {
    return entry(argc,argv);
}
#endif
