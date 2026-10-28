#ifndef FA18_GAME_IMAGE_POINTERS_H
#define FA18_GAME_IMAGE_POINTERS_H
#include <stdint.h>

/* Game variables that hold native pointers (see game/game_vars.h). The original keeps addresses in these words: the
 * image at $C00000 and the low buffers at $0. The driver that compares memory with the original's, and the bytes it
 * sends over, use that numbering, so a range crossing a pointer word is translated on the way out and in. */
void native_image_pointers_to_original(uint8_t *copy, uint32_t first, uint32_t length);
void native_image_pointers_from_original(uint32_t first, uint32_t length);
/* Once, after the storage is bound: turn the pointer words the disk's relocations produced into native pointers. */
void native_image_relocate(void);
#endif
