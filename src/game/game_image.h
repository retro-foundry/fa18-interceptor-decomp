#ifndef FA18_GAME_GAME_IMAGE_H
#define FA18_GAME_GAME_IMAGE_H

/* The 512 KB source image ($C00000-$C7FFFF) as one object in BSS, laid out by
 * 64 KB page. Each page that has a game_vars.h struct is a union of it with the
 * raw bytes, so `native_game_image.view_mode` names the same bytes
 * as a plain field access. The object's address is fixed at link time, which
 * lets its members be addressed absolutely. */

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


union GameImage {
    uint8_t bytes[0x80000];
    GameData;   /* anonymous: the game's variables and tables are members of the image itself */
    /* The sixteen control records, 0x200 bytes each, from CONTROL_RECORDS to
     * WORKSPACE_RECORDS. They lie inside the C4 page, over its unnamed bytes. */
    struct {
        uint8_t before[CONTROL_RECORDS - 0xC00000u];
        ControlRecord control[16];
    } records;
    GAME_OBJECT(projected_pair_overlay, ScreenPair, PROJECTED_PAIR);
    GAME_OBJECT(target_mark, ScreenPair, TARGET_MARK);
    GAME_OBJECT(postflight_vector_previous_overlay, Point3L, POSTFLIGHT_VECTOR_PREVIOUS);
    GAME_OBJECT(postflight_mark_overlay, ScreenPair, POSTFLIGHT_MARK);
    GAME_OBJECT(postflight_vector_current_overlay, Point3L, POSTFLIGHT_VECTOR_CURRENT);
    GAME_OBJECT(view_angle_matrix_overlay, Matrix3, VIEW_ANGLE_MATRIX);
    GAME_OBJECT(projection_origin_overlay, Point3L, PROJECTION_ORIGIN);
    GAME_OBJECT(normalized_overlay, Point3, NORMALIZED);
    GAME_OBJECT(projection_words_overlay, Point3, PROJECTION_WORDS);
    GAME_OBJECT(observer, Observer, OBSERVER);
    GAME_OBJECT(clip_input_overlay, ClipInput, CLIP_INPUT);
    GAME_OBJECT(clip_point, Point3, CLIP_POINT);
    GAME_OBJECT(segment_points_overlay, SegmentPoints, SEGMENT_POINTS);
    GAME_OBJECT(target_point, Point3L, TARGET_POINT);
    GAME_OBJECT(matrix_transform_rotation_overlay, Matrix3, MATRIX_TRANSFORM_ROTATION);
    GAME_TABLE(grid_adjust_words_overlay, uint16_t, 0xC1D7E2u);    /* 61 word pairs */
    GAME_TABLE(shift_table_overlay, uint8_t, 0xC1DF46u);
    GAME_TABLE(descriptor_pointers_overlay, uint32_t, 0xC4D790u);  /* eleven packet pointers */
    GAME_TABLE(marker_shapes, uint8_t, 0xC2B7E4u);
    GAME_TABLE(class_twenty_stream, uint8_t, 0xC2B91Eu);
    GAME_TABLE(at_C2CC40, uint8_t, 0xC2CC40u);
    GAME_TABLE(at_C2CC56, uint8_t, 0xC2CC56u);
    GAME_TABLE(at_C2CC6C, uint8_t, 0xC2CC6Cu);
    GAME_TABLE(at_C2CC82, uint8_t, 0xC2CC82u);
    GAME_TABLE(pair_masks, uint8_t, 0xC2F7C6u);
    GAME_TABLE(date_line_overlay, uint8_t, 0xC3FD96u);
    GAME_TABLE(descriptor_packets, DescriptorPacket, 0xC4D7BCu);
    GAME_TABLE(at_C50C70, uint8_t, 0xC50C70u);
    GAME_TABLE(at_C50C74, uint8_t, 0xC50C74u);
    GAME_TABLE(at_C50C7C, uint8_t, 0xC50C7Cu);
    GAME_TABLE(at_C55000, uint8_t, 0xC55000u);
    GAME_TABLE(at_C7E000, uint8_t, 0xC7E000u);
};
GAME_STATIC_CHECK(GameImage_size_check, sizeof(union GameImage) == 0x80000);
GAME_STATIC_CHECK(GameImage_records_check,
    offsetof(union GameImage, records.control) + sizeof(ControlRecord[16]) == WORKSPACE_RECORDS - 0xC00000u);

/* A control record's game address (CONTROL_RECORDS + n * 0x200); a null pointer is address 0. */
static inline uint32_t game_control_addr(const ControlRecord *record) {
    return record ? (uint32_t)((const uint8_t *)record - (const uint8_t *)native_game_image.records.control) + CONTROL_RECORDS
                  : 0;
}
/* The control record `byte_offset` bytes (a multiple of the 0x200 record size, signed as the 68000 added it) into the table. */
static inline ControlRecord *control_record_at(int32_t byte_offset) {
    return (ControlRecord *)((uint8_t *)native_game_image.records.control + byte_offset);
}
/* The record the view follows: the one at the viewed offset. */
static inline ControlRecord *viewed_control_record(void) {
    return control_record_at((int32_t)native_game_image.view_record);
}
/* The player's own record, the first of the table. */
static inline ControlRecord *player_record(void) { return native_game_image.records.control; }
#define CONTROL_ADDR(record) game_control_addr(record)

/* Any record by its game address, and back. Like the control-record pair, game
 * address 0 and a null pointer stand for each other. This is the one boundary from original-numbered addresses held in data (sound programs) to pointers. */
static inline void *game_ptr_checked(uint32_t address) {
    return address ? (void *)native_data_scalar(address, 1) : (void *)0;
}

#endif
