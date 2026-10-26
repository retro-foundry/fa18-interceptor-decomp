#include "platform/sdl_memory.h"
#include <SDL3/SDL.h>
#include <stdalign.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef _MSC_VER
typedef __declspec(align(16)) struct { unsigned char bytes[16]; } PoolAlignment;
#else
typedef max_align_t PoolAlignment;
#endif
typedef struct Block Block;
struct Block {
    alignas(PoolAlignment) size_t bytes;   /* the header is a multiple of the alignment, so the blocks after it are aligned */
    Block *next,*previous; int used;
};
alignas(PoolAlignment) static unsigned char arena[AMIGA_SDL_MEMORY_BYTES];
static SDL_SpinLock lock;
static AmigaSdlMemoryStats stats;
static int installed;

static void *allocate(size_t bytes) {
    const size_t alignment=sizeof(PoolAlignment);
    ++stats.requests;
    if(!bytes) bytes=1;
    if(bytes>SIZE_MAX-alignment+1) {++stats.failures;return NULL;}
    bytes=(bytes+alignment-1)/alignment*alignment;
    for(Block *block=(Block *)arena;block;block=block->next) {
        if(block->used || block->bytes<bytes) continue;
        if(block->bytes-bytes>=sizeof(Block)+alignment) {
            Block *rest=(Block *)((unsigned char *)(block+1)+bytes);
            rest->bytes=block->bytes-bytes-sizeof(Block);
            rest->used=0;rest->previous=block;rest->next=block->next;
            if(rest->next) rest->next->previous=rest;
            block->next=rest;block->bytes=bytes;
        }
        block->used=1;stats.used+=block->bytes;
        if(stats.used>stats.peak) stats.peak=stats.used;
        return block+1;
    }
    ++stats.failures;return NULL;
}
static void release(void *pointer) {
    if(!pointer) return;
    Block *block=(Block *)pointer-1;
    if(!block->used) abort();
    block->used=0;stats.used-=block->bytes;
    Block *next=block->next;
    if(next && !next->used) {
        block->bytes+=sizeof(Block)+next->bytes;block->next=next->next;
        if(block->next) block->next->previous=block;
    }
    Block *previous=block->previous;
    if(previous && !previous->used) {
        previous->bytes+=sizeof(Block)+block->bytes;previous->next=block->next;
        if(previous->next) previous->next->previous=previous;
    }
}
static void *SDLCALL pool_malloc(size_t bytes) {
    SDL_LockSpinlock(&lock);void *result=allocate(bytes);SDL_UnlockSpinlock(&lock);return result;
}
static void SDLCALL pool_free(void *pointer) {
    SDL_LockSpinlock(&lock);release(pointer);SDL_UnlockSpinlock(&lock);
}
static void *SDLCALL pool_calloc(size_t count,size_t bytes) {
    if(bytes && count>SIZE_MAX/bytes) {
        SDL_LockSpinlock(&lock);++stats.requests;++stats.failures;SDL_UnlockSpinlock(&lock);return NULL;
    }
    void *result=pool_malloc(count*bytes);
    if(result) memset(result,0,count*bytes);
    return result;
}
static void *SDLCALL pool_realloc(void *pointer,size_t bytes) {
    if(!pointer) return pool_malloc(bytes);
    if(!bytes) {pool_free(pointer);return NULL;}
    SDL_LockSpinlock(&lock);
    Block *block=(Block *)pointer-1;
    void *result=pointer;
    if(bytes>block->bytes) {
        result=allocate(bytes);
        if(result) {memcpy(result,pointer,block->bytes);release(pointer);}
    }
    SDL_UnlockSpinlock(&lock);return result;
}
int amiga_sdl_memory_install(void) {
    if(installed) return 1;
    memset(arena,0,sizeof arena);
    Block *first=(Block *)arena;first->bytes=sizeof arena-sizeof *first;
    if(!SDL_SetMemoryFunctions(pool_malloc,pool_calloc,pool_realloc,pool_free)) return 0;
    installed=1;return 1;
}
AmigaSdlMemoryStats amiga_sdl_memory_stats(void) {
    SDL_LockSpinlock(&lock);AmigaSdlMemoryStats result=stats;SDL_UnlockSpinlock(&lock);return result;
}
