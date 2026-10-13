#ifndef FA18_AMIGA_OS_H
#define FA18_AMIGA_OS_H
#include <exec/types.h>
#include <exec/execbase.h>
/* The 3.5 NDK predates the public 68060 AttnFlags name. */
#ifndef AFF_68060
#define AFF_68060 (1L<<7)
#endif
/* Modern vbcc inlines also support the earlier AmigaOS 3.x NDK. */
#ifndef CONST_APTR
#define CONST_APTR const void *
#endif
#ifndef CONST_STRPTR
#define CONST_STRPTR const unsigned char *
#endif
#endif
