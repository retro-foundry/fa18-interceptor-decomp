#ifndef FA18_GAME_GAME_IMAGE_H
#define FA18_GAME_GAME_IMAGE_H

/* The 512 KB source image ($C00000-$C7FFFF) as one object in BSS, laid out by
 * 64 KB page. Each page that has a game_vars.h struct is a union of it with the
 * raw bytes, so `native_game_image.page.c4.vars.view_mode` names the same bytes
 * as GAME_PTR(Vars_C4, Vars_C4_base)->view_mode. The object's address is fixed
 * at link time, which lets GAME_PTR fold constant addresses to absolute ones. */

#include "game/game_vars.h"
#include "game/globals.h"
#include "game/records.h"
#include "game/shapes.h"

/* An object of type T at a fixed game address, overlaid on the image. */
#define GAME_OBJECT(name, T, address) \
    struct { uint8_t before[(address) - 0xC00000u]; T value; } name

/* A static table of the original executable: an array of T at its address, as long as the
 * image from there on (the tables do not record their own lengths). */
#define GAME_TABLE(name, T, address) \
    struct { uint8_t before[(address) - 0xC00000u]; T at[(0x80000u - ((address) - 0xC00000u)) / sizeof(T)]; } name


/* A fixed address of the image as a byte pointer; an address outside the image fails to compile. */
#define GAME_IMAGE_AT(address) \
    (NATIVE_GAME_IMAGE_BYTES + ((address) - 0xC00000u) + 0u * sizeof(char[((address) - 0xC00000u) < 0x80000u ? 1 : -1]))

/* A byte, word or long at a computed game address (a stream, a table entry, a field of a record
 * whose layout is not named yet). */
#define GAME_BYTE(a) (GAME_IMAGE_REF(Shape_b0, a)->b0)
#define GAME_WORD(a) (*GAME_IMAGE_REF(GameWord, a))
#define GAME_LONG(a) (GAME_IMAGE_REF(Shape_l0, a)->l0)

/* Row types of the template selection tables (world/template_placements.c). */
typedef struct GAME_PACKED { uint8_t octant[8]; } RowHelperRow;
typedef struct GAME_PACKED { uint8_t selector[16]; } GroupHelperRow;
typedef struct GAME_PACKED { uint8_t type[24]; } TranslateRow;

union GameImage {
    uint8_t bytes[0x80000];
    struct {
        union { Vars_C0 vars; uint8_t raw[0x10000]; } c0;
        union { Vars_C1 vars; uint8_t raw[0x10000]; } c1;
        union { Vars_C2 vars; uint8_t raw[0x10000]; } c2;
        union { Vars_C3 vars; uint8_t raw[0x10000]; } c3;
        union { Vars_C4 vars; uint8_t raw[0x10000]; } c4;
        union { Vars_C5 vars; uint8_t raw[0x10000]; } c5;
        uint8_t c6[0x10000];
        uint8_t c7[0x10000];
    } page;
    /* The sixteen control records, 0x200 bytes each, from CONTROL_RECORDS to
     * WORKSPACE_RECORDS. They lie inside the C4 page, over its unnamed bytes. */
    struct {
        uint8_t before[CONTROL_RECORDS - 0xC00000u];
        ControlRecord control[16];
    } records;
    GAME_OBJECT(projected_pair, ScreenPair, PROJECTED_PAIR);
    GAME_OBJECT(seeker_mark, ScreenPair, SEEKER_MARK);
    GAME_OBJECT(target_mark, ScreenPair, TARGET_MARK);
    GAME_OBJECT(postflight_vector_previous, Point3L, POSTFLIGHT_VECTOR_PREVIOUS);
    GAME_OBJECT(postflight_mark, ScreenPair, POSTFLIGHT_MARK);
    GAME_OBJECT(postflight_vector_current, Point3L, POSTFLIGHT_VECTOR_CURRENT);
    GAME_OBJECT(view_angle_matrix, Matrix3, VIEW_ANGLE_MATRIX);
    GAME_OBJECT(projection_origin, Point3L, PROJECTION_ORIGIN);
    GAME_OBJECT(normalized, Point3, NORMALIZED);
    GAME_OBJECT(projection_words, Point3, PROJECTION_WORDS);
    GAME_OBJECT(matrix_transform_product, Matrix3L, MATRIX_TRANSFORM_PRODUCT);
    GAME_OBJECT(observer, Observer, OBSERVER);
    GAME_OBJECT(clip_input, ClipInput, CLIP_INPUT);
    GAME_OBJECT(clip_point, Point3, CLIP_POINT);
    GAME_OBJECT(segment_points, SegmentPoints, SEGMENT_POINTS);
    GAME_OBJECT(target_point, Point3L, TARGET_POINT);
    GAME_OBJECT(list_matrix, Matrix3, LIST_MATRIX);
    GAME_OBJECT(view_matrix, Matrix3, VIEW_MATRIX);
    GAME_OBJECT(matrix_transform_rotation, Matrix3, MATRIX_TRANSFORM_ROTATION);
    GAME_OBJECT(camera_matrix, Matrix3, CAMERA_MATRIX);
    GAME_OBJECT(display_candidate_matrix_wide, Matrix3, DISPLAY_CANDIDATE_MATRIX_WIDE);
    GAME_TABLE(selector_map, uint8_t, 0xC41170u);          /* template selector -> helper row */
    GAME_TABLE(row_helpers, RowHelperRow, 0xC41180u);
    GAME_TABLE(cursor_map, uint8_t, 0xC411A0u);
    GAME_TABLE(group_helpers, GroupHelperRow, 0xC411B0u);
    GAME_TABLE(control_translate, TranslateRow, 0xC411F0u);
    GAME_TABLE(root_route, uint16_t, 0xC4124Eu);           /* word tables of template stream offsets */
    GAME_TABLE(root_normal, uint16_t, 0xC414B0u);
    GAME_TABLE(root_derived, uint16_t, 0xC42092u);
    GAME_TABLE(control_deltas, uint8_t, 0xC1D764u);        /* signed byte (dx, dz) pairs */
    GAME_TABLE(origin_pairs_a, uint16_t, 0xC1D78Eu);
    GAME_TABLE(grid_adjust_words, uint16_t, 0xC1D7E2u);    /* 61 word pairs */
    GAME_TABLE(origin_pairs_b, uint16_t, 0xC1D822u);
    GAME_TABLE(translation_pairs_b, uint16_t, 0xC1D876u);
    GAME_TABLE(shift_table, uint8_t, 0xC1DF46u);
    GAME_TABLE(descriptor_pointers, uint32_t, 0xC4D790u);  /* eleven packet pointers */
};
GAME_STATIC_CHECK(GameImage_size_check, sizeof(union GameImage) == 0x80000);
GAME_STATIC_CHECK(GameImage_records_check,
    offsetof(union GameImage, records.control) + sizeof(ControlRecord[16]) == WORKSPACE_RECORDS - 0xC00000u);
