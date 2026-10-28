#ifndef FA18_GAME_MEMORY_H
#define FA18_GAME_MEMORY_H

/* Game memory access for the recreated source.
 *
 * Game state uses native typed values laid out against the original image.
 * Structured tables are generated or converted once into the target's byte
 * order; byte streams retain their declared disk format. Data addresses are
 * native pointers (see game/image_pointers.c); the
 * original's code addresses (`fnaddr`) are only compared. */

#include <stdint.h>
#include "game/storage.h"

typedef uint32_t fnaddr; /* the address of original code (a routine or label); it has no native pointer, so the code switches on it */
typedef const uint8_t *StreamPtr; /* a cursor into a command stream; the stream routines advance it */
/* Native values in views that can start at an odd byte or a 2-byte step. */
typedef int16_t GameWord __attribute__((aligned(1)));
typedef uint32_t GameLong __attribute__((aligned(1)));
/* A pointer stored in the image's data (command streams and tables), at any 2-byte step. */
typedef uint8_t *GamePointer __attribute__((aligned(1)));

#endif
