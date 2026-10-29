#ifndef FA18_GAME_BYTE_ORDER_H
#define FA18_GAME_BYTE_ORDER_H

/* MSVC does not define GCC's byte-order macros. Windows targets are little
 * endian; the native Amiga compilers retain the original big-endian layout. */
#if defined(_WIN32) || (defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__)
#define GAME_LITTLE_ENDIAN 1
#elif defined(__m68k__) || defined(__M68K__) || (defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__)
#define GAME_LITTLE_ENDIAN 0
#else
#error Unsupported target byte order
#endif
#define GAME_BIG_ENDIAN (!GAME_LITTLE_ENDIAN)

#endif