GAME_STATIC_CHECK(GameImage_c0_check, offsetof(union GameImage, page.c0) == Vars_C0_base - 0xC00000u);
GAME_STATIC_CHECK(GameImage_c1_check, offsetof(union GameImage, page.c1) == Vars_C1_base - 0xC00000u);
GAME_STATIC_CHECK(GameImage_c2_check, offsetof(union GameImage, page.c2) == Vars_C2_base - 0xC00000u);
GAME_STATIC_CHECK(GameImage_c3_check, offsetof(union GameImage, page.c3) == Vars_C3_base - 0xC00000u);
GAME_STATIC_CHECK(GameImage_c4_check, offsetof(union GameImage, page.c4) == Vars_C4_base - 0xC00000u);
GAME_STATIC_CHECK(GameImage_c5_check, offsetof(union GameImage, page.c5) == Vars_C5_base - 0xC00000u);

/* A control record by its game address (CONTROL_RECORDS + n * 0x200), and back.
 * Game address 0 and a null pointer stand for each other: work structs start
 * zeroed, and a null handle must not turn into a bogus address. */
static inline ControlRecord *game_control_record(gaddr handle) {
    handle = native_address(handle);
    return handle ? (ControlRecord *)((uint8_t *)native_game_image.records.control + (handle - CONTROL_RECORDS))
                  : (ControlRecord *)0;
}
static inline gaddr game_control_addr(const ControlRecord *record) {
    return record ? (gaddr)((const uint8_t *)record - (const uint8_t *)native_game_image.records.control) + CONTROL_RECORDS
                  : 0;
}
/* The control record `byte_offset` bytes (a multiple of the 0x200 record size, signed as the 68000 added it) into the table. */
static inline ControlRecord *control_record_at(int32_t byte_offset) {
    return (ControlRecord *)((uint8_t *)native_game_image.records.control + byte_offset);
}
/* The record the view follows: the one at the viewed offset. */
static inline ControlRecord *viewed_control_record(void) {
    return control_record_at((int32_t)native_game_image.page.c4.vars.view_record);
}
/* The player's own record, the first of the table. */
static inline ControlRecord *player_record(void) { return native_game_image.records.control; }
#define CONTROL_RECORD(handle) game_control_record(GAME_ARG(handle))
#define CONTROL_ADDR(record) game_control_addr(record)

/* Any record by its game address, and back. Like the control-record pair, game
 * address 0 and a null pointer stand for each other. GAME_IMAGE_REF (the eager form behind GAME_PTR) has no null case. */
static inline void *game_ptr_checked(gaddr address) {
    return address ? (void *)native_data_scalar(address, 1) : (void *)0;
}
#define GAME_PTR(T, address) \
    ((T *)(__builtin_constant_p(address) ? (void *)GAME_IMAGE_REF(T, address) : game_ptr_checked(GAME_ARG(address))))
static inline gaddr game_addr_of(const void *pointer) {
    const uint8_t *bytes = (const uint8_t *)pointer;
    if (!bytes) return 0;
    if ((uint32_t)(bytes - NATIVE_GAME_IMAGE_BYTES) < 0x80000u)
        return 0xC00000u + (gaddr)(bytes - NATIVE_GAME_IMAGE_BYTES);
    return (gaddr)(bytes - native_storage_buffers);
}
#define GAME_ADDR_OF(pointer) game_addr_of(pointer)
/* A pointer for an address held in a register (the inverse of game_addr_of): no validity check, the register may be reloaded before use. */
static inline uint8_t *game_image_ptr(gaddr address) {
    if (native_address(address) != address) return (uint8_t *)(uintptr_t)address;   /* already a native pointer */
    return (address - 0xC00000u) < 0x80000u ? NATIVE_GAME_IMAGE_BYTES + (address - 0xC00000u) : native_storage_buffers + address;
}

/* The typed pointer a GamePtrTo variable names, and storing one back (a null pointer is address 0). */
#define game_ptr_get(field) ((__typeof__((field).typed[0]))game_image_ptr((field).address))
#define game_ptr_set(field, pointer) ((void)((field).address = GAME_ADDR_OF(pointer)))

#endif
