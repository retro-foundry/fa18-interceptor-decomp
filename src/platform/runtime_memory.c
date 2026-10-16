#include "platform/runtime_memory.h"
#undef malloc
#undef calloc
#undef realloc
#undef free
#undef fopen
#undef fclose
#include <string.h>
#ifdef FA18_AMIGA
#include "platform/amiga_os.h"
#include <exec/memory.h>
#include <proto/exec.h>
#endif
static int gameplay;
static size_t violations;
void amiga_runtime_memory_lock(int locked) {gameplay=locked;}
size_t amiga_runtime_memory_violations(void) {return violations;}
void amiga_runtime_copy(void *destination,const void *source,size_t bytes) {
#ifdef FA18_AMIGA
    if(bytes) CopyMem((APTR)source,destination,(ULONG)bytes);
#else
    memcpy(destination,source,bytes);
#endif
}
void *amiga_runtime_malloc(size_t size) {
    if(gameplay) {++violations;return NULL;}
#ifdef FA18_AMIGA
    /* CPU assets must not consume Chip RAM when Fast RAM runs out. Keep the
     * requested extent for realloc; only these wrappers own this header. */
    if(!size || size>(size_t)-1-sizeof(size_t)) return NULL;
    size_t *block=AllocVec(size+sizeof *block,MEMF_FAST);
    if(!block) return NULL;
    *block=size;return block+1;
#else
    return malloc(size);
#endif
}
void *amiga_runtime_calloc(size_t count,size_t size) {
    if(gameplay) {++violations;return NULL;}
#ifdef FA18_AMIGA
    if(count && size>(size_t)-1/count) return NULL;
    const size_t bytes=count*size;
    void *block=amiga_runtime_malloc(bytes);
    if(block) memset(block,0,bytes);
    return block;
#else
    return calloc(count,size);
#endif
}
void *amiga_runtime_realloc(void *pointer,size_t size) {
    if(gameplay) {++violations;return NULL;}
#ifdef FA18_AMIGA
    if(!pointer) return amiga_runtime_malloc(size);
    if(!size) {amiga_runtime_free(pointer);return NULL;}
    void *block=amiga_runtime_malloc(size);
    if(!block) return NULL; /* The old allocation remains owned by the caller. */
    const size_t previous=((size_t *)pointer)[-1];
    amiga_runtime_copy(block,pointer,previous<size?previous:size);
    amiga_runtime_free(pointer);return block;
#else
    return realloc(pointer,size);
#endif
}
void amiga_runtime_free(void *pointer) {
    if(!pointer) return;
    if(gameplay) {++violations;return;}
#ifdef FA18_AMIGA
    FreeVec((size_t *)pointer-1);
#else
    free(pointer);
#endif
}
FILE *amiga_runtime_fopen(const char *path,const char *mode) {
    if(gameplay) {++violations;return NULL;}
    return fopen(path,mode);
}
int amiga_runtime_fclose(FILE *file) {
    if(gameplay) {++violations;return EOF;}
    return fclose(file);
}
