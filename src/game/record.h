#ifndef FA18_GAME_RECORD_H
#define FA18_GAME_RECORD_H

/* Typed views of records in game memory.
 *
 * Game memory is the original big-endian 68000 image, reached through the
 * rd_/wr_ accessors (see memory.h), so a record cannot be a host pointer
 * cast. Each record layout is instead a real struct (in the *_records.h and
 * *_layouts.h headers) that documents every field's width, signedness and
 * offset, and that header also defines one accessor macro per field. The
 * accessors expand to the same rd_/wr_ call at the same address as the
 * open-coded form they replace:
 *
 *     uint16_t h = GAME_GET(PlacementEntry, entry, head);
 *     GAME_SET(PlacementEntry, entry, head, h | 1);
 *     int16_t  s = GAME_GET_AS(s16, ControlRecord, record, f56w);
 *     gaddr    a = GAME_ADDR(ControlRecord, record, position_x);
 *     GAME_VAR_SET(Vars_C4, view_mode, 2);       // a fixed-address game variable
 *
 * GAME_GET_AS reads a field with the other signedness (the suffix is the
 * rd_ suffix: u8 s8 u16 s16 u32 s32) for code that treats it both ways; the
 * width must match the field's.
 *
 * This is plain C99: the Amiga builds compile it with vbcc. Offsets in the
 * accessors are literal, and the generated struct is checked against them with
 * negative-array-size typedefs (GAME_FIELD_AT, GAME_RECORD_SIZE), so a compiler
 * that lays a struct out differently fails to build instead of reading the
 * wrong bytes. Fields of an overlapping access (a word and one of its bytes) share a named union. Unknown spans are
 * `uint8_t unknown_NN[n]`, so a struct never relies on padding. */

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

#define GAME_ADDR(T, base, field) T##_at_##field(base)
#define GAME_GET(T, base, field) T##_get_##field(base)
#define GAME_SET(T, base, field, ...) T##_set_##field(base, __VA_ARGS__)
#define GAME_GET_AS(suffix, T, base, field) rd_##suffix(T##_at_##field(base))

/* The same at a computed byte offset from the field, for an array of fields or
 * an indexed table (`field` is the first element, `off` the byte offset of the
 * element wanted). The suffix names the access: rd_/wr_ u8 s8 u16 s16 u32 s32.
 * `off` is spliced in as written, so a sum of terms associates exactly as the
 * address expression it replaces (`BASE + a + b` stays `(BASE + a) + b`); it
 * must only contain + and - at the top level. */
#define GAME_GET_OFF(suffix, T, base, field, off) rd_##suffix(T##_at_##field(base) + off)
#define GAME_SET_OFF(suffix, T, base, field, off, ...) wr_##suffix(T##_at_##field(base) + off, __VA_ARGS__)

/* Game variables: a struct per page of RAM (game_vars.h) with a *_base macro. */
#define GAME_VAR_GET(T, field) GAME_GET(T, T##_base, field)
#define GAME_VAR_SET(T, field, ...) GAME_SET(T, T##_base, field, __VA_ARGS__)
#define GAME_VAR_GET_AS(suffix, T, field) GAME_GET_AS(suffix, T, T##_base, field)
#define GAME_VAR_ADDR(T, field) GAME_ADDR(T, T##_base, field)
#define GAME_VAR_GET_OFF(suffix, T, field, off) GAME_GET_OFF(suffix, T, T##_base, field, off)
#define GAME_VAR_SET_OFF(suffix, T, field, off, ...) GAME_SET_OFF(suffix, T, T##_base, field, off, __VA_ARGS__)

/* Layout checks. The condition is false -> an array of size -1 -> a diagnostic. */
#define GAME_STATIC_CHECK(name, condition) typedef char name[(condition) ? 1 : -1]
#define GAME_RECORD_SIZE(T, bytes) \
    GAME_STATIC_CHECK(T##_size_check, sizeof(T) == (bytes))
#define GAME_FIELD_AT(T, field, member, bytes) \
    GAME_STATIC_CHECK(T##_##field##_check, offsetof(T, member) == (bytes))

#endif
