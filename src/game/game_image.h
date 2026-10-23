#ifndef FA18_GAME_GAME_IMAGE_H
#define FA18_GAME_GAME_IMAGE_H

/* The 512 KB source image ($C00000-$C7FFFF) as one object in BSS, laid out by
 * 64 KB page. Each page that has a game_vars.h struct is a union of it with the
 * raw bytes, so `native_game_image.page.c4.vars.view_mode` names the same bytes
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

/* Row types of the template selection tables (world/template_placements.c). */
typedef struct GAME_PACKED { uint8_t octant[8]; } RowHelperRow;
typedef struct GAME_PACKED { uint8_t selector[16]; } GroupHelperRow;
typedef struct GAME_PACKED { uint8_t type[24]; } TranslateRow;
/* A message-table entry (cockpit/message_line.c, game/messages.c). */
typedef struct GAME_PACKED { uint8_t bytes[28]; } MessageEntry;
/* A 256-byte descriptor packet. */
typedef struct GAME_PACKED { uint8_t bytes[256]; } DescriptorPacket;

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
    GAME_TABLE(menu_file_name, uint8_t, 0xC08028u);
    GAME_TABLE(at_C084D0, int16_t, 0xC084D0u);
    GAME_TABLE(at_C08510, uint8_t, 0xC08510u);
    GAME_TABLE(conditions_a, uint8_t, 0xC09B48u);
    GAME_TABLE(conditions_b, uint8_t, 0xC09D78u);
    GAME_TABLE(template_pairs, uint8_t, 0xC1D8B6u);
    GAME_TABLE(at_C23A32, uint8_t, 0xC23A32u);
    GAME_TABLE(at_C23A56, uint8_t, 0xC23A56u);
    GAME_TABLE(month_names, uint8_t, 0xC24E08u);
    GAME_TABLE(at_C28124, uint8_t, 0xC28124u);
    GAME_TABLE(at_C28368, uint8_t, 0xC28368u);
    GAME_TABLE(at_C2854C, uint8_t, 0xC2854Cu);
    GAME_TABLE(marker_shapes, uint8_t, 0xC2B7E4u);
    GAME_TABLE(class_twenty_stream, uint8_t, 0xC2B91Eu);
    GAME_TABLE(at_C2CC40, uint8_t, 0xC2CC40u);
    GAME_TABLE(at_C2CC56, uint8_t, 0xC2CC56u);
    GAME_TABLE(at_C2CC6C, uint8_t, 0xC2CC6Cu);
    GAME_TABLE(at_C2CC82, uint8_t, 0xC2CC82u);
    GAME_TABLE(matrix_route_table, int16_t, 0xC2DCC2u);
    GAME_TABLE(matrix_route_special_table, int16_t, 0xC2DD04u);
    GAME_TABLE(pair_masks, uint8_t, 0xC2F7C6u);
    GAME_TABLE(postflight_tuples, uint8_t, 0xC3128Au);
    GAME_TABLE(at_C31A4C, uint8_t, 0xC31A4Cu);
    GAME_TABLE(text_g, uint8_t, 0xC31E5Eu);
    GAME_TABLE(text_in_range, uint8_t, 0xC31E5Fu);
    GAME_TABLE(text_shoot, uint8_t, 0xC31E65u);
    GAME_TABLE(text_blank, uint8_t, 0xC326B8u);
    GAME_TABLE(text_alt, uint8_t, 0xC326D3u);
    GAME_TABLE(text_hdg, uint8_t, 0xC326D8u);
    GAME_TABLE(text_spd, uint8_t, 0xC326DDu);
    GAME_TABLE(text_mig29, uint8_t, 0xC326E2u);
    GAME_TABLE(text_mig25, uint8_t, 0xC326E9u);
    GAME_TABLE(text_af1, uint8_t, 0xC326F0u);
    GAME_TABLE(text_f16, uint8_t, 0xC326F7u);
    GAME_TABLE(text_cruise, uint8_t, 0xC326FEu);
    GAME_TABLE(text_no_sig, uint8_t, 0xC32705u);
    GAME_TABLE(text_707, uint8_t, 0xC3270Cu);
    GAME_TABLE(text_767, uint8_t, 0xC32713u);
    GAME_TABLE(altitude_label, uint8_t, 0xC33418u);
    GAME_TABLE(speed_label, uint8_t, 0xC33642u);
    GAME_TABLE(layout_heading_tick, uint8_t, 0xC33A16u);
    GAME_TABLE(jitter_steps, Shape_w0_w2, 0xC34540u);
    GAME_TABLE(box_corners, Shape_w0_w2, 0xC3458Cu);
    GAME_TABLE(range_ring, uint8_t, 0xC3494Cu);
    GAME_TABLE(range_point, uint8_t, 0xC34976u);
    GAME_TABLE(symbol_small, uint8_t, 0xC349D0u);
    GAME_TABLE(symbol_large, uint8_t, 0xC349EAu);
    GAME_TABLE(at_C39168, uint8_t, 0xC39168u);
    GAME_TABLE(at_C391E4, uint8_t, 0xC391E4u);
    GAME_TABLE(at_C39E48, uint8_t, 0xC39E48u);
    GAME_TABLE(at_C39E68, uint8_t, 0xC39E68u);
    GAME_TABLE(message_table, MessageEntry, 0xC3D0A0u);
    GAME_TABLE(matrix_side_zero_targets, int16_t, 0xC3D690u);
    GAME_TABLE(at_C3D8FC, uint8_t, 0xC3D8FCu);
    GAME_TABLE(matrix_angle_table_mid, uint8_t, 0xC3DF98u);
    GAME_TABLE(matrix_angle_table_coarse, uint8_t, 0xC3E3E8u);
    GAME_TABLE(menu_available_codes, uint8_t, 0xC3ED00u);
    GAME_TABLE(at_C3F558, uint8_t, 0xC3F558u);
    GAME_TABLE(at_C3F583, uint8_t, 0xC3F583u);
    GAME_TABLE(at_C3F5D9, uint8_t, 0xC3F5D9u);
    GAME_TABLE(at_C3F601, uint8_t, 0xC3F601u);
    GAME_TABLE(at_C3F629, uint8_t, 0xC3F629u);
    GAME_TABLE(at_C3F655, uint8_t, 0xC3F655u);
    GAME_TABLE(at_C3F67F, uint8_t, 0xC3F67Fu);
    GAME_TABLE(at_C3F69D, uint8_t, 0xC3F69Du);
    GAME_TABLE(date_line, uint8_t, 0xC3FD96u);
    GAME_TABLE(template_selector_x, uint8_t, 0xC42290u);
    GAME_TABLE(template_selector_y, uint8_t, 0xC42390u);
    GAME_TABLE(template_selector_z, uint8_t, 0xC42490u);
    GAME_TABLE(context_position_presets, uint8_t, 0xC42A54u);
    GAME_TABLE(at_C42A96, uint8_t, 0xC42A96u);
    GAME_TABLE(at_C457FB, uint8_t, 0xC457FBu);
    GAME_TABLE(at_C4588D, uint8_t, 0xC4588Du);
    GAME_TABLE(selector_origin_middle, uint8_t, 0xC45C42u);
    GAME_TABLE(selector_origin_third, uint8_t, 0xC45C46u);
    GAME_TABLE(corner_screen, uint8_t, 0xC4B990u);
    GAME_TABLE(descriptor_packets, DescriptorPacket, 0xC4D7BCu);
    GAME_TABLE(at_C50C70, uint8_t, 0xC50C70u);
    GAME_TABLE(at_C50C74, uint8_t, 0xC50C74u);
    GAME_TABLE(at_C50C7C, uint8_t, 0xC50C7Cu);
    GAME_TABLE(at_C55000, uint8_t, 0xC55000u);
    GAME_TABLE(at_C7E000, uint8_t, 0xC7E000u);
    GAME_TABLE(at_C23622, uint8_t, 0xC23622u);
    GAME_TABLE(at_C2366A, uint8_t, 0xC2366Au);
    GAME_TABLE(at_C23A26, uint8_t, 0xC23A26u);
    GAME_TABLE(layout_load, uint8_t, 0xC31900u);
    GAME_TABLE(layout_load_g, uint8_t, 0xC3190Cu);
    GAME_TABLE(layout_g, uint8_t, 0xC31918u);
    GAME_TABLE(layout_status, uint8_t, 0xC3191Cu);
    GAME_TABLE(layout_altitude, uint8_t, 0xC31928u);
    GAME_TABLE(layout_speed, uint8_t, 0xC31948u);
    GAME_TABLE(layout_speed_c, uint8_t, 0xC31958u);
    GAME_TABLE(layout_heading, uint8_t, 0xC31974u);
    GAME_TABLE(layout_three, uint8_t, 0xC3198Cu);
    GAME_TABLE(layout_five, uint8_t, 0xC31994u);
    GAME_TABLE(layout_eight, uint8_t, 0xC31998u);
    GAME_TABLE(layout_zoom, uint8_t, 0xC31A1Cu);
    GAME_TABLE(layout_grid_x, uint8_t, 0xC31A24u);
    GAME_TABLE(layout_grid_z, uint8_t, 0xC31A38u);
    GAME_TABLE(layout_altitude_tick, uint8_t, 0xC33258u);
    GAME_TABLE(layout_speed_tick, uint8_t, 0xC33264u);
    GAME_TABLE(layout_altitude_value, uint8_t, 0xC33270u);
    GAME_TABLE(layout_altitude_label, uint8_t, 0xC3328Cu);
    GAME_TABLE(layout_speed_value, uint8_t, 0xC33294u);
    GAME_TABLE(layout_speed_label, uint8_t, 0xC332A8u);
    GAME_TABLE(at_C38B34, uint8_t, 0xC38B34u);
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
    return control_record_at((int32_t)native_game_image.page.c4.vars.view_record);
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
