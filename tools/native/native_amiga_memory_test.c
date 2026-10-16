/* Exercise the linked C API through volatile function pointers. Volatile
 * byte stores keep the independent oracle from becoming another memcpy or
 * memset call. No game/media setup is needed for this native CPU check. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "platform/runtime_memory.h"
#include "platform/amiga_memory.h"
#include "platform/amiga_os.h"
#include <exec/memory.h>
#include <exec/tasks.h>
#include <proto/exec.h>

static int fast_range(const void *p,size_t bytes) {
    return p && (TypeOfMem((APTR)p)&MEMF_FAST) &&
        (TypeOfMem((APTR)((const char *)p+bytes-1))&MEMF_FAST);
}
static int stack_probe(int argc,char **argv) {
    int local;const struct Task *task=FindTask(NULL);
    return argc==37 && argv && !strcmp(argv[0],"Fast stack") &&
        fast_range(&local,sizeof local) &&
        fast_range(task->tc_SPLower,(char *)task->tc_SPUpper-(char *)task->tc_SPLower)?37:20;
}
static int chip_entry(int argc,char **argv) {
    int local;struct Task *task=FindTask(NULL);void *lower=task->tc_SPLower,*upper=task->tc_SPUpper;
    if(!(TypeOfMem(&local)&MEMF_CHIP)) return 20;
    const int result=native_amiga_fast_main(stack_probe,argc,argv);
    return result==37 && task->tc_SPLower==lower && task->tc_SPUpper==upper?37:20;
}
/* An independent caller supplies a Chip RAM stack to exercise the launch
 * condition, argument/result forwarding and restoration of the task bounds. */
__regsused("d0/d1/a0/a1") static int on_chip_stack(
    __reg("a0") struct StackSwapStruct *swap,__reg("a1") int (*entry)(int,char **),
    __reg("d0") int argc,__reg("d1") char **argv,__reg("a6") struct ExecBase *exec) =
    "\tmovem.l\td2-d3/a2-a3,-(sp)\n"
    "\tmovea.l\ta0,a2\n\tmovea.l\ta1,a3\n\tmove.l\td0,d2\n\tmove.l\td1,d3\n"
    "\tjsr\t-732(a6)\n\tmove.l\td3,-(sp)\n\tmove.l\td2,-(sp)\n\tjsr\t(a3)\n"
    "\taddq.l\t#8,sp\n\tmove.l\td0,d2\n\tmovea.l\ta2,a0\n\tjsr\t-732(a6)\n"
    "\tmove.l\td2,d0\n\tmovem.l\t(sp)+,d2-d3/a2-a3";

static int allocation_check(void) {
    const size_t capacity=65537;
    uint8_t *p=calloc(capacity,1);
    if(!fast_range(p,capacity)) return 0;
    for(size_t i=0;i<capacity;++i) {if(p[i]) return 0;p[i]=(uint8_t)(i*37u);}
    uint8_t *q=realloc(p,capacity*2);
    if(!fast_range(q,capacity*2)) return 0;
    for(size_t i=0;i<capacity;++i) if(q[i]!=(uint8_t)(i*37u)) return 0;
    if(realloc(q,(size_t)-1) || calloc((size_t)-1,2) || malloc((size_t)-1)) return 0;
    p=realloc(q,31);
    if(!fast_range(p,31)) return 0;
    for(size_t i=0;i<31;++i) if(p[i]!=(uint8_t)(i*37u)) return 0;
    const size_t violations=amiga_runtime_memory_violations();
    amiga_runtime_memory_lock(1);
    if(malloc(1) || calloc(1,1) || realloc(p,32)) return 0;
    free(p); /* Rejected; the allocation must remain intact. */
    amiga_runtime_memory_lock(0);
    if(amiga_runtime_memory_violations()!=violations+4) return 0;
    for(size_t i=0;i<31;++i) if(p[i]!=(uint8_t)(i*37u)) return 0;
    if(realloc(p,0)) return 0;
    p=realloc(NULL,17);if(!fast_range(p,17)) return 0;free(p);free(NULL);
    char *argv[]={"Fast stack",NULL};
    if(native_amiga_fast_main(stack_probe,37,argv)!=37) return 0;
    uint8_t *chip=AllocVec(262144,MEMF_CHIP);
    if(!chip) return 0;
    struct StackSwapStruct swap;swap.stk_Lower=chip;swap.stk_Upper=(ULONG)(chip+262144);swap.stk_Pointer=chip+262144;
    const int result=on_chip_stack(&swap,chip_entry,37,argv);
    FreeVec(chip);
    if(result!=37) return 0;
    puts("Fast RAM allocations, overflow, realloc preservation, heap lock and Chip-to-Fast stack restoration passed");
    return 1;
}
static void *(*volatile copy_function)(void *,const void *,size_t)=memcpy;
static void *(*volatile fill_function)(void *,int,size_t)=memset;
int main(void) {
    if(!allocation_check()) {puts("Fast RAM allocation/stack check failed");return 20;}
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
