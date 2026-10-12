#ifndef FA18_AMIGA_OS_H
#define FA18_AMIGA_OS_H
#include <exec/types.h>
/* Modern vbcc inlines also support the earlier AmigaOS 3.x NDK. */
#ifndef CONST_APTR
#define CONST_APTR const void *
#endif
#ifndef CONST_STRPTR
#define CONST_STRPTR const unsigned char *
#endif
#endif
