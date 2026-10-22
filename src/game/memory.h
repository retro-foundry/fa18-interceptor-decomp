#ifndef FA18_GAME_MEMORY_H
#define FA18_GAME_MEMORY_H

/* Game memory access for the recreated source.
 *
 * Game state lives in the original big-endian 68000 memory image. `gaddr` is an
 * original address, kept for values the game itself stores (cursors, stage and
 * routine ids, hardware registers); the code reaches the image through typed
 * pointers (game/game_image.h). */

#include <stdint.h>
#include "game/storage.h"

typedef uint32_t gaddr; /* an address in game memory */
/* A game variable holding the address of a T. It stays the original 32-bit address in the image (the emulator
 * compares it), and is read and written through game_ptr_get/game_ptr_set (game/game_image.h). */
#define GamePtrTo(T) struct { uint32_t address; T *typed[0]; }
typedef uint32_t fnaddr; /* the address of original code (a routine or label); it has no native pointer, so the code switches on it */
typedef const uint8_t *StreamPtr; /* a cursor into a command stream; the stream routines advance it */
/* A big-endian word or long in the image, which streams read at any 2-byte step. */
typedef int16_t GameWord __attribute__((aligned(1)));
typedef uint32_t GameLong __attribute__((aligned(1)));

#endif
