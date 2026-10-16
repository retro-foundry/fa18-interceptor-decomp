#include <stddef.h>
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

void *memset(void *destination,int value,size_t bytes) {
    uint32_t ink=(uint8_t)value;
    ink|=ink<<8;ink|=ink<<16;
    amiga_fill_span(destination,bytes,ink);
    return destination;
}
#endif
