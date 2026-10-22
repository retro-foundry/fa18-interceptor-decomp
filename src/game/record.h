#ifndef FA18_GAME_RECORD_H
#define FA18_GAME_RECORD_H

/* Typed views of records in game memory.
 *
 * Game memory is the original big-endian 68000 image. Each record layout is a
 * packed struct (in the *_records.h and *_layouts.h headers) that documents every
 * field's width, signedness and offset, and GAME_IMAGE_REF overlays it on the image at
 * a game address, so a field is read and written as an ordinary member:
 *
 *     uint16_t h = GAME_IMAGE_REF(PlacementEntry, entry)->head;
 *     GAME_IMAGE_REF(PlacementEntry, entry)->head = h | 1;
 *     GAME_IMAGE_REF(Vars_C4, Vars_C4_base)->view_mode = 2;   // a fixed-address game variable
 *
 * The image is big-endian and the members are read as stored, so this is right
 * only on big-endian targets (the Amiga). There is no range guard either.
 * GAME_ADDR gives a member's game address, for passing a field's address on or for
 * an indexed access with rd_/wr_ past the struct.
 *
 * Offsets are checked: the generated struct is compared with the literal offset
 * of every field by negative-array-size typedefs (GAME_FIELD_AT, GAME_RECORD_SIZE),
 * so a compiler that lays a struct out differently fails to build instead of
 * reading the wrong bytes. Fields of an overlapping access (a word and one of its
 * bytes) share a named union. Unknown spans are `uint8_t unknown_NN[n]`, so a
 * struct never relies on padding. A base that lies inside its struct (locals below
 * a frame pointer) is passed as `(base) - shift`. */

#include <stddef.h>
#include <stdint.h>
#include "game/memory.h"

/* The 68000 aligns words and longs to two bytes; a host compiler would align
 * longs to four. Packing makes both lay a record out the same way. */
#if defined(__GNUC__) || defined(__clang__)
#define GAME_PACKED __attribute__((packed))
#else
#define GAME_PACKED
#endif

/* A constant address inside the image window (the fixed-address variable pages,
 * table bases) is an absolute address inside native_game_image: no range check,
 * no pointer load, no fallback. Any other address goes through native_data_scalar. */
/* GAME_ARG rejects a pointer where a game address belongs (the conditional
 * mixes a pointer and an integer, which the compiler refuses), instead of
 * casting it into a bogus address. */
#define GAME_ARG(base) (1 ? (base) : (uint32_t)1)
#define GAME_IMAGE_REF(T, base) \
    ((T *)(__builtin_constant_p((uint32_t)GAME_ARG(base)) && (uint32_t)GAME_ARG(base) - 0xC00000u < 0x80000u \
        ? NATIVE_GAME_IMAGE_BYTES + ((uint32_t)GAME_ARG(base) - 0xC00000u) \
        : native_data_scalar((uint32_t)GAME_ARG(base), 1)))
#define GAME_ADDR(T, base, member) ((uint32_t)GAME_ARG(base) + offsetof(T, member))

/* Layout checks. The condition is false -> an array of size -1 -> a diagnostic. */
#define GAME_STATIC_CHECK(name, condition) typedef char name[(condition) ? 1 : -1]
#define GAME_RECORD_SIZE(T, bytes) \
    GAME_STATIC_CHECK(T##_size_check, sizeof(T) == (bytes))
#define GAME_FIELD_AT(T, field, member, bytes) \
    GAME_STATIC_CHECK(T##_##field##_check, offsetof(T, member) == (bytes))

#endif
