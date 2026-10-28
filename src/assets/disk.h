#ifndef FA18_DISK_H
#define FA18_DISK_H

#include <stddef.h>
#include <stdint.h>

/* An AmigaDOS OFS floppy image (ADF). The game reads its executable, pictures
 * and text files from it. */
#include "assets/ofs.h"
typedef AmigaOfs FA18Disk;

#endif
