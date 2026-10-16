#ifndef AMIGA_RUNTIME_MEMORY_H
#define AMIGA_RUNTIME_MEMORY_H
#include <stdlib.h>
#include <stdio.h>
#if defined(FA18_AMIGA) && defined(__VBCC__) && defined(__M68K__)
/* The SDK otherwise expands these calls to its slow inline string loops.
 * Keep other SDK string helpers, and route copies/clears through the CPU
 * implementations linked from amiga_memory.c, including aggregate helpers. */
#include <string.h>
#undef memcpy
#undef memset
#endif
/* Forced include on the native runner/runtime only. Startup loaders may use
 * the heap; project malloc/calloc/realloc/free are rejected in gameplay.
 * Amiga startup allocations require Fast RAM, with no Chip RAM spill.
 * SDL uses its own fixed arena. CRT/OS internals are not intercepted. */
void *amiga_runtime_malloc(size_t size);
void *amiga_runtime_calloc(size_t count,size_t size);
void *amiga_runtime_realloc(void *pointer,size_t size);
void amiga_runtime_free(void *pointer);
FILE *amiga_runtime_fopen(const char *path,const char *mode);
int amiga_runtime_fclose(FILE *file);
void amiga_runtime_memory_lock(int locked);
size_t amiga_runtime_memory_violations(void);
/* Complete, disjoint presentation owners: use the platform's bulk copier. */
void amiga_runtime_copy(void *destination,const void *source,size_t bytes);
#define malloc(size) amiga_runtime_malloc(size)
#define calloc(count,size) amiga_runtime_calloc(count,size)
#define realloc(pointer,size) amiga_runtime_realloc(pointer,size)
#define free(pointer) amiga_runtime_free(pointer)
#define fopen(path,mode) amiga_runtime_fopen(path,mode)
#define fclose(file) amiga_runtime_fclose(file)
#endif
