#ifndef FA18_GAME_RECORD_H
#define FA18_GAME_RECORD_H

/* Typed views of records in game memory.
 *
 * The source layouts describe the original 68000 image. Each record layout is a
 * packed struct (in the *_records.h and *_layouts.h headers) that documents every
 * field's width, signedness and offset, so a field is read and written as an ordinary
 * member through a pointer to the record:
 *
 *     uint16_t h = entry->head;
 *     native_game_image.view_mode = 2;   // a fixed-address game variable
 *
 * Generated initializers and startup loaders store native values and pointers.
 * Explicit little-endian alternatives preserve value-semantic word/byte
 * overlays. Read the named members on hosts; original byte offsets do not
 * identify every overlaid host member. There is no per-member range guard.
 *
 * Offsets are checked: the generated struct is compared with the literal offset
 * of every field on the 68000 by negative-array-size typedefs (GAME_FIELD_AT,
 * GAME_RECORD_SIZE); complete sizes are checked on all 32-bit targets,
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
/* Scope compiler packing pragmas to record declarations. Restore alignment
 * before including AmigaOS structures, whose ABI needs its normal alignment. */
#if defined(_MSC_VER) && !defined(__clang__)
#define GAME_PACK_BEGIN __pragma(pack(push,1))
#define GAME_PACK_END __pragma(pack(pop))
#elif defined(__VBCC__)
#define GAME_PACK_BEGIN _Pragma("pack(push,1)")
#define GAME_PACK_END _Pragma("pack(pop)")
#else
#define GAME_PACK_BEGIN
#define GAME_PACK_END
#endif
/* A word view of a long's first half: the 68000 holds the high half first, so on a little-endian target it follows the low half. */
#if GAME_LITTLE_ENDIAN
#define GAME_HIGH_WORD(type, name) struct GAME_PACKED { uint16_t name##_low; type name; }
#else
#define GAME_HIGH_WORD(type, name) type name
#endif

/* Layout checks. The condition is false -> an array of size -1 -> a diagnostic. */
/* Offsets are the 68000 layout (32-bit pointers); a host with wider pointers lays structs out differently. */
#if defined(__m68k__) || defined(__M68K__) || __SIZEOF_POINTER__ == 4 || (defined(_MSC_VER) && !defined(_WIN64))
#define GAME_STATIC_CHECK(name, condition) typedef char name[(condition) ? 1 : -1]
#else
#define GAME_STATIC_CHECK(name, condition) typedef char name[1]
#endif
#define GAME_RECORD_SIZE(T, bytes) \
    GAME_STATIC_CHECK(T##_size_check, sizeof(T) == (bytes))
/* Field offsets are the 68000's, where a word view of a long's half is at its big-endian position. */
#if GAME_BIG_ENDIAN
#define GAME_FIELD_AT(T, field, member, bytes) \
    GAME_STATIC_CHECK(T##_##field##_check, offsetof(T, member) == (bytes))
#define GAME_ELEMENT_AT(T, field, member, index, bytes) \
    GAME_STATIC_CHECK(T##_##field##_check, offsetof(T, member) + (index)*sizeof(((T *)0)->member[0]) == (bytes))
#else
#define GAME_FIELD_AT(T, field, member, bytes) typedef char T##_##field##_unchecked
#define GAME_ELEMENT_AT(T, field, member, index, bytes) typedef char T##_##field##_unchecked
#endif

#endif
