#ifndef FA18_GAME_GAME_VARS_H
#define FA18_GAME_GAME_VARS_H

/* Game variables, by 64 KB page of RAM. Each struct names the variables the code
 * touches (docs from globals.h) and is read with GAME_VAR_GET / GAME_VAR_SET. */

#include "game/record.h"

/* Game variables in the 64 KB page at $000000, one field per address the code reads or writes. */
#define Vars_00_base 0x000000u
typedef struct GAME_PACKED Vars_00 {
    uint8_t unknown_00[25856];
    uint16_t var_006500; /* +6500 */
    uint32_t var_006502; /* +6502 */
    uint8_t unknown_6506[254];
    uint32_t var_006604; /* +6604 */
    uint8_t unknown_6608[248];
    uint16_t var_006700; /* +6700 */
    uint8_t unknown_6702[5];
    uint8_t var_006707; /* +6707 */
} Vars_00;
GAME_RECORD_SIZE(Vars_00, 0x6708);
GAME_FIELD_AT(Vars_00, var_006500, var_006500, 0x6500);
GAME_FIELD_AT(Vars_00, var_006502, var_006502, 0x6502);
GAME_FIELD_AT(Vars_00, var_006604, var_006604, 0x6604);
GAME_FIELD_AT(Vars_00, var_006700, var_006700, 0x6700);
GAME_FIELD_AT(Vars_00, var_006707, var_006707, 0x6707);
#define Vars_00_at_var_006500(b) ((gaddr)(b) + 0x6500u)
#define Vars_00_get_var_006500(b) rd_u16(Vars_00_at_var_006500(b))
#define Vars_00_set_var_006500(b, ...) wr_u16(Vars_00_at_var_006500(b), __VA_ARGS__)
#define Vars_00_at_var_006502(b) ((gaddr)(b) + 0x6502u)
#define Vars_00_get_var_006502(b) rd_u32(Vars_00_at_var_006502(b))
#define Vars_00_set_var_006502(b, ...) wr_u32(Vars_00_at_var_006502(b), __VA_ARGS__)
#define Vars_00_at_var_006604(b) ((gaddr)(b) + 0x6604u)
#define Vars_00_get_var_006604(b) rd_u32(Vars_00_at_var_006604(b))
#define Vars_00_set_var_006604(b, ...) wr_u32(Vars_00_at_var_006604(b), __VA_ARGS__)
#define Vars_00_at_var_006700(b) ((gaddr)(b) + 0x6700u)
#define Vars_00_get_var_006700(b) rd_u16(Vars_00_at_var_006700(b))
#define Vars_00_set_var_006700(b, ...) wr_u16(Vars_00_at_var_006700(b), __VA_ARGS__)
#define Vars_00_at_var_006707(b) ((gaddr)(b) + 0x6707u)
#define Vars_00_get_var_006707(b) rd_u8(Vars_00_at_var_006707(b))
#define Vars_00_set_var_006707(b, ...) wr_u8(Vars_00_at_var_006707(b), __VA_ARGS__)

/* Game variables in the 64 KB page at $C00000, one field per address the code reads or writes. */
#define Vars_C0_base 0xC00000u
typedef struct GAME_PACKED Vars_C0 {
    uint8_t unknown_00[29320];
    uint32_t random_seed; /* +7288: long: 31-bit shift register */
    uint8_t unknown_728C[3460];
    uint16_t menu_file_ready; /* +8010: word gate checked before the source file open */
    uint8_t unknown_8012[170];
    uint16_t wheel_table_1; /* +80BC */
    uint8_t unknown_80BE[30];
    uint16_t wheel_table_2; /* +80DC */
    uint8_t unknown_80DE[30];
    uint16_t wheel_table_3; /* +80FC */
    uint8_t unknown_80FE[54];
    uint32_t keyboard_release_handle; /* +8134 */
    uint8_t unknown_8138[36];
    uint32_t keyboard_input_handle; /* +815C */
    uint8_t unknown_8160[34];
    uint16_t raw_key_latch; /* +8182 */
    uint8_t unknown_8184[780];
    uint16_t max_y_2de; /* +8490 */
    uint8_t unknown_8492[8102];
    uint32_t sound_voices; /* +A438: long[]: voice record of each sound */
    uint32_t sound_voices_04; /* +A43C */
    uint32_t sound_voices_08; /* +A440 */
    uint32_t sound_voices_0c; /* +A444 */
    uint32_t sound_voices_10; /* +A448 */
    uint32_t alert_voice; /* +A44C: long: voice parameters for the chosen-record alert, or 0 */
    uint32_t alert_voice_04; /* +A450 */
    uint8_t unknown_A454[4];
    uint32_t alert_voice_0c; /* +A458 */
    uint32_t alert_voice_10; /* +A45C */
    uint32_t alert_voice_14; /* +A460 */
    uint32_t alert_voice_18; /* +A464 */
    uint32_t alert_voice_1c; /* +A468 */
    uint8_t unknown_A46C[12980];
    int16_t display_candidate_inputs; /* +D720: four source word pairs ($C0D752) */
    uint8_t unknown_D722[10428];
    uint32_t var_C0FFDE; /* +FFDE */
} Vars_C0;
GAME_RECORD_SIZE(Vars_C0, 0xFFE2);
GAME_FIELD_AT(Vars_C0, random_seed, random_seed, 0x7288);
GAME_FIELD_AT(Vars_C0, menu_file_ready, menu_file_ready, 0x8010);
GAME_FIELD_AT(Vars_C0, wheel_table_1, wheel_table_1, 0x80BC);
GAME_FIELD_AT(Vars_C0, wheel_table_2, wheel_table_2, 0x80DC);
GAME_FIELD_AT(Vars_C0, wheel_table_3, wheel_table_3, 0x80FC);
GAME_FIELD_AT(Vars_C0, keyboard_release_handle, keyboard_release_handle, 0x8134);
GAME_FIELD_AT(Vars_C0, keyboard_input_handle, keyboard_input_handle, 0x815C);
GAME_FIELD_AT(Vars_C0, raw_key_latch, raw_key_latch, 0x8182);
GAME_FIELD_AT(Vars_C0, max_y_2de, max_y_2de, 0x8490);
GAME_FIELD_AT(Vars_C0, sound_voices, sound_voices, 0xA438);
GAME_FIELD_AT(Vars_C0, sound_voices_04, sound_voices_04, 0xA43C);
GAME_FIELD_AT(Vars_C0, sound_voices_08, sound_voices_08, 0xA440);
GAME_FIELD_AT(Vars_C0, sound_voices_0c, sound_voices_0c, 0xA444);
GAME_FIELD_AT(Vars_C0, sound_voices_10, sound_voices_10, 0xA448);
GAME_FIELD_AT(Vars_C0, alert_voice, alert_voice, 0xA44C);
GAME_FIELD_AT(Vars_C0, alert_voice_04, alert_voice_04, 0xA450);
GAME_FIELD_AT(Vars_C0, alert_voice_0c, alert_voice_0c, 0xA458);
GAME_FIELD_AT(Vars_C0, alert_voice_10, alert_voice_10, 0xA45C);
GAME_FIELD_AT(Vars_C0, alert_voice_14, alert_voice_14, 0xA460);
GAME_FIELD_AT(Vars_C0, alert_voice_18, alert_voice_18, 0xA464);
GAME_FIELD_AT(Vars_C0, alert_voice_1c, alert_voice_1c, 0xA468);
GAME_FIELD_AT(Vars_C0, display_candidate_inputs, display_candidate_inputs, 0xD720);
GAME_FIELD_AT(Vars_C0, var_C0FFDE, var_C0FFDE, 0xFFDE);
#define Vars_C0_at_random_seed(b) ((gaddr)(b) + 0x7288u)
#define Vars_C0_get_random_seed(b) rd_u32(Vars_C0_at_random_seed(b))
#define Vars_C0_set_random_seed(b, ...) wr_u32(Vars_C0_at_random_seed(b), __VA_ARGS__)
#define Vars_C0_at_menu_file_ready(b) ((gaddr)(b) + 0x8010u)
#define Vars_C0_get_menu_file_ready(b) rd_u16(Vars_C0_at_menu_file_ready(b))
#define Vars_C0_set_menu_file_ready(b, ...) wr_u16(Vars_C0_at_menu_file_ready(b), __VA_ARGS__)
#define Vars_C0_at_wheel_table_1(b) ((gaddr)(b) + 0x80BCu)
#define Vars_C0_get_wheel_table_1(b) rd_u16(Vars_C0_at_wheel_table_1(b))
#define Vars_C0_set_wheel_table_1(b, ...) wr_u16(Vars_C0_at_wheel_table_1(b), __VA_ARGS__)
#define Vars_C0_at_wheel_table_2(b) ((gaddr)(b) + 0x80DCu)
#define Vars_C0_get_wheel_table_2(b) rd_u16(Vars_C0_at_wheel_table_2(b))
#define Vars_C0_set_wheel_table_2(b, ...) wr_u16(Vars_C0_at_wheel_table_2(b), __VA_ARGS__)
#define Vars_C0_at_wheel_table_3(b) ((gaddr)(b) + 0x80FCu)
#define Vars_C0_get_wheel_table_3(b) rd_u16(Vars_C0_at_wheel_table_3(b))
#define Vars_C0_set_wheel_table_3(b, ...) wr_u16(Vars_C0_at_wheel_table_3(b), __VA_ARGS__)
#define Vars_C0_at_keyboard_release_handle(b) ((gaddr)(b) + 0x8134u)
#define Vars_C0_get_keyboard_release_handle(b) rd_u32(Vars_C0_at_keyboard_release_handle(b))
#define Vars_C0_set_keyboard_release_handle(b, ...) wr_u32(Vars_C0_at_keyboard_release_handle(b), __VA_ARGS__)
#define Vars_C0_at_keyboard_input_handle(b) ((gaddr)(b) + 0x815Cu)
#define Vars_C0_get_keyboard_input_handle(b) rd_u32(Vars_C0_at_keyboard_input_handle(b))
#define Vars_C0_set_keyboard_input_handle(b, ...) wr_u32(Vars_C0_at_keyboard_input_handle(b), __VA_ARGS__)
#define Vars_C0_at_raw_key_latch(b) ((gaddr)(b) + 0x8182u)
#define Vars_C0_get_raw_key_latch(b) rd_u16(Vars_C0_at_raw_key_latch(b))
#define Vars_C0_set_raw_key_latch(b, ...) wr_u16(Vars_C0_at_raw_key_latch(b), __VA_ARGS__)
#define Vars_C0_at_max_y_2de(b) ((gaddr)(b) + 0x8490u)
#define Vars_C0_get_max_y_2de(b) rd_u16(Vars_C0_at_max_y_2de(b))
#define Vars_C0_set_max_y_2de(b, ...) wr_u16(Vars_C0_at_max_y_2de(b), __VA_ARGS__)
#define Vars_C0_at_sound_voices(b) ((gaddr)(b) + 0xA438u)
#define Vars_C0_get_sound_voices(b) rd_u32(Vars_C0_at_sound_voices(b))
#define Vars_C0_set_sound_voices(b, ...) wr_u32(Vars_C0_at_sound_voices(b), __VA_ARGS__)
#define Vars_C0_at_sound_voices_04(b) ((gaddr)(b) + 0xA43Cu)
#define Vars_C0_get_sound_voices_04(b) rd_u32(Vars_C0_at_sound_voices_04(b))
#define Vars_C0_set_sound_voices_04(b, ...) wr_u32(Vars_C0_at_sound_voices_04(b), __VA_ARGS__)
#define Vars_C0_at_sound_voices_08(b) ((gaddr)(b) + 0xA440u)
#define Vars_C0_get_sound_voices_08(b) rd_u32(Vars_C0_at_sound_voices_08(b))
#define Vars_C0_set_sound_voices_08(b, ...) wr_u32(Vars_C0_at_sound_voices_08(b), __VA_ARGS__)
#define Vars_C0_at_sound_voices_0c(b) ((gaddr)(b) + 0xA444u)
#define Vars_C0_get_sound_voices_0c(b) rd_u32(Vars_C0_at_sound_voices_0c(b))
#define Vars_C0_set_sound_voices_0c(b, ...) wr_u32(Vars_C0_at_sound_voices_0c(b), __VA_ARGS__)
#define Vars_C0_at_sound_voices_10(b) ((gaddr)(b) + 0xA448u)
#define Vars_C0_get_sound_voices_10(b) rd_u32(Vars_C0_at_sound_voices_10(b))
#define Vars_C0_set_sound_voices_10(b, ...) wr_u32(Vars_C0_at_sound_voices_10(b), __VA_ARGS__)
#define Vars_C0_at_alert_voice(b) ((gaddr)(b) + 0xA44Cu)
#define Vars_C0_get_alert_voice(b) rd_u32(Vars_C0_at_alert_voice(b))
#define Vars_C0_set_alert_voice(b, ...) wr_u32(Vars_C0_at_alert_voice(b), __VA_ARGS__)
#define Vars_C0_at_alert_voice_04(b) ((gaddr)(b) + 0xA450u)
#define Vars_C0_get_alert_voice_04(b) rd_u32(Vars_C0_at_alert_voice_04(b))
#define Vars_C0_set_alert_voice_04(b, ...) wr_u32(Vars_C0_at_alert_voice_04(b), __VA_ARGS__)
#define Vars_C0_at_alert_voice_0c(b) ((gaddr)(b) + 0xA458u)
#define Vars_C0_get_alert_voice_0c(b) rd_u32(Vars_C0_at_alert_voice_0c(b))
#define Vars_C0_set_alert_voice_0c(b, ...) wr_u32(Vars_C0_at_alert_voice_0c(b), __VA_ARGS__)
#define Vars_C0_at_alert_voice_10(b) ((gaddr)(b) + 0xA45Cu)
#define Vars_C0_get_alert_voice_10(b) rd_u32(Vars_C0_at_alert_voice_10(b))
#define Vars_C0_set_alert_voice_10(b, ...) wr_u32(Vars_C0_at_alert_voice_10(b), __VA_ARGS__)
#define Vars_C0_at_alert_voice_14(b) ((gaddr)(b) + 0xA460u)
#define Vars_C0_get_alert_voice_14(b) rd_u32(Vars_C0_at_alert_voice_14(b))
#define Vars_C0_set_alert_voice_14(b, ...) wr_u32(Vars_C0_at_alert_voice_14(b), __VA_ARGS__)
#define Vars_C0_at_alert_voice_18(b) ((gaddr)(b) + 0xA464u)
#define Vars_C0_get_alert_voice_18(b) rd_u32(Vars_C0_at_alert_voice_18(b))
#define Vars_C0_set_alert_voice_18(b, ...) wr_u32(Vars_C0_at_alert_voice_18(b), __VA_ARGS__)
#define Vars_C0_at_alert_voice_1c(b) ((gaddr)(b) + 0xA468u)
#define Vars_C0_get_alert_voice_1c(b) rd_u32(Vars_C0_at_alert_voice_1c(b))
#define Vars_C0_set_alert_voice_1c(b, ...) wr_u32(Vars_C0_at_alert_voice_1c(b), __VA_ARGS__)
#define Vars_C0_at_display_candidate_inputs(b) ((gaddr)(b) + 0xD720u)
#define Vars_C0_get_display_candidate_inputs(b) rd_s16(Vars_C0_at_display_candidate_inputs(b))
#define Vars_C0_set_display_candidate_inputs(b, ...) wr_s16(Vars_C0_at_display_candidate_inputs(b), __VA_ARGS__)
#define Vars_C0_at_var_C0FFDE(b) ((gaddr)(b) + 0xFFDEu)
#define Vars_C0_get_var_C0FFDE(b) rd_u32(Vars_C0_at_var_C0FFDE(b))
#define Vars_C0_set_var_C0FFDE(b, ...) wr_u32(Vars_C0_at_var_C0FFDE(b), __VA_ARGS__)

/* Game variables in the 64 KB page at $C10000, one field per address the code reads or writes. */
#define Vars_C1_base 0xC10000u
typedef struct GAME_PACKED Vars_C1 {
    uint8_t unknown_00[2088];
    uint32_t menu_outcome_case_table; /* +828: four original long keys followed by branch instructions */
    uint8_t unknown_82C[5126];
    uint16_t wheel_a; /* +1C32 */
    union GAME_PACKED {
        uint16_t wheel_b;
        struct GAME_PACKED {
            uint8_t unknown_1C34[1];
            uint8_t wheel_b_01;
        } s1C34;
    } u1C34; /* +1C34 */
    uint16_t wheel_c; /* +1C36 */
    uint16_t wheel_d; /* +1C38 */
    uint16_t wheel_length; /* +1C3A */
    uint8_t unknown_1C3C[26064];
    uint32_t stage_callback; /* +820C: long: routine run by the next update */
    uint32_t current_record; /* +8210: long: address of the current control record (memory map) */
    uint32_t selected_control; /* +8214 */
    uint8_t unknown_8218[386];
    uint8_t ciaa_port_copy; /* +839A: byte: last CIA-A port A; bit 6 = /FIR0 ($C1715C) */
    uint8_t unknown_839B[9985];
    uint16_t var_C1AA9C; /* +AA9C */
    uint8_t unknown_AA9E[106];
    uint32_t instrument_object; /* +AB08 */
    uint8_t unknown_AB0C[14];
    uint8_t instrument_header_0e; /* +AB1A */
    uint8_t instrument_header_0f; /* +AB1B */
    uint8_t unknown_AB1C[4];
    uint32_t instrument_planes; /* +AB20 */
    uint8_t unknown_AB24[16];
    uint32_t panel_mask; /* +AB34 */
    uint32_t frame_object; /* +AB38 */
    uint16_t frame_header; /* +AB3C */
    uint16_t frame_header_02; /* +AB3E */
    uint8_t unknown_AB40[16];
    uint32_t frame_planes; /* +AB50 */
    uint8_t unknown_AB54[12];
    uint32_t panel_workspace; /* +AB60 */
    uint32_t panel_subimages; /* +AB64 */
    uint8_t unknown_AB68[12];
    uint32_t mode_table; /* +AB74: long: address of a table; bytes from +$12 */
    uint8_t unknown_AB78[10];
    int16_t expected_length; /* +AB82: word: its length less 2 */
    uint8_t unknown_AB84[8];
    uint8_t menu_time_request_08; /* +AB8C */
    uint8_t unknown_AB8D[19];
    uint16_t menu_time_request_1c; /* +ABA0 */
    uint8_t unknown_ABA2[2];
    uint32_t menu_time_request_20; /* +ABA4 */
    uint32_t menu_time_request_24; /* +ABA8 */
    uint32_t keyboard_input_descriptor; /* +ABAC */
    uint8_t unknown_ABB0[24];
    uint16_t raw_key_word; /* +ABC8 */
    uint32_t external_input_descriptor; /* +ABCA */
    uint32_t external_input_release_handle; /* +ABCE */
    uint8_t unknown_ABD2[22];
    uint32_t gameport_buffer; /* +ABE8 */
    uint32_t external_input_handle; /* +ABEC */
    uint8_t unknown_ABF0[22];
    uint16_t counter_x; /* +AC06 */
    uint16_t counter_y; /* +AC08 */
    uint8_t unknown_AC0A[3786];
    int8_t view_span_offsets; /* +BAD4 */
    uint8_t unknown_BAD5[7437];
    int16_t grid_adjust_words; /* +D7E2: 61 signed word pairs, $C1D7E2-$C1D8D5 ($C0941C) */
    uint8_t unknown_D7E4[242];
    uint8_t grid_adjust_bytes; /* +D8D6: 129 signed byte pairs, $C1D8D6-$C1D9D7 ($C093E0) */
    uint8_t unknown_D8D7[257];
    uint16_t magnitude_table; /* +D9D8: word[]: sqrt(1 + (i/256)^2), 2.14 */
    uint8_t unknown_D9DA[1388];
    int8_t shift_table; /* +DF46 */
    uint8_t unknown_DF47[471];
    int16_t cache_thresholds; /* +E11E */
} Vars_C1;
GAME_RECORD_SIZE(Vars_C1, 0xE120);
GAME_FIELD_AT(Vars_C1, menu_outcome_case_table, menu_outcome_case_table, 0x828);
GAME_FIELD_AT(Vars_C1, wheel_a, wheel_a, 0x1C32);
GAME_FIELD_AT(Vars_C1, wheel_b, u1C34.wheel_b, 0x1C34);
GAME_FIELD_AT(Vars_C1, wheel_b_01, u1C34.s1C34.wheel_b_01, 0x1C35);
GAME_FIELD_AT(Vars_C1, wheel_c, wheel_c, 0x1C36);
GAME_FIELD_AT(Vars_C1, wheel_d, wheel_d, 0x1C38);
GAME_FIELD_AT(Vars_C1, wheel_length, wheel_length, 0x1C3A);
GAME_FIELD_AT(Vars_C1, stage_callback, stage_callback, 0x820C);
GAME_FIELD_AT(Vars_C1, current_record, current_record, 0x8210);
GAME_FIELD_AT(Vars_C1, selected_control, selected_control, 0x8214);
GAME_FIELD_AT(Vars_C1, ciaa_port_copy, ciaa_port_copy, 0x839A);
GAME_FIELD_AT(Vars_C1, var_C1AA9C, var_C1AA9C, 0xAA9C);
GAME_FIELD_AT(Vars_C1, instrument_object, instrument_object, 0xAB08);
GAME_FIELD_AT(Vars_C1, instrument_header_0e, instrument_header_0e, 0xAB1A);
GAME_FIELD_AT(Vars_C1, instrument_header_0f, instrument_header_0f, 0xAB1B);
GAME_FIELD_AT(Vars_C1, instrument_planes, instrument_planes, 0xAB20);
GAME_FIELD_AT(Vars_C1, panel_mask, panel_mask, 0xAB34);
GAME_FIELD_AT(Vars_C1, frame_object, frame_object, 0xAB38);
GAME_FIELD_AT(Vars_C1, frame_header, frame_header, 0xAB3C);
GAME_FIELD_AT(Vars_C1, frame_header_02, frame_header_02, 0xAB3E);
GAME_FIELD_AT(Vars_C1, frame_planes, frame_planes, 0xAB50);
GAME_FIELD_AT(Vars_C1, panel_workspace, panel_workspace, 0xAB60);
GAME_FIELD_AT(Vars_C1, panel_subimages, panel_subimages, 0xAB64);
GAME_FIELD_AT(Vars_C1, mode_table, mode_table, 0xAB74);
GAME_FIELD_AT(Vars_C1, expected_length, expected_length, 0xAB82);
GAME_FIELD_AT(Vars_C1, menu_time_request_08, menu_time_request_08, 0xAB8C);
GAME_FIELD_AT(Vars_C1, menu_time_request_1c, menu_time_request_1c, 0xABA0);
GAME_FIELD_AT(Vars_C1, menu_time_request_20, menu_time_request_20, 0xABA4);
GAME_FIELD_AT(Vars_C1, menu_time_request_24, menu_time_request_24, 0xABA8);
GAME_FIELD_AT(Vars_C1, keyboard_input_descriptor, keyboard_input_descriptor, 0xABAC);
GAME_FIELD_AT(Vars_C1, raw_key_word, raw_key_word, 0xABC8);
GAME_FIELD_AT(Vars_C1, external_input_descriptor, external_input_descriptor, 0xABCA);
GAME_FIELD_AT(Vars_C1, external_input_release_handle, external_input_release_handle, 0xABCE);
GAME_FIELD_AT(Vars_C1, gameport_buffer, gameport_buffer, 0xABE8);
GAME_FIELD_AT(Vars_C1, external_input_handle, external_input_handle, 0xABEC);
GAME_FIELD_AT(Vars_C1, counter_x, counter_x, 0xAC06);
GAME_FIELD_AT(Vars_C1, counter_y, counter_y, 0xAC08);
GAME_FIELD_AT(Vars_C1, view_span_offsets, view_span_offsets, 0xBAD4);
GAME_FIELD_AT(Vars_C1, grid_adjust_words, grid_adjust_words, 0xD7E2);
GAME_FIELD_AT(Vars_C1, grid_adjust_bytes, grid_adjust_bytes, 0xD8D6);
GAME_FIELD_AT(Vars_C1, magnitude_table, magnitude_table, 0xD9D8);
GAME_FIELD_AT(Vars_C1, shift_table, shift_table, 0xDF46);
GAME_FIELD_AT(Vars_C1, cache_thresholds, cache_thresholds, 0xE11E);
#define Vars_C1_at_menu_outcome_case_table(b) ((gaddr)(b) + 0x828u)
#define Vars_C1_get_menu_outcome_case_table(b) rd_u32(Vars_C1_at_menu_outcome_case_table(b))
#define Vars_C1_set_menu_outcome_case_table(b, ...) wr_u32(Vars_C1_at_menu_outcome_case_table(b), __VA_ARGS__)
#define Vars_C1_at_wheel_a(b) ((gaddr)(b) + 0x1C32u)
#define Vars_C1_get_wheel_a(b) rd_u16(Vars_C1_at_wheel_a(b))
#define Vars_C1_set_wheel_a(b, ...) wr_u16(Vars_C1_at_wheel_a(b), __VA_ARGS__)
#define Vars_C1_at_wheel_b(b) ((gaddr)(b) + 0x1C34u)
#define Vars_C1_get_wheel_b(b) rd_u16(Vars_C1_at_wheel_b(b))
#define Vars_C1_set_wheel_b(b, ...) wr_u16(Vars_C1_at_wheel_b(b), __VA_ARGS__)
#define Vars_C1_at_wheel_b_01(b) ((gaddr)(b) + 0x1C35u)
#define Vars_C1_get_wheel_b_01(b) rd_u8(Vars_C1_at_wheel_b_01(b))
#define Vars_C1_set_wheel_b_01(b, ...) wr_u8(Vars_C1_at_wheel_b_01(b), __VA_ARGS__)
#define Vars_C1_at_wheel_c(b) ((gaddr)(b) + 0x1C36u)
#define Vars_C1_get_wheel_c(b) rd_u16(Vars_C1_at_wheel_c(b))
#define Vars_C1_set_wheel_c(b, ...) wr_u16(Vars_C1_at_wheel_c(b), __VA_ARGS__)
#define Vars_C1_at_wheel_d(b) ((gaddr)(b) + 0x1C38u)
#define Vars_C1_get_wheel_d(b) rd_u16(Vars_C1_at_wheel_d(b))
#define Vars_C1_set_wheel_d(b, ...) wr_u16(Vars_C1_at_wheel_d(b), __VA_ARGS__)
#define Vars_C1_at_wheel_length(b) ((gaddr)(b) + 0x1C3Au)
#define Vars_C1_get_wheel_length(b) rd_u16(Vars_C1_at_wheel_length(b))
#define Vars_C1_set_wheel_length(b, ...) wr_u16(Vars_C1_at_wheel_length(b), __VA_ARGS__)
#define Vars_C1_at_stage_callback(b) ((gaddr)(b) + 0x820Cu)
#define Vars_C1_get_stage_callback(b) rd_u32(Vars_C1_at_stage_callback(b))
#define Vars_C1_set_stage_callback(b, ...) wr_u32(Vars_C1_at_stage_callback(b), __VA_ARGS__)
#define Vars_C1_at_current_record(b) ((gaddr)(b) + 0x8210u)
#define Vars_C1_get_current_record(b) rd_u32(Vars_C1_at_current_record(b))
#define Vars_C1_set_current_record(b, ...) wr_u32(Vars_C1_at_current_record(b), __VA_ARGS__)
#define Vars_C1_at_selected_control(b) ((gaddr)(b) + 0x8214u)
#define Vars_C1_get_selected_control(b) rd_u32(Vars_C1_at_selected_control(b))
#define Vars_C1_set_selected_control(b, ...) wr_u32(Vars_C1_at_selected_control(b), __VA_ARGS__)
#define Vars_C1_at_ciaa_port_copy(b) ((gaddr)(b) + 0x839Au)
#define Vars_C1_get_ciaa_port_copy(b) rd_u8(Vars_C1_at_ciaa_port_copy(b))
#define Vars_C1_set_ciaa_port_copy(b, ...) wr_u8(Vars_C1_at_ciaa_port_copy(b), __VA_ARGS__)
#define Vars_C1_at_var_C1AA9C(b) ((gaddr)(b) + 0xAA9Cu)
#define Vars_C1_get_var_C1AA9C(b) rd_u16(Vars_C1_at_var_C1AA9C(b))
#define Vars_C1_set_var_C1AA9C(b, ...) wr_u16(Vars_C1_at_var_C1AA9C(b), __VA_ARGS__)
#define Vars_C1_at_instrument_object(b) ((gaddr)(b) + 0xAB08u)
#define Vars_C1_get_instrument_object(b) rd_u32(Vars_C1_at_instrument_object(b))
#define Vars_C1_set_instrument_object(b, ...) wr_u32(Vars_C1_at_instrument_object(b), __VA_ARGS__)
#define Vars_C1_at_instrument_header_0e(b) ((gaddr)(b) + 0xAB1Au)
#define Vars_C1_get_instrument_header_0e(b) rd_u8(Vars_C1_at_instrument_header_0e(b))
#define Vars_C1_set_instrument_header_0e(b, ...) wr_u8(Vars_C1_at_instrument_header_0e(b), __VA_ARGS__)
#define Vars_C1_at_instrument_header_0f(b) ((gaddr)(b) + 0xAB1Bu)
#define Vars_C1_get_instrument_header_0f(b) rd_u8(Vars_C1_at_instrument_header_0f(b))
#define Vars_C1_set_instrument_header_0f(b, ...) wr_u8(Vars_C1_at_instrument_header_0f(b), __VA_ARGS__)
#define Vars_C1_at_instrument_planes(b) ((gaddr)(b) + 0xAB20u)
#define Vars_C1_get_instrument_planes(b) rd_u32(Vars_C1_at_instrument_planes(b))
#define Vars_C1_set_instrument_planes(b, ...) wr_u32(Vars_C1_at_instrument_planes(b), __VA_ARGS__)
#define Vars_C1_at_panel_mask(b) ((gaddr)(b) + 0xAB34u)
#define Vars_C1_get_panel_mask(b) rd_u32(Vars_C1_at_panel_mask(b))
#define Vars_C1_set_panel_mask(b, ...) wr_u32(Vars_C1_at_panel_mask(b), __VA_ARGS__)
#define Vars_C1_at_frame_object(b) ((gaddr)(b) + 0xAB38u)
#define Vars_C1_get_frame_object(b) rd_u32(Vars_C1_at_frame_object(b))
#define Vars_C1_set_frame_object(b, ...) wr_u32(Vars_C1_at_frame_object(b), __VA_ARGS__)
#define Vars_C1_at_frame_header(b) ((gaddr)(b) + 0xAB3Cu)
#define Vars_C1_get_frame_header(b) rd_u16(Vars_C1_at_frame_header(b))
#define Vars_C1_set_frame_header(b, ...) wr_u16(Vars_C1_at_frame_header(b), __VA_ARGS__)
#define Vars_C1_at_frame_header_02(b) ((gaddr)(b) + 0xAB3Eu)
#define Vars_C1_get_frame_header_02(b) rd_u16(Vars_C1_at_frame_header_02(b))
#define Vars_C1_set_frame_header_02(b, ...) wr_u16(Vars_C1_at_frame_header_02(b), __VA_ARGS__)
#define Vars_C1_at_frame_planes(b) ((gaddr)(b) + 0xAB50u)
#define Vars_C1_get_frame_planes(b) rd_u32(Vars_C1_at_frame_planes(b))
#define Vars_C1_set_frame_planes(b, ...) wr_u32(Vars_C1_at_frame_planes(b), __VA_ARGS__)
#define Vars_C1_at_panel_workspace(b) ((gaddr)(b) + 0xAB60u)
#define Vars_C1_get_panel_workspace(b) rd_u32(Vars_C1_at_panel_workspace(b))
#define Vars_C1_set_panel_workspace(b, ...) wr_u32(Vars_C1_at_panel_workspace(b), __VA_ARGS__)
#define Vars_C1_at_panel_subimages(b) ((gaddr)(b) + 0xAB64u)
#define Vars_C1_get_panel_subimages(b) rd_u32(Vars_C1_at_panel_subimages(b))
#define Vars_C1_set_panel_subimages(b, ...) wr_u32(Vars_C1_at_panel_subimages(b), __VA_ARGS__)
#define Vars_C1_at_mode_table(b) ((gaddr)(b) + 0xAB74u)
#define Vars_C1_get_mode_table(b) rd_u32(Vars_C1_at_mode_table(b))
#define Vars_C1_set_mode_table(b, ...) wr_u32(Vars_C1_at_mode_table(b), __VA_ARGS__)
#define Vars_C1_at_expected_length(b) ((gaddr)(b) + 0xAB82u)
#define Vars_C1_get_expected_length(b) rd_s16(Vars_C1_at_expected_length(b))
#define Vars_C1_set_expected_length(b, ...) wr_s16(Vars_C1_at_expected_length(b), __VA_ARGS__)
#define Vars_C1_at_menu_time_request_08(b) ((gaddr)(b) + 0xAB8Cu)
#define Vars_C1_get_menu_time_request_08(b) rd_u8(Vars_C1_at_menu_time_request_08(b))
#define Vars_C1_set_menu_time_request_08(b, ...) wr_u8(Vars_C1_at_menu_time_request_08(b), __VA_ARGS__)
#define Vars_C1_at_menu_time_request_1c(b) ((gaddr)(b) + 0xABA0u)
#define Vars_C1_get_menu_time_request_1c(b) rd_u16(Vars_C1_at_menu_time_request_1c(b))
#define Vars_C1_set_menu_time_request_1c(b, ...) wr_u16(Vars_C1_at_menu_time_request_1c(b), __VA_ARGS__)
#define Vars_C1_at_menu_time_request_20(b) ((gaddr)(b) + 0xABA4u)
#define Vars_C1_get_menu_time_request_20(b) rd_u32(Vars_C1_at_menu_time_request_20(b))
#define Vars_C1_set_menu_time_request_20(b, ...) wr_u32(Vars_C1_at_menu_time_request_20(b), __VA_ARGS__)
#define Vars_C1_at_menu_time_request_24(b) ((gaddr)(b) + 0xABA8u)
#define Vars_C1_get_menu_time_request_24(b) rd_u32(Vars_C1_at_menu_time_request_24(b))
#define Vars_C1_set_menu_time_request_24(b, ...) wr_u32(Vars_C1_at_menu_time_request_24(b), __VA_ARGS__)
#define Vars_C1_at_keyboard_input_descriptor(b) ((gaddr)(b) + 0xABACu)
#define Vars_C1_get_keyboard_input_descriptor(b) rd_u32(Vars_C1_at_keyboard_input_descriptor(b))
#define Vars_C1_set_keyboard_input_descriptor(b, ...) wr_u32(Vars_C1_at_keyboard_input_descriptor(b), __VA_ARGS__)
#define Vars_C1_at_raw_key_word(b) ((gaddr)(b) + 0xABC8u)
#define Vars_C1_get_raw_key_word(b) rd_u16(Vars_C1_at_raw_key_word(b))
#define Vars_C1_set_raw_key_word(b, ...) wr_u16(Vars_C1_at_raw_key_word(b), __VA_ARGS__)
#define Vars_C1_at_external_input_descriptor(b) ((gaddr)(b) + 0xABCAu)
#define Vars_C1_get_external_input_descriptor(b) rd_u32(Vars_C1_at_external_input_descriptor(b))
#define Vars_C1_set_external_input_descriptor(b, ...) wr_u32(Vars_C1_at_external_input_descriptor(b), __VA_ARGS__)
#define Vars_C1_at_external_input_release_handle(b) ((gaddr)(b) + 0xABCEu)
#define Vars_C1_get_external_input_release_handle(b) rd_u32(Vars_C1_at_external_input_release_handle(b))
#define Vars_C1_set_external_input_release_handle(b, ...) wr_u32(Vars_C1_at_external_input_release_handle(b), __VA_ARGS__)
#define Vars_C1_at_gameport_buffer(b) ((gaddr)(b) + 0xABE8u)
#define Vars_C1_get_gameport_buffer(b) rd_u32(Vars_C1_at_gameport_buffer(b))
#define Vars_C1_set_gameport_buffer(b, ...) wr_u32(Vars_C1_at_gameport_buffer(b), __VA_ARGS__)
#define Vars_C1_at_external_input_handle(b) ((gaddr)(b) + 0xABECu)
#define Vars_C1_get_external_input_handle(b) rd_u32(Vars_C1_at_external_input_handle(b))
#define Vars_C1_set_external_input_handle(b, ...) wr_u32(Vars_C1_at_external_input_handle(b), __VA_ARGS__)
#define Vars_C1_at_counter_x(b) ((gaddr)(b) + 0xAC06u)
#define Vars_C1_get_counter_x(b) rd_u16(Vars_C1_at_counter_x(b))
#define Vars_C1_set_counter_x(b, ...) wr_u16(Vars_C1_at_counter_x(b), __VA_ARGS__)
#define Vars_C1_at_counter_y(b) ((gaddr)(b) + 0xAC08u)
#define Vars_C1_get_counter_y(b) rd_u16(Vars_C1_at_counter_y(b))
#define Vars_C1_set_counter_y(b, ...) wr_u16(Vars_C1_at_counter_y(b), __VA_ARGS__)
#define Vars_C1_at_view_span_offsets(b) ((gaddr)(b) + 0xBAD4u)
#define Vars_C1_get_view_span_offsets(b) rd_s8(Vars_C1_at_view_span_offsets(b))
#define Vars_C1_set_view_span_offsets(b, ...) wr_u8(Vars_C1_at_view_span_offsets(b), __VA_ARGS__)
#define Vars_C1_at_grid_adjust_words(b) ((gaddr)(b) + 0xD7E2u)
#define Vars_C1_get_grid_adjust_words(b) rd_s16(Vars_C1_at_grid_adjust_words(b))
#define Vars_C1_set_grid_adjust_words(b, ...) wr_s16(Vars_C1_at_grid_adjust_words(b), __VA_ARGS__)
#define Vars_C1_at_grid_adjust_bytes(b) ((gaddr)(b) + 0xD8D6u)
#define Vars_C1_get_grid_adjust_bytes(b) rd_u8(Vars_C1_at_grid_adjust_bytes(b))
#define Vars_C1_set_grid_adjust_bytes(b, ...) wr_u8(Vars_C1_at_grid_adjust_bytes(b), __VA_ARGS__)
#define Vars_C1_at_magnitude_table(b) ((gaddr)(b) + 0xD9D8u)
#define Vars_C1_get_magnitude_table(b) rd_u16(Vars_C1_at_magnitude_table(b))
#define Vars_C1_set_magnitude_table(b, ...) wr_u16(Vars_C1_at_magnitude_table(b), __VA_ARGS__)
#define Vars_C1_at_shift_table(b) ((gaddr)(b) + 0xDF46u)
#define Vars_C1_get_shift_table(b) rd_s8(Vars_C1_at_shift_table(b))
#define Vars_C1_set_shift_table(b, ...) wr_u8(Vars_C1_at_shift_table(b), __VA_ARGS__)
#define Vars_C1_at_cache_thresholds(b) ((gaddr)(b) + 0xE11Eu)
#define Vars_C1_get_cache_thresholds(b) rd_s16(Vars_C1_at_cache_thresholds(b))
#define Vars_C1_set_cache_thresholds(b, ...) wr_s16(Vars_C1_at_cache_thresholds(b), __VA_ARGS__)

/* Game variables in the 64 KB page at $C20000, one field per address the code reads or writes. */
#define Vars_C2_base 0xC20000u
typedef struct GAME_PACKED Vars_C2 {
    uint8_t unknown_00[8264];
    uint32_t scene_pointer_table; /* +2048: scene pointer triplets, $C22048-$C22C74 */
    uint8_t unknown_204C[56];
    uint32_t scene_pointer_table_3c; /* +2084 */
    uint8_t unknown_2088[256];
    uint32_t scene_pointers; /* +2188: long[5]: the scene's pointers, copied from that table */
    uint32_t scene_pointers_04; /* +218C */
    uint8_t unknown_2190[8];
    uint32_t scene_pointers_10; /* +2198 */
    uint8_t unknown_219C[60];
    uint32_t scene_pointers_50; /* +21D8 */
    uint8_t unknown_21DC[3992];
    int16_t var_C23174; /* +3174 */
    uint8_t unknown_3176[7864];
    uint16_t month_names_226; /* +502E */
    uint8_t unknown_5030[579];
    uint8_t var_C25273; /* +5273 */
    uint8_t unknown_5274[10928];
    int8_t var_C27D24; /* +7D24 */
    uint8_t unknown_7D25[2475];
    int16_t var_C286D0; /* +86D0 */
    uint8_t unknown_86D2[3854];
    int16_t view_parameter_table; /* +95E0: word offsets to five-word view parameter sets ($C28800) */
    uint8_t unknown_95E2[318];
    union GAME_PACKED {
        uint32_t zone_areas;
        int16_t zone_areas_word;
    } u9720; /* +9720 */
    uint8_t unknown_9724[8];
    uint32_t zone_areas_0c; /* +972C */
    uint8_t unknown_9730[162];
    union GAME_PACKED {
        int16_t scene_dispatch_table; /* +97D2: mode/variant stream-offset table ($C28760) */
        uint8_t scene_dispatch_table_byte; /* +97D2: mode/variant stream-offset table ($C28760) */
    } u97D2; /* +97D2 */
    uint8_t unknown_97D4[14058];
    uint32_t shape_point_lists; /* +CEBE */
    uint8_t unknown_CEC2[380];
    uint16_t shape_point_sets; /* +D03E */
    uint8_t unknown_D040[3714];
    int16_t matrix_depth_scale_table; /* +DEC2: word scale table selected by $C2DD4E */
    uint8_t unknown_DEC4[5246];
    uint16_t var_C2F342; /* +F342 */
    uint8_t unknown_F344[70];
    uint16_t var_C2F38A; /* +F38A */
    uint8_t unknown_F38C[986];
    uint16_t pixel_masks; /* +F766: word[16]: one pixel at x & 15 */
} Vars_C2;
GAME_RECORD_SIZE(Vars_C2, 0xF768);
GAME_FIELD_AT(Vars_C2, scene_pointer_table, scene_pointer_table, 0x2048);
GAME_FIELD_AT(Vars_C2, scene_pointer_table_3c, scene_pointer_table_3c, 0x2084);
GAME_FIELD_AT(Vars_C2, scene_pointers, scene_pointers, 0x2188);
GAME_FIELD_AT(Vars_C2, scene_pointers_04, scene_pointers_04, 0x218C);
GAME_FIELD_AT(Vars_C2, scene_pointers_10, scene_pointers_10, 0x2198);
GAME_FIELD_AT(Vars_C2, scene_pointers_50, scene_pointers_50, 0x21D8);
GAME_FIELD_AT(Vars_C2, var_C23174, var_C23174, 0x3174);
GAME_FIELD_AT(Vars_C2, month_names_226, month_names_226, 0x502E);
GAME_FIELD_AT(Vars_C2, var_C25273, var_C25273, 0x5273);
GAME_FIELD_AT(Vars_C2, var_C27D24, var_C27D24, 0x7D24);
GAME_FIELD_AT(Vars_C2, var_C286D0, var_C286D0, 0x86D0);
GAME_FIELD_AT(Vars_C2, view_parameter_table, view_parameter_table, 0x95E0);
GAME_FIELD_AT(Vars_C2, zone_areas, u9720.zone_areas, 0x9720);
GAME_FIELD_AT(Vars_C2, zone_areas_word, u9720.zone_areas_word, 0x9720);
GAME_FIELD_AT(Vars_C2, zone_areas_0c, zone_areas_0c, 0x972C);
GAME_FIELD_AT(Vars_C2, scene_dispatch_table, u97D2.scene_dispatch_table, 0x97D2);
GAME_FIELD_AT(Vars_C2, scene_dispatch_table_byte, u97D2.scene_dispatch_table_byte, 0x97D2);
GAME_FIELD_AT(Vars_C2, shape_point_lists, shape_point_lists, 0xCEBE);
GAME_FIELD_AT(Vars_C2, shape_point_sets, shape_point_sets, 0xD03E);
GAME_FIELD_AT(Vars_C2, matrix_depth_scale_table, matrix_depth_scale_table, 0xDEC2);
GAME_FIELD_AT(Vars_C2, var_C2F342, var_C2F342, 0xF342);
GAME_FIELD_AT(Vars_C2, var_C2F38A, var_C2F38A, 0xF38A);
GAME_FIELD_AT(Vars_C2, pixel_masks, pixel_masks, 0xF766);
#define Vars_C2_at_scene_pointer_table(b) ((gaddr)(b) + 0x2048u)
#define Vars_C2_get_scene_pointer_table(b) rd_u32(Vars_C2_at_scene_pointer_table(b))
#define Vars_C2_set_scene_pointer_table(b, ...) wr_u32(Vars_C2_at_scene_pointer_table(b), __VA_ARGS__)
#define Vars_C2_at_scene_pointer_table_3c(b) ((gaddr)(b) + 0x2084u)
#define Vars_C2_get_scene_pointer_table_3c(b) rd_u32(Vars_C2_at_scene_pointer_table_3c(b))
#define Vars_C2_set_scene_pointer_table_3c(b, ...) wr_u32(Vars_C2_at_scene_pointer_table_3c(b), __VA_ARGS__)
#define Vars_C2_at_scene_pointers(b) ((gaddr)(b) + 0x2188u)
#define Vars_C2_get_scene_pointers(b) rd_u32(Vars_C2_at_scene_pointers(b))
#define Vars_C2_set_scene_pointers(b, ...) wr_u32(Vars_C2_at_scene_pointers(b), __VA_ARGS__)
#define Vars_C2_at_scene_pointers_04(b) ((gaddr)(b) + 0x218Cu)
#define Vars_C2_get_scene_pointers_04(b) rd_u32(Vars_C2_at_scene_pointers_04(b))
#define Vars_C2_set_scene_pointers_04(b, ...) wr_u32(Vars_C2_at_scene_pointers_04(b), __VA_ARGS__)
#define Vars_C2_at_scene_pointers_10(b) ((gaddr)(b) + 0x2198u)
#define Vars_C2_get_scene_pointers_10(b) rd_u32(Vars_C2_at_scene_pointers_10(b))
#define Vars_C2_set_scene_pointers_10(b, ...) wr_u32(Vars_C2_at_scene_pointers_10(b), __VA_ARGS__)
#define Vars_C2_at_scene_pointers_50(b) ((gaddr)(b) + 0x21D8u)
#define Vars_C2_get_scene_pointers_50(b) rd_u32(Vars_C2_at_scene_pointers_50(b))
#define Vars_C2_set_scene_pointers_50(b, ...) wr_u32(Vars_C2_at_scene_pointers_50(b), __VA_ARGS__)
#define Vars_C2_at_var_C23174(b) ((gaddr)(b) + 0x3174u)
#define Vars_C2_get_var_C23174(b) rd_s16(Vars_C2_at_var_C23174(b))
#define Vars_C2_set_var_C23174(b, ...) wr_s16(Vars_C2_at_var_C23174(b), __VA_ARGS__)
#define Vars_C2_at_month_names_226(b) ((gaddr)(b) + 0x502Eu)
#define Vars_C2_get_month_names_226(b) rd_u16(Vars_C2_at_month_names_226(b))
#define Vars_C2_set_month_names_226(b, ...) wr_u16(Vars_C2_at_month_names_226(b), __VA_ARGS__)
#define Vars_C2_at_var_C25273(b) ((gaddr)(b) + 0x5273u)
#define Vars_C2_get_var_C25273(b) rd_u8(Vars_C2_at_var_C25273(b))
#define Vars_C2_set_var_C25273(b, ...) wr_u8(Vars_C2_at_var_C25273(b), __VA_ARGS__)
#define Vars_C2_at_var_C27D24(b) ((gaddr)(b) + 0x7D24u)
#define Vars_C2_get_var_C27D24(b) rd_s8(Vars_C2_at_var_C27D24(b))
#define Vars_C2_set_var_C27D24(b, ...) wr_u8(Vars_C2_at_var_C27D24(b), __VA_ARGS__)
#define Vars_C2_at_var_C286D0(b) ((gaddr)(b) + 0x86D0u)
#define Vars_C2_get_var_C286D0(b) rd_s16(Vars_C2_at_var_C286D0(b))
#define Vars_C2_set_var_C286D0(b, ...) wr_s16(Vars_C2_at_var_C286D0(b), __VA_ARGS__)
#define Vars_C2_at_view_parameter_table(b) ((gaddr)(b) + 0x95E0u)
#define Vars_C2_get_view_parameter_table(b) rd_s16(Vars_C2_at_view_parameter_table(b))
#define Vars_C2_set_view_parameter_table(b, ...) wr_s16(Vars_C2_at_view_parameter_table(b), __VA_ARGS__)
#define Vars_C2_at_zone_areas(b) ((gaddr)(b) + 0x9720u)
#define Vars_C2_get_zone_areas(b) rd_u32(Vars_C2_at_zone_areas(b))
#define Vars_C2_set_zone_areas(b, ...) wr_u32(Vars_C2_at_zone_areas(b), __VA_ARGS__)
#define Vars_C2_at_zone_areas_word(b) ((gaddr)(b) + 0x9720u)
#define Vars_C2_get_zone_areas_word(b) rd_s16(Vars_C2_at_zone_areas_word(b))
#define Vars_C2_set_zone_areas_word(b, ...) wr_s16(Vars_C2_at_zone_areas_word(b), __VA_ARGS__)
#define Vars_C2_at_zone_areas_0c(b) ((gaddr)(b) + 0x972Cu)
#define Vars_C2_get_zone_areas_0c(b) rd_u32(Vars_C2_at_zone_areas_0c(b))
#define Vars_C2_set_zone_areas_0c(b, ...) wr_u32(Vars_C2_at_zone_areas_0c(b), __VA_ARGS__)
#define Vars_C2_at_scene_dispatch_table(b) ((gaddr)(b) + 0x97D2u)
#define Vars_C2_get_scene_dispatch_table(b) rd_s16(Vars_C2_at_scene_dispatch_table(b))
#define Vars_C2_set_scene_dispatch_table(b, ...) wr_s16(Vars_C2_at_scene_dispatch_table(b), __VA_ARGS__)
#define Vars_C2_at_scene_dispatch_table_byte(b) ((gaddr)(b) + 0x97D2u)
#define Vars_C2_get_scene_dispatch_table_byte(b) rd_u8(Vars_C2_at_scene_dispatch_table_byte(b))
#define Vars_C2_set_scene_dispatch_table_byte(b, ...) wr_u8(Vars_C2_at_scene_dispatch_table_byte(b), __VA_ARGS__)
#define Vars_C2_at_shape_point_lists(b) ((gaddr)(b) + 0xCEBEu)
#define Vars_C2_get_shape_point_lists(b) rd_u32(Vars_C2_at_shape_point_lists(b))
#define Vars_C2_set_shape_point_lists(b, ...) wr_u32(Vars_C2_at_shape_point_lists(b), __VA_ARGS__)
#define Vars_C2_at_shape_point_sets(b) ((gaddr)(b) + 0xD03Eu)
#define Vars_C2_get_shape_point_sets(b) rd_u16(Vars_C2_at_shape_point_sets(b))
#define Vars_C2_set_shape_point_sets(b, ...) wr_u16(Vars_C2_at_shape_point_sets(b), __VA_ARGS__)
#define Vars_C2_at_matrix_depth_scale_table(b) ((gaddr)(b) + 0xDEC2u)
#define Vars_C2_get_matrix_depth_scale_table(b) rd_s16(Vars_C2_at_matrix_depth_scale_table(b))
#define Vars_C2_set_matrix_depth_scale_table(b, ...) wr_s16(Vars_C2_at_matrix_depth_scale_table(b), __VA_ARGS__)
#define Vars_C2_at_var_C2F342(b) ((gaddr)(b) + 0xF342u)
#define Vars_C2_get_var_C2F342(b) rd_u16(Vars_C2_at_var_C2F342(b))
#define Vars_C2_set_var_C2F342(b, ...) wr_u16(Vars_C2_at_var_C2F342(b), __VA_ARGS__)
#define Vars_C2_at_var_C2F38A(b) ((gaddr)(b) + 0xF38Au)
#define Vars_C2_get_var_C2F38A(b) rd_u16(Vars_C2_at_var_C2F38A(b))
#define Vars_C2_set_var_C2F38A(b, ...) wr_u16(Vars_C2_at_var_C2F38A(b), __VA_ARGS__)
#define Vars_C2_at_pixel_masks(b) ((gaddr)(b) + 0xF766u)
#define Vars_C2_get_pixel_masks(b) rd_u16(Vars_C2_at_pixel_masks(b))
#define Vars_C2_set_pixel_masks(b, ...) wr_u16(Vars_C2_at_pixel_masks(b), __VA_ARGS__)

/* Game variables in the 64 KB page at $C30000, one field per address the code reads or writes. */
#define Vars_C3_base 0xC30000u
typedef struct GAME_PACKED Vars_C3 {
    uint8_t unknown_00[1874];
    uint32_t frame_plane_images; /* +752 */
    uint8_t unknown_756[588];
    uint32_t panel_image; /* +9A2 */
    uint8_t unknown_9A6[892];
    uint32_t mode_masks; /* +D22 */
    uint8_t unknown_D26[9384];
    uint8_t key_table; /* +31CE: byte[128]: raw key -> translated */
    uint8_t unknown_31CF[5009];
    uint16_t hud_frame_points; /* +4560 */
    uint16_t hud_frame_points_02; /* +4562 */
    uint8_t unknown_4564[2];
    uint16_t hud_frame_points_06; /* +4566 */
    uint8_t unknown_4568[8];
    uint16_t hud_frame_points_10; /* +4570 */
    uint8_t unknown_4572[6];
    uint16_t hud_frame_colours; /* +4578 */
    uint8_t unknown_457A[37154];
    int16_t matrix_side_zero_targets_0c; /* +D69C */
    uint8_t unknown_D69E[242];
    int16_t small_glyphs; /* +D790: word offsets from here, per character from ' ' */
    uint8_t unknown_D792[878];
    int16_t arctan_table; /* +DB00: word[257]: atan(i / 256) in tenths of a degree */
    uint8_t unknown_DB02[656];
    int16_t matrix_angle_table_fine; /* +DD92: signed angle lookup in $C2DEE0 */
    uint8_t unknown_DD94[2132];
    int16_t sine_table; /* +E5E8: word[901]: sin(i/10 degree), 2.14 ($C2E6DA) */
    uint8_t unknown_E5EA[2044];
    int16_t menu_selector_directory; /* +EDE6: signed relative words in C24FA4 */
    uint8_t unknown_EDE8[493];
    uint8_t challenge_text; /* +EFD5 */
    uint8_t unknown_EFD6[535];
    uint8_t challenge_text_218; /* +F1ED */
    uint8_t unknown_F1EE[3004];
    uint8_t date_line_14; /* +FDAA */
} Vars_C3;
GAME_RECORD_SIZE(Vars_C3, 0xFDAB);
GAME_FIELD_AT(Vars_C3, frame_plane_images, frame_plane_images, 0x752);
GAME_FIELD_AT(Vars_C3, panel_image, panel_image, 0x9A2);
GAME_FIELD_AT(Vars_C3, mode_masks, mode_masks, 0xD22);
GAME_FIELD_AT(Vars_C3, key_table, key_table, 0x31CE);
GAME_FIELD_AT(Vars_C3, hud_frame_points, hud_frame_points, 0x4560);
GAME_FIELD_AT(Vars_C3, hud_frame_points_02, hud_frame_points_02, 0x4562);
GAME_FIELD_AT(Vars_C3, hud_frame_points_06, hud_frame_points_06, 0x4566);
GAME_FIELD_AT(Vars_C3, hud_frame_points_10, hud_frame_points_10, 0x4570);
GAME_FIELD_AT(Vars_C3, hud_frame_colours, hud_frame_colours, 0x4578);
GAME_FIELD_AT(Vars_C3, matrix_side_zero_targets_0c, matrix_side_zero_targets_0c, 0xD69C);
GAME_FIELD_AT(Vars_C3, small_glyphs, small_glyphs, 0xD790);
GAME_FIELD_AT(Vars_C3, arctan_table, arctan_table, 0xDB00);
GAME_FIELD_AT(Vars_C3, matrix_angle_table_fine, matrix_angle_table_fine, 0xDD92);
GAME_FIELD_AT(Vars_C3, sine_table, sine_table, 0xE5E8);
GAME_FIELD_AT(Vars_C3, menu_selector_directory, menu_selector_directory, 0xEDE6);
GAME_FIELD_AT(Vars_C3, challenge_text, challenge_text, 0xEFD5);
GAME_FIELD_AT(Vars_C3, challenge_text_218, challenge_text_218, 0xF1ED);
GAME_FIELD_AT(Vars_C3, date_line_14, date_line_14, 0xFDAA);
#define Vars_C3_at_frame_plane_images(b) ((gaddr)(b) + 0x752u)
#define Vars_C3_get_frame_plane_images(b) rd_u32(Vars_C3_at_frame_plane_images(b))
#define Vars_C3_set_frame_plane_images(b, ...) wr_u32(Vars_C3_at_frame_plane_images(b), __VA_ARGS__)
#define Vars_C3_at_panel_image(b) ((gaddr)(b) + 0x9A2u)
#define Vars_C3_get_panel_image(b) rd_u32(Vars_C3_at_panel_image(b))
#define Vars_C3_set_panel_image(b, ...) wr_u32(Vars_C3_at_panel_image(b), __VA_ARGS__)
#define Vars_C3_at_mode_masks(b) ((gaddr)(b) + 0xD22u)
#define Vars_C3_get_mode_masks(b) rd_u32(Vars_C3_at_mode_masks(b))
#define Vars_C3_set_mode_masks(b, ...) wr_u32(Vars_C3_at_mode_masks(b), __VA_ARGS__)
#define Vars_C3_at_key_table(b) ((gaddr)(b) + 0x31CEu)
#define Vars_C3_get_key_table(b) rd_u8(Vars_C3_at_key_table(b))
#define Vars_C3_set_key_table(b, ...) wr_u8(Vars_C3_at_key_table(b), __VA_ARGS__)
#define Vars_C3_at_hud_frame_points(b) ((gaddr)(b) + 0x4560u)
#define Vars_C3_get_hud_frame_points(b) rd_u16(Vars_C3_at_hud_frame_points(b))
#define Vars_C3_set_hud_frame_points(b, ...) wr_u16(Vars_C3_at_hud_frame_points(b), __VA_ARGS__)
#define Vars_C3_at_hud_frame_points_02(b) ((gaddr)(b) + 0x4562u)
#define Vars_C3_get_hud_frame_points_02(b) rd_u16(Vars_C3_at_hud_frame_points_02(b))
#define Vars_C3_set_hud_frame_points_02(b, ...) wr_u16(Vars_C3_at_hud_frame_points_02(b), __VA_ARGS__)
#define Vars_C3_at_hud_frame_points_06(b) ((gaddr)(b) + 0x4566u)
#define Vars_C3_get_hud_frame_points_06(b) rd_u16(Vars_C3_at_hud_frame_points_06(b))
#define Vars_C3_set_hud_frame_points_06(b, ...) wr_u16(Vars_C3_at_hud_frame_points_06(b), __VA_ARGS__)
#define Vars_C3_at_hud_frame_points_10(b) ((gaddr)(b) + 0x4570u)
#define Vars_C3_get_hud_frame_points_10(b) rd_u16(Vars_C3_at_hud_frame_points_10(b))
#define Vars_C3_set_hud_frame_points_10(b, ...) wr_u16(Vars_C3_at_hud_frame_points_10(b), __VA_ARGS__)
#define Vars_C3_at_hud_frame_colours(b) ((gaddr)(b) + 0x4578u)
#define Vars_C3_get_hud_frame_colours(b) rd_u16(Vars_C3_at_hud_frame_colours(b))
#define Vars_C3_set_hud_frame_colours(b, ...) wr_u16(Vars_C3_at_hud_frame_colours(b), __VA_ARGS__)
#define Vars_C3_at_matrix_side_zero_targets_0c(b) ((gaddr)(b) + 0xD69Cu)
#define Vars_C3_get_matrix_side_zero_targets_0c(b) rd_s16(Vars_C3_at_matrix_side_zero_targets_0c(b))
#define Vars_C3_set_matrix_side_zero_targets_0c(b, ...) wr_s16(Vars_C3_at_matrix_side_zero_targets_0c(b), __VA_ARGS__)
#define Vars_C3_at_small_glyphs(b) ((gaddr)(b) + 0xD790u)
#define Vars_C3_get_small_glyphs(b) rd_s16(Vars_C3_at_small_glyphs(b))
#define Vars_C3_set_small_glyphs(b, ...) wr_s16(Vars_C3_at_small_glyphs(b), __VA_ARGS__)
#define Vars_C3_at_arctan_table(b) ((gaddr)(b) + 0xDB00u)
#define Vars_C3_get_arctan_table(b) rd_s16(Vars_C3_at_arctan_table(b))
#define Vars_C3_set_arctan_table(b, ...) wr_s16(Vars_C3_at_arctan_table(b), __VA_ARGS__)
#define Vars_C3_at_matrix_angle_table_fine(b) ((gaddr)(b) + 0xDD92u)
#define Vars_C3_get_matrix_angle_table_fine(b) rd_s16(Vars_C3_at_matrix_angle_table_fine(b))
#define Vars_C3_set_matrix_angle_table_fine(b, ...) wr_s16(Vars_C3_at_matrix_angle_table_fine(b), __VA_ARGS__)
#define Vars_C3_at_sine_table(b) ((gaddr)(b) + 0xE5E8u)
#define Vars_C3_get_sine_table(b) rd_s16(Vars_C3_at_sine_table(b))
#define Vars_C3_set_sine_table(b, ...) wr_s16(Vars_C3_at_sine_table(b), __VA_ARGS__)
#define Vars_C3_at_menu_selector_directory(b) ((gaddr)(b) + 0xEDE6u)
#define Vars_C3_get_menu_selector_directory(b) rd_s16(Vars_C3_at_menu_selector_directory(b))
#define Vars_C3_set_menu_selector_directory(b, ...) wr_s16(Vars_C3_at_menu_selector_directory(b), __VA_ARGS__)
#define Vars_C3_at_challenge_text(b) ((gaddr)(b) + 0xEFD5u)
#define Vars_C3_get_challenge_text(b) rd_u8(Vars_C3_at_challenge_text(b))
#define Vars_C3_set_challenge_text(b, ...) wr_u8(Vars_C3_at_challenge_text(b), __VA_ARGS__)
#define Vars_C3_at_challenge_text_218(b) ((gaddr)(b) + 0xF1EDu)
#define Vars_C3_get_challenge_text_218(b) rd_u8(Vars_C3_at_challenge_text_218(b))
#define Vars_C3_set_challenge_text_218(b, ...) wr_u8(Vars_C3_at_challenge_text_218(b), __VA_ARGS__)
#define Vars_C3_at_date_line_14(b) ((gaddr)(b) + 0xFDAAu)
#define Vars_C3_get_date_line_14(b) rd_u8(Vars_C3_at_date_line_14(b))
#define Vars_C3_set_date_line_14(b, ...) wr_u8(Vars_C3_at_date_line_14(b), __VA_ARGS__)

/* Game variables in the 64 KB page at $C40000, one field per address the code reads or writes. */
#define Vars_C4_base 0xC40000u
typedef struct GAME_PACKED Vars_C4 {
    uint8_t unknown_00[4400];
    int8_t depth_table; /* +1130 */
    uint8_t unknown_1131[6353];
    int16_t scene_pose_table; /* +2A02: 16-byte scene pose entries ($C093A2) */
    uint8_t unknown_2A04[1128];
    int16_t fa18_map_packet_packet_runtime_base_1c4; /* +2E6C */
    uint8_t unknown_2E6E[10218];
    uint32_t var_C45658; /* +5658 */
    int32_t fixed_altitude; /* +565C: long: the altitude shown while FIXED_READOUTS is set */
    uint32_t long_table; /* +5660: long: address of a 16-long table */
    uint32_t context_map_middle_cache; /* +5664 */
    uint32_t master_volume_target; /* +5668: long: level the master volume fades toward ($C24FE8) */
    uint16_t draw_page; /* +566C: word: nonzero when page 1 is the draw page */
    uint32_t page0_plane_table; /* +566E: long[4] per page, page 1 follows */
    uint8_t unknown_5672[68];
    uint32_t page_plane_table; /* +56B6: long: address of the draw page's plane-pointer table */
    uint32_t page_pointer_table; /* +56BA: long: address of the draw page's second table ($C2F558) */
    uint32_t render_buffers_a; /* +56BE: long[5]: work buffers, the fifth optional */
    uint8_t unknown_56C2[12];
    uint32_t render_buffers_a_10; /* +56CE */
    uint32_t render_buffers_b; /* +56D2: long[5]: work buffers */
    uint8_t unknown_56D6[12];
    uint32_t poly_mask_plane; /* +56E2: long: row 0 of the one-plane mask buffer ($C305AA) */
    union GAME_PACKED {
        uint32_t line_style; /* +56E6: long: $C456E6-$C456E9 (planes, colour) */
        struct GAME_PACKED {
            union GAME_PACKED {
                uint16_t line_style_word; /* +56E6: long: $C456E6-$C456E9 (planes, colour) */
                struct GAME_PACKED {
                    uint8_t unknown_56E6[1];
                    uint8_t line_planes; /* +56E7: byte: planes a line is drawn into (bit n: table entry 3-n) */
                } s56E6;
            } u56E6;
            union GAME_PACKED {
                uint16_t line_colour; /* +56E8: word: line colour in the low byte; negative: CURRENT_COLOUR */
                struct GAME_PACKED {
                    uint8_t unknown_56E8[1];
                    uint8_t line_colour_01;
                } s56E8;
            } u56E8;
        } s56E6;
    } u56E6; /* +56E6 */
    union GAME_PACKED {
        uint32_t poly_complement; /* +56EA: word: bit n complements plane entry 3 - n (with LINE_COLOUR) */
        struct GAME_PACKED {
            union GAME_PACKED {
                uint16_t poly_complement_word; /* +56EA: word: bit n complements plane entry 3 - n (with LINE_COLOUR) */
                struct GAME_PACKED {
                    uint8_t unknown_56EA[1];
                    uint8_t point_xor_planes; /* +56EB: byte: planes toggled instead of drawn (LINE_COLOUR >= 0) */
                } s56EA;
            } u56EA;
            uint16_t poly_mask_blit; /* +56EC: word: nonzero: blit the mask between planes instead */
        } s56EA;
    } u56EA; /* +56EA */
    int32_t work_x; /* +56EE */
    uint16_t work_y; /* +56F2 */
    uint8_t unknown_56F4[2];
    int32_t work_z; /* +56F6 */
    uint32_t reference_18; /* +56FA: long: compared with record field +$18 */
    uint8_t unknown_56FE[4];
    uint32_t message_live_cursor_04; /* +5702 */
    uint32_t message_live_cursor_08; /* +5706 */
    uint8_t unknown_570A[12];
    uint32_t postflight_vector_current; /* +5716: three longs: last postflight transformed record vector */
    uint32_t postflight_vector_current_04; /* +571A */
    uint32_t postflight_vector_current_08; /* +571E */
    uint32_t postflight_vector_previous; /* +5722: three longs: vector before POSTFLIGHT_VECTOR_CURRENT */
    uint32_t postflight_vector_previous_04; /* +5726 */
    uint32_t postflight_vector_previous_08; /* +572A */
    uint8_t unknown_572E[12];
    uint32_t post_input_record_list; /* +573A: long: signed-word-terminated 10-byte entries scanned by $C25070 */
    uint32_t message_timer; /* +573E: long */
    uint8_t unknown_5742[2];
    uint16_t message_delay; /* +5744 */
    uint8_t unknown_5746[4];
    union GAME_PACKED {
        uint32_t message_queue; /* +574A: words: queued message codes */
        struct GAME_PACKED {
            uint16_t message_queue_word; /* +574A: words: queued message codes */
            uint16_t message_queue_02;
        } s574A;
    } u574A; /* +574A */
    uint8_t unknown_574E[36];
    uint16_t message_queue_28; /* +5772 */
    uint16_t input_ticks; /* +5774 */
    uint8_t unknown_5776[2];
    uint16_t control_accumulator_y; /* +5778: word: cleared by $C1B602 */
    uint8_t unknown_577A[2];
    uint16_t control_accumulator_companion; /* +577C: word: cleared by $C1B602 */
    uint16_t input_state_word; /* +577E */
    uint16_t input_state_mirror; /* +5780 */
    int16_t scene_dispatch_gate; /* +5782: word: cleared at scene dispatch entry ($C28734) */
    uint8_t record_updates_on; /* +5784: byte */
    uint8_t context_select; /* +5785: byte: dispatcher context (memory map) */
    uint8_t attitude_latch; /* +5786: byte: set while angle A is in (60, 315) degrees */
    uint8_t command_mode_gate; /* +5787 */
    uint8_t context_aux; /* +5788: byte */
    uint8_t unknown_5789[1];
    uint8_t record_view_flag; /* +578A: byte: selected viewer +$16 bit 2 at $C24150 */
    uint8_t unknown_578B[3];
    uint8_t menu_context_flag_02; /* +578E */
    uint8_t menu_context_flag_03; /* +578F */
    uint8_t schedule_blocked; /* +5790: byte: active recorder blocks dispatch */
    uint8_t command_enable_gate; /* +5791 */
    uint8_t menu_table_action; /* +5792: byte consumed by C0FE36: 1 load, 2 clear */
    uint8_t text_always; /* +5793: byte: draw text even while a context runs */
    uint8_t unknown_5794[1];
    uint8_t post_input_aux; /* +5795: byte */
    uint8_t mode_messages_off; /* +5796: byte: skips the mode messages once (cleared after) */
    uint8_t fire_alert_countdown; /* +5797: byte: set to 8 for the viewed selected-fire record ($C237E8) */
    uint8_t player_phase; /* +5798: byte: set to 4 when nonzero */
    uint8_t player_phase_01; /* +5799 */
    uint8_t command_status_byte; /* +579A: byte: sign tested by $C0833E */
    uint8_t unknown_579B[1];
    uint8_t command_status_byte_02; /* +579C */
    uint8_t command_status_byte_03; /* +579D */
    uint8_t command_status_byte_04; /* +579E */
    uint8_t command_status_byte_05; /* +579F */
    uint8_t scene_root_ready; /* +57A0: byte: cleared as the scene root is placed ($C092A0) */
    uint8_t post_input_expired; /* +57A1: byte: set once POST_INPUT_COUNTDOWN runs out */
    uint8_t keep_line_style; /* +57A2: byte: thin polygons keep the line style */
    uint8_t key_taken; /* +57A3: byte: a key was queued this update */
    uint8_t fixed_readouts; /* +57A4: byte: nonzero holds the position readouts and shows FIXED_ALTITUDE */
    uint8_t sort_lists_on; /* +57A5: byte: sort the lists at SORT_LISTS */
    uint8_t track_started; /* +57A6: byte: set once tracking has snapped to a direction */
    uint8_t view_mode; /* +57A7: byte: selects LINE_LAST_ROW */
    uint8_t view_mode_auxiliary; /* +57A8 */
    uint8_t view_mode_companion; /* +57A9 */
    uint8_t unknown_57AA[1];
    uint8_t bar_e_flag; /* +57AB: byte */
    uint8_t target_enabled; /* +57AC: byte: compute TARGET_POINT */
    uint8_t pause_a; /* +57AD: byte: nonzero blocks panning */
    uint8_t post_input_event; /* +57AE: byte: event flag cleared on completion */
    uint8_t post_input_event_01; /* +57AF */
    uint8_t update_map_override; /* +57B0 */
    int8_t matrix_route_selector; /* +57B1: signed byte selector for the default route */
    uint8_t update_tail_condition; /* +57B2 */
    uint8_t update_tail_condition_01; /* +57B3 */
    uint8_t context_started; /* +57B4: byte */
    uint8_t context_smooth; /* +57B5: byte: nonzero turns a context view gradually */
    uint8_t origin_adjustment_mode; /* +57B6 */
    uint8_t fire_record_pending; /* +57B7: byte: set by selected-fire record initializer ($C23752) */
    uint8_t fire_record_pending_01; /* +57B8 */
    uint8_t command_next_target_flag; /* +57B9 */
    uint8_t space_command_latch; /* +57BA: byte: set by $C0833E */
    uint8_t space_command_latch_01; /* +57BB */
    uint8_t pair_override; /* +57BC: byte: one-shot "ready" override, consumed */
    uint8_t pair_override_01; /* +57BD */
    uint8_t schedule_saved_view; /* +57BE: byte: saved VIEW_SIDE, bit 7 marks it taken */
    uint8_t unknown_57BF[1];
    uint8_t redraw_keep_state; /* +57C0: byte: nonzero keeps the two values below */
    uint8_t tick_clock; /* +57C1 */
    uint8_t unknown_57C2[1];
    uint8_t message_state_b; /* +57C3: byte */
    uint8_t unknown_57C4[1];
    uint8_t mode_table_changed; /* +57C5: byte: mode-table counter changed ($C23832/$C23852) */
    uint8_t message_state_a; /* +57C6: byte */
    uint8_t challenge; /* +57C7 */
    uint8_t challenge_01; /* +57C8 */
    uint8_t unknown_57C9[2];
    uint8_t expected_code; /* +57CB: byte[]: the code to type; a byte <= 0 ends it */
    uint8_t unknown_57CC[7];
    uint8_t command_return_state; /* +57D3 */
    uint8_t command_return_state_01; /* +57D4 */
    uint8_t command_event_counter; /* +57D5 */
    uint8_t fifth_buffer_used; /* +57D6: byte: clear the fifth A buffer too */
    uint8_t volume_fading; /* +57D7: byte: nonzero while the master volume fades */
    uint8_t player_ready; /* +57D8: byte: set to 1 */
    uint8_t context_readouts; /* +57D9: byte: with COCKPIT_FLAGS bit 6, readouts are drawn in a context */
    uint8_t unknown_57DA[2];
    uint8_t message_flags; /* +57DC */
    uint8_t zoom_flags; /* +57DD: byte: bit 7 = zoom at $80 */
    uint8_t message_ready; /* +57DE */
    uint8_t unknown_57DF[1];
    uint8_t message_state_c; /* +57E0: byte */
    uint8_t key_raw; /* +57E1: byte[10]: raw key codes */
    uint8_t unknown_57E2[9];
    uint8_t key_translated; /* +57EB: byte[]: translated keys */
    uint8_t unknown_57EC[9];
    uint8_t message_buffer_space; /* +57F5 */
    uint8_t key_translated_write; /* +57F6: byte: KEY_TRANSLATED slot */
    uint8_t key_write; /* +57F7: byte: next KEY_RAW slot */
    uint8_t message_event_cursor; /* +57F8 */
    uint8_t key_count; /* +57F9: byte: keys queued */
    uint8_t text_line; /* +57FA: bytes: a readout's characters, built for the text plotters */
    uint8_t unknown_57FB[15];
    uint8_t message_line; /* +580A: 26 characters: the message line as drawn */
    uint8_t unknown_580B[31];
    uint8_t sequence_phase; /* +582A: byte: $FF, 1, 2 or 3 */
    uint8_t sequence_flag; /* +582B: byte */
    int8_t sequence_step; /* +582C: byte: set to 4 with phase 3 */
    uint8_t external_input_latch; /* +582D */
    uint8_t stick_y; /* +582E: byte: joystick up $10, down $20 (pans the view) */
    uint8_t command_trim_input; /* +582F */
    uint8_t stick_x; /* +5830: byte: joystick left $08, right $04 (rotates the view) */
    uint8_t stick_y_held; /* +5831: byte: an up/down direction is latched */
    uint8_t stick_x_held; /* +5832: byte: a left/right direction is latched */
    uint8_t context_publish_return_mode; /* +5833: byte: copied to CONTEXT_SELECT by C1BF1E */
    uint8_t unknown_5834[1];
    uint8_t menu_context_saved_select_01; /* +5835 */
    uint8_t redraw_first; /* +5836 */
    int8_t gauge_refresh; /* +5837: byte: positive redraws the gauge bar */
    uint8_t postflight_prefix_gate; /* +5838 */
    uint8_t unknown_5839[2];
    uint8_t scale_redraws; /* +583B: byte: passes left to redraw the scale readout */
    uint8_t info_redraws; /* +583C: byte: passes left to redraw the message line */
    uint8_t display_update; /* +583D: byte: display update request */
    uint8_t bar_redraws_a; /* +583E: byte: passes left to redraw the $C30B5C marker line */
    uint8_t bar_redraws_b; /* +583F: byte: ... its first bar (record word 0 bit 11) */
    uint8_t bar_redraws_c; /* +5840: byte: ... its second bar (PLAYER_FLAGS_G) */
    uint8_t unknown_5841[1];
    uint8_t bar_redraws_e; /* +5842: byte: ... its third bar, flashing with BAR_E_FLAG */
    uint8_t stores_redraws; /* +5843: byte: stores mark draw count ($C30A00) */
    uint8_t weapon_redraws; /* +5844: byte: passes left to redraw the weapon status */
    uint8_t bar_redraws_d; /* +5845: byte: passes left to redraw the $C30D34 image */
    uint8_t bar_redraws_f; /* +5846: byte: positive sets the $C30D34 bar (with DISPLAY_FORCE bit 1) */
    uint8_t script_count; /* +5847: byte: bit 7 is a flag; bits 0-6 a repeat count */
    uint8_t scene_pose_entry; /* +5848: byte: which SCENE_POSE_TABLE entry the root takes */
    uint8_t postflight_failure_input; /* +5849: byte: $10 selects queue code $62 ($C118A0) */
    uint8_t unknown_584A[1];
    uint8_t recorder_mode; /* +584B: byte: 0 records, 1 plays back, 4 full */
    uint8_t mission_level_a; /* +584C: byte: reset to $10 */
    uint8_t mission_level_b; /* +584D: byte: reset to $10 */
    uint8_t command_chaff_timer; /* +584E */
    uint8_t command_flare_timer; /* +584F */
    int8_t condition_byte_a; /* +5850: byte: matched against the first byte list */
    uint8_t selector_b; /* +5851 */
    uint8_t unknown_5852[2];
    uint8_t view_octant; /* +5854: byte: 0-7, 45-degree sector of the view angle */
    uint8_t view_octant_01; /* +5855 */
    uint8_t derived_root; /* +5856 */
    uint8_t menu_transition_flag; /* +5857: byte set/cleared by alternate menu callbacks */
    uint8_t update_mask; /* +5858: byte: bits $0B set when the latch changes */
    uint8_t refresh_prepared; /* +5859 */
    uint8_t item_flags; /* +585A */
    uint8_t header_byte; /* +585B */
    uint8_t sort_list_count; /* +585C: byte: lists to sort */
    uint8_t sort_list_next; /* +585D: byte: the next list, counting down */
    uint8_t emitted_count; /* +585E */
    uint8_t reverse_count; /* +585F */
    uint8_t message_kind; /* +5860: byte: kind bits last shown */
    uint8_t message_redraws; /* +5861: byte: redraw passes for a new kind */
    uint8_t message_flags_5862; /* +5862: byte: the loaded entry's flags; its kind bits after each update */
    uint8_t message_sound; /* +5863: byte: the loaded entry's sound byte */
    uint8_t cell_checks; /* +5864: byte: nonzero enables the cell check */
    uint8_t refresh_alternate; /* +5865 */
    uint8_t retain_context; /* +5866 */
    uint8_t retain_context_01; /* +5867 */
    uint8_t selection_active; /* +5868: byte: cleared with the selection */
    uint8_t selection_active_01; /* +5869 */
    uint8_t selection_active_02; /* +586A */
    uint8_t attitude_band; /* +586B: byte: 0-3 by how far angle A is from level */
    uint8_t attitude_near; /* +586C: byte: 1 while angle A is in (45, 320) degrees */
    uint8_t postflight_prefix_bits; /* +586D */
    uint8_t threat_events; /* +586E: byte: bit 1 friendly near, 2 enemy near, 3 cruise, 4 IR, 5 radar missile */
    uint8_t player_flags_f; /* +586F */
    uint8_t function_key_level; /* +5870: byte: F1-F9 $0C..$6C, F10 $79 */
    uint8_t message_state_d; /* +5871: byte */
    uint8_t unknown_5872[6];
    uint8_t key_state; /* +5878: byte[3]: cleared after a key */
    uint8_t key_state_01; /* +5879 */
    uint8_t key_state_02; /* +587A */
    uint8_t unknown_587B[8];
    uint8_t postflight_prefix_tick; /* +5883 */
    uint8_t zoom_readout_flags; /* +5884: byte: bit 0 clears the zoom readout instead */
    uint8_t command_gear_message; /* +5885 */
    uint8_t info_request; /* +5886: byte: negative asks for the next info page, bit 0 the same page */
    uint8_t info_delay; /* +5887: byte: passes before the target info takes the line */
    uint8_t unknown_5888[1];
    uint8_t player_flags_e; /* +5889 */
    uint8_t tone_mute; /* +588A: byte: > 0 suppresses tones ($C3316A) */
    uint8_t mission_flags_a; /* +588B */
    uint8_t mission_flags_b; /* +588C */
    uint8_t mission_flags_c; /* +588D */
    uint8_t notify_code; /* +588E: byte: code for this step ($86, $06, $04 or 0) */
    uint8_t slide_step; /* +588F: byte: current step */
    uint8_t notify_countdown; /* +5890: byte: 8..1 cadence counter */
    uint8_t view_refresh_request; /* +5891 */
    uint8_t message_countdown; /* +5892: byte: steps left to show or flash */
    uint8_t message_time; /* +5893: byte: the loaded entry's time (flag bits 0-5) */
    uint8_t unknown_5894[3];
    uint8_t postflight_reset_remaining; /* +5897: byte: decremented by $C11788; positive value repeats at $C11830 */
    uint8_t attempts_left; /* +5898: byte: decremented by the outcome stage; negative ends it */
    uint8_t player_flags_a; /* +5899 */
    uint8_t player_flags_b; /* +589A */
    uint8_t condition_met_a; /* +589B: byte: 1 when CONDITIONS_A matches */
    uint8_t condition_met_b; /* +589C: byte */
    uint8_t condition_met_b_01; /* +589D */
    uint8_t display_selection_flag; /* +589E */
    uint8_t display_selection_flag_01; /* +589F */
    uint8_t viewport_mode; /* +58A0: byte: current viewport mode */
    uint8_t viewport_target; /* +58A1: byte: mode being changed to */
    uint8_t unknown_58A2[2];
    uint8_t table_clear_mode; /* +58A4: byte: set to 2 by clear_long_table */
    uint8_t origin_detail_counter; /* +58A5 */
    uint8_t mode_select; /* +58A6: byte: $7E/$7F have no table entry */
    uint8_t scene_dispatch_limit; /* +58A7: byte: maximum low-seven-bit stream selector ($C287A6) */
    uint8_t scene_dispatch_limit_previous; /* +58A8: byte: saved before scene initialization ($C0FAA4) */
    uint8_t scene_dispatch_created; /* +58A9: signed byte: incremented for created class-$10 records ($C28C4A) */
    uint8_t scene_dispatch_admitted; /* +58AA: signed byte: must exceed SCENE_DISPATCH_CREATED ($C28BC2) */
    uint8_t scene_dispatch_aux; /* +58AB: byte: non-transient enemy aircraft expiries (C25B66); reset at C2872E, compared with mission qu... */
    uint8_t context_request; /* +58AC: byte: a context run was asked for (negative: cancelled) */
    uint8_t context_gate; /* +58AD: byte */
    uint8_t context_state; /* +58AE: byte */
    uint8_t origin_auxiliary_flag; /* +58AF */
    uint8_t fire_state; /* +58B0: byte */
    uint8_t player_flags_d; /* +58B1 */
    uint8_t view_side; /* +58B2: byte: or'ed into the tracked view identity */
    uint8_t player_flags_c; /* +58B3 */
    uint8_t shoot_cue; /* +58B4: byte: 1 target in reach, 2 in reach and closing fast; the cue shows while set */
    uint8_t player_flags_g; /* +58B5 */
    uint8_t unknown_58B6[5];
    uint8_t position_valid; /* +58BB: byte: set to 1 */
    uint8_t record_rate; /* +58BC: byte: 5, 3 or 1 from classify_record_rate ($C1C7F6) */
    uint8_t visit_clock; /* +58BD */
    uint8_t visit_clock_01; /* +58BE */
    uint8_t unknown_58BF[1];
    uint16_t phase_word; /* +58C0: word: cleared with phase 3 */
    uint16_t mission_counter; /* +58C2: word */
    int16_t compass_tape; /* +58C4: word: compass tape position, 0-95 */
    uint16_t command_word; /* +58C6: word: bit 3 cleared by $C08394 */
    uint16_t crash_flags; /* +58C8: word: bit 15 crash imminent */
    uint16_t status_ca; /* +58CA: word: bit 1 = exactly one angle past 90 degrees */
    union GAME_PACKED {
        uint16_t cockpit_flags; /* +58CC: word: bit 0 posted message held, 2 keep message, 7 threat message, 10 slide animation started */
        struct GAME_PACKED {
            uint8_t cockpit_flags_byte; /* +58CC: word: bit 0 posted message held, 2 keep message, 7 threat message, 10 slide animation started */
            uint8_t schedule_status; /* +58CD: byte: bit 6 enables C09E06 mode dispatch */
        } s58CC;
    } u58CC; /* +58CC */
    uint16_t message_state; /* +58CE: word: bit 13 timing started, bit 5 flash in its second phase */
    uint8_t unknown_58D0[2];
    uint16_t update_display_flags; /* +58D2 */
    uint8_t unknown_58D4[2];
    uint16_t posted_flags; /* +58D6: word: bit 5 a message was posted with its own time */
    int16_t redraw_state_word; /* +58D8: word */
    union GAME_PACKED {
        uint16_t stream_skip; /* +58DA: word: low 4 bits = 52-byte records to skip */
        struct GAME_PACKED {
            uint8_t unknown_58DA[1];
            uint8_t display_force; /* +58DB: byte: bit 0 forces display updates */
        } s58DA;
    } u58DA; /* +58DA */
    uint16_t target_record; /* +58DC: word: index of the targeted record, 0 = none */
    int16_t view_record; /* +58DE: word: offset of the viewed control record */
    uint16_t readout_maximum; /* +58E0: word */
    uint8_t unknown_58E2[10];
    uint16_t clip_errors; /* +58EC: word: polygons dropped for a degenerate closing edge */
    uint8_t unknown_58EE[2];
    uint16_t matrix_side_response; /* +58F0: word: $C1342C changes negative to 2 */
    uint8_t unknown_58F2[4];
    uint16_t gauge_source; /* +58F6: word: bits 10-14 are the gauge bar's level */
    uint8_t unknown_58F8[8];
    uint32_t altitude_shown; /* +5900: long: the altitude readout's cache (bit 31 drawn) */
    uint32_t menu_time_pending; /* +5904: long: saved sample, then elapsed delta in C11A50 */
    uint32_t menu_time_total; /* +5908: long: accumulated by C11A50 */
    uint32_t menu_time_optional; /* +590C: long: accumulated when nonzero */
    uint32_t tick_fixed_offset; /* +5910 */
    uint32_t menu_time_saved; /* +5914: long: sample copied by C10CFE */
    uint32_t redraw_state_long; /* +5918: long */
    uint8_t unknown_591C[12];
    uint16_t menu_table_status; /* +5928: word returned by the source volume-info check */
    uint16_t origin_angle_history; /* +592A */
    uint16_t recorder_count; /* +592C: word: cleared when the recorder is reset ($C09266) */
    uint8_t unknown_592E[2];
    uint16_t playback_count; /* +5930: word: cleared with it */
    uint32_t extra; /* +5932 */
    union GAME_PACKED {
        uint32_t target_mark; /* +5936: word x, y: the target's screen position (x -1 none) */
        uint16_t target_mark_word; /* +5936: word x, y: the target's screen position (x -1 none) */
    } u5936; /* +5936 */
    union GAME_PACKED {
        uint32_t selection_marker; /* +593A: word: set to -1 with the selection */
        struct GAME_PACKED {
            int16_t selection_marker_word; /* +593A: word: set to -1 with the selection */
            int16_t selection_marker_02;
        } s593A;
    } u593A; /* +593A */
    uint16_t postflight_mark; /* +593E: two words: postflight projected screen position */
    uint16_t postflight_mark_02; /* +5940 */
    uint8_t unknown_5942[4];
    uint16_t load_trim; /* +5946: word: added to the load readout when beyond +-1 */
    int16_t condition_key_a; /* +5948: word: first key of the condition tables */
    int16_t condition_key_b; /* +594A: word: second key */
    uint16_t grid_origin_x; /* +594C: word: low byte = grid column */
    uint16_t grid_origin_z; /* +594E: word: low byte = grid row */
    uint16_t stick_raw; /* +5950: word: last JOY1DAT */
    uint16_t message_colour; /* +5952 */
    union GAME_PACKED {
        uint16_t current_colour; /* +5954: word: colour bits of the object being drawn */
        struct GAME_PACKED {
            uint8_t unknown_5954[1];
            uint8_t current_colour_01;
        } s5954;
    } u5954; /* +5954 */
    union GAME_PACKED {
        uint16_t poly_plane_bits; /* +5956: word: colour bits still to composite, one per plane */
        struct GAME_PACKED {
            uint8_t unknown_5956[1];
            uint8_t poly_plane_bits_01;
        } s5956;
    } u5956; /* +5956 */
    uint16_t projected_pair; /* +5958: two words: reflected screen position, or -1 */
    uint16_t projected_pair_02; /* +595A */
    uint8_t unknown_595C[4];
    uint32_t poly_mask_end; /* +5960: long: last word of the mask buffer (descending blits) */
    uint32_t poly_mask_source; /* +5964: long: mask word the compositing blit starts from */
    uint32_t poly_plane_offset; /* +5968: long: byte offset of the same word within a plane */
    uint8_t unknown_596C[2];
    uint16_t poly_blit_size; /* +596E: word: BLTSIZE covering the polygon's bounding box */
    int16_t poly_edges_left; /* +5970: word: edge counter */
    uint8_t unknown_5972[10];
    int16_t poly_min_x; /* +597C: word: left column less one */
    int16_t poly_max_x; /* +597E: word: polygon bounds, right column */
    uint16_t poly_min_y; /* +5980: word: polygon bounds, top row */
    uint16_t poly_max_y; /* +5982: word: polygon bounds, bottom row ($C301F6) */
    uint16_t line_last_row; /* +5984: word: last row lines may reach */
    uint16_t span_origin; /* +5986: word: added to a span position (default $32) */
    int16_t span_origin_y; /* +5988: word */
    uint8_t unknown_598A[2];
    int16_t hud_centre_x; /* +598C: word: the HUD's centre column */
    uint8_t unknown_598E[8];
    uint16_t record_word_a; /* +5996: word: accumulated since the last pass */
    uint16_t record_word_b; /* +5998: word */
    union GAME_PACKED {
        uint16_t event_flag_byte; /* +599A: byte: bit 3 set by $C08394 */
        uint8_t event_flag_byte_byte; /* +599A: byte: bit 3 set by $C08394 */
    } u599A; /* +599A */
    union GAME_PACKED {
        uint16_t pending_command_word_b;
        uint8_t pending_command_word_b_byte;
    } u599C; /* +599C */
    uint16_t error_code; /* +599E: word: set to $46 on a misaligned glyph */
    uint16_t compass_degrees; /* +59A0: word: heading in whole degrees */
    uint16_t tape_shown; /* +59A2: word: the compass tape's cache (bit 15 drawn) */
    int16_t gauge_shown; /* +59A4: word: the gauge level last kept */
    uint16_t gauge_shown_02; /* +59A6 */
    uint16_t gauge_shown_04; /* +59A8 */
    uint16_t hud_line_index; /* +59AA: word: 4 x the HUD frame line being drawn */
    uint16_t primary_offset; /* +59AC */
    uint16_t alternate_offset; /* +59AE */
    uint16_t alternate_offset_59B0; /* +59B0 */
    int16_t comparison; /* +59B2 */
    union GAME_PACKED {
        uint16_t stream_mode; /* +59B4: word: $57 skips a word in the face stream */
        struct GAME_PACKED {
            uint8_t unknown_59B4[1];
            uint8_t stream_mode_01;
        } s59B4;
    } u59B4; /* +59B4 */
    uint16_t script_record; /* +59B6: word: offset of the record the script shows */
    uint16_t script_record_02; /* +59B8 */
    uint16_t origin_selected_offset; /* +59BA */
    union GAME_PACKED {
        uint32_t cell_packet;
        uint16_t cell_packet_word;
    } u59BC; /* +59BC */
    int16_t selected_record; /* +59C0: word: byte offset of the selected record, or -1 ($C230B0) */
    uint16_t context_record; /* +59C2: word: offset of the record a context view may follow */
    uint16_t info_page; /* +59C4: word: 1 altitude, 2 heading, 3 speed of the selected record (bit 15 new); 0 or -1 none */
    uint32_t last_placement; /* +59C6 */
    uint32_t list_write; /* +59CA: long: next free entry */
    uint8_t unknown_59CE[96];
    uint32_t list_end; /* +5A2E: long: end of the level list being scanned */
    uint32_t bound_record; /* +5A32: long: record whose component is tested */
    uint32_t control_stream; /* +5A36 */
    uint32_t aux; /* +5A3A */
    uint16_t matrix_row_scales; /* +5A3E: word[3]: per-row scale, 8 fraction bits */
    uint16_t matrix_row_scales_02; /* +5A40 */
    uint16_t zoom_scale; /* +5A42: word: $20 (wide) .. $80 */
    uint8_t unknown_5A44[8];
    uint16_t normalized; /* +5A4C: word[3]: normalize_vector's result */
    uint16_t normalized_02; /* +5A4E */
    uint16_t normalized_04; /* +5A50 */
    uint32_t control_vector; /* +5A52 */
    uint8_t unknown_5A56[4];
    uint32_t control_vector_08; /* +5A5A */
    uint16_t control_vector_0c; /* +5A5E */
    uint16_t tracked_view; /* +5A60: word: VIEW_RECORD | VIEW_SIDE last aimed at */
    uint8_t unknown_5A62[4];
    union GAME_PACKED {
        uint32_t position_bias; /* +5A66: long: added to +$18 before scaling */
        int16_t position_bias_word; /* +5A66: long: added to +$18 before scaling */
    } u5A66; /* +5A66 */
    uint8_t unknown_5A6A[4];
    uint32_t position_bias_08; /* +5A6E */
    uint16_t projection_words; /* +5A72: word[3]: TARGET_POINT >> 8 */
    uint8_t unknown_5A74[2];
    uint16_t projection_words_04; /* +5A76 */
    int32_t projection_y; /* +5A78: long: its y */
    uint32_t projection_origin; /* +5A7C: long[3]: where the projection is seen from */
    uint32_t projection_origin_04; /* +5A80 */
    uint32_t projection_origin_08; /* +5A84 */
    union GAME_PACKED {
        int32_t attitude_a; /* +5A88: long: angle, 1/80 degree (>> 3 = tenths) */
        struct GAME_PACKED {
            uint8_t unknown_5A88[2];
            uint16_t display_mode_zero_threshold; /* +5A8A: fallback limit in mode zero ($C0DA5A) */
        } s5A88;
    } u5A88; /* +5A88 */
    union GAME_PACKED {
        uint32_t heading_angle; /* +5A8C: long: low word is the heading used outside contexts */
        struct GAME_PACKED {
            uint8_t unknown_5A8C[2];
            uint16_t heading_angle_02;
        } s5A8C;
    } u5A8C; /* +5A8C */
    union GAME_PACKED {
        int32_t attitude_b; /* +5A90: long: angle, 1/80 degree */
        struct GAME_PACKED {
            uint8_t unknown_5A90[2];
            uint16_t display_selection_threshold; /* +5A92: branch-five selector limit ($C0D9B2) */
        } s5A90;
    } u5A90; /* +5A90 */
    uint16_t view_pan; /* +5A94: word: 1/80 degree, limited to 270..90 through 0 */
    uint16_t view_rotate; /* +5A96: word: 1/80 degree, full circle */
    uint8_t unknown_5A98[8];
    uint16_t view_rotate_0a; /* +5AA0 */
    uint16_t view_rotate_0c; /* +5AA2 */
    uint16_t view_rotate_0e; /* +5AA4 */
    uint8_t unknown_5AA6[16];
    uint16_t view_depth; /* +5AB6: word: the last view-rotated point's depth (row 3) */
    int16_t bound_shift; /* +5AB8: word: shift for the bound offsets */
    uint16_t distance_gate; /* +5ABA */
    uint8_t unknown_5ABC[4];
    uint16_t tracked_pitch; /* +5AC0: word: track_direction's elevation angle */
    uint16_t tracked_heading; /* +5AC2: word: track_direction's azimuth angle */
    uint8_t unknown_5AC4[6];
    int16_t clip_point_04; /* +5ACA */
    int32_t divide_numerator; /* +5ACC: long */
    int16_t divide_denominator; /* +5AD0: word */
    int16_t divide_quotient; /* +5AD2: word: rounded to nearest, halves away from zero */
    uint16_t cell_timer; /* +5AD4: word: set to $50 by the check */
    uint16_t post_input_countdown; /* +5AD6: word: negative once expired */
    uint8_t unknown_5AD8[6];
    uint16_t message_shown; /* +5ADE: word: entry shown this step (flashing alternates it) */
    uint16_t message_code; /* +5AE0: word: message wanted; low byte = entry, bit 15 flashes, 14 times out, 12 flashes slowly */
    uint16_t message_loaded; /* +5AE2: word: the code whose entry is loaded */
    uint16_t message_drawn; /* +5AE4: word: the MESSAGE_TABLE entry last copied to MESSAGE_LINE */
    uint16_t readout_value; /* +5AE6: word: 800000 / divisor, 9999 above $7FFF */
    uint16_t readout_minimum; /* +5AE8: word */
    uint8_t unknown_5AEA[8];
    uint32_t readout_sample; /* +5AF2: two longs, copied to READOUT_SOURCE_VALID.. */
    union GAME_PACKED {
        uint32_t sample_fraction;
        struct GAME_PACKED {
            uint8_t unknown_5AF6[2];
            union GAME_PACKED {
                uint16_t scene_dispatch_bits; /* +5AF8: word: two small signed coordinate adjustments ($C28CAE) */
                struct GAME_PACKED {
                    uint8_t unknown_5AF8[1];
                    uint8_t scene_dispatch_bits_01;
                } s5AF8;
            } u5AF8;
        } s5AF6;
    } u5AF6; /* +5AF6 */
    uint32_t readout_source_valid; /* +5AFA: long: negative until a first sample */
    uint8_t unknown_5AFE[4];
    uint32_t previous_seconds; /* +5B02 */
    uint8_t unknown_5B06[4];
    uint32_t readout_divisor; /* +5B0A: long */
    uint16_t partial_total; /* +5B0E */
    uint32_t elapsed_total; /* +5B10 */
    uint32_t notified_total; /* +5B14 */
    int16_t scene_dispatch_shift_x; /* +5B18: word: first coordinate adjustment ($C28CA6/$C28CC6) */
    int16_t scene_dispatch_shift_z; /* +5B1A: word: second coordinate adjustment ($C28CA8/$C28CEE) */
    int16_t scene_dispatch_variant; /* +5B1C: word: retained variant when SEQUENCE_FLAG is set ($C2877A) */
    uint32_t display_value; /* +5B1E: long: value to show ($C25A08) */
    union GAME_PACKED {
        uint32_t display_value_bcd; /* +5B22: long: the same as eight packed BCD digits */
        struct GAME_PACKED {
            uint8_t display_value_bcd_byte; /* +5B22: long: the same as eight packed BCD digits */
            uint8_t unknown_5B23[1];
            union GAME_PACKED {
                uint16_t display_value_bcd_02;
                struct GAME_PACKED {
                    uint8_t unknown_5B24[1];
                    uint8_t display_value_bcd_03;
                } s5B24;
            } u5B24;
        } s5B22;
    } u5B22; /* +5B22 */
    uint32_t postflight_bcd_tick; /* +5B26: long: postflight tape's BCD tick scratch */
    int16_t bound_offset_x; /* +5B2A: word */
    uint8_t unknown_5B2C[2];
    uint16_t bound_offset_z; /* +5B2E: word */
    uint32_t shadow_offset_x; /* +5B30: long: added (scaled) to a shadow's x */
    int32_t shadow_offset_y; /* +5B34: long */
    int32_t shadow_offset_z; /* +5B38: long: added (scaled) to a shadow's z */
    int32_t position_level; /* +5B3C: long: (+$18 + POSITION_BIAS) >> shift */
    int16_t magnitude; /* +5B40: word: the last magnitude3 result */
    uint16_t player_limit; /* +5B42: word: reset to $7FFF */
    int16_t postflight_range_last; /* +5B44: word: previous record +$4A used by the postflight rate */
    int16_t range_rate; /* +5B46: word: the change in the target's range (record +$4A) */
    uint8_t unknown_5B48[8];
    union GAME_PACKED {
        uint32_t warning_causes; /* +5B50: long: low byte bit 0 low fuel, 1 fuel critical, 6 fuel exhausted, 7 stall */
        struct GAME_PACKED {
            uint8_t unknown_5B50[3];
            uint8_t matrix_side_status; /* +5B53: byte: $C1342C state bits */
        } s5B50;
    } u5B50; /* +5B50 */
    union GAME_PACKED {
        uint32_t event_bits; /* +5B54: long: event bits; low byte bit 2 message sound, bit 3 its flash-off sound */
        struct GAME_PACKED {
            uint8_t unknown_5B54[2];
            uint8_t event_bits_02;
            uint8_t matrix_side_event_status; /* +5B57: byte: $C1342C bit 5 */
        } s5B54;
    } u5B54; /* +5B54 */
    union GAME_PACKED {
        uint32_t command_gear_gate;
        struct GAME_PACKED {
            uint8_t unknown_5B58[2];
            uint8_t command_gear_gate_02;
            uint8_t sound_flags; /* +5B5B: byte: enables: bit 1 engine, 2 alert tone, 4 noise, 6 scripted */
        } s5B58;
    } u5B58; /* +5B58 */
    uint8_t unknown_5B5C[2];
    uint16_t matrix_side_target_x; /* +5B5E: word: first table target */
    uint16_t matrix_side_target_y; /* +5B60: word: second table target */
    uint16_t matrix_side_target_z; /* +5B62: word: third table target */
    uint32_t sqrt_input; /* +5B64: long */
    uint16_t sqrt_result; /* +5B68: word */
    uint8_t unknown_5B6A[10];
    uint8_t posted_time; /* +5B74: byte: that message's time */
    uint8_t unknown_5B75[27];
    int16_t matrix_transform_rotation; /* +5B90: nine-word rotation built by $C2DEE0 */
    uint8_t unknown_5B92[52];
    int16_t bound_matrix; /* +5BC6: word[9]: the bound record's own rotation (8 fraction bits) */
    uint8_t unknown_5BC8[16];
    uint16_t view_angle_matrix; /* +5BD8: word[9]: pan and rotate matrix, rows scaled, 8 fraction bits */
    uint8_t unknown_5BDA[100];
    uint32_t selector_origin; /* +5C3E */
    uint32_t selector_origin_middle; /* +5C42 */
    uint32_t selector_origin_third; /* +5C46 */
    int32_t origin_smoothed_delta; /* +5C4A */
    uint32_t origin_auxiliary_delta; /* +5C4E */
    uint32_t origin_auxiliary_delta_04; /* +5C52 */
    uint32_t origin_candidate_triple; /* +5C56 */
    uint8_t unknown_5C5A[24];
    uint16_t slot_table; /* +5C72: 20 slots of 64 bytes */
    uint8_t unknown_5C74[6];
    uint32_t slot_table_08; /* +5C7A */
    uint8_t unknown_5C7E[1282];
    uint16_t var_C46180; /* +6180 */
    uint16_t list_count; /* +6182: word: entries in the list at LIST_BUFFER ($C25864) */
    uint16_t control_records; /* +6184 */
    uint16_t button_command_flags; /* +6186 */
    uint8_t unknown_6188[2];
    uint16_t button_command_flags_04; /* +618A */
    uint16_t button_command_flags_06; /* +618C */
    uint8_t unknown_618E[10];
    union GAME_PACKED {
        uint32_t origin_root_preset;
        struct GAME_PACKED {
            uint8_t unknown_6198[2];
            uint16_t origin_root_preset_02;
        } s6198;
    } u6198; /* +6198 */
    uint32_t origin_root_preset_04; /* +619C */
    uint32_t origin_root_preset_08; /* +61A0 */
    uint8_t unknown_61A4[11];
    uint8_t button_command_level; /* +61AF */
    uint8_t unknown_61B0[42];
    uint16_t control_cooldown_1b; /* +61DA */
    uint8_t unknown_61DC[10];
    uint8_t control_budget_02; /* +61E6 */
    uint8_t space_command_mode; /* +61E7: byte: high nibble tested by $C0833E */
    uint8_t unknown_61E8[1];
    uint8_t player_stick; /* +61E9: byte: player record +$65; bits 4-5 Y, 2-3 X, while paused */
    uint8_t unknown_61EA[8];
    uint16_t player_stick_09; /* +61F2 */
    uint8_t unknown_61F4[2];
    int32_t matrix_side_metric; /* +61F6: long: thresholded by $C1342C */
    uint8_t unknown_61FA[6];
    uint8_t command_block_flags; /* +6200 */
    uint8_t control_request; /* +6201 */
    uint8_t unknown_6202[386];
    uint32_t control_request_183; /* +6384 */
    uint8_t unknown_6388[1534];
    union GAME_PACKED {
        uint16_t secondary_request_flags; /* +6986: byte: bit 3 set by $C0833E */
        uint8_t secondary_request_flags_byte; /* +6986: byte: bit 3 set by $C0833E */
    } u6986; /* +6986 */
    uint8_t unknown_6988[6140];
    union GAME_PACKED {
        uint32_t workspace_records; /* +8184: sixteen 32-byte records */
        int16_t workspace_records_word; /* +8184: sixteen 32-byte records */
    } u8184; /* +8184 */
    uint8_t unknown_8188[520];
    union GAME_PACKED {
        int16_t display_vertex_base; /* +8390: packed view-space triplets for display stream */
        uint8_t display_vertex_base_byte; /* +8390: packed view-space triplets for display stream */
    } u8390; /* +8390 */
    uint8_t unknown_8392[4];
    int16_t display_vertex_base_06; /* +8396 */
    int16_t display_vertex_base_08; /* +8398 */
    int16_t display_vertex_base_0a; /* +839A */
    uint8_t unknown_839C[10740];
    uint32_t strip_points; /* +AD90 */
    uint8_t unknown_AD94[8];
    uint32_t strip_points_0c; /* +AD9C */
    uint8_t unknown_ADA0[1520];
    union GAME_PACKED {
        uint32_t poly_vertices; /* +B390: word count, then (x, y) word pairs */
        struct GAME_PACKED {
            uint16_t poly_vertices_word; /* +B390: word count, then (x, y) word pairs */
            union GAME_PACKED {
                uint32_t poly_vertices_02;
                struct GAME_PACKED {
                    int16_t poly_vertices_02_word;
                    union GAME_PACKED {
                        uint32_t poly_vertices_04;
                        struct GAME_PACKED {
                            int16_t poly_vertices_04_word;
                            int16_t poly_vertices_06;
                        } sB394;
                    } uB394;
                } sB392;
            } uB392;
        } sB390;
    } uB390; /* +B390 */
    int16_t poly_vertices_08; /* +B398 */
    uint8_t unknown_B39A[152];
    uint16_t display_secondary_record; /* +B432: selected wide record copy ($C2FF2E) */
    uint32_t display_secondary_record_02; /* +B434 */
    uint8_t unknown_B438[2904];
    uint16_t clip_input; /* +BF90: word shift, word count, then word[3] vertices */
    uint8_t unknown_BF92[1536];
    uint16_t segment_points; /* +C592: word[6]: two view-space points of a segment */
    uint16_t segment_points_02; /* +C594 */
    uint16_t segment_points_04; /* +C596 */
    uint8_t unknown_C598[4600];
    uint32_t descriptor_pointers; /* +D790 */
    uint8_t unknown_D794[2856];
    union GAME_PACKED {
        int32_t list_buffer;
        uint16_t list_buffer_word;
    } uE2BC; /* +E2BC */
    uint8_t unknown_E2C0[1116];
    uint16_t postflight_point_table; /* +E71C */
    uint8_t unknown_E71E[38];
    uint16_t postflight_point_table_28; /* +E744 */
    uint8_t unknown_E746[50];
    union GAME_PACKED {
        uint32_t depth_keys_source; /* +E778: 22 words: keys of this frame, negative = unused */
        uint16_t depth_keys_source_word; /* +E778: 22 words: keys of this frame, negative = unused */
    } uE778; /* +E778 */
    uint8_t unknown_E77C[40];
    uint32_t depth_keys; /* +E7A4: working copy; values follow at +$2C */
    uint8_t unknown_E7A8[40];
    uint16_t depth_values; /* +E7D0 */
    uint8_t unknown_E7D2[86];
    int16_t depth_order; /* +E828: output: values, far to near */
    uint8_t unknown_E82A[42];
    union GAME_PACKED {
        uint32_t crossing_counts; /* +E854: word[4]: crossings through y = z, x = z, y = -z, x = -z */
        int16_t crossing_counts_word; /* +E854: word[4]: crossings through y = z, x = z, y = -z, x = -z */
    } uE854; /* +E854 */
    uint8_t unknown_E858[4];
    uint16_t crossing_last; /* +E85C: word[4]: the corner of each plane's last crossing */
    uint8_t unknown_E85E[22];
    uint8_t clip_flags; /* +E874: byte[4] started, byte[4] passed, per stage */
    uint8_t unknown_E875[3];
    uint8_t clip_flags_04; /* +E878 */
    uint8_t unknown_E879[271];
    uint16_t cache_count; /* +E988 */
    int16_t selected_list; /* +E98A */
    uint8_t unknown_E98C[3390];
    int16_t alternate_list; /* +F6CA */
    uint8_t unknown_F6CC[1678];
    int16_t anchor_index; /* +FD5A */
    int16_t suffix_index; /* +FD5C */
    int16_t classified_count; /* +FD5E */
    uint8_t unknown_FD60[64];
    uint16_t classified_count_42; /* +FDA0 */
    uint16_t menu_return_word; /* +FDA2: word cleared by C10362's non-125 return path */
    uint32_t recorder_start; /* +FDA4: long: stick byte buffer */
    uint32_t recorder_size; /* +FDA8: long */
    uint32_t recorder_cursor; /* +FDAC: long */
    uint32_t recorder_words; /* +FDB0: long: word pair buffer */
    uint32_t recorder_word_cursor; /* +FDB4: long */
    uint32_t playback_words; /* +FDB8: long: word pair being played back */
    uint32_t playback_bytes; /* +FDBC: long: stick byte being played back */
    uint8_t unknown_FDC0[4];
    uint32_t mode_file_info_pointer; /* +FDC4: source C0EF08's allocated volume-info buffer */
    uint8_t unknown_FDC8[8];
    uint8_t history_count; /* +FDD0: byte: 0-6 entries filled */
    uint8_t history_next; /* +FDD1: byte: 0-5 next slot */
    uint16_t history_record; /* +FDD2: word: record offset the history follows */
    uint8_t unknown_FDD4[72];
    uint32_t circle_spans_ptr; /* +FE1C: long: work table of left/right extents by row */
    uint8_t unknown_FE20[8];
    uint32_t voice_table; /* +FE28: long[4]: voice record per channel ($C4FFB4) */
    uint8_t unknown_FE2C[12];
    uint32_t voice_slots; /* +FE38: long[4]: the voice playing on each channel */
    uint32_t voice_slots_04; /* +FE3C */
    uint8_t unknown_FE40[230];
    union GAME_PACKED {
        uint32_t master_volume; /* +FF26: long: 0-63, 16.16; limits every voice ($C501E0) */
        int16_t master_volume_word; /* +FF26: long: 0-63, 16.16; limits every voice ($C501E0) */
    } uFF26; /* +FF26 */
} Vars_C4;
GAME_RECORD_SIZE(Vars_C4, 0xFF2A);
GAME_FIELD_AT(Vars_C4, depth_table, depth_table, 0x1130);
GAME_FIELD_AT(Vars_C4, scene_pose_table, scene_pose_table, 0x2A02);
GAME_FIELD_AT(Vars_C4, fa18_map_packet_packet_runtime_base_1c4, fa18_map_packet_packet_runtime_base_1c4, 0x2E6C);
GAME_FIELD_AT(Vars_C4, var_C45658, var_C45658, 0x5658);
GAME_FIELD_AT(Vars_C4, fixed_altitude, fixed_altitude, 0x565C);
GAME_FIELD_AT(Vars_C4, long_table, long_table, 0x5660);
GAME_FIELD_AT(Vars_C4, context_map_middle_cache, context_map_middle_cache, 0x5664);
GAME_FIELD_AT(Vars_C4, master_volume_target, master_volume_target, 0x5668);
GAME_FIELD_AT(Vars_C4, draw_page, draw_page, 0x566C);
GAME_FIELD_AT(Vars_C4, page0_plane_table, page0_plane_table, 0x566E);
GAME_FIELD_AT(Vars_C4, page_plane_table, page_plane_table, 0x56B6);
GAME_FIELD_AT(Vars_C4, page_pointer_table, page_pointer_table, 0x56BA);
GAME_FIELD_AT(Vars_C4, render_buffers_a, render_buffers_a, 0x56BE);
GAME_FIELD_AT(Vars_C4, render_buffers_a_10, render_buffers_a_10, 0x56CE);
GAME_FIELD_AT(Vars_C4, render_buffers_b, render_buffers_b, 0x56D2);
GAME_FIELD_AT(Vars_C4, poly_mask_plane, poly_mask_plane, 0x56E2);
GAME_FIELD_AT(Vars_C4, line_style, u56E6.line_style, 0x56E6);
GAME_FIELD_AT(Vars_C4, line_style_word, u56E6.s56E6.u56E6.line_style_word, 0x56E6);
GAME_FIELD_AT(Vars_C4, line_planes, u56E6.s56E6.u56E6.s56E6.line_planes, 0x56E7);
GAME_FIELD_AT(Vars_C4, line_colour, u56E6.s56E6.u56E8.line_colour, 0x56E8);
GAME_FIELD_AT(Vars_C4, line_colour_01, u56E6.s56E6.u56E8.s56E8.line_colour_01, 0x56E9);
GAME_FIELD_AT(Vars_C4, poly_complement, u56EA.poly_complement, 0x56EA);
GAME_FIELD_AT(Vars_C4, poly_complement_word, u56EA.s56EA.u56EA.poly_complement_word, 0x56EA);
GAME_FIELD_AT(Vars_C4, point_xor_planes, u56EA.s56EA.u56EA.s56EA.point_xor_planes, 0x56EB);
GAME_FIELD_AT(Vars_C4, poly_mask_blit, u56EA.s56EA.poly_mask_blit, 0x56EC);
GAME_FIELD_AT(Vars_C4, work_x, work_x, 0x56EE);
GAME_FIELD_AT(Vars_C4, work_y, work_y, 0x56F2);
GAME_FIELD_AT(Vars_C4, work_z, work_z, 0x56F6);
GAME_FIELD_AT(Vars_C4, reference_18, reference_18, 0x56FA);
GAME_FIELD_AT(Vars_C4, message_live_cursor_04, message_live_cursor_04, 0x5702);
GAME_FIELD_AT(Vars_C4, message_live_cursor_08, message_live_cursor_08, 0x5706);
GAME_FIELD_AT(Vars_C4, postflight_vector_current, postflight_vector_current, 0x5716);
GAME_FIELD_AT(Vars_C4, postflight_vector_current_04, postflight_vector_current_04, 0x571A);
GAME_FIELD_AT(Vars_C4, postflight_vector_current_08, postflight_vector_current_08, 0x571E);
GAME_FIELD_AT(Vars_C4, postflight_vector_previous, postflight_vector_previous, 0x5722);
GAME_FIELD_AT(Vars_C4, postflight_vector_previous_04, postflight_vector_previous_04, 0x5726);
GAME_FIELD_AT(Vars_C4, postflight_vector_previous_08, postflight_vector_previous_08, 0x572A);
GAME_FIELD_AT(Vars_C4, post_input_record_list, post_input_record_list, 0x573A);
GAME_FIELD_AT(Vars_C4, message_timer, message_timer, 0x573E);
GAME_FIELD_AT(Vars_C4, message_delay, message_delay, 0x5744);
GAME_FIELD_AT(Vars_C4, message_queue, u574A.message_queue, 0x574A);
GAME_FIELD_AT(Vars_C4, message_queue_word, u574A.s574A.message_queue_word, 0x574A);
GAME_FIELD_AT(Vars_C4, message_queue_02, u574A.s574A.message_queue_02, 0x574C);
GAME_FIELD_AT(Vars_C4, message_queue_28, message_queue_28, 0x5772);
GAME_FIELD_AT(Vars_C4, input_ticks, input_ticks, 0x5774);
GAME_FIELD_AT(Vars_C4, control_accumulator_y, control_accumulator_y, 0x5778);
GAME_FIELD_AT(Vars_C4, control_accumulator_companion, control_accumulator_companion, 0x577C);
GAME_FIELD_AT(Vars_C4, input_state_word, input_state_word, 0x577E);
GAME_FIELD_AT(Vars_C4, input_state_mirror, input_state_mirror, 0x5780);
GAME_FIELD_AT(Vars_C4, scene_dispatch_gate, scene_dispatch_gate, 0x5782);
GAME_FIELD_AT(Vars_C4, record_updates_on, record_updates_on, 0x5784);
GAME_FIELD_AT(Vars_C4, context_select, context_select, 0x5785);
GAME_FIELD_AT(Vars_C4, attitude_latch, attitude_latch, 0x5786);
GAME_FIELD_AT(Vars_C4, command_mode_gate, command_mode_gate, 0x5787);
GAME_FIELD_AT(Vars_C4, context_aux, context_aux, 0x5788);
GAME_FIELD_AT(Vars_C4, record_view_flag, record_view_flag, 0x578A);
GAME_FIELD_AT(Vars_C4, menu_context_flag_02, menu_context_flag_02, 0x578E);
GAME_FIELD_AT(Vars_C4, menu_context_flag_03, menu_context_flag_03, 0x578F);
GAME_FIELD_AT(Vars_C4, schedule_blocked, schedule_blocked, 0x5790);
GAME_FIELD_AT(Vars_C4, command_enable_gate, command_enable_gate, 0x5791);
GAME_FIELD_AT(Vars_C4, menu_table_action, menu_table_action, 0x5792);
GAME_FIELD_AT(Vars_C4, text_always, text_always, 0x5793);
GAME_FIELD_AT(Vars_C4, post_input_aux, post_input_aux, 0x5795);
GAME_FIELD_AT(Vars_C4, mode_messages_off, mode_messages_off, 0x5796);
GAME_FIELD_AT(Vars_C4, fire_alert_countdown, fire_alert_countdown, 0x5797);
GAME_FIELD_AT(Vars_C4, player_phase, player_phase, 0x5798);
GAME_FIELD_AT(Vars_C4, player_phase_01, player_phase_01, 0x5799);
GAME_FIELD_AT(Vars_C4, command_status_byte, command_status_byte, 0x579A);
GAME_FIELD_AT(Vars_C4, command_status_byte_02, command_status_byte_02, 0x579C);
GAME_FIELD_AT(Vars_C4, command_status_byte_03, command_status_byte_03, 0x579D);
GAME_FIELD_AT(Vars_C4, command_status_byte_04, command_status_byte_04, 0x579E);
GAME_FIELD_AT(Vars_C4, command_status_byte_05, command_status_byte_05, 0x579F);
GAME_FIELD_AT(Vars_C4, scene_root_ready, scene_root_ready, 0x57A0);
GAME_FIELD_AT(Vars_C4, post_input_expired, post_input_expired, 0x57A1);
GAME_FIELD_AT(Vars_C4, keep_line_style, keep_line_style, 0x57A2);
GAME_FIELD_AT(Vars_C4, key_taken, key_taken, 0x57A3);
GAME_FIELD_AT(Vars_C4, fixed_readouts, fixed_readouts, 0x57A4);
GAME_FIELD_AT(Vars_C4, sort_lists_on, sort_lists_on, 0x57A5);
GAME_FIELD_AT(Vars_C4, track_started, track_started, 0x57A6);
GAME_FIELD_AT(Vars_C4, view_mode, view_mode, 0x57A7);
GAME_FIELD_AT(Vars_C4, view_mode_auxiliary, view_mode_auxiliary, 0x57A8);
GAME_FIELD_AT(Vars_C4, view_mode_companion, view_mode_companion, 0x57A9);
GAME_FIELD_AT(Vars_C4, bar_e_flag, bar_e_flag, 0x57AB);
GAME_FIELD_AT(Vars_C4, target_enabled, target_enabled, 0x57AC);
GAME_FIELD_AT(Vars_C4, pause_a, pause_a, 0x57AD);
GAME_FIELD_AT(Vars_C4, post_input_event, post_input_event, 0x57AE);
GAME_FIELD_AT(Vars_C4, post_input_event_01, post_input_event_01, 0x57AF);
GAME_FIELD_AT(Vars_C4, update_map_override, update_map_override, 0x57B0);
GAME_FIELD_AT(Vars_C4, matrix_route_selector, matrix_route_selector, 0x57B1);
GAME_FIELD_AT(Vars_C4, update_tail_condition, update_tail_condition, 0x57B2);
GAME_FIELD_AT(Vars_C4, update_tail_condition_01, update_tail_condition_01, 0x57B3);
GAME_FIELD_AT(Vars_C4, context_started, context_started, 0x57B4);
GAME_FIELD_AT(Vars_C4, context_smooth, context_smooth, 0x57B5);
GAME_FIELD_AT(Vars_C4, origin_adjustment_mode, origin_adjustment_mode, 0x57B6);
GAME_FIELD_AT(Vars_C4, fire_record_pending, fire_record_pending, 0x57B7);
GAME_FIELD_AT(Vars_C4, fire_record_pending_01, fire_record_pending_01, 0x57B8);
GAME_FIELD_AT(Vars_C4, command_next_target_flag, command_next_target_flag, 0x57B9);
GAME_FIELD_AT(Vars_C4, space_command_latch, space_command_latch, 0x57BA);
GAME_FIELD_AT(Vars_C4, space_command_latch_01, space_command_latch_01, 0x57BB);
GAME_FIELD_AT(Vars_C4, pair_override, pair_override, 0x57BC);
GAME_FIELD_AT(Vars_C4, pair_override_01, pair_override_01, 0x57BD);
GAME_FIELD_AT(Vars_C4, schedule_saved_view, schedule_saved_view, 0x57BE);
GAME_FIELD_AT(Vars_C4, redraw_keep_state, redraw_keep_state, 0x57C0);
GAME_FIELD_AT(Vars_C4, tick_clock, tick_clock, 0x57C1);
GAME_FIELD_AT(Vars_C4, message_state_b, message_state_b, 0x57C3);
GAME_FIELD_AT(Vars_C4, mode_table_changed, mode_table_changed, 0x57C5);
GAME_FIELD_AT(Vars_C4, message_state_a, message_state_a, 0x57C6);
GAME_FIELD_AT(Vars_C4, challenge, challenge, 0x57C7);
GAME_FIELD_AT(Vars_C4, challenge_01, challenge_01, 0x57C8);
GAME_FIELD_AT(Vars_C4, expected_code, expected_code, 0x57CB);
GAME_FIELD_AT(Vars_C4, command_return_state, command_return_state, 0x57D3);
GAME_FIELD_AT(Vars_C4, command_return_state_01, command_return_state_01, 0x57D4);
GAME_FIELD_AT(Vars_C4, command_event_counter, command_event_counter, 0x57D5);
GAME_FIELD_AT(Vars_C4, fifth_buffer_used, fifth_buffer_used, 0x57D6);
GAME_FIELD_AT(Vars_C4, volume_fading, volume_fading, 0x57D7);
GAME_FIELD_AT(Vars_C4, player_ready, player_ready, 0x57D8);
GAME_FIELD_AT(Vars_C4, context_readouts, context_readouts, 0x57D9);
GAME_FIELD_AT(Vars_C4, message_flags, message_flags, 0x57DC);
GAME_FIELD_AT(Vars_C4, zoom_flags, zoom_flags, 0x57DD);
GAME_FIELD_AT(Vars_C4, message_ready, message_ready, 0x57DE);
GAME_FIELD_AT(Vars_C4, message_state_c, message_state_c, 0x57E0);
GAME_FIELD_AT(Vars_C4, key_raw, key_raw, 0x57E1);
GAME_FIELD_AT(Vars_C4, key_translated, key_translated, 0x57EB);
GAME_FIELD_AT(Vars_C4, message_buffer_space, message_buffer_space, 0x57F5);
GAME_FIELD_AT(Vars_C4, key_translated_write, key_translated_write, 0x57F6);
GAME_FIELD_AT(Vars_C4, key_write, key_write, 0x57F7);
GAME_FIELD_AT(Vars_C4, message_event_cursor, message_event_cursor, 0x57F8);
GAME_FIELD_AT(Vars_C4, key_count, key_count, 0x57F9);
GAME_FIELD_AT(Vars_C4, text_line, text_line, 0x57FA);
GAME_FIELD_AT(Vars_C4, message_line, message_line, 0x580A);
GAME_FIELD_AT(Vars_C4, sequence_phase, sequence_phase, 0x582A);
GAME_FIELD_AT(Vars_C4, sequence_flag, sequence_flag, 0x582B);
GAME_FIELD_AT(Vars_C4, sequence_step, sequence_step, 0x582C);
GAME_FIELD_AT(Vars_C4, external_input_latch, external_input_latch, 0x582D);
GAME_FIELD_AT(Vars_C4, stick_y, stick_y, 0x582E);
GAME_FIELD_AT(Vars_C4, command_trim_input, command_trim_input, 0x582F);
GAME_FIELD_AT(Vars_C4, stick_x, stick_x, 0x5830);
GAME_FIELD_AT(Vars_C4, stick_y_held, stick_y_held, 0x5831);
GAME_FIELD_AT(Vars_C4, stick_x_held, stick_x_held, 0x5832);
GAME_FIELD_AT(Vars_C4, context_publish_return_mode, context_publish_return_mode, 0x5833);
GAME_FIELD_AT(Vars_C4, menu_context_saved_select_01, menu_context_saved_select_01, 0x5835);
GAME_FIELD_AT(Vars_C4, redraw_first, redraw_first, 0x5836);
GAME_FIELD_AT(Vars_C4, gauge_refresh, gauge_refresh, 0x5837);
GAME_FIELD_AT(Vars_C4, postflight_prefix_gate, postflight_prefix_gate, 0x5838);
GAME_FIELD_AT(Vars_C4, scale_redraws, scale_redraws, 0x583B);
GAME_FIELD_AT(Vars_C4, info_redraws, info_redraws, 0x583C);
GAME_FIELD_AT(Vars_C4, display_update, display_update, 0x583D);
GAME_FIELD_AT(Vars_C4, bar_redraws_a, bar_redraws_a, 0x583E);
GAME_FIELD_AT(Vars_C4, bar_redraws_b, bar_redraws_b, 0x583F);
GAME_FIELD_AT(Vars_C4, bar_redraws_c, bar_redraws_c, 0x5840);
GAME_FIELD_AT(Vars_C4, bar_redraws_e, bar_redraws_e, 0x5842);
GAME_FIELD_AT(Vars_C4, stores_redraws, stores_redraws, 0x5843);
GAME_FIELD_AT(Vars_C4, weapon_redraws, weapon_redraws, 0x5844);
GAME_FIELD_AT(Vars_C4, bar_redraws_d, bar_redraws_d, 0x5845);
GAME_FIELD_AT(Vars_C4, bar_redraws_f, bar_redraws_f, 0x5846);
GAME_FIELD_AT(Vars_C4, script_count, script_count, 0x5847);
GAME_FIELD_AT(Vars_C4, scene_pose_entry, scene_pose_entry, 0x5848);
GAME_FIELD_AT(Vars_C4, postflight_failure_input, postflight_failure_input, 0x5849);
GAME_FIELD_AT(Vars_C4, recorder_mode, recorder_mode, 0x584B);
GAME_FIELD_AT(Vars_C4, mission_level_a, mission_level_a, 0x584C);
GAME_FIELD_AT(Vars_C4, mission_level_b, mission_level_b, 0x584D);
GAME_FIELD_AT(Vars_C4, command_chaff_timer, command_chaff_timer, 0x584E);
GAME_FIELD_AT(Vars_C4, command_flare_timer, command_flare_timer, 0x584F);
GAME_FIELD_AT(Vars_C4, condition_byte_a, condition_byte_a, 0x5850);
GAME_FIELD_AT(Vars_C4, selector_b, selector_b, 0x5851);
GAME_FIELD_AT(Vars_C4, view_octant, view_octant, 0x5854);
GAME_FIELD_AT(Vars_C4, view_octant_01, view_octant_01, 0x5855);
GAME_FIELD_AT(Vars_C4, derived_root, derived_root, 0x5856);
GAME_FIELD_AT(Vars_C4, menu_transition_flag, menu_transition_flag, 0x5857);
GAME_FIELD_AT(Vars_C4, update_mask, update_mask, 0x5858);
GAME_FIELD_AT(Vars_C4, refresh_prepared, refresh_prepared, 0x5859);
GAME_FIELD_AT(Vars_C4, item_flags, item_flags, 0x585A);
GAME_FIELD_AT(Vars_C4, header_byte, header_byte, 0x585B);
GAME_FIELD_AT(Vars_C4, sort_list_count, sort_list_count, 0x585C);
GAME_FIELD_AT(Vars_C4, sort_list_next, sort_list_next, 0x585D);
GAME_FIELD_AT(Vars_C4, emitted_count, emitted_count, 0x585E);
GAME_FIELD_AT(Vars_C4, reverse_count, reverse_count, 0x585F);
GAME_FIELD_AT(Vars_C4, message_kind, message_kind, 0x5860);
GAME_FIELD_AT(Vars_C4, message_redraws, message_redraws, 0x5861);
GAME_FIELD_AT(Vars_C4, message_flags_5862, message_flags_5862, 0x5862);
GAME_FIELD_AT(Vars_C4, message_sound, message_sound, 0x5863);
GAME_FIELD_AT(Vars_C4, cell_checks, cell_checks, 0x5864);
GAME_FIELD_AT(Vars_C4, refresh_alternate, refresh_alternate, 0x5865);
GAME_FIELD_AT(Vars_C4, retain_context, retain_context, 0x5866);
GAME_FIELD_AT(Vars_C4, retain_context_01, retain_context_01, 0x5867);
GAME_FIELD_AT(Vars_C4, selection_active, selection_active, 0x5868);
GAME_FIELD_AT(Vars_C4, selection_active_01, selection_active_01, 0x5869);
GAME_FIELD_AT(Vars_C4, selection_active_02, selection_active_02, 0x586A);
GAME_FIELD_AT(Vars_C4, attitude_band, attitude_band, 0x586B);
GAME_FIELD_AT(Vars_C4, attitude_near, attitude_near, 0x586C);
GAME_FIELD_AT(Vars_C4, postflight_prefix_bits, postflight_prefix_bits, 0x586D);
GAME_FIELD_AT(Vars_C4, threat_events, threat_events, 0x586E);
GAME_FIELD_AT(Vars_C4, player_flags_f, player_flags_f, 0x586F);
GAME_FIELD_AT(Vars_C4, function_key_level, function_key_level, 0x5870);
GAME_FIELD_AT(Vars_C4, message_state_d, message_state_d, 0x5871);
GAME_FIELD_AT(Vars_C4, key_state, key_state, 0x5878);
GAME_FIELD_AT(Vars_C4, key_state_01, key_state_01, 0x5879);
GAME_FIELD_AT(Vars_C4, key_state_02, key_state_02, 0x587A);
GAME_FIELD_AT(Vars_C4, postflight_prefix_tick, postflight_prefix_tick, 0x5883);
GAME_FIELD_AT(Vars_C4, zoom_readout_flags, zoom_readout_flags, 0x5884);
GAME_FIELD_AT(Vars_C4, command_gear_message, command_gear_message, 0x5885);
GAME_FIELD_AT(Vars_C4, info_request, info_request, 0x5886);
GAME_FIELD_AT(Vars_C4, info_delay, info_delay, 0x5887);
GAME_FIELD_AT(Vars_C4, player_flags_e, player_flags_e, 0x5889);
GAME_FIELD_AT(Vars_C4, tone_mute, tone_mute, 0x588A);
GAME_FIELD_AT(Vars_C4, mission_flags_a, mission_flags_a, 0x588B);
GAME_FIELD_AT(Vars_C4, mission_flags_b, mission_flags_b, 0x588C);
GAME_FIELD_AT(Vars_C4, mission_flags_c, mission_flags_c, 0x588D);
GAME_FIELD_AT(Vars_C4, notify_code, notify_code, 0x588E);
GAME_FIELD_AT(Vars_C4, slide_step, slide_step, 0x588F);
GAME_FIELD_AT(Vars_C4, notify_countdown, notify_countdown, 0x5890);
GAME_FIELD_AT(Vars_C4, view_refresh_request, view_refresh_request, 0x5891);
GAME_FIELD_AT(Vars_C4, message_countdown, message_countdown, 0x5892);
GAME_FIELD_AT(Vars_C4, message_time, message_time, 0x5893);
GAME_FIELD_AT(Vars_C4, postflight_reset_remaining, postflight_reset_remaining, 0x5897);
GAME_FIELD_AT(Vars_C4, attempts_left, attempts_left, 0x5898);
GAME_FIELD_AT(Vars_C4, player_flags_a, player_flags_a, 0x5899);
GAME_FIELD_AT(Vars_C4, player_flags_b, player_flags_b, 0x589A);
GAME_FIELD_AT(Vars_C4, condition_met_a, condition_met_a, 0x589B);
GAME_FIELD_AT(Vars_C4, condition_met_b, condition_met_b, 0x589C);
GAME_FIELD_AT(Vars_C4, condition_met_b_01, condition_met_b_01, 0x589D);
GAME_FIELD_AT(Vars_C4, display_selection_flag, display_selection_flag, 0x589E);
GAME_FIELD_AT(Vars_C4, display_selection_flag_01, display_selection_flag_01, 0x589F);
GAME_FIELD_AT(Vars_C4, viewport_mode, viewport_mode, 0x58A0);
GAME_FIELD_AT(Vars_C4, viewport_target, viewport_target, 0x58A1);
GAME_FIELD_AT(Vars_C4, table_clear_mode, table_clear_mode, 0x58A4);
GAME_FIELD_AT(Vars_C4, origin_detail_counter, origin_detail_counter, 0x58A5);
GAME_FIELD_AT(Vars_C4, mode_select, mode_select, 0x58A6);
GAME_FIELD_AT(Vars_C4, scene_dispatch_limit, scene_dispatch_limit, 0x58A7);
GAME_FIELD_AT(Vars_C4, scene_dispatch_limit_previous, scene_dispatch_limit_previous, 0x58A8);
GAME_FIELD_AT(Vars_C4, scene_dispatch_created, scene_dispatch_created, 0x58A9);
GAME_FIELD_AT(Vars_C4, scene_dispatch_admitted, scene_dispatch_admitted, 0x58AA);
GAME_FIELD_AT(Vars_C4, scene_dispatch_aux, scene_dispatch_aux, 0x58AB);
GAME_FIELD_AT(Vars_C4, context_request, context_request, 0x58AC);
GAME_FIELD_AT(Vars_C4, context_gate, context_gate, 0x58AD);
GAME_FIELD_AT(Vars_C4, context_state, context_state, 0x58AE);
GAME_FIELD_AT(Vars_C4, origin_auxiliary_flag, origin_auxiliary_flag, 0x58AF);
GAME_FIELD_AT(Vars_C4, fire_state, fire_state, 0x58B0);
GAME_FIELD_AT(Vars_C4, player_flags_d, player_flags_d, 0x58B1);
GAME_FIELD_AT(Vars_C4, view_side, view_side, 0x58B2);
GAME_FIELD_AT(Vars_C4, player_flags_c, player_flags_c, 0x58B3);
GAME_FIELD_AT(Vars_C4, shoot_cue, shoot_cue, 0x58B4);
GAME_FIELD_AT(Vars_C4, player_flags_g, player_flags_g, 0x58B5);
GAME_FIELD_AT(Vars_C4, position_valid, position_valid, 0x58BB);
GAME_FIELD_AT(Vars_C4, record_rate, record_rate, 0x58BC);
GAME_FIELD_AT(Vars_C4, visit_clock, visit_clock, 0x58BD);
GAME_FIELD_AT(Vars_C4, visit_clock_01, visit_clock_01, 0x58BE);
GAME_FIELD_AT(Vars_C4, phase_word, phase_word, 0x58C0);
GAME_FIELD_AT(Vars_C4, mission_counter, mission_counter, 0x58C2);
GAME_FIELD_AT(Vars_C4, compass_tape, compass_tape, 0x58C4);
GAME_FIELD_AT(Vars_C4, command_word, command_word, 0x58C6);
GAME_FIELD_AT(Vars_C4, crash_flags, crash_flags, 0x58C8);
GAME_FIELD_AT(Vars_C4, status_ca, status_ca, 0x58CA);
GAME_FIELD_AT(Vars_C4, cockpit_flags, u58CC.cockpit_flags, 0x58CC);
GAME_FIELD_AT(Vars_C4, cockpit_flags_byte, u58CC.s58CC.cockpit_flags_byte, 0x58CC);
GAME_FIELD_AT(Vars_C4, schedule_status, u58CC.s58CC.schedule_status, 0x58CD);
GAME_FIELD_AT(Vars_C4, message_state, message_state, 0x58CE);
GAME_FIELD_AT(Vars_C4, update_display_flags, update_display_flags, 0x58D2);
GAME_FIELD_AT(Vars_C4, posted_flags, posted_flags, 0x58D6);
GAME_FIELD_AT(Vars_C4, redraw_state_word, redraw_state_word, 0x58D8);
GAME_FIELD_AT(Vars_C4, stream_skip, u58DA.stream_skip, 0x58DA);
GAME_FIELD_AT(Vars_C4, display_force, u58DA.s58DA.display_force, 0x58DB);
GAME_FIELD_AT(Vars_C4, target_record, target_record, 0x58DC);
GAME_FIELD_AT(Vars_C4, view_record, view_record, 0x58DE);
GAME_FIELD_AT(Vars_C4, readout_maximum, readout_maximum, 0x58E0);
GAME_FIELD_AT(Vars_C4, clip_errors, clip_errors, 0x58EC);
GAME_FIELD_AT(Vars_C4, matrix_side_response, matrix_side_response, 0x58F0);
GAME_FIELD_AT(Vars_C4, gauge_source, gauge_source, 0x58F6);
GAME_FIELD_AT(Vars_C4, altitude_shown, altitude_shown, 0x5900);
GAME_FIELD_AT(Vars_C4, menu_time_pending, menu_time_pending, 0x5904);
GAME_FIELD_AT(Vars_C4, menu_time_total, menu_time_total, 0x5908);
GAME_FIELD_AT(Vars_C4, menu_time_optional, menu_time_optional, 0x590C);
GAME_FIELD_AT(Vars_C4, tick_fixed_offset, tick_fixed_offset, 0x5910);
GAME_FIELD_AT(Vars_C4, menu_time_saved, menu_time_saved, 0x5914);
GAME_FIELD_AT(Vars_C4, redraw_state_long, redraw_state_long, 0x5918);
GAME_FIELD_AT(Vars_C4, menu_table_status, menu_table_status, 0x5928);
GAME_FIELD_AT(Vars_C4, origin_angle_history, origin_angle_history, 0x592A);
GAME_FIELD_AT(Vars_C4, recorder_count, recorder_count, 0x592C);
GAME_FIELD_AT(Vars_C4, playback_count, playback_count, 0x5930);
GAME_FIELD_AT(Vars_C4, extra, extra, 0x5932);
GAME_FIELD_AT(Vars_C4, target_mark, u5936.target_mark, 0x5936);
GAME_FIELD_AT(Vars_C4, target_mark_word, u5936.target_mark_word, 0x5936);
GAME_FIELD_AT(Vars_C4, selection_marker, u593A.selection_marker, 0x593A);
GAME_FIELD_AT(Vars_C4, selection_marker_word, u593A.s593A.selection_marker_word, 0x593A);
GAME_FIELD_AT(Vars_C4, selection_marker_02, u593A.s593A.selection_marker_02, 0x593C);
GAME_FIELD_AT(Vars_C4, postflight_mark, postflight_mark, 0x593E);
GAME_FIELD_AT(Vars_C4, postflight_mark_02, postflight_mark_02, 0x5940);
GAME_FIELD_AT(Vars_C4, load_trim, load_trim, 0x5946);
GAME_FIELD_AT(Vars_C4, condition_key_a, condition_key_a, 0x5948);
GAME_FIELD_AT(Vars_C4, condition_key_b, condition_key_b, 0x594A);
GAME_FIELD_AT(Vars_C4, grid_origin_x, grid_origin_x, 0x594C);
GAME_FIELD_AT(Vars_C4, grid_origin_z, grid_origin_z, 0x594E);
GAME_FIELD_AT(Vars_C4, stick_raw, stick_raw, 0x5950);
GAME_FIELD_AT(Vars_C4, message_colour, message_colour, 0x5952);
GAME_FIELD_AT(Vars_C4, current_colour, u5954.current_colour, 0x5954);
GAME_FIELD_AT(Vars_C4, current_colour_01, u5954.s5954.current_colour_01, 0x5955);
GAME_FIELD_AT(Vars_C4, poly_plane_bits, u5956.poly_plane_bits, 0x5956);
GAME_FIELD_AT(Vars_C4, poly_plane_bits_01, u5956.s5956.poly_plane_bits_01, 0x5957);
GAME_FIELD_AT(Vars_C4, projected_pair, projected_pair, 0x5958);
GAME_FIELD_AT(Vars_C4, projected_pair_02, projected_pair_02, 0x595A);
GAME_FIELD_AT(Vars_C4, poly_mask_end, poly_mask_end, 0x5960);
GAME_FIELD_AT(Vars_C4, poly_mask_source, poly_mask_source, 0x5964);
GAME_FIELD_AT(Vars_C4, poly_plane_offset, poly_plane_offset, 0x5968);
GAME_FIELD_AT(Vars_C4, poly_blit_size, poly_blit_size, 0x596E);
GAME_FIELD_AT(Vars_C4, poly_edges_left, poly_edges_left, 0x5970);
GAME_FIELD_AT(Vars_C4, poly_min_x, poly_min_x, 0x597C);
GAME_FIELD_AT(Vars_C4, poly_max_x, poly_max_x, 0x597E);
GAME_FIELD_AT(Vars_C4, poly_min_y, poly_min_y, 0x5980);
GAME_FIELD_AT(Vars_C4, poly_max_y, poly_max_y, 0x5982);
GAME_FIELD_AT(Vars_C4, line_last_row, line_last_row, 0x5984);
GAME_FIELD_AT(Vars_C4, span_origin, span_origin, 0x5986);
GAME_FIELD_AT(Vars_C4, span_origin_y, span_origin_y, 0x5988);
GAME_FIELD_AT(Vars_C4, hud_centre_x, hud_centre_x, 0x598C);
GAME_FIELD_AT(Vars_C4, record_word_a, record_word_a, 0x5996);
GAME_FIELD_AT(Vars_C4, record_word_b, record_word_b, 0x5998);
GAME_FIELD_AT(Vars_C4, event_flag_byte, u599A.event_flag_byte, 0x599A);
GAME_FIELD_AT(Vars_C4, event_flag_byte_byte, u599A.event_flag_byte_byte, 0x599A);
GAME_FIELD_AT(Vars_C4, pending_command_word_b, u599C.pending_command_word_b, 0x599C);
GAME_FIELD_AT(Vars_C4, pending_command_word_b_byte, u599C.pending_command_word_b_byte, 0x599C);
GAME_FIELD_AT(Vars_C4, error_code, error_code, 0x599E);
GAME_FIELD_AT(Vars_C4, compass_degrees, compass_degrees, 0x59A0);
GAME_FIELD_AT(Vars_C4, tape_shown, tape_shown, 0x59A2);
GAME_FIELD_AT(Vars_C4, gauge_shown, gauge_shown, 0x59A4);
GAME_FIELD_AT(Vars_C4, gauge_shown_02, gauge_shown_02, 0x59A6);
GAME_FIELD_AT(Vars_C4, gauge_shown_04, gauge_shown_04, 0x59A8);
GAME_FIELD_AT(Vars_C4, hud_line_index, hud_line_index, 0x59AA);
GAME_FIELD_AT(Vars_C4, primary_offset, primary_offset, 0x59AC);
GAME_FIELD_AT(Vars_C4, alternate_offset, alternate_offset, 0x59AE);
GAME_FIELD_AT(Vars_C4, alternate_offset_59B0, alternate_offset_59B0, 0x59B0);
GAME_FIELD_AT(Vars_C4, comparison, comparison, 0x59B2);
GAME_FIELD_AT(Vars_C4, stream_mode, u59B4.stream_mode, 0x59B4);
GAME_FIELD_AT(Vars_C4, stream_mode_01, u59B4.s59B4.stream_mode_01, 0x59B5);
GAME_FIELD_AT(Vars_C4, script_record, script_record, 0x59B6);
GAME_FIELD_AT(Vars_C4, script_record_02, script_record_02, 0x59B8);
GAME_FIELD_AT(Vars_C4, origin_selected_offset, origin_selected_offset, 0x59BA);
GAME_FIELD_AT(Vars_C4, cell_packet, u59BC.cell_packet, 0x59BC);
GAME_FIELD_AT(Vars_C4, cell_packet_word, u59BC.cell_packet_word, 0x59BC);
GAME_FIELD_AT(Vars_C4, selected_record, selected_record, 0x59C0);
GAME_FIELD_AT(Vars_C4, context_record, context_record, 0x59C2);
GAME_FIELD_AT(Vars_C4, info_page, info_page, 0x59C4);
GAME_FIELD_AT(Vars_C4, last_placement, last_placement, 0x59C6);
GAME_FIELD_AT(Vars_C4, list_write, list_write, 0x59CA);
GAME_FIELD_AT(Vars_C4, list_end, list_end, 0x5A2E);
GAME_FIELD_AT(Vars_C4, bound_record, bound_record, 0x5A32);
GAME_FIELD_AT(Vars_C4, control_stream, control_stream, 0x5A36);
GAME_FIELD_AT(Vars_C4, aux, aux, 0x5A3A);
GAME_FIELD_AT(Vars_C4, matrix_row_scales, matrix_row_scales, 0x5A3E);
GAME_FIELD_AT(Vars_C4, matrix_row_scales_02, matrix_row_scales_02, 0x5A40);
GAME_FIELD_AT(Vars_C4, zoom_scale, zoom_scale, 0x5A42);
GAME_FIELD_AT(Vars_C4, normalized, normalized, 0x5A4C);
GAME_FIELD_AT(Vars_C4, normalized_02, normalized_02, 0x5A4E);
GAME_FIELD_AT(Vars_C4, normalized_04, normalized_04, 0x5A50);
GAME_FIELD_AT(Vars_C4, control_vector, control_vector, 0x5A52);
GAME_FIELD_AT(Vars_C4, control_vector_08, control_vector_08, 0x5A5A);
GAME_FIELD_AT(Vars_C4, control_vector_0c, control_vector_0c, 0x5A5E);
GAME_FIELD_AT(Vars_C4, tracked_view, tracked_view, 0x5A60);
GAME_FIELD_AT(Vars_C4, position_bias, u5A66.position_bias, 0x5A66);
GAME_FIELD_AT(Vars_C4, position_bias_word, u5A66.position_bias_word, 0x5A66);
GAME_FIELD_AT(Vars_C4, position_bias_08, position_bias_08, 0x5A6E);
GAME_FIELD_AT(Vars_C4, projection_words, projection_words, 0x5A72);
GAME_FIELD_AT(Vars_C4, projection_words_04, projection_words_04, 0x5A76);
GAME_FIELD_AT(Vars_C4, projection_y, projection_y, 0x5A78);
GAME_FIELD_AT(Vars_C4, projection_origin, projection_origin, 0x5A7C);
GAME_FIELD_AT(Vars_C4, projection_origin_04, projection_origin_04, 0x5A80);
GAME_FIELD_AT(Vars_C4, projection_origin_08, projection_origin_08, 0x5A84);
GAME_FIELD_AT(Vars_C4, attitude_a, u5A88.attitude_a, 0x5A88);
GAME_FIELD_AT(Vars_C4, display_mode_zero_threshold, u5A88.s5A88.display_mode_zero_threshold, 0x5A8A);
GAME_FIELD_AT(Vars_C4, heading_angle, u5A8C.heading_angle, 0x5A8C);
GAME_FIELD_AT(Vars_C4, heading_angle_02, u5A8C.s5A8C.heading_angle_02, 0x5A8E);
GAME_FIELD_AT(Vars_C4, attitude_b, u5A90.attitude_b, 0x5A90);
GAME_FIELD_AT(Vars_C4, display_selection_threshold, u5A90.s5A90.display_selection_threshold, 0x5A92);
GAME_FIELD_AT(Vars_C4, view_pan, view_pan, 0x5A94);
GAME_FIELD_AT(Vars_C4, view_rotate, view_rotate, 0x5A96);
GAME_FIELD_AT(Vars_C4, view_rotate_0a, view_rotate_0a, 0x5AA0);
GAME_FIELD_AT(Vars_C4, view_rotate_0c, view_rotate_0c, 0x5AA2);
GAME_FIELD_AT(Vars_C4, view_rotate_0e, view_rotate_0e, 0x5AA4);
GAME_FIELD_AT(Vars_C4, view_depth, view_depth, 0x5AB6);
GAME_FIELD_AT(Vars_C4, bound_shift, bound_shift, 0x5AB8);
GAME_FIELD_AT(Vars_C4, distance_gate, distance_gate, 0x5ABA);
GAME_FIELD_AT(Vars_C4, tracked_pitch, tracked_pitch, 0x5AC0);
GAME_FIELD_AT(Vars_C4, tracked_heading, tracked_heading, 0x5AC2);
GAME_FIELD_AT(Vars_C4, clip_point_04, clip_point_04, 0x5ACA);
GAME_FIELD_AT(Vars_C4, divide_numerator, divide_numerator, 0x5ACC);
GAME_FIELD_AT(Vars_C4, divide_denominator, divide_denominator, 0x5AD0);
GAME_FIELD_AT(Vars_C4, divide_quotient, divide_quotient, 0x5AD2);
GAME_FIELD_AT(Vars_C4, cell_timer, cell_timer, 0x5AD4);
GAME_FIELD_AT(Vars_C4, post_input_countdown, post_input_countdown, 0x5AD6);
GAME_FIELD_AT(Vars_C4, message_shown, message_shown, 0x5ADE);
GAME_FIELD_AT(Vars_C4, message_code, message_code, 0x5AE0);
GAME_FIELD_AT(Vars_C4, message_loaded, message_loaded, 0x5AE2);
GAME_FIELD_AT(Vars_C4, message_drawn, message_drawn, 0x5AE4);
GAME_FIELD_AT(Vars_C4, readout_value, readout_value, 0x5AE6);
GAME_FIELD_AT(Vars_C4, readout_minimum, readout_minimum, 0x5AE8);
GAME_FIELD_AT(Vars_C4, readout_sample, readout_sample, 0x5AF2);
GAME_FIELD_AT(Vars_C4, sample_fraction, u5AF6.sample_fraction, 0x5AF6);
GAME_FIELD_AT(Vars_C4, scene_dispatch_bits, u5AF6.s5AF6.u5AF8.scene_dispatch_bits, 0x5AF8);
GAME_FIELD_AT(Vars_C4, scene_dispatch_bits_01, u5AF6.s5AF6.u5AF8.s5AF8.scene_dispatch_bits_01, 0x5AF9);
GAME_FIELD_AT(Vars_C4, readout_source_valid, readout_source_valid, 0x5AFA);
GAME_FIELD_AT(Vars_C4, previous_seconds, previous_seconds, 0x5B02);
GAME_FIELD_AT(Vars_C4, readout_divisor, readout_divisor, 0x5B0A);
GAME_FIELD_AT(Vars_C4, partial_total, partial_total, 0x5B0E);
GAME_FIELD_AT(Vars_C4, elapsed_total, elapsed_total, 0x5B10);
GAME_FIELD_AT(Vars_C4, notified_total, notified_total, 0x5B14);
GAME_FIELD_AT(Vars_C4, scene_dispatch_shift_x, scene_dispatch_shift_x, 0x5B18);
GAME_FIELD_AT(Vars_C4, scene_dispatch_shift_z, scene_dispatch_shift_z, 0x5B1A);
GAME_FIELD_AT(Vars_C4, scene_dispatch_variant, scene_dispatch_variant, 0x5B1C);
GAME_FIELD_AT(Vars_C4, display_value, display_value, 0x5B1E);
GAME_FIELD_AT(Vars_C4, display_value_bcd, u5B22.display_value_bcd, 0x5B22);
GAME_FIELD_AT(Vars_C4, display_value_bcd_byte, u5B22.s5B22.display_value_bcd_byte, 0x5B22);
GAME_FIELD_AT(Vars_C4, display_value_bcd_02, u5B22.s5B22.u5B24.display_value_bcd_02, 0x5B24);
GAME_FIELD_AT(Vars_C4, display_value_bcd_03, u5B22.s5B22.u5B24.s5B24.display_value_bcd_03, 0x5B25);
GAME_FIELD_AT(Vars_C4, postflight_bcd_tick, postflight_bcd_tick, 0x5B26);
GAME_FIELD_AT(Vars_C4, bound_offset_x, bound_offset_x, 0x5B2A);
GAME_FIELD_AT(Vars_C4, bound_offset_z, bound_offset_z, 0x5B2E);
GAME_FIELD_AT(Vars_C4, shadow_offset_x, shadow_offset_x, 0x5B30);
GAME_FIELD_AT(Vars_C4, shadow_offset_y, shadow_offset_y, 0x5B34);
GAME_FIELD_AT(Vars_C4, shadow_offset_z, shadow_offset_z, 0x5B38);
GAME_FIELD_AT(Vars_C4, position_level, position_level, 0x5B3C);
GAME_FIELD_AT(Vars_C4, magnitude, magnitude, 0x5B40);
GAME_FIELD_AT(Vars_C4, player_limit, player_limit, 0x5B42);
GAME_FIELD_AT(Vars_C4, postflight_range_last, postflight_range_last, 0x5B44);
GAME_FIELD_AT(Vars_C4, range_rate, range_rate, 0x5B46);
GAME_FIELD_AT(Vars_C4, warning_causes, u5B50.warning_causes, 0x5B50);
GAME_FIELD_AT(Vars_C4, matrix_side_status, u5B50.s5B50.matrix_side_status, 0x5B53);
GAME_FIELD_AT(Vars_C4, event_bits, u5B54.event_bits, 0x5B54);
GAME_FIELD_AT(Vars_C4, event_bits_02, u5B54.s5B54.event_bits_02, 0x5B56);
GAME_FIELD_AT(Vars_C4, matrix_side_event_status, u5B54.s5B54.matrix_side_event_status, 0x5B57);
GAME_FIELD_AT(Vars_C4, command_gear_gate, u5B58.command_gear_gate, 0x5B58);
GAME_FIELD_AT(Vars_C4, command_gear_gate_02, u5B58.s5B58.command_gear_gate_02, 0x5B5A);
GAME_FIELD_AT(Vars_C4, sound_flags, u5B58.s5B58.sound_flags, 0x5B5B);
GAME_FIELD_AT(Vars_C4, matrix_side_target_x, matrix_side_target_x, 0x5B5E);
GAME_FIELD_AT(Vars_C4, matrix_side_target_y, matrix_side_target_y, 0x5B60);
GAME_FIELD_AT(Vars_C4, matrix_side_target_z, matrix_side_target_z, 0x5B62);
GAME_FIELD_AT(Vars_C4, sqrt_input, sqrt_input, 0x5B64);
GAME_FIELD_AT(Vars_C4, sqrt_result, sqrt_result, 0x5B68);
GAME_FIELD_AT(Vars_C4, posted_time, posted_time, 0x5B74);
GAME_FIELD_AT(Vars_C4, matrix_transform_rotation, matrix_transform_rotation, 0x5B90);
GAME_FIELD_AT(Vars_C4, bound_matrix, bound_matrix, 0x5BC6);
GAME_FIELD_AT(Vars_C4, view_angle_matrix, view_angle_matrix, 0x5BD8);
GAME_FIELD_AT(Vars_C4, selector_origin, selector_origin, 0x5C3E);
GAME_FIELD_AT(Vars_C4, selector_origin_middle, selector_origin_middle, 0x5C42);
GAME_FIELD_AT(Vars_C4, selector_origin_third, selector_origin_third, 0x5C46);
GAME_FIELD_AT(Vars_C4, origin_smoothed_delta, origin_smoothed_delta, 0x5C4A);
GAME_FIELD_AT(Vars_C4, origin_auxiliary_delta, origin_auxiliary_delta, 0x5C4E);
GAME_FIELD_AT(Vars_C4, origin_auxiliary_delta_04, origin_auxiliary_delta_04, 0x5C52);
GAME_FIELD_AT(Vars_C4, origin_candidate_triple, origin_candidate_triple, 0x5C56);
GAME_FIELD_AT(Vars_C4, slot_table, slot_table, 0x5C72);
GAME_FIELD_AT(Vars_C4, slot_table_08, slot_table_08, 0x5C7A);
GAME_FIELD_AT(Vars_C4, var_C46180, var_C46180, 0x6180);
GAME_FIELD_AT(Vars_C4, list_count, list_count, 0x6182);
GAME_FIELD_AT(Vars_C4, control_records, control_records, 0x6184);
GAME_FIELD_AT(Vars_C4, button_command_flags, button_command_flags, 0x6186);
GAME_FIELD_AT(Vars_C4, button_command_flags_04, button_command_flags_04, 0x618A);
GAME_FIELD_AT(Vars_C4, button_command_flags_06, button_command_flags_06, 0x618C);
GAME_FIELD_AT(Vars_C4, origin_root_preset, u6198.origin_root_preset, 0x6198);
GAME_FIELD_AT(Vars_C4, origin_root_preset_02, u6198.s6198.origin_root_preset_02, 0x619A);
GAME_FIELD_AT(Vars_C4, origin_root_preset_04, origin_root_preset_04, 0x619C);
GAME_FIELD_AT(Vars_C4, origin_root_preset_08, origin_root_preset_08, 0x61A0);
GAME_FIELD_AT(Vars_C4, button_command_level, button_command_level, 0x61AF);
GAME_FIELD_AT(Vars_C4, control_cooldown_1b, control_cooldown_1b, 0x61DA);
GAME_FIELD_AT(Vars_C4, control_budget_02, control_budget_02, 0x61E6);
GAME_FIELD_AT(Vars_C4, space_command_mode, space_command_mode, 0x61E7);
GAME_FIELD_AT(Vars_C4, player_stick, player_stick, 0x61E9);
GAME_FIELD_AT(Vars_C4, player_stick_09, player_stick_09, 0x61F2);
GAME_FIELD_AT(Vars_C4, matrix_side_metric, matrix_side_metric, 0x61F6);
GAME_FIELD_AT(Vars_C4, command_block_flags, command_block_flags, 0x6200);
GAME_FIELD_AT(Vars_C4, control_request, control_request, 0x6201);
GAME_FIELD_AT(Vars_C4, control_request_183, control_request_183, 0x6384);
GAME_FIELD_AT(Vars_C4, secondary_request_flags, u6986.secondary_request_flags, 0x6986);
GAME_FIELD_AT(Vars_C4, secondary_request_flags_byte, u6986.secondary_request_flags_byte, 0x6986);
GAME_FIELD_AT(Vars_C4, workspace_records, u8184.workspace_records, 0x8184);
GAME_FIELD_AT(Vars_C4, workspace_records_word, u8184.workspace_records_word, 0x8184);
GAME_FIELD_AT(Vars_C4, display_vertex_base, u8390.display_vertex_base, 0x8390);
GAME_FIELD_AT(Vars_C4, display_vertex_base_byte, u8390.display_vertex_base_byte, 0x8390);
GAME_FIELD_AT(Vars_C4, display_vertex_base_06, display_vertex_base_06, 0x8396);
GAME_FIELD_AT(Vars_C4, display_vertex_base_08, display_vertex_base_08, 0x8398);
GAME_FIELD_AT(Vars_C4, display_vertex_base_0a, display_vertex_base_0a, 0x839A);
GAME_FIELD_AT(Vars_C4, strip_points, strip_points, 0xAD90);
GAME_FIELD_AT(Vars_C4, strip_points_0c, strip_points_0c, 0xAD9C);
GAME_FIELD_AT(Vars_C4, poly_vertices, uB390.poly_vertices, 0xB390);
GAME_FIELD_AT(Vars_C4, poly_vertices_word, uB390.sB390.poly_vertices_word, 0xB390);
GAME_FIELD_AT(Vars_C4, poly_vertices_02, uB390.sB390.uB392.poly_vertices_02, 0xB392);
GAME_FIELD_AT(Vars_C4, poly_vertices_02_word, uB390.sB390.uB392.sB392.poly_vertices_02_word, 0xB392);
GAME_FIELD_AT(Vars_C4, poly_vertices_04, uB390.sB390.uB392.sB392.uB394.poly_vertices_04, 0xB394);
GAME_FIELD_AT(Vars_C4, poly_vertices_04_word, uB390.sB390.uB392.sB392.uB394.sB394.poly_vertices_04_word, 0xB394);
GAME_FIELD_AT(Vars_C4, poly_vertices_06, uB390.sB390.uB392.sB392.uB394.sB394.poly_vertices_06, 0xB396);
GAME_FIELD_AT(Vars_C4, poly_vertices_08, poly_vertices_08, 0xB398);
GAME_FIELD_AT(Vars_C4, display_secondary_record, display_secondary_record, 0xB432);
GAME_FIELD_AT(Vars_C4, display_secondary_record_02, display_secondary_record_02, 0xB434);
GAME_FIELD_AT(Vars_C4, clip_input, clip_input, 0xBF90);
GAME_FIELD_AT(Vars_C4, segment_points, segment_points, 0xC592);
GAME_FIELD_AT(Vars_C4, segment_points_02, segment_points_02, 0xC594);
GAME_FIELD_AT(Vars_C4, segment_points_04, segment_points_04, 0xC596);
GAME_FIELD_AT(Vars_C4, descriptor_pointers, descriptor_pointers, 0xD790);
GAME_FIELD_AT(Vars_C4, list_buffer, uE2BC.list_buffer, 0xE2BC);
GAME_FIELD_AT(Vars_C4, list_buffer_word, uE2BC.list_buffer_word, 0xE2BC);
GAME_FIELD_AT(Vars_C4, postflight_point_table, postflight_point_table, 0xE71C);
GAME_FIELD_AT(Vars_C4, postflight_point_table_28, postflight_point_table_28, 0xE744);
GAME_FIELD_AT(Vars_C4, depth_keys_source, uE778.depth_keys_source, 0xE778);
GAME_FIELD_AT(Vars_C4, depth_keys_source_word, uE778.depth_keys_source_word, 0xE778);
GAME_FIELD_AT(Vars_C4, depth_keys, depth_keys, 0xE7A4);
GAME_FIELD_AT(Vars_C4, depth_values, depth_values, 0xE7D0);
GAME_FIELD_AT(Vars_C4, depth_order, depth_order, 0xE828);
GAME_FIELD_AT(Vars_C4, crossing_counts, uE854.crossing_counts, 0xE854);
GAME_FIELD_AT(Vars_C4, crossing_counts_word, uE854.crossing_counts_word, 0xE854);
GAME_FIELD_AT(Vars_C4, crossing_last, crossing_last, 0xE85C);
GAME_FIELD_AT(Vars_C4, clip_flags, clip_flags, 0xE874);
GAME_FIELD_AT(Vars_C4, clip_flags_04, clip_flags_04, 0xE878);
GAME_FIELD_AT(Vars_C4, cache_count, cache_count, 0xE988);
GAME_FIELD_AT(Vars_C4, selected_list, selected_list, 0xE98A);
GAME_FIELD_AT(Vars_C4, alternate_list, alternate_list, 0xF6CA);
GAME_FIELD_AT(Vars_C4, anchor_index, anchor_index, 0xFD5A);
GAME_FIELD_AT(Vars_C4, suffix_index, suffix_index, 0xFD5C);
GAME_FIELD_AT(Vars_C4, classified_count, classified_count, 0xFD5E);
GAME_FIELD_AT(Vars_C4, classified_count_42, classified_count_42, 0xFDA0);
GAME_FIELD_AT(Vars_C4, menu_return_word, menu_return_word, 0xFDA2);
GAME_FIELD_AT(Vars_C4, recorder_start, recorder_start, 0xFDA4);
GAME_FIELD_AT(Vars_C4, recorder_size, recorder_size, 0xFDA8);
GAME_FIELD_AT(Vars_C4, recorder_cursor, recorder_cursor, 0xFDAC);
GAME_FIELD_AT(Vars_C4, recorder_words, recorder_words, 0xFDB0);
GAME_FIELD_AT(Vars_C4, recorder_word_cursor, recorder_word_cursor, 0xFDB4);
GAME_FIELD_AT(Vars_C4, playback_words, playback_words, 0xFDB8);
GAME_FIELD_AT(Vars_C4, playback_bytes, playback_bytes, 0xFDBC);
GAME_FIELD_AT(Vars_C4, mode_file_info_pointer, mode_file_info_pointer, 0xFDC4);
GAME_FIELD_AT(Vars_C4, history_count, history_count, 0xFDD0);
GAME_FIELD_AT(Vars_C4, history_next, history_next, 0xFDD1);
GAME_FIELD_AT(Vars_C4, history_record, history_record, 0xFDD2);
GAME_FIELD_AT(Vars_C4, circle_spans_ptr, circle_spans_ptr, 0xFE1C);
GAME_FIELD_AT(Vars_C4, voice_table, voice_table, 0xFE28);
GAME_FIELD_AT(Vars_C4, voice_slots, voice_slots, 0xFE38);
GAME_FIELD_AT(Vars_C4, voice_slots_04, voice_slots_04, 0xFE3C);
GAME_FIELD_AT(Vars_C4, master_volume, uFF26.master_volume, 0xFF26);
GAME_FIELD_AT(Vars_C4, master_volume_word, uFF26.master_volume_word, 0xFF26);
#define Vars_C4_at_depth_table(b) ((gaddr)(b) + 0x1130u)
#define Vars_C4_get_depth_table(b) rd_s8(Vars_C4_at_depth_table(b))
#define Vars_C4_set_depth_table(b, ...) wr_u8(Vars_C4_at_depth_table(b), __VA_ARGS__)
#define Vars_C4_at_scene_pose_table(b) ((gaddr)(b) + 0x2A02u)
#define Vars_C4_get_scene_pose_table(b) rd_s16(Vars_C4_at_scene_pose_table(b))
#define Vars_C4_set_scene_pose_table(b, ...) wr_s16(Vars_C4_at_scene_pose_table(b), __VA_ARGS__)
#define Vars_C4_at_fa18_map_packet_packet_runtime_base_1c4(b) ((gaddr)(b) + 0x2E6Cu)
#define Vars_C4_get_fa18_map_packet_packet_runtime_base_1c4(b) rd_s16(Vars_C4_at_fa18_map_packet_packet_runtime_base_1c4(b))
#define Vars_C4_set_fa18_map_packet_packet_runtime_base_1c4(b, ...) wr_s16(Vars_C4_at_fa18_map_packet_packet_runtime_base_1c4(b), __VA_ARGS__)
#define Vars_C4_at_var_C45658(b) ((gaddr)(b) + 0x5658u)
#define Vars_C4_get_var_C45658(b) rd_u32(Vars_C4_at_var_C45658(b))
#define Vars_C4_set_var_C45658(b, ...) wr_u32(Vars_C4_at_var_C45658(b), __VA_ARGS__)
#define Vars_C4_at_fixed_altitude(b) ((gaddr)(b) + 0x565Cu)
#define Vars_C4_get_fixed_altitude(b) rd_s32(Vars_C4_at_fixed_altitude(b))
#define Vars_C4_set_fixed_altitude(b, ...) wr_s32(Vars_C4_at_fixed_altitude(b), __VA_ARGS__)
#define Vars_C4_at_long_table(b) ((gaddr)(b) + 0x5660u)
#define Vars_C4_get_long_table(b) rd_u32(Vars_C4_at_long_table(b))
#define Vars_C4_set_long_table(b, ...) wr_u32(Vars_C4_at_long_table(b), __VA_ARGS__)
#define Vars_C4_at_context_map_middle_cache(b) ((gaddr)(b) + 0x5664u)
#define Vars_C4_get_context_map_middle_cache(b) rd_u32(Vars_C4_at_context_map_middle_cache(b))
#define Vars_C4_set_context_map_middle_cache(b, ...) wr_u32(Vars_C4_at_context_map_middle_cache(b), __VA_ARGS__)
#define Vars_C4_at_master_volume_target(b) ((gaddr)(b) + 0x5668u)
#define Vars_C4_get_master_volume_target(b) rd_u32(Vars_C4_at_master_volume_target(b))
#define Vars_C4_set_master_volume_target(b, ...) wr_u32(Vars_C4_at_master_volume_target(b), __VA_ARGS__)
#define Vars_C4_at_draw_page(b) ((gaddr)(b) + 0x566Cu)
#define Vars_C4_get_draw_page(b) rd_u16(Vars_C4_at_draw_page(b))
#define Vars_C4_set_draw_page(b, ...) wr_u16(Vars_C4_at_draw_page(b), __VA_ARGS__)
#define Vars_C4_at_page0_plane_table(b) ((gaddr)(b) + 0x566Eu)
#define Vars_C4_get_page0_plane_table(b) rd_u32(Vars_C4_at_page0_plane_table(b))
#define Vars_C4_set_page0_plane_table(b, ...) wr_u32(Vars_C4_at_page0_plane_table(b), __VA_ARGS__)
#define Vars_C4_at_page_plane_table(b) ((gaddr)(b) + 0x56B6u)
#define Vars_C4_get_page_plane_table(b) rd_u32(Vars_C4_at_page_plane_table(b))
#define Vars_C4_set_page_plane_table(b, ...) wr_u32(Vars_C4_at_page_plane_table(b), __VA_ARGS__)
#define Vars_C4_at_page_pointer_table(b) ((gaddr)(b) + 0x56BAu)
#define Vars_C4_get_page_pointer_table(b) rd_u32(Vars_C4_at_page_pointer_table(b))
#define Vars_C4_set_page_pointer_table(b, ...) wr_u32(Vars_C4_at_page_pointer_table(b), __VA_ARGS__)
#define Vars_C4_at_render_buffers_a(b) ((gaddr)(b) + 0x56BEu)
#define Vars_C4_get_render_buffers_a(b) rd_u32(Vars_C4_at_render_buffers_a(b))
#define Vars_C4_set_render_buffers_a(b, ...) wr_u32(Vars_C4_at_render_buffers_a(b), __VA_ARGS__)
#define Vars_C4_at_render_buffers_a_10(b) ((gaddr)(b) + 0x56CEu)
#define Vars_C4_get_render_buffers_a_10(b) rd_u32(Vars_C4_at_render_buffers_a_10(b))
#define Vars_C4_set_render_buffers_a_10(b, ...) wr_u32(Vars_C4_at_render_buffers_a_10(b), __VA_ARGS__)
#define Vars_C4_at_render_buffers_b(b) ((gaddr)(b) + 0x56D2u)
#define Vars_C4_get_render_buffers_b(b) rd_u32(Vars_C4_at_render_buffers_b(b))
#define Vars_C4_set_render_buffers_b(b, ...) wr_u32(Vars_C4_at_render_buffers_b(b), __VA_ARGS__)
#define Vars_C4_at_poly_mask_plane(b) ((gaddr)(b) + 0x56E2u)
#define Vars_C4_get_poly_mask_plane(b) rd_u32(Vars_C4_at_poly_mask_plane(b))
#define Vars_C4_set_poly_mask_plane(b, ...) wr_u32(Vars_C4_at_poly_mask_plane(b), __VA_ARGS__)
#define Vars_C4_at_line_style(b) ((gaddr)(b) + 0x56E6u)
#define Vars_C4_get_line_style(b) rd_u32(Vars_C4_at_line_style(b))
#define Vars_C4_set_line_style(b, ...) wr_u32(Vars_C4_at_line_style(b), __VA_ARGS__)
#define Vars_C4_at_line_style_word(b) ((gaddr)(b) + 0x56E6u)
#define Vars_C4_get_line_style_word(b) rd_u16(Vars_C4_at_line_style_word(b))
#define Vars_C4_set_line_style_word(b, ...) wr_u16(Vars_C4_at_line_style_word(b), __VA_ARGS__)
#define Vars_C4_at_line_planes(b) ((gaddr)(b) + 0x56E7u)
#define Vars_C4_get_line_planes(b) rd_u8(Vars_C4_at_line_planes(b))
#define Vars_C4_set_line_planes(b, ...) wr_u8(Vars_C4_at_line_planes(b), __VA_ARGS__)
#define Vars_C4_at_line_colour(b) ((gaddr)(b) + 0x56E8u)
#define Vars_C4_get_line_colour(b) rd_u16(Vars_C4_at_line_colour(b))
#define Vars_C4_set_line_colour(b, ...) wr_u16(Vars_C4_at_line_colour(b), __VA_ARGS__)
#define Vars_C4_at_line_colour_01(b) ((gaddr)(b) + 0x56E9u)
#define Vars_C4_get_line_colour_01(b) rd_u8(Vars_C4_at_line_colour_01(b))
#define Vars_C4_set_line_colour_01(b, ...) wr_u8(Vars_C4_at_line_colour_01(b), __VA_ARGS__)
#define Vars_C4_at_poly_complement(b) ((gaddr)(b) + 0x56EAu)
#define Vars_C4_get_poly_complement(b) rd_u32(Vars_C4_at_poly_complement(b))
#define Vars_C4_set_poly_complement(b, ...) wr_u32(Vars_C4_at_poly_complement(b), __VA_ARGS__)
#define Vars_C4_at_poly_complement_word(b) ((gaddr)(b) + 0x56EAu)
#define Vars_C4_get_poly_complement_word(b) rd_u16(Vars_C4_at_poly_complement_word(b))
#define Vars_C4_set_poly_complement_word(b, ...) wr_u16(Vars_C4_at_poly_complement_word(b), __VA_ARGS__)
#define Vars_C4_at_point_xor_planes(b) ((gaddr)(b) + 0x56EBu)
#define Vars_C4_get_point_xor_planes(b) rd_u8(Vars_C4_at_point_xor_planes(b))
#define Vars_C4_set_point_xor_planes(b, ...) wr_u8(Vars_C4_at_point_xor_planes(b), __VA_ARGS__)
#define Vars_C4_at_poly_mask_blit(b) ((gaddr)(b) + 0x56ECu)
#define Vars_C4_get_poly_mask_blit(b) rd_u16(Vars_C4_at_poly_mask_blit(b))
#define Vars_C4_set_poly_mask_blit(b, ...) wr_u16(Vars_C4_at_poly_mask_blit(b), __VA_ARGS__)
#define Vars_C4_at_work_x(b) ((gaddr)(b) + 0x56EEu)
#define Vars_C4_get_work_x(b) rd_s32(Vars_C4_at_work_x(b))
#define Vars_C4_set_work_x(b, ...) wr_s32(Vars_C4_at_work_x(b), __VA_ARGS__)
#define Vars_C4_at_work_y(b) ((gaddr)(b) + 0x56F2u)
#define Vars_C4_get_work_y(b) rd_u16(Vars_C4_at_work_y(b))
#define Vars_C4_set_work_y(b, ...) wr_u16(Vars_C4_at_work_y(b), __VA_ARGS__)
#define Vars_C4_at_work_z(b) ((gaddr)(b) + 0x56F6u)
#define Vars_C4_get_work_z(b) rd_s32(Vars_C4_at_work_z(b))
#define Vars_C4_set_work_z(b, ...) wr_s32(Vars_C4_at_work_z(b), __VA_ARGS__)
#define Vars_C4_at_reference_18(b) ((gaddr)(b) + 0x56FAu)
#define Vars_C4_get_reference_18(b) rd_u32(Vars_C4_at_reference_18(b))
#define Vars_C4_set_reference_18(b, ...) wr_u32(Vars_C4_at_reference_18(b), __VA_ARGS__)
#define Vars_C4_at_message_live_cursor_04(b) ((gaddr)(b) + 0x5702u)
#define Vars_C4_get_message_live_cursor_04(b) rd_u32(Vars_C4_at_message_live_cursor_04(b))
#define Vars_C4_set_message_live_cursor_04(b, ...) wr_u32(Vars_C4_at_message_live_cursor_04(b), __VA_ARGS__)
#define Vars_C4_at_message_live_cursor_08(b) ((gaddr)(b) + 0x5706u)
#define Vars_C4_get_message_live_cursor_08(b) rd_u32(Vars_C4_at_message_live_cursor_08(b))
#define Vars_C4_set_message_live_cursor_08(b, ...) wr_u32(Vars_C4_at_message_live_cursor_08(b), __VA_ARGS__)
#define Vars_C4_at_postflight_vector_current(b) ((gaddr)(b) + 0x5716u)
#define Vars_C4_get_postflight_vector_current(b) rd_u32(Vars_C4_at_postflight_vector_current(b))
#define Vars_C4_set_postflight_vector_current(b, ...) wr_u32(Vars_C4_at_postflight_vector_current(b), __VA_ARGS__)
#define Vars_C4_at_postflight_vector_current_04(b) ((gaddr)(b) + 0x571Au)
#define Vars_C4_get_postflight_vector_current_04(b) rd_u32(Vars_C4_at_postflight_vector_current_04(b))
#define Vars_C4_set_postflight_vector_current_04(b, ...) wr_u32(Vars_C4_at_postflight_vector_current_04(b), __VA_ARGS__)
#define Vars_C4_at_postflight_vector_current_08(b) ((gaddr)(b) + 0x571Eu)
#define Vars_C4_get_postflight_vector_current_08(b) rd_u32(Vars_C4_at_postflight_vector_current_08(b))
#define Vars_C4_set_postflight_vector_current_08(b, ...) wr_u32(Vars_C4_at_postflight_vector_current_08(b), __VA_ARGS__)
#define Vars_C4_at_postflight_vector_previous(b) ((gaddr)(b) + 0x5722u)
#define Vars_C4_get_postflight_vector_previous(b) rd_u32(Vars_C4_at_postflight_vector_previous(b))
#define Vars_C4_set_postflight_vector_previous(b, ...) wr_u32(Vars_C4_at_postflight_vector_previous(b), __VA_ARGS__)
#define Vars_C4_at_postflight_vector_previous_04(b) ((gaddr)(b) + 0x5726u)
#define Vars_C4_get_postflight_vector_previous_04(b) rd_u32(Vars_C4_at_postflight_vector_previous_04(b))
#define Vars_C4_set_postflight_vector_previous_04(b, ...) wr_u32(Vars_C4_at_postflight_vector_previous_04(b), __VA_ARGS__)
#define Vars_C4_at_postflight_vector_previous_08(b) ((gaddr)(b) + 0x572Au)
#define Vars_C4_get_postflight_vector_previous_08(b) rd_u32(Vars_C4_at_postflight_vector_previous_08(b))
#define Vars_C4_set_postflight_vector_previous_08(b, ...) wr_u32(Vars_C4_at_postflight_vector_previous_08(b), __VA_ARGS__)
#define Vars_C4_at_post_input_record_list(b) ((gaddr)(b) + 0x573Au)
#define Vars_C4_get_post_input_record_list(b) rd_u32(Vars_C4_at_post_input_record_list(b))
#define Vars_C4_set_post_input_record_list(b, ...) wr_u32(Vars_C4_at_post_input_record_list(b), __VA_ARGS__)
#define Vars_C4_at_message_timer(b) ((gaddr)(b) + 0x573Eu)
#define Vars_C4_get_message_timer(b) rd_u32(Vars_C4_at_message_timer(b))
#define Vars_C4_set_message_timer(b, ...) wr_u32(Vars_C4_at_message_timer(b), __VA_ARGS__)
#define Vars_C4_at_message_delay(b) ((gaddr)(b) + 0x5744u)
#define Vars_C4_get_message_delay(b) rd_u16(Vars_C4_at_message_delay(b))
#define Vars_C4_set_message_delay(b, ...) wr_u16(Vars_C4_at_message_delay(b), __VA_ARGS__)
#define Vars_C4_at_message_queue(b) ((gaddr)(b) + 0x574Au)
#define Vars_C4_get_message_queue(b) rd_u32(Vars_C4_at_message_queue(b))
#define Vars_C4_set_message_queue(b, ...) wr_u32(Vars_C4_at_message_queue(b), __VA_ARGS__)
#define Vars_C4_at_message_queue_word(b) ((gaddr)(b) + 0x574Au)
#define Vars_C4_get_message_queue_word(b) rd_u16(Vars_C4_at_message_queue_word(b))
#define Vars_C4_set_message_queue_word(b, ...) wr_u16(Vars_C4_at_message_queue_word(b), __VA_ARGS__)
#define Vars_C4_at_message_queue_02(b) ((gaddr)(b) + 0x574Cu)
#define Vars_C4_get_message_queue_02(b) rd_u16(Vars_C4_at_message_queue_02(b))
#define Vars_C4_set_message_queue_02(b, ...) wr_u16(Vars_C4_at_message_queue_02(b), __VA_ARGS__)
#define Vars_C4_at_message_queue_28(b) ((gaddr)(b) + 0x5772u)
#define Vars_C4_get_message_queue_28(b) rd_u16(Vars_C4_at_message_queue_28(b))
#define Vars_C4_set_message_queue_28(b, ...) wr_u16(Vars_C4_at_message_queue_28(b), __VA_ARGS__)
#define Vars_C4_at_input_ticks(b) ((gaddr)(b) + 0x5774u)
#define Vars_C4_get_input_ticks(b) rd_u16(Vars_C4_at_input_ticks(b))
#define Vars_C4_set_input_ticks(b, ...) wr_u16(Vars_C4_at_input_ticks(b), __VA_ARGS__)
#define Vars_C4_at_control_accumulator_y(b) ((gaddr)(b) + 0x5778u)
#define Vars_C4_get_control_accumulator_y(b) rd_u16(Vars_C4_at_control_accumulator_y(b))
#define Vars_C4_set_control_accumulator_y(b, ...) wr_u16(Vars_C4_at_control_accumulator_y(b), __VA_ARGS__)
#define Vars_C4_at_control_accumulator_companion(b) ((gaddr)(b) + 0x577Cu)
#define Vars_C4_get_control_accumulator_companion(b) rd_u16(Vars_C4_at_control_accumulator_companion(b))
#define Vars_C4_set_control_accumulator_companion(b, ...) wr_u16(Vars_C4_at_control_accumulator_companion(b), __VA_ARGS__)
#define Vars_C4_at_input_state_word(b) ((gaddr)(b) + 0x577Eu)
#define Vars_C4_get_input_state_word(b) rd_u16(Vars_C4_at_input_state_word(b))
#define Vars_C4_set_input_state_word(b, ...) wr_u16(Vars_C4_at_input_state_word(b), __VA_ARGS__)
#define Vars_C4_at_input_state_mirror(b) ((gaddr)(b) + 0x5780u)
#define Vars_C4_get_input_state_mirror(b) rd_u16(Vars_C4_at_input_state_mirror(b))
#define Vars_C4_set_input_state_mirror(b, ...) wr_u16(Vars_C4_at_input_state_mirror(b), __VA_ARGS__)
#define Vars_C4_at_scene_dispatch_gate(b) ((gaddr)(b) + 0x5782u)
#define Vars_C4_get_scene_dispatch_gate(b) rd_s16(Vars_C4_at_scene_dispatch_gate(b))
#define Vars_C4_set_scene_dispatch_gate(b, ...) wr_s16(Vars_C4_at_scene_dispatch_gate(b), __VA_ARGS__)
#define Vars_C4_at_record_updates_on(b) ((gaddr)(b) + 0x5784u)
#define Vars_C4_get_record_updates_on(b) rd_u8(Vars_C4_at_record_updates_on(b))
#define Vars_C4_set_record_updates_on(b, ...) wr_u8(Vars_C4_at_record_updates_on(b), __VA_ARGS__)
#define Vars_C4_at_context_select(b) ((gaddr)(b) + 0x5785u)
#define Vars_C4_get_context_select(b) rd_u8(Vars_C4_at_context_select(b))
#define Vars_C4_set_context_select(b, ...) wr_u8(Vars_C4_at_context_select(b), __VA_ARGS__)
#define Vars_C4_at_attitude_latch(b) ((gaddr)(b) + 0x5786u)
#define Vars_C4_get_attitude_latch(b) rd_u8(Vars_C4_at_attitude_latch(b))
#define Vars_C4_set_attitude_latch(b, ...) wr_u8(Vars_C4_at_attitude_latch(b), __VA_ARGS__)
#define Vars_C4_at_command_mode_gate(b) ((gaddr)(b) + 0x5787u)
#define Vars_C4_get_command_mode_gate(b) rd_u8(Vars_C4_at_command_mode_gate(b))
#define Vars_C4_set_command_mode_gate(b, ...) wr_u8(Vars_C4_at_command_mode_gate(b), __VA_ARGS__)
#define Vars_C4_at_context_aux(b) ((gaddr)(b) + 0x5788u)
#define Vars_C4_get_context_aux(b) rd_u8(Vars_C4_at_context_aux(b))
#define Vars_C4_set_context_aux(b, ...) wr_u8(Vars_C4_at_context_aux(b), __VA_ARGS__)
#define Vars_C4_at_record_view_flag(b) ((gaddr)(b) + 0x578Au)
#define Vars_C4_get_record_view_flag(b) rd_u8(Vars_C4_at_record_view_flag(b))
#define Vars_C4_set_record_view_flag(b, ...) wr_u8(Vars_C4_at_record_view_flag(b), __VA_ARGS__)
#define Vars_C4_at_menu_context_flag_02(b) ((gaddr)(b) + 0x578Eu)
#define Vars_C4_get_menu_context_flag_02(b) rd_u8(Vars_C4_at_menu_context_flag_02(b))
#define Vars_C4_set_menu_context_flag_02(b, ...) wr_u8(Vars_C4_at_menu_context_flag_02(b), __VA_ARGS__)
#define Vars_C4_at_menu_context_flag_03(b) ((gaddr)(b) + 0x578Fu)
#define Vars_C4_get_menu_context_flag_03(b) rd_u8(Vars_C4_at_menu_context_flag_03(b))
#define Vars_C4_set_menu_context_flag_03(b, ...) wr_u8(Vars_C4_at_menu_context_flag_03(b), __VA_ARGS__)
#define Vars_C4_at_schedule_blocked(b) ((gaddr)(b) + 0x5790u)
#define Vars_C4_get_schedule_blocked(b) rd_u8(Vars_C4_at_schedule_blocked(b))
#define Vars_C4_set_schedule_blocked(b, ...) wr_u8(Vars_C4_at_schedule_blocked(b), __VA_ARGS__)
#define Vars_C4_at_command_enable_gate(b) ((gaddr)(b) + 0x5791u)
#define Vars_C4_get_command_enable_gate(b) rd_u8(Vars_C4_at_command_enable_gate(b))
#define Vars_C4_set_command_enable_gate(b, ...) wr_u8(Vars_C4_at_command_enable_gate(b), __VA_ARGS__)
#define Vars_C4_at_menu_table_action(b) ((gaddr)(b) + 0x5792u)
#define Vars_C4_get_menu_table_action(b) rd_u8(Vars_C4_at_menu_table_action(b))
#define Vars_C4_set_menu_table_action(b, ...) wr_u8(Vars_C4_at_menu_table_action(b), __VA_ARGS__)
#define Vars_C4_at_text_always(b) ((gaddr)(b) + 0x5793u)
#define Vars_C4_get_text_always(b) rd_u8(Vars_C4_at_text_always(b))
#define Vars_C4_set_text_always(b, ...) wr_u8(Vars_C4_at_text_always(b), __VA_ARGS__)
#define Vars_C4_at_post_input_aux(b) ((gaddr)(b) + 0x5795u)
#define Vars_C4_get_post_input_aux(b) rd_u8(Vars_C4_at_post_input_aux(b))
#define Vars_C4_set_post_input_aux(b, ...) wr_u8(Vars_C4_at_post_input_aux(b), __VA_ARGS__)
#define Vars_C4_at_mode_messages_off(b) ((gaddr)(b) + 0x5796u)
#define Vars_C4_get_mode_messages_off(b) rd_u8(Vars_C4_at_mode_messages_off(b))
#define Vars_C4_set_mode_messages_off(b, ...) wr_u8(Vars_C4_at_mode_messages_off(b), __VA_ARGS__)
#define Vars_C4_at_fire_alert_countdown(b) ((gaddr)(b) + 0x5797u)
#define Vars_C4_get_fire_alert_countdown(b) rd_u8(Vars_C4_at_fire_alert_countdown(b))
#define Vars_C4_set_fire_alert_countdown(b, ...) wr_u8(Vars_C4_at_fire_alert_countdown(b), __VA_ARGS__)
#define Vars_C4_at_player_phase(b) ((gaddr)(b) + 0x5798u)
#define Vars_C4_get_player_phase(b) rd_u8(Vars_C4_at_player_phase(b))
#define Vars_C4_set_player_phase(b, ...) wr_u8(Vars_C4_at_player_phase(b), __VA_ARGS__)
#define Vars_C4_at_player_phase_01(b) ((gaddr)(b) + 0x5799u)
#define Vars_C4_get_player_phase_01(b) rd_u8(Vars_C4_at_player_phase_01(b))
#define Vars_C4_set_player_phase_01(b, ...) wr_u8(Vars_C4_at_player_phase_01(b), __VA_ARGS__)
#define Vars_C4_at_command_status_byte(b) ((gaddr)(b) + 0x579Au)
#define Vars_C4_get_command_status_byte(b) rd_u8(Vars_C4_at_command_status_byte(b))
#define Vars_C4_set_command_status_byte(b, ...) wr_u8(Vars_C4_at_command_status_byte(b), __VA_ARGS__)
#define Vars_C4_at_command_status_byte_02(b) ((gaddr)(b) + 0x579Cu)
#define Vars_C4_get_command_status_byte_02(b) rd_u8(Vars_C4_at_command_status_byte_02(b))
#define Vars_C4_set_command_status_byte_02(b, ...) wr_u8(Vars_C4_at_command_status_byte_02(b), __VA_ARGS__)
#define Vars_C4_at_command_status_byte_03(b) ((gaddr)(b) + 0x579Du)
#define Vars_C4_get_command_status_byte_03(b) rd_u8(Vars_C4_at_command_status_byte_03(b))
#define Vars_C4_set_command_status_byte_03(b, ...) wr_u8(Vars_C4_at_command_status_byte_03(b), __VA_ARGS__)
#define Vars_C4_at_command_status_byte_04(b) ((gaddr)(b) + 0x579Eu)
#define Vars_C4_get_command_status_byte_04(b) rd_u8(Vars_C4_at_command_status_byte_04(b))
#define Vars_C4_set_command_status_byte_04(b, ...) wr_u8(Vars_C4_at_command_status_byte_04(b), __VA_ARGS__)
#define Vars_C4_at_command_status_byte_05(b) ((gaddr)(b) + 0x579Fu)
#define Vars_C4_get_command_status_byte_05(b) rd_u8(Vars_C4_at_command_status_byte_05(b))
#define Vars_C4_set_command_status_byte_05(b, ...) wr_u8(Vars_C4_at_command_status_byte_05(b), __VA_ARGS__)
#define Vars_C4_at_scene_root_ready(b) ((gaddr)(b) + 0x57A0u)
#define Vars_C4_get_scene_root_ready(b) rd_u8(Vars_C4_at_scene_root_ready(b))
#define Vars_C4_set_scene_root_ready(b, ...) wr_u8(Vars_C4_at_scene_root_ready(b), __VA_ARGS__)
#define Vars_C4_at_post_input_expired(b) ((gaddr)(b) + 0x57A1u)
#define Vars_C4_get_post_input_expired(b) rd_u8(Vars_C4_at_post_input_expired(b))
#define Vars_C4_set_post_input_expired(b, ...) wr_u8(Vars_C4_at_post_input_expired(b), __VA_ARGS__)
#define Vars_C4_at_keep_line_style(b) ((gaddr)(b) + 0x57A2u)
#define Vars_C4_get_keep_line_style(b) rd_u8(Vars_C4_at_keep_line_style(b))
#define Vars_C4_set_keep_line_style(b, ...) wr_u8(Vars_C4_at_keep_line_style(b), __VA_ARGS__)
#define Vars_C4_at_key_taken(b) ((gaddr)(b) + 0x57A3u)
#define Vars_C4_get_key_taken(b) rd_u8(Vars_C4_at_key_taken(b))
#define Vars_C4_set_key_taken(b, ...) wr_u8(Vars_C4_at_key_taken(b), __VA_ARGS__)
#define Vars_C4_at_fixed_readouts(b) ((gaddr)(b) + 0x57A4u)
#define Vars_C4_get_fixed_readouts(b) rd_u8(Vars_C4_at_fixed_readouts(b))
#define Vars_C4_set_fixed_readouts(b, ...) wr_u8(Vars_C4_at_fixed_readouts(b), __VA_ARGS__)
#define Vars_C4_at_sort_lists_on(b) ((gaddr)(b) + 0x57A5u)
#define Vars_C4_get_sort_lists_on(b) rd_u8(Vars_C4_at_sort_lists_on(b))
#define Vars_C4_set_sort_lists_on(b, ...) wr_u8(Vars_C4_at_sort_lists_on(b), __VA_ARGS__)
#define Vars_C4_at_track_started(b) ((gaddr)(b) + 0x57A6u)
#define Vars_C4_get_track_started(b) rd_u8(Vars_C4_at_track_started(b))
#define Vars_C4_set_track_started(b, ...) wr_u8(Vars_C4_at_track_started(b), __VA_ARGS__)
#define Vars_C4_at_view_mode(b) ((gaddr)(b) + 0x57A7u)
#define Vars_C4_get_view_mode(b) rd_u8(Vars_C4_at_view_mode(b))
#define Vars_C4_set_view_mode(b, ...) wr_u8(Vars_C4_at_view_mode(b), __VA_ARGS__)
#define Vars_C4_at_view_mode_auxiliary(b) ((gaddr)(b) + 0x57A8u)
#define Vars_C4_get_view_mode_auxiliary(b) rd_u8(Vars_C4_at_view_mode_auxiliary(b))
#define Vars_C4_set_view_mode_auxiliary(b, ...) wr_u8(Vars_C4_at_view_mode_auxiliary(b), __VA_ARGS__)
#define Vars_C4_at_view_mode_companion(b) ((gaddr)(b) + 0x57A9u)
#define Vars_C4_get_view_mode_companion(b) rd_u8(Vars_C4_at_view_mode_companion(b))
#define Vars_C4_set_view_mode_companion(b, ...) wr_u8(Vars_C4_at_view_mode_companion(b), __VA_ARGS__)
#define Vars_C4_at_bar_e_flag(b) ((gaddr)(b) + 0x57ABu)
#define Vars_C4_get_bar_e_flag(b) rd_u8(Vars_C4_at_bar_e_flag(b))
#define Vars_C4_set_bar_e_flag(b, ...) wr_u8(Vars_C4_at_bar_e_flag(b), __VA_ARGS__)
#define Vars_C4_at_target_enabled(b) ((gaddr)(b) + 0x57ACu)
#define Vars_C4_get_target_enabled(b) rd_u8(Vars_C4_at_target_enabled(b))
#define Vars_C4_set_target_enabled(b, ...) wr_u8(Vars_C4_at_target_enabled(b), __VA_ARGS__)
#define Vars_C4_at_pause_a(b) ((gaddr)(b) + 0x57ADu)
#define Vars_C4_get_pause_a(b) rd_u8(Vars_C4_at_pause_a(b))
#define Vars_C4_set_pause_a(b, ...) wr_u8(Vars_C4_at_pause_a(b), __VA_ARGS__)
#define Vars_C4_at_post_input_event(b) ((gaddr)(b) + 0x57AEu)
#define Vars_C4_get_post_input_event(b) rd_u8(Vars_C4_at_post_input_event(b))
#define Vars_C4_set_post_input_event(b, ...) wr_u8(Vars_C4_at_post_input_event(b), __VA_ARGS__)
#define Vars_C4_at_post_input_event_01(b) ((gaddr)(b) + 0x57AFu)
#define Vars_C4_get_post_input_event_01(b) rd_u8(Vars_C4_at_post_input_event_01(b))
#define Vars_C4_set_post_input_event_01(b, ...) wr_u8(Vars_C4_at_post_input_event_01(b), __VA_ARGS__)
#define Vars_C4_at_update_map_override(b) ((gaddr)(b) + 0x57B0u)
#define Vars_C4_get_update_map_override(b) rd_u8(Vars_C4_at_update_map_override(b))
#define Vars_C4_set_update_map_override(b, ...) wr_u8(Vars_C4_at_update_map_override(b), __VA_ARGS__)
#define Vars_C4_at_matrix_route_selector(b) ((gaddr)(b) + 0x57B1u)
#define Vars_C4_get_matrix_route_selector(b) rd_s8(Vars_C4_at_matrix_route_selector(b))
#define Vars_C4_set_matrix_route_selector(b, ...) wr_u8(Vars_C4_at_matrix_route_selector(b), __VA_ARGS__)
#define Vars_C4_at_update_tail_condition(b) ((gaddr)(b) + 0x57B2u)
#define Vars_C4_get_update_tail_condition(b) rd_u8(Vars_C4_at_update_tail_condition(b))
#define Vars_C4_set_update_tail_condition(b, ...) wr_u8(Vars_C4_at_update_tail_condition(b), __VA_ARGS__)
#define Vars_C4_at_update_tail_condition_01(b) ((gaddr)(b) + 0x57B3u)
#define Vars_C4_get_update_tail_condition_01(b) rd_u8(Vars_C4_at_update_tail_condition_01(b))
#define Vars_C4_set_update_tail_condition_01(b, ...) wr_u8(Vars_C4_at_update_tail_condition_01(b), __VA_ARGS__)
#define Vars_C4_at_context_started(b) ((gaddr)(b) + 0x57B4u)
#define Vars_C4_get_context_started(b) rd_u8(Vars_C4_at_context_started(b))
#define Vars_C4_set_context_started(b, ...) wr_u8(Vars_C4_at_context_started(b), __VA_ARGS__)
#define Vars_C4_at_context_smooth(b) ((gaddr)(b) + 0x57B5u)
#define Vars_C4_get_context_smooth(b) rd_u8(Vars_C4_at_context_smooth(b))
#define Vars_C4_set_context_smooth(b, ...) wr_u8(Vars_C4_at_context_smooth(b), __VA_ARGS__)
#define Vars_C4_at_origin_adjustment_mode(b) ((gaddr)(b) + 0x57B6u)
#define Vars_C4_get_origin_adjustment_mode(b) rd_u8(Vars_C4_at_origin_adjustment_mode(b))
#define Vars_C4_set_origin_adjustment_mode(b, ...) wr_u8(Vars_C4_at_origin_adjustment_mode(b), __VA_ARGS__)
#define Vars_C4_at_fire_record_pending(b) ((gaddr)(b) + 0x57B7u)
#define Vars_C4_get_fire_record_pending(b) rd_u8(Vars_C4_at_fire_record_pending(b))
#define Vars_C4_set_fire_record_pending(b, ...) wr_u8(Vars_C4_at_fire_record_pending(b), __VA_ARGS__)
#define Vars_C4_at_fire_record_pending_01(b) ((gaddr)(b) + 0x57B8u)
#define Vars_C4_get_fire_record_pending_01(b) rd_u8(Vars_C4_at_fire_record_pending_01(b))
#define Vars_C4_set_fire_record_pending_01(b, ...) wr_u8(Vars_C4_at_fire_record_pending_01(b), __VA_ARGS__)
#define Vars_C4_at_command_next_target_flag(b) ((gaddr)(b) + 0x57B9u)
#define Vars_C4_get_command_next_target_flag(b) rd_u8(Vars_C4_at_command_next_target_flag(b))
#define Vars_C4_set_command_next_target_flag(b, ...) wr_u8(Vars_C4_at_command_next_target_flag(b), __VA_ARGS__)
#define Vars_C4_at_space_command_latch(b) ((gaddr)(b) + 0x57BAu)
#define Vars_C4_get_space_command_latch(b) rd_u8(Vars_C4_at_space_command_latch(b))
#define Vars_C4_set_space_command_latch(b, ...) wr_u8(Vars_C4_at_space_command_latch(b), __VA_ARGS__)
#define Vars_C4_at_space_command_latch_01(b) ((gaddr)(b) + 0x57BBu)
#define Vars_C4_get_space_command_latch_01(b) rd_u8(Vars_C4_at_space_command_latch_01(b))
#define Vars_C4_set_space_command_latch_01(b, ...) wr_u8(Vars_C4_at_space_command_latch_01(b), __VA_ARGS__)
#define Vars_C4_at_pair_override(b) ((gaddr)(b) + 0x57BCu)
#define Vars_C4_get_pair_override(b) rd_u8(Vars_C4_at_pair_override(b))
#define Vars_C4_set_pair_override(b, ...) wr_u8(Vars_C4_at_pair_override(b), __VA_ARGS__)
#define Vars_C4_at_pair_override_01(b) ((gaddr)(b) + 0x57BDu)
#define Vars_C4_get_pair_override_01(b) rd_u8(Vars_C4_at_pair_override_01(b))
#define Vars_C4_set_pair_override_01(b, ...) wr_u8(Vars_C4_at_pair_override_01(b), __VA_ARGS__)
#define Vars_C4_at_schedule_saved_view(b) ((gaddr)(b) + 0x57BEu)
#define Vars_C4_get_schedule_saved_view(b) rd_u8(Vars_C4_at_schedule_saved_view(b))
#define Vars_C4_set_schedule_saved_view(b, ...) wr_u8(Vars_C4_at_schedule_saved_view(b), __VA_ARGS__)
#define Vars_C4_at_redraw_keep_state(b) ((gaddr)(b) + 0x57C0u)
#define Vars_C4_get_redraw_keep_state(b) rd_u8(Vars_C4_at_redraw_keep_state(b))
#define Vars_C4_set_redraw_keep_state(b, ...) wr_u8(Vars_C4_at_redraw_keep_state(b), __VA_ARGS__)
#define Vars_C4_at_tick_clock(b) ((gaddr)(b) + 0x57C1u)
#define Vars_C4_get_tick_clock(b) rd_u8(Vars_C4_at_tick_clock(b))
#define Vars_C4_set_tick_clock(b, ...) wr_u8(Vars_C4_at_tick_clock(b), __VA_ARGS__)
#define Vars_C4_at_message_state_b(b) ((gaddr)(b) + 0x57C3u)
#define Vars_C4_get_message_state_b(b) rd_u8(Vars_C4_at_message_state_b(b))
#define Vars_C4_set_message_state_b(b, ...) wr_u8(Vars_C4_at_message_state_b(b), __VA_ARGS__)
#define Vars_C4_at_mode_table_changed(b) ((gaddr)(b) + 0x57C5u)
#define Vars_C4_get_mode_table_changed(b) rd_u8(Vars_C4_at_mode_table_changed(b))
#define Vars_C4_set_mode_table_changed(b, ...) wr_u8(Vars_C4_at_mode_table_changed(b), __VA_ARGS__)
#define Vars_C4_at_message_state_a(b) ((gaddr)(b) + 0x57C6u)
#define Vars_C4_get_message_state_a(b) rd_u8(Vars_C4_at_message_state_a(b))
#define Vars_C4_set_message_state_a(b, ...) wr_u8(Vars_C4_at_message_state_a(b), __VA_ARGS__)
#define Vars_C4_at_challenge(b) ((gaddr)(b) + 0x57C7u)
#define Vars_C4_get_challenge(b) rd_u8(Vars_C4_at_challenge(b))
#define Vars_C4_set_challenge(b, ...) wr_u8(Vars_C4_at_challenge(b), __VA_ARGS__)
#define Vars_C4_at_challenge_01(b) ((gaddr)(b) + 0x57C8u)
#define Vars_C4_get_challenge_01(b) rd_u8(Vars_C4_at_challenge_01(b))
#define Vars_C4_set_challenge_01(b, ...) wr_u8(Vars_C4_at_challenge_01(b), __VA_ARGS__)
#define Vars_C4_at_expected_code(b) ((gaddr)(b) + 0x57CBu)
#define Vars_C4_get_expected_code(b) rd_u8(Vars_C4_at_expected_code(b))
#define Vars_C4_set_expected_code(b, ...) wr_u8(Vars_C4_at_expected_code(b), __VA_ARGS__)
#define Vars_C4_at_command_return_state(b) ((gaddr)(b) + 0x57D3u)
#define Vars_C4_get_command_return_state(b) rd_u8(Vars_C4_at_command_return_state(b))
#define Vars_C4_set_command_return_state(b, ...) wr_u8(Vars_C4_at_command_return_state(b), __VA_ARGS__)
#define Vars_C4_at_command_return_state_01(b) ((gaddr)(b) + 0x57D4u)
#define Vars_C4_get_command_return_state_01(b) rd_u8(Vars_C4_at_command_return_state_01(b))
#define Vars_C4_set_command_return_state_01(b, ...) wr_u8(Vars_C4_at_command_return_state_01(b), __VA_ARGS__)
#define Vars_C4_at_command_event_counter(b) ((gaddr)(b) + 0x57D5u)
#define Vars_C4_get_command_event_counter(b) rd_u8(Vars_C4_at_command_event_counter(b))
#define Vars_C4_set_command_event_counter(b, ...) wr_u8(Vars_C4_at_command_event_counter(b), __VA_ARGS__)
#define Vars_C4_at_fifth_buffer_used(b) ((gaddr)(b) + 0x57D6u)
#define Vars_C4_get_fifth_buffer_used(b) rd_u8(Vars_C4_at_fifth_buffer_used(b))
#define Vars_C4_set_fifth_buffer_used(b, ...) wr_u8(Vars_C4_at_fifth_buffer_used(b), __VA_ARGS__)
#define Vars_C4_at_volume_fading(b) ((gaddr)(b) + 0x57D7u)
#define Vars_C4_get_volume_fading(b) rd_u8(Vars_C4_at_volume_fading(b))
#define Vars_C4_set_volume_fading(b, ...) wr_u8(Vars_C4_at_volume_fading(b), __VA_ARGS__)
#define Vars_C4_at_player_ready(b) ((gaddr)(b) + 0x57D8u)
#define Vars_C4_get_player_ready(b) rd_u8(Vars_C4_at_player_ready(b))
#define Vars_C4_set_player_ready(b, ...) wr_u8(Vars_C4_at_player_ready(b), __VA_ARGS__)
#define Vars_C4_at_context_readouts(b) ((gaddr)(b) + 0x57D9u)
#define Vars_C4_get_context_readouts(b) rd_u8(Vars_C4_at_context_readouts(b))
#define Vars_C4_set_context_readouts(b, ...) wr_u8(Vars_C4_at_context_readouts(b), __VA_ARGS__)
#define Vars_C4_at_message_flags(b) ((gaddr)(b) + 0x57DCu)
#define Vars_C4_get_message_flags(b) rd_u8(Vars_C4_at_message_flags(b))
#define Vars_C4_set_message_flags(b, ...) wr_u8(Vars_C4_at_message_flags(b), __VA_ARGS__)
#define Vars_C4_at_zoom_flags(b) ((gaddr)(b) + 0x57DDu)
#define Vars_C4_get_zoom_flags(b) rd_u8(Vars_C4_at_zoom_flags(b))
#define Vars_C4_set_zoom_flags(b, ...) wr_u8(Vars_C4_at_zoom_flags(b), __VA_ARGS__)
#define Vars_C4_at_message_ready(b) ((gaddr)(b) + 0x57DEu)
#define Vars_C4_get_message_ready(b) rd_u8(Vars_C4_at_message_ready(b))
#define Vars_C4_set_message_ready(b, ...) wr_u8(Vars_C4_at_message_ready(b), __VA_ARGS__)
#define Vars_C4_at_message_state_c(b) ((gaddr)(b) + 0x57E0u)
#define Vars_C4_get_message_state_c(b) rd_u8(Vars_C4_at_message_state_c(b))
#define Vars_C4_set_message_state_c(b, ...) wr_u8(Vars_C4_at_message_state_c(b), __VA_ARGS__)
#define Vars_C4_at_key_raw(b) ((gaddr)(b) + 0x57E1u)
#define Vars_C4_get_key_raw(b) rd_u8(Vars_C4_at_key_raw(b))
#define Vars_C4_set_key_raw(b, ...) wr_u8(Vars_C4_at_key_raw(b), __VA_ARGS__)
#define Vars_C4_at_key_translated(b) ((gaddr)(b) + 0x57EBu)
#define Vars_C4_get_key_translated(b) rd_u8(Vars_C4_at_key_translated(b))
#define Vars_C4_set_key_translated(b, ...) wr_u8(Vars_C4_at_key_translated(b), __VA_ARGS__)
#define Vars_C4_at_message_buffer_space(b) ((gaddr)(b) + 0x57F5u)
#define Vars_C4_get_message_buffer_space(b) rd_u8(Vars_C4_at_message_buffer_space(b))
#define Vars_C4_set_message_buffer_space(b, ...) wr_u8(Vars_C4_at_message_buffer_space(b), __VA_ARGS__)
#define Vars_C4_at_key_translated_write(b) ((gaddr)(b) + 0x57F6u)
#define Vars_C4_get_key_translated_write(b) rd_u8(Vars_C4_at_key_translated_write(b))
#define Vars_C4_set_key_translated_write(b, ...) wr_u8(Vars_C4_at_key_translated_write(b), __VA_ARGS__)
#define Vars_C4_at_key_write(b) ((gaddr)(b) + 0x57F7u)
#define Vars_C4_get_key_write(b) rd_u8(Vars_C4_at_key_write(b))
#define Vars_C4_set_key_write(b, ...) wr_u8(Vars_C4_at_key_write(b), __VA_ARGS__)
#define Vars_C4_at_message_event_cursor(b) ((gaddr)(b) + 0x57F8u)
#define Vars_C4_get_message_event_cursor(b) rd_u8(Vars_C4_at_message_event_cursor(b))
#define Vars_C4_set_message_event_cursor(b, ...) wr_u8(Vars_C4_at_message_event_cursor(b), __VA_ARGS__)
#define Vars_C4_at_key_count(b) ((gaddr)(b) + 0x57F9u)
#define Vars_C4_get_key_count(b) rd_u8(Vars_C4_at_key_count(b))
#define Vars_C4_set_key_count(b, ...) wr_u8(Vars_C4_at_key_count(b), __VA_ARGS__)
#define Vars_C4_at_text_line(b) ((gaddr)(b) + 0x57FAu)
#define Vars_C4_get_text_line(b) rd_u8(Vars_C4_at_text_line(b))
#define Vars_C4_set_text_line(b, ...) wr_u8(Vars_C4_at_text_line(b), __VA_ARGS__)
#define Vars_C4_at_message_line(b) ((gaddr)(b) + 0x580Au)
#define Vars_C4_get_message_line(b) rd_u8(Vars_C4_at_message_line(b))
#define Vars_C4_set_message_line(b, ...) wr_u8(Vars_C4_at_message_line(b), __VA_ARGS__)
#define Vars_C4_at_sequence_phase(b) ((gaddr)(b) + 0x582Au)
#define Vars_C4_get_sequence_phase(b) rd_u8(Vars_C4_at_sequence_phase(b))
#define Vars_C4_set_sequence_phase(b, ...) wr_u8(Vars_C4_at_sequence_phase(b), __VA_ARGS__)
#define Vars_C4_at_sequence_flag(b) ((gaddr)(b) + 0x582Bu)
#define Vars_C4_get_sequence_flag(b) rd_u8(Vars_C4_at_sequence_flag(b))
#define Vars_C4_set_sequence_flag(b, ...) wr_u8(Vars_C4_at_sequence_flag(b), __VA_ARGS__)
#define Vars_C4_at_sequence_step(b) ((gaddr)(b) + 0x582Cu)
#define Vars_C4_get_sequence_step(b) rd_s8(Vars_C4_at_sequence_step(b))
#define Vars_C4_set_sequence_step(b, ...) wr_u8(Vars_C4_at_sequence_step(b), __VA_ARGS__)
#define Vars_C4_at_external_input_latch(b) ((gaddr)(b) + 0x582Du)
#define Vars_C4_get_external_input_latch(b) rd_u8(Vars_C4_at_external_input_latch(b))
#define Vars_C4_set_external_input_latch(b, ...) wr_u8(Vars_C4_at_external_input_latch(b), __VA_ARGS__)
#define Vars_C4_at_stick_y(b) ((gaddr)(b) + 0x582Eu)
#define Vars_C4_get_stick_y(b) rd_u8(Vars_C4_at_stick_y(b))
#define Vars_C4_set_stick_y(b, ...) wr_u8(Vars_C4_at_stick_y(b), __VA_ARGS__)
#define Vars_C4_at_command_trim_input(b) ((gaddr)(b) + 0x582Fu)
#define Vars_C4_get_command_trim_input(b) rd_u8(Vars_C4_at_command_trim_input(b))
#define Vars_C4_set_command_trim_input(b, ...) wr_u8(Vars_C4_at_command_trim_input(b), __VA_ARGS__)
#define Vars_C4_at_stick_x(b) ((gaddr)(b) + 0x5830u)
#define Vars_C4_get_stick_x(b) rd_u8(Vars_C4_at_stick_x(b))
#define Vars_C4_set_stick_x(b, ...) wr_u8(Vars_C4_at_stick_x(b), __VA_ARGS__)
#define Vars_C4_at_stick_y_held(b) ((gaddr)(b) + 0x5831u)
#define Vars_C4_get_stick_y_held(b) rd_u8(Vars_C4_at_stick_y_held(b))
#define Vars_C4_set_stick_y_held(b, ...) wr_u8(Vars_C4_at_stick_y_held(b), __VA_ARGS__)
#define Vars_C4_at_stick_x_held(b) ((gaddr)(b) + 0x5832u)
#define Vars_C4_get_stick_x_held(b) rd_u8(Vars_C4_at_stick_x_held(b))
#define Vars_C4_set_stick_x_held(b, ...) wr_u8(Vars_C4_at_stick_x_held(b), __VA_ARGS__)
#define Vars_C4_at_context_publish_return_mode(b) ((gaddr)(b) + 0x5833u)
#define Vars_C4_get_context_publish_return_mode(b) rd_u8(Vars_C4_at_context_publish_return_mode(b))
#define Vars_C4_set_context_publish_return_mode(b, ...) wr_u8(Vars_C4_at_context_publish_return_mode(b), __VA_ARGS__)
#define Vars_C4_at_menu_context_saved_select_01(b) ((gaddr)(b) + 0x5835u)
#define Vars_C4_get_menu_context_saved_select_01(b) rd_u8(Vars_C4_at_menu_context_saved_select_01(b))
#define Vars_C4_set_menu_context_saved_select_01(b, ...) wr_u8(Vars_C4_at_menu_context_saved_select_01(b), __VA_ARGS__)
#define Vars_C4_at_redraw_first(b) ((gaddr)(b) + 0x5836u)
#define Vars_C4_get_redraw_first(b) rd_u8(Vars_C4_at_redraw_first(b))
#define Vars_C4_set_redraw_first(b, ...) wr_u8(Vars_C4_at_redraw_first(b), __VA_ARGS__)
#define Vars_C4_at_gauge_refresh(b) ((gaddr)(b) + 0x5837u)
#define Vars_C4_get_gauge_refresh(b) rd_s8(Vars_C4_at_gauge_refresh(b))
#define Vars_C4_set_gauge_refresh(b, ...) wr_u8(Vars_C4_at_gauge_refresh(b), __VA_ARGS__)
#define Vars_C4_at_postflight_prefix_gate(b) ((gaddr)(b) + 0x5838u)
#define Vars_C4_get_postflight_prefix_gate(b) rd_u8(Vars_C4_at_postflight_prefix_gate(b))
#define Vars_C4_set_postflight_prefix_gate(b, ...) wr_u8(Vars_C4_at_postflight_prefix_gate(b), __VA_ARGS__)
#define Vars_C4_at_scale_redraws(b) ((gaddr)(b) + 0x583Bu)
#define Vars_C4_get_scale_redraws(b) rd_u8(Vars_C4_at_scale_redraws(b))
#define Vars_C4_set_scale_redraws(b, ...) wr_u8(Vars_C4_at_scale_redraws(b), __VA_ARGS__)
#define Vars_C4_at_info_redraws(b) ((gaddr)(b) + 0x583Cu)
#define Vars_C4_get_info_redraws(b) rd_u8(Vars_C4_at_info_redraws(b))
#define Vars_C4_set_info_redraws(b, ...) wr_u8(Vars_C4_at_info_redraws(b), __VA_ARGS__)
#define Vars_C4_at_display_update(b) ((gaddr)(b) + 0x583Du)
#define Vars_C4_get_display_update(b) rd_u8(Vars_C4_at_display_update(b))
#define Vars_C4_set_display_update(b, ...) wr_u8(Vars_C4_at_display_update(b), __VA_ARGS__)
#define Vars_C4_at_bar_redraws_a(b) ((gaddr)(b) + 0x583Eu)
#define Vars_C4_get_bar_redraws_a(b) rd_u8(Vars_C4_at_bar_redraws_a(b))
#define Vars_C4_set_bar_redraws_a(b, ...) wr_u8(Vars_C4_at_bar_redraws_a(b), __VA_ARGS__)
#define Vars_C4_at_bar_redraws_b(b) ((gaddr)(b) + 0x583Fu)
#define Vars_C4_get_bar_redraws_b(b) rd_u8(Vars_C4_at_bar_redraws_b(b))
#define Vars_C4_set_bar_redraws_b(b, ...) wr_u8(Vars_C4_at_bar_redraws_b(b), __VA_ARGS__)
#define Vars_C4_at_bar_redraws_c(b) ((gaddr)(b) + 0x5840u)
#define Vars_C4_get_bar_redraws_c(b) rd_u8(Vars_C4_at_bar_redraws_c(b))
#define Vars_C4_set_bar_redraws_c(b, ...) wr_u8(Vars_C4_at_bar_redraws_c(b), __VA_ARGS__)
#define Vars_C4_at_bar_redraws_e(b) ((gaddr)(b) + 0x5842u)
#define Vars_C4_get_bar_redraws_e(b) rd_u8(Vars_C4_at_bar_redraws_e(b))
#define Vars_C4_set_bar_redraws_e(b, ...) wr_u8(Vars_C4_at_bar_redraws_e(b), __VA_ARGS__)
#define Vars_C4_at_stores_redraws(b) ((gaddr)(b) + 0x5843u)
#define Vars_C4_get_stores_redraws(b) rd_u8(Vars_C4_at_stores_redraws(b))
#define Vars_C4_set_stores_redraws(b, ...) wr_u8(Vars_C4_at_stores_redraws(b), __VA_ARGS__)
#define Vars_C4_at_weapon_redraws(b) ((gaddr)(b) + 0x5844u)
#define Vars_C4_get_weapon_redraws(b) rd_u8(Vars_C4_at_weapon_redraws(b))
#define Vars_C4_set_weapon_redraws(b, ...) wr_u8(Vars_C4_at_weapon_redraws(b), __VA_ARGS__)
#define Vars_C4_at_bar_redraws_d(b) ((gaddr)(b) + 0x5845u)
#define Vars_C4_get_bar_redraws_d(b) rd_u8(Vars_C4_at_bar_redraws_d(b))
#define Vars_C4_set_bar_redraws_d(b, ...) wr_u8(Vars_C4_at_bar_redraws_d(b), __VA_ARGS__)
#define Vars_C4_at_bar_redraws_f(b) ((gaddr)(b) + 0x5846u)
#define Vars_C4_get_bar_redraws_f(b) rd_u8(Vars_C4_at_bar_redraws_f(b))
#define Vars_C4_set_bar_redraws_f(b, ...) wr_u8(Vars_C4_at_bar_redraws_f(b), __VA_ARGS__)
#define Vars_C4_at_script_count(b) ((gaddr)(b) + 0x5847u)
#define Vars_C4_get_script_count(b) rd_u8(Vars_C4_at_script_count(b))
#define Vars_C4_set_script_count(b, ...) wr_u8(Vars_C4_at_script_count(b), __VA_ARGS__)
#define Vars_C4_at_scene_pose_entry(b) ((gaddr)(b) + 0x5848u)
#define Vars_C4_get_scene_pose_entry(b) rd_u8(Vars_C4_at_scene_pose_entry(b))
#define Vars_C4_set_scene_pose_entry(b, ...) wr_u8(Vars_C4_at_scene_pose_entry(b), __VA_ARGS__)
#define Vars_C4_at_postflight_failure_input(b) ((gaddr)(b) + 0x5849u)
#define Vars_C4_get_postflight_failure_input(b) rd_u8(Vars_C4_at_postflight_failure_input(b))
#define Vars_C4_set_postflight_failure_input(b, ...) wr_u8(Vars_C4_at_postflight_failure_input(b), __VA_ARGS__)
#define Vars_C4_at_recorder_mode(b) ((gaddr)(b) + 0x584Bu)
#define Vars_C4_get_recorder_mode(b) rd_u8(Vars_C4_at_recorder_mode(b))
#define Vars_C4_set_recorder_mode(b, ...) wr_u8(Vars_C4_at_recorder_mode(b), __VA_ARGS__)
#define Vars_C4_at_mission_level_a(b) ((gaddr)(b) + 0x584Cu)
#define Vars_C4_get_mission_level_a(b) rd_u8(Vars_C4_at_mission_level_a(b))
#define Vars_C4_set_mission_level_a(b, ...) wr_u8(Vars_C4_at_mission_level_a(b), __VA_ARGS__)
#define Vars_C4_at_mission_level_b(b) ((gaddr)(b) + 0x584Du)
#define Vars_C4_get_mission_level_b(b) rd_u8(Vars_C4_at_mission_level_b(b))
#define Vars_C4_set_mission_level_b(b, ...) wr_u8(Vars_C4_at_mission_level_b(b), __VA_ARGS__)
#define Vars_C4_at_command_chaff_timer(b) ((gaddr)(b) + 0x584Eu)
#define Vars_C4_get_command_chaff_timer(b) rd_u8(Vars_C4_at_command_chaff_timer(b))
#define Vars_C4_set_command_chaff_timer(b, ...) wr_u8(Vars_C4_at_command_chaff_timer(b), __VA_ARGS__)
#define Vars_C4_at_command_flare_timer(b) ((gaddr)(b) + 0x584Fu)
#define Vars_C4_get_command_flare_timer(b) rd_u8(Vars_C4_at_command_flare_timer(b))
#define Vars_C4_set_command_flare_timer(b, ...) wr_u8(Vars_C4_at_command_flare_timer(b), __VA_ARGS__)
#define Vars_C4_at_condition_byte_a(b) ((gaddr)(b) + 0x5850u)
#define Vars_C4_get_condition_byte_a(b) rd_s8(Vars_C4_at_condition_byte_a(b))
#define Vars_C4_set_condition_byte_a(b, ...) wr_u8(Vars_C4_at_condition_byte_a(b), __VA_ARGS__)
#define Vars_C4_at_selector_b(b) ((gaddr)(b) + 0x5851u)
#define Vars_C4_get_selector_b(b) rd_u8(Vars_C4_at_selector_b(b))
#define Vars_C4_set_selector_b(b, ...) wr_u8(Vars_C4_at_selector_b(b), __VA_ARGS__)
#define Vars_C4_at_view_octant(b) ((gaddr)(b) + 0x5854u)
#define Vars_C4_get_view_octant(b) rd_u8(Vars_C4_at_view_octant(b))
#define Vars_C4_set_view_octant(b, ...) wr_u8(Vars_C4_at_view_octant(b), __VA_ARGS__)
#define Vars_C4_at_view_octant_01(b) ((gaddr)(b) + 0x5855u)
#define Vars_C4_get_view_octant_01(b) rd_u8(Vars_C4_at_view_octant_01(b))
#define Vars_C4_set_view_octant_01(b, ...) wr_u8(Vars_C4_at_view_octant_01(b), __VA_ARGS__)
#define Vars_C4_at_derived_root(b) ((gaddr)(b) + 0x5856u)
#define Vars_C4_get_derived_root(b) rd_u8(Vars_C4_at_derived_root(b))
#define Vars_C4_set_derived_root(b, ...) wr_u8(Vars_C4_at_derived_root(b), __VA_ARGS__)
#define Vars_C4_at_menu_transition_flag(b) ((gaddr)(b) + 0x5857u)
#define Vars_C4_get_menu_transition_flag(b) rd_u8(Vars_C4_at_menu_transition_flag(b))
#define Vars_C4_set_menu_transition_flag(b, ...) wr_u8(Vars_C4_at_menu_transition_flag(b), __VA_ARGS__)
#define Vars_C4_at_update_mask(b) ((gaddr)(b) + 0x5858u)
#define Vars_C4_get_update_mask(b) rd_u8(Vars_C4_at_update_mask(b))
#define Vars_C4_set_update_mask(b, ...) wr_u8(Vars_C4_at_update_mask(b), __VA_ARGS__)
#define Vars_C4_at_refresh_prepared(b) ((gaddr)(b) + 0x5859u)
#define Vars_C4_get_refresh_prepared(b) rd_u8(Vars_C4_at_refresh_prepared(b))
#define Vars_C4_set_refresh_prepared(b, ...) wr_u8(Vars_C4_at_refresh_prepared(b), __VA_ARGS__)
#define Vars_C4_at_item_flags(b) ((gaddr)(b) + 0x585Au)
#define Vars_C4_get_item_flags(b) rd_u8(Vars_C4_at_item_flags(b))
#define Vars_C4_set_item_flags(b, ...) wr_u8(Vars_C4_at_item_flags(b), __VA_ARGS__)
#define Vars_C4_at_header_byte(b) ((gaddr)(b) + 0x585Bu)
#define Vars_C4_get_header_byte(b) rd_u8(Vars_C4_at_header_byte(b))
#define Vars_C4_set_header_byte(b, ...) wr_u8(Vars_C4_at_header_byte(b), __VA_ARGS__)
#define Vars_C4_at_sort_list_count(b) ((gaddr)(b) + 0x585Cu)
#define Vars_C4_get_sort_list_count(b) rd_u8(Vars_C4_at_sort_list_count(b))
#define Vars_C4_set_sort_list_count(b, ...) wr_u8(Vars_C4_at_sort_list_count(b), __VA_ARGS__)
#define Vars_C4_at_sort_list_next(b) ((gaddr)(b) + 0x585Du)
#define Vars_C4_get_sort_list_next(b) rd_u8(Vars_C4_at_sort_list_next(b))
#define Vars_C4_set_sort_list_next(b, ...) wr_u8(Vars_C4_at_sort_list_next(b), __VA_ARGS__)
#define Vars_C4_at_emitted_count(b) ((gaddr)(b) + 0x585Eu)
#define Vars_C4_get_emitted_count(b) rd_u8(Vars_C4_at_emitted_count(b))
#define Vars_C4_set_emitted_count(b, ...) wr_u8(Vars_C4_at_emitted_count(b), __VA_ARGS__)
#define Vars_C4_at_reverse_count(b) ((gaddr)(b) + 0x585Fu)
#define Vars_C4_get_reverse_count(b) rd_u8(Vars_C4_at_reverse_count(b))
#define Vars_C4_set_reverse_count(b, ...) wr_u8(Vars_C4_at_reverse_count(b), __VA_ARGS__)
#define Vars_C4_at_message_kind(b) ((gaddr)(b) + 0x5860u)
#define Vars_C4_get_message_kind(b) rd_u8(Vars_C4_at_message_kind(b))
#define Vars_C4_set_message_kind(b, ...) wr_u8(Vars_C4_at_message_kind(b), __VA_ARGS__)
#define Vars_C4_at_message_redraws(b) ((gaddr)(b) + 0x5861u)
#define Vars_C4_get_message_redraws(b) rd_u8(Vars_C4_at_message_redraws(b))
#define Vars_C4_set_message_redraws(b, ...) wr_u8(Vars_C4_at_message_redraws(b), __VA_ARGS__)
#define Vars_C4_at_message_flags_5862(b) ((gaddr)(b) + 0x5862u)
#define Vars_C4_get_message_flags_5862(b) rd_u8(Vars_C4_at_message_flags_5862(b))
#define Vars_C4_set_message_flags_5862(b, ...) wr_u8(Vars_C4_at_message_flags_5862(b), __VA_ARGS__)
#define Vars_C4_at_message_sound(b) ((gaddr)(b) + 0x5863u)
#define Vars_C4_get_message_sound(b) rd_u8(Vars_C4_at_message_sound(b))
#define Vars_C4_set_message_sound(b, ...) wr_u8(Vars_C4_at_message_sound(b), __VA_ARGS__)
#define Vars_C4_at_cell_checks(b) ((gaddr)(b) + 0x5864u)
#define Vars_C4_get_cell_checks(b) rd_u8(Vars_C4_at_cell_checks(b))
#define Vars_C4_set_cell_checks(b, ...) wr_u8(Vars_C4_at_cell_checks(b), __VA_ARGS__)
#define Vars_C4_at_refresh_alternate(b) ((gaddr)(b) + 0x5865u)
#define Vars_C4_get_refresh_alternate(b) rd_u8(Vars_C4_at_refresh_alternate(b))
#define Vars_C4_set_refresh_alternate(b, ...) wr_u8(Vars_C4_at_refresh_alternate(b), __VA_ARGS__)
#define Vars_C4_at_retain_context(b) ((gaddr)(b) + 0x5866u)
#define Vars_C4_get_retain_context(b) rd_u8(Vars_C4_at_retain_context(b))
#define Vars_C4_set_retain_context(b, ...) wr_u8(Vars_C4_at_retain_context(b), __VA_ARGS__)
#define Vars_C4_at_retain_context_01(b) ((gaddr)(b) + 0x5867u)
#define Vars_C4_get_retain_context_01(b) rd_u8(Vars_C4_at_retain_context_01(b))
#define Vars_C4_set_retain_context_01(b, ...) wr_u8(Vars_C4_at_retain_context_01(b), __VA_ARGS__)
#define Vars_C4_at_selection_active(b) ((gaddr)(b) + 0x5868u)
#define Vars_C4_get_selection_active(b) rd_u8(Vars_C4_at_selection_active(b))
#define Vars_C4_set_selection_active(b, ...) wr_u8(Vars_C4_at_selection_active(b), __VA_ARGS__)
#define Vars_C4_at_selection_active_01(b) ((gaddr)(b) + 0x5869u)
#define Vars_C4_get_selection_active_01(b) rd_u8(Vars_C4_at_selection_active_01(b))
#define Vars_C4_set_selection_active_01(b, ...) wr_u8(Vars_C4_at_selection_active_01(b), __VA_ARGS__)
#define Vars_C4_at_selection_active_02(b) ((gaddr)(b) + 0x586Au)
#define Vars_C4_get_selection_active_02(b) rd_u8(Vars_C4_at_selection_active_02(b))
#define Vars_C4_set_selection_active_02(b, ...) wr_u8(Vars_C4_at_selection_active_02(b), __VA_ARGS__)
#define Vars_C4_at_attitude_band(b) ((gaddr)(b) + 0x586Bu)
#define Vars_C4_get_attitude_band(b) rd_u8(Vars_C4_at_attitude_band(b))
#define Vars_C4_set_attitude_band(b, ...) wr_u8(Vars_C4_at_attitude_band(b), __VA_ARGS__)
#define Vars_C4_at_attitude_near(b) ((gaddr)(b) + 0x586Cu)
#define Vars_C4_get_attitude_near(b) rd_u8(Vars_C4_at_attitude_near(b))
#define Vars_C4_set_attitude_near(b, ...) wr_u8(Vars_C4_at_attitude_near(b), __VA_ARGS__)
#define Vars_C4_at_postflight_prefix_bits(b) ((gaddr)(b) + 0x586Du)
#define Vars_C4_get_postflight_prefix_bits(b) rd_u8(Vars_C4_at_postflight_prefix_bits(b))
#define Vars_C4_set_postflight_prefix_bits(b, ...) wr_u8(Vars_C4_at_postflight_prefix_bits(b), __VA_ARGS__)
#define Vars_C4_at_threat_events(b) ((gaddr)(b) + 0x586Eu)
#define Vars_C4_get_threat_events(b) rd_u8(Vars_C4_at_threat_events(b))
#define Vars_C4_set_threat_events(b, ...) wr_u8(Vars_C4_at_threat_events(b), __VA_ARGS__)
#define Vars_C4_at_player_flags_f(b) ((gaddr)(b) + 0x586Fu)
#define Vars_C4_get_player_flags_f(b) rd_u8(Vars_C4_at_player_flags_f(b))
#define Vars_C4_set_player_flags_f(b, ...) wr_u8(Vars_C4_at_player_flags_f(b), __VA_ARGS__)
#define Vars_C4_at_function_key_level(b) ((gaddr)(b) + 0x5870u)
#define Vars_C4_get_function_key_level(b) rd_u8(Vars_C4_at_function_key_level(b))
#define Vars_C4_set_function_key_level(b, ...) wr_u8(Vars_C4_at_function_key_level(b), __VA_ARGS__)
#define Vars_C4_at_message_state_d(b) ((gaddr)(b) + 0x5871u)
#define Vars_C4_get_message_state_d(b) rd_u8(Vars_C4_at_message_state_d(b))
#define Vars_C4_set_message_state_d(b, ...) wr_u8(Vars_C4_at_message_state_d(b), __VA_ARGS__)
#define Vars_C4_at_key_state(b) ((gaddr)(b) + 0x5878u)
#define Vars_C4_get_key_state(b) rd_u8(Vars_C4_at_key_state(b))
#define Vars_C4_set_key_state(b, ...) wr_u8(Vars_C4_at_key_state(b), __VA_ARGS__)
#define Vars_C4_at_key_state_01(b) ((gaddr)(b) + 0x5879u)
#define Vars_C4_get_key_state_01(b) rd_u8(Vars_C4_at_key_state_01(b))
#define Vars_C4_set_key_state_01(b, ...) wr_u8(Vars_C4_at_key_state_01(b), __VA_ARGS__)
#define Vars_C4_at_key_state_02(b) ((gaddr)(b) + 0x587Au)
#define Vars_C4_get_key_state_02(b) rd_u8(Vars_C4_at_key_state_02(b))
#define Vars_C4_set_key_state_02(b, ...) wr_u8(Vars_C4_at_key_state_02(b), __VA_ARGS__)
#define Vars_C4_at_postflight_prefix_tick(b) ((gaddr)(b) + 0x5883u)
#define Vars_C4_get_postflight_prefix_tick(b) rd_u8(Vars_C4_at_postflight_prefix_tick(b))
#define Vars_C4_set_postflight_prefix_tick(b, ...) wr_u8(Vars_C4_at_postflight_prefix_tick(b), __VA_ARGS__)
#define Vars_C4_at_zoom_readout_flags(b) ((gaddr)(b) + 0x5884u)
#define Vars_C4_get_zoom_readout_flags(b) rd_u8(Vars_C4_at_zoom_readout_flags(b))
#define Vars_C4_set_zoom_readout_flags(b, ...) wr_u8(Vars_C4_at_zoom_readout_flags(b), __VA_ARGS__)
#define Vars_C4_at_command_gear_message(b) ((gaddr)(b) + 0x5885u)
#define Vars_C4_get_command_gear_message(b) rd_u8(Vars_C4_at_command_gear_message(b))
#define Vars_C4_set_command_gear_message(b, ...) wr_u8(Vars_C4_at_command_gear_message(b), __VA_ARGS__)
#define Vars_C4_at_info_request(b) ((gaddr)(b) + 0x5886u)
#define Vars_C4_get_info_request(b) rd_u8(Vars_C4_at_info_request(b))
#define Vars_C4_set_info_request(b, ...) wr_u8(Vars_C4_at_info_request(b), __VA_ARGS__)
#define Vars_C4_at_info_delay(b) ((gaddr)(b) + 0x5887u)
#define Vars_C4_get_info_delay(b) rd_u8(Vars_C4_at_info_delay(b))
#define Vars_C4_set_info_delay(b, ...) wr_u8(Vars_C4_at_info_delay(b), __VA_ARGS__)
#define Vars_C4_at_player_flags_e(b) ((gaddr)(b) + 0x5889u)
#define Vars_C4_get_player_flags_e(b) rd_u8(Vars_C4_at_player_flags_e(b))
#define Vars_C4_set_player_flags_e(b, ...) wr_u8(Vars_C4_at_player_flags_e(b), __VA_ARGS__)
#define Vars_C4_at_tone_mute(b) ((gaddr)(b) + 0x588Au)
#define Vars_C4_get_tone_mute(b) rd_u8(Vars_C4_at_tone_mute(b))
#define Vars_C4_set_tone_mute(b, ...) wr_u8(Vars_C4_at_tone_mute(b), __VA_ARGS__)
#define Vars_C4_at_mission_flags_a(b) ((gaddr)(b) + 0x588Bu)
#define Vars_C4_get_mission_flags_a(b) rd_u8(Vars_C4_at_mission_flags_a(b))
#define Vars_C4_set_mission_flags_a(b, ...) wr_u8(Vars_C4_at_mission_flags_a(b), __VA_ARGS__)
#define Vars_C4_at_mission_flags_b(b) ((gaddr)(b) + 0x588Cu)
#define Vars_C4_get_mission_flags_b(b) rd_u8(Vars_C4_at_mission_flags_b(b))
#define Vars_C4_set_mission_flags_b(b, ...) wr_u8(Vars_C4_at_mission_flags_b(b), __VA_ARGS__)
#define Vars_C4_at_mission_flags_c(b) ((gaddr)(b) + 0x588Du)
#define Vars_C4_get_mission_flags_c(b) rd_u8(Vars_C4_at_mission_flags_c(b))
#define Vars_C4_set_mission_flags_c(b, ...) wr_u8(Vars_C4_at_mission_flags_c(b), __VA_ARGS__)
#define Vars_C4_at_notify_code(b) ((gaddr)(b) + 0x588Eu)
#define Vars_C4_get_notify_code(b) rd_u8(Vars_C4_at_notify_code(b))
#define Vars_C4_set_notify_code(b, ...) wr_u8(Vars_C4_at_notify_code(b), __VA_ARGS__)
#define Vars_C4_at_slide_step(b) ((gaddr)(b) + 0x588Fu)
#define Vars_C4_get_slide_step(b) rd_u8(Vars_C4_at_slide_step(b))
#define Vars_C4_set_slide_step(b, ...) wr_u8(Vars_C4_at_slide_step(b), __VA_ARGS__)
#define Vars_C4_at_notify_countdown(b) ((gaddr)(b) + 0x5890u)
#define Vars_C4_get_notify_countdown(b) rd_u8(Vars_C4_at_notify_countdown(b))
#define Vars_C4_set_notify_countdown(b, ...) wr_u8(Vars_C4_at_notify_countdown(b), __VA_ARGS__)
#define Vars_C4_at_view_refresh_request(b) ((gaddr)(b) + 0x5891u)
#define Vars_C4_get_view_refresh_request(b) rd_u8(Vars_C4_at_view_refresh_request(b))
#define Vars_C4_set_view_refresh_request(b, ...) wr_u8(Vars_C4_at_view_refresh_request(b), __VA_ARGS__)
#define Vars_C4_at_message_countdown(b) ((gaddr)(b) + 0x5892u)
#define Vars_C4_get_message_countdown(b) rd_u8(Vars_C4_at_message_countdown(b))
#define Vars_C4_set_message_countdown(b, ...) wr_u8(Vars_C4_at_message_countdown(b), __VA_ARGS__)
#define Vars_C4_at_message_time(b) ((gaddr)(b) + 0x5893u)
#define Vars_C4_get_message_time(b) rd_u8(Vars_C4_at_message_time(b))
#define Vars_C4_set_message_time(b, ...) wr_u8(Vars_C4_at_message_time(b), __VA_ARGS__)
#define Vars_C4_at_postflight_reset_remaining(b) ((gaddr)(b) + 0x5897u)
#define Vars_C4_get_postflight_reset_remaining(b) rd_u8(Vars_C4_at_postflight_reset_remaining(b))
#define Vars_C4_set_postflight_reset_remaining(b, ...) wr_u8(Vars_C4_at_postflight_reset_remaining(b), __VA_ARGS__)
#define Vars_C4_at_attempts_left(b) ((gaddr)(b) + 0x5898u)
#define Vars_C4_get_attempts_left(b) rd_u8(Vars_C4_at_attempts_left(b))
#define Vars_C4_set_attempts_left(b, ...) wr_u8(Vars_C4_at_attempts_left(b), __VA_ARGS__)
#define Vars_C4_at_player_flags_a(b) ((gaddr)(b) + 0x5899u)
#define Vars_C4_get_player_flags_a(b) rd_u8(Vars_C4_at_player_flags_a(b))
#define Vars_C4_set_player_flags_a(b, ...) wr_u8(Vars_C4_at_player_flags_a(b), __VA_ARGS__)
#define Vars_C4_at_player_flags_b(b) ((gaddr)(b) + 0x589Au)
#define Vars_C4_get_player_flags_b(b) rd_u8(Vars_C4_at_player_flags_b(b))
#define Vars_C4_set_player_flags_b(b, ...) wr_u8(Vars_C4_at_player_flags_b(b), __VA_ARGS__)
#define Vars_C4_at_condition_met_a(b) ((gaddr)(b) + 0x589Bu)
#define Vars_C4_get_condition_met_a(b) rd_u8(Vars_C4_at_condition_met_a(b))
#define Vars_C4_set_condition_met_a(b, ...) wr_u8(Vars_C4_at_condition_met_a(b), __VA_ARGS__)
#define Vars_C4_at_condition_met_b(b) ((gaddr)(b) + 0x589Cu)
#define Vars_C4_get_condition_met_b(b) rd_u8(Vars_C4_at_condition_met_b(b))
#define Vars_C4_set_condition_met_b(b, ...) wr_u8(Vars_C4_at_condition_met_b(b), __VA_ARGS__)
#define Vars_C4_at_condition_met_b_01(b) ((gaddr)(b) + 0x589Du)
#define Vars_C4_get_condition_met_b_01(b) rd_u8(Vars_C4_at_condition_met_b_01(b))
#define Vars_C4_set_condition_met_b_01(b, ...) wr_u8(Vars_C4_at_condition_met_b_01(b), __VA_ARGS__)
#define Vars_C4_at_display_selection_flag(b) ((gaddr)(b) + 0x589Eu)
#define Vars_C4_get_display_selection_flag(b) rd_u8(Vars_C4_at_display_selection_flag(b))
#define Vars_C4_set_display_selection_flag(b, ...) wr_u8(Vars_C4_at_display_selection_flag(b), __VA_ARGS__)
#define Vars_C4_at_display_selection_flag_01(b) ((gaddr)(b) + 0x589Fu)
#define Vars_C4_get_display_selection_flag_01(b) rd_u8(Vars_C4_at_display_selection_flag_01(b))
#define Vars_C4_set_display_selection_flag_01(b, ...) wr_u8(Vars_C4_at_display_selection_flag_01(b), __VA_ARGS__)
#define Vars_C4_at_viewport_mode(b) ((gaddr)(b) + 0x58A0u)
#define Vars_C4_get_viewport_mode(b) rd_u8(Vars_C4_at_viewport_mode(b))
#define Vars_C4_set_viewport_mode(b, ...) wr_u8(Vars_C4_at_viewport_mode(b), __VA_ARGS__)
#define Vars_C4_at_viewport_target(b) ((gaddr)(b) + 0x58A1u)
#define Vars_C4_get_viewport_target(b) rd_u8(Vars_C4_at_viewport_target(b))
#define Vars_C4_set_viewport_target(b, ...) wr_u8(Vars_C4_at_viewport_target(b), __VA_ARGS__)
#define Vars_C4_at_table_clear_mode(b) ((gaddr)(b) + 0x58A4u)
#define Vars_C4_get_table_clear_mode(b) rd_u8(Vars_C4_at_table_clear_mode(b))
#define Vars_C4_set_table_clear_mode(b, ...) wr_u8(Vars_C4_at_table_clear_mode(b), __VA_ARGS__)
#define Vars_C4_at_origin_detail_counter(b) ((gaddr)(b) + 0x58A5u)
#define Vars_C4_get_origin_detail_counter(b) rd_u8(Vars_C4_at_origin_detail_counter(b))
#define Vars_C4_set_origin_detail_counter(b, ...) wr_u8(Vars_C4_at_origin_detail_counter(b), __VA_ARGS__)
#define Vars_C4_at_mode_select(b) ((gaddr)(b) + 0x58A6u)
#define Vars_C4_get_mode_select(b) rd_u8(Vars_C4_at_mode_select(b))
#define Vars_C4_set_mode_select(b, ...) wr_u8(Vars_C4_at_mode_select(b), __VA_ARGS__)
#define Vars_C4_at_scene_dispatch_limit(b) ((gaddr)(b) + 0x58A7u)
#define Vars_C4_get_scene_dispatch_limit(b) rd_u8(Vars_C4_at_scene_dispatch_limit(b))
#define Vars_C4_set_scene_dispatch_limit(b, ...) wr_u8(Vars_C4_at_scene_dispatch_limit(b), __VA_ARGS__)
#define Vars_C4_at_scene_dispatch_limit_previous(b) ((gaddr)(b) + 0x58A8u)
#define Vars_C4_get_scene_dispatch_limit_previous(b) rd_u8(Vars_C4_at_scene_dispatch_limit_previous(b))
#define Vars_C4_set_scene_dispatch_limit_previous(b, ...) wr_u8(Vars_C4_at_scene_dispatch_limit_previous(b), __VA_ARGS__)
#define Vars_C4_at_scene_dispatch_created(b) ((gaddr)(b) + 0x58A9u)
#define Vars_C4_get_scene_dispatch_created(b) rd_u8(Vars_C4_at_scene_dispatch_created(b))
#define Vars_C4_set_scene_dispatch_created(b, ...) wr_u8(Vars_C4_at_scene_dispatch_created(b), __VA_ARGS__)
#define Vars_C4_at_scene_dispatch_admitted(b) ((gaddr)(b) + 0x58AAu)
#define Vars_C4_get_scene_dispatch_admitted(b) rd_u8(Vars_C4_at_scene_dispatch_admitted(b))
#define Vars_C4_set_scene_dispatch_admitted(b, ...) wr_u8(Vars_C4_at_scene_dispatch_admitted(b), __VA_ARGS__)
#define Vars_C4_at_scene_dispatch_aux(b) ((gaddr)(b) + 0x58ABu)
#define Vars_C4_get_scene_dispatch_aux(b) rd_u8(Vars_C4_at_scene_dispatch_aux(b))
#define Vars_C4_set_scene_dispatch_aux(b, ...) wr_u8(Vars_C4_at_scene_dispatch_aux(b), __VA_ARGS__)
#define Vars_C4_at_context_request(b) ((gaddr)(b) + 0x58ACu)
#define Vars_C4_get_context_request(b) rd_u8(Vars_C4_at_context_request(b))
#define Vars_C4_set_context_request(b, ...) wr_u8(Vars_C4_at_context_request(b), __VA_ARGS__)
#define Vars_C4_at_context_gate(b) ((gaddr)(b) + 0x58ADu)
#define Vars_C4_get_context_gate(b) rd_u8(Vars_C4_at_context_gate(b))
#define Vars_C4_set_context_gate(b, ...) wr_u8(Vars_C4_at_context_gate(b), __VA_ARGS__)
#define Vars_C4_at_context_state(b) ((gaddr)(b) + 0x58AEu)
#define Vars_C4_get_context_state(b) rd_u8(Vars_C4_at_context_state(b))
#define Vars_C4_set_context_state(b, ...) wr_u8(Vars_C4_at_context_state(b), __VA_ARGS__)
#define Vars_C4_at_origin_auxiliary_flag(b) ((gaddr)(b) + 0x58AFu)
#define Vars_C4_get_origin_auxiliary_flag(b) rd_u8(Vars_C4_at_origin_auxiliary_flag(b))
#define Vars_C4_set_origin_auxiliary_flag(b, ...) wr_u8(Vars_C4_at_origin_auxiliary_flag(b), __VA_ARGS__)
#define Vars_C4_at_fire_state(b) ((gaddr)(b) + 0x58B0u)
#define Vars_C4_get_fire_state(b) rd_u8(Vars_C4_at_fire_state(b))
#define Vars_C4_set_fire_state(b, ...) wr_u8(Vars_C4_at_fire_state(b), __VA_ARGS__)
#define Vars_C4_at_player_flags_d(b) ((gaddr)(b) + 0x58B1u)
#define Vars_C4_get_player_flags_d(b) rd_u8(Vars_C4_at_player_flags_d(b))
#define Vars_C4_set_player_flags_d(b, ...) wr_u8(Vars_C4_at_player_flags_d(b), __VA_ARGS__)
#define Vars_C4_at_view_side(b) ((gaddr)(b) + 0x58B2u)
#define Vars_C4_get_view_side(b) rd_u8(Vars_C4_at_view_side(b))
#define Vars_C4_set_view_side(b, ...) wr_u8(Vars_C4_at_view_side(b), __VA_ARGS__)
#define Vars_C4_at_player_flags_c(b) ((gaddr)(b) + 0x58B3u)
#define Vars_C4_get_player_flags_c(b) rd_u8(Vars_C4_at_player_flags_c(b))
#define Vars_C4_set_player_flags_c(b, ...) wr_u8(Vars_C4_at_player_flags_c(b), __VA_ARGS__)
#define Vars_C4_at_shoot_cue(b) ((gaddr)(b) + 0x58B4u)
#define Vars_C4_get_shoot_cue(b) rd_u8(Vars_C4_at_shoot_cue(b))
#define Vars_C4_set_shoot_cue(b, ...) wr_u8(Vars_C4_at_shoot_cue(b), __VA_ARGS__)
#define Vars_C4_at_player_flags_g(b) ((gaddr)(b) + 0x58B5u)
#define Vars_C4_get_player_flags_g(b) rd_u8(Vars_C4_at_player_flags_g(b))
#define Vars_C4_set_player_flags_g(b, ...) wr_u8(Vars_C4_at_player_flags_g(b), __VA_ARGS__)
#define Vars_C4_at_position_valid(b) ((gaddr)(b) + 0x58BBu)
#define Vars_C4_get_position_valid(b) rd_u8(Vars_C4_at_position_valid(b))
#define Vars_C4_set_position_valid(b, ...) wr_u8(Vars_C4_at_position_valid(b), __VA_ARGS__)
#define Vars_C4_at_record_rate(b) ((gaddr)(b) + 0x58BCu)
#define Vars_C4_get_record_rate(b) rd_u8(Vars_C4_at_record_rate(b))
#define Vars_C4_set_record_rate(b, ...) wr_u8(Vars_C4_at_record_rate(b), __VA_ARGS__)
#define Vars_C4_at_visit_clock(b) ((gaddr)(b) + 0x58BDu)
#define Vars_C4_get_visit_clock(b) rd_u8(Vars_C4_at_visit_clock(b))
#define Vars_C4_set_visit_clock(b, ...) wr_u8(Vars_C4_at_visit_clock(b), __VA_ARGS__)
#define Vars_C4_at_visit_clock_01(b) ((gaddr)(b) + 0x58BEu)
#define Vars_C4_get_visit_clock_01(b) rd_u8(Vars_C4_at_visit_clock_01(b))
#define Vars_C4_set_visit_clock_01(b, ...) wr_u8(Vars_C4_at_visit_clock_01(b), __VA_ARGS__)
#define Vars_C4_at_phase_word(b) ((gaddr)(b) + 0x58C0u)
#define Vars_C4_get_phase_word(b) rd_u16(Vars_C4_at_phase_word(b))
#define Vars_C4_set_phase_word(b, ...) wr_u16(Vars_C4_at_phase_word(b), __VA_ARGS__)
#define Vars_C4_at_mission_counter(b) ((gaddr)(b) + 0x58C2u)
#define Vars_C4_get_mission_counter(b) rd_u16(Vars_C4_at_mission_counter(b))
#define Vars_C4_set_mission_counter(b, ...) wr_u16(Vars_C4_at_mission_counter(b), __VA_ARGS__)
#define Vars_C4_at_compass_tape(b) ((gaddr)(b) + 0x58C4u)
#define Vars_C4_get_compass_tape(b) rd_s16(Vars_C4_at_compass_tape(b))
#define Vars_C4_set_compass_tape(b, ...) wr_s16(Vars_C4_at_compass_tape(b), __VA_ARGS__)
#define Vars_C4_at_command_word(b) ((gaddr)(b) + 0x58C6u)
#define Vars_C4_get_command_word(b) rd_u16(Vars_C4_at_command_word(b))
#define Vars_C4_set_command_word(b, ...) wr_u16(Vars_C4_at_command_word(b), __VA_ARGS__)
#define Vars_C4_at_crash_flags(b) ((gaddr)(b) + 0x58C8u)
#define Vars_C4_get_crash_flags(b) rd_u16(Vars_C4_at_crash_flags(b))
#define Vars_C4_set_crash_flags(b, ...) wr_u16(Vars_C4_at_crash_flags(b), __VA_ARGS__)
#define Vars_C4_at_status_ca(b) ((gaddr)(b) + 0x58CAu)
#define Vars_C4_get_status_ca(b) rd_u16(Vars_C4_at_status_ca(b))
#define Vars_C4_set_status_ca(b, ...) wr_u16(Vars_C4_at_status_ca(b), __VA_ARGS__)
#define Vars_C4_at_cockpit_flags(b) ((gaddr)(b) + 0x58CCu)
#define Vars_C4_get_cockpit_flags(b) rd_u16(Vars_C4_at_cockpit_flags(b))
#define Vars_C4_set_cockpit_flags(b, ...) wr_u16(Vars_C4_at_cockpit_flags(b), __VA_ARGS__)
#define Vars_C4_at_cockpit_flags_byte(b) ((gaddr)(b) + 0x58CCu)
#define Vars_C4_get_cockpit_flags_byte(b) rd_u8(Vars_C4_at_cockpit_flags_byte(b))
#define Vars_C4_set_cockpit_flags_byte(b, ...) wr_u8(Vars_C4_at_cockpit_flags_byte(b), __VA_ARGS__)
#define Vars_C4_at_schedule_status(b) ((gaddr)(b) + 0x58CDu)
#define Vars_C4_get_schedule_status(b) rd_u8(Vars_C4_at_schedule_status(b))
#define Vars_C4_set_schedule_status(b, ...) wr_u8(Vars_C4_at_schedule_status(b), __VA_ARGS__)
#define Vars_C4_at_message_state(b) ((gaddr)(b) + 0x58CEu)
#define Vars_C4_get_message_state(b) rd_u16(Vars_C4_at_message_state(b))
#define Vars_C4_set_message_state(b, ...) wr_u16(Vars_C4_at_message_state(b), __VA_ARGS__)
#define Vars_C4_at_update_display_flags(b) ((gaddr)(b) + 0x58D2u)
#define Vars_C4_get_update_display_flags(b) rd_u16(Vars_C4_at_update_display_flags(b))
#define Vars_C4_set_update_display_flags(b, ...) wr_u16(Vars_C4_at_update_display_flags(b), __VA_ARGS__)
#define Vars_C4_at_posted_flags(b) ((gaddr)(b) + 0x58D6u)
#define Vars_C4_get_posted_flags(b) rd_u16(Vars_C4_at_posted_flags(b))
#define Vars_C4_set_posted_flags(b, ...) wr_u16(Vars_C4_at_posted_flags(b), __VA_ARGS__)
#define Vars_C4_at_redraw_state_word(b) ((gaddr)(b) + 0x58D8u)
#define Vars_C4_get_redraw_state_word(b) rd_s16(Vars_C4_at_redraw_state_word(b))
#define Vars_C4_set_redraw_state_word(b, ...) wr_s16(Vars_C4_at_redraw_state_word(b), __VA_ARGS__)
#define Vars_C4_at_stream_skip(b) ((gaddr)(b) + 0x58DAu)
#define Vars_C4_get_stream_skip(b) rd_u16(Vars_C4_at_stream_skip(b))
#define Vars_C4_set_stream_skip(b, ...) wr_u16(Vars_C4_at_stream_skip(b), __VA_ARGS__)
#define Vars_C4_at_display_force(b) ((gaddr)(b) + 0x58DBu)
#define Vars_C4_get_display_force(b) rd_u8(Vars_C4_at_display_force(b))
#define Vars_C4_set_display_force(b, ...) wr_u8(Vars_C4_at_display_force(b), __VA_ARGS__)
#define Vars_C4_at_target_record(b) ((gaddr)(b) + 0x58DCu)
#define Vars_C4_get_target_record(b) rd_u16(Vars_C4_at_target_record(b))
#define Vars_C4_set_target_record(b, ...) wr_u16(Vars_C4_at_target_record(b), __VA_ARGS__)
#define Vars_C4_at_view_record(b) ((gaddr)(b) + 0x58DEu)
#define Vars_C4_get_view_record(b) rd_s16(Vars_C4_at_view_record(b))
#define Vars_C4_set_view_record(b, ...) wr_s16(Vars_C4_at_view_record(b), __VA_ARGS__)
#define Vars_C4_at_readout_maximum(b) ((gaddr)(b) + 0x58E0u)
#define Vars_C4_get_readout_maximum(b) rd_u16(Vars_C4_at_readout_maximum(b))
#define Vars_C4_set_readout_maximum(b, ...) wr_u16(Vars_C4_at_readout_maximum(b), __VA_ARGS__)
#define Vars_C4_at_clip_errors(b) ((gaddr)(b) + 0x58ECu)
#define Vars_C4_get_clip_errors(b) rd_u16(Vars_C4_at_clip_errors(b))
#define Vars_C4_set_clip_errors(b, ...) wr_u16(Vars_C4_at_clip_errors(b), __VA_ARGS__)
#define Vars_C4_at_matrix_side_response(b) ((gaddr)(b) + 0x58F0u)
#define Vars_C4_get_matrix_side_response(b) rd_u16(Vars_C4_at_matrix_side_response(b))
#define Vars_C4_set_matrix_side_response(b, ...) wr_u16(Vars_C4_at_matrix_side_response(b), __VA_ARGS__)
#define Vars_C4_at_gauge_source(b) ((gaddr)(b) + 0x58F6u)
#define Vars_C4_get_gauge_source(b) rd_u16(Vars_C4_at_gauge_source(b))
#define Vars_C4_set_gauge_source(b, ...) wr_u16(Vars_C4_at_gauge_source(b), __VA_ARGS__)
#define Vars_C4_at_altitude_shown(b) ((gaddr)(b) + 0x5900u)
#define Vars_C4_get_altitude_shown(b) rd_u32(Vars_C4_at_altitude_shown(b))
#define Vars_C4_set_altitude_shown(b, ...) wr_u32(Vars_C4_at_altitude_shown(b), __VA_ARGS__)
#define Vars_C4_at_menu_time_pending(b) ((gaddr)(b) + 0x5904u)
#define Vars_C4_get_menu_time_pending(b) rd_u32(Vars_C4_at_menu_time_pending(b))
#define Vars_C4_set_menu_time_pending(b, ...) wr_u32(Vars_C4_at_menu_time_pending(b), __VA_ARGS__)
#define Vars_C4_at_menu_time_total(b) ((gaddr)(b) + 0x5908u)
#define Vars_C4_get_menu_time_total(b) rd_u32(Vars_C4_at_menu_time_total(b))
#define Vars_C4_set_menu_time_total(b, ...) wr_u32(Vars_C4_at_menu_time_total(b), __VA_ARGS__)
#define Vars_C4_at_menu_time_optional(b) ((gaddr)(b) + 0x590Cu)
#define Vars_C4_get_menu_time_optional(b) rd_u32(Vars_C4_at_menu_time_optional(b))
#define Vars_C4_set_menu_time_optional(b, ...) wr_u32(Vars_C4_at_menu_time_optional(b), __VA_ARGS__)
#define Vars_C4_at_tick_fixed_offset(b) ((gaddr)(b) + 0x5910u)
#define Vars_C4_get_tick_fixed_offset(b) rd_u32(Vars_C4_at_tick_fixed_offset(b))
#define Vars_C4_set_tick_fixed_offset(b, ...) wr_u32(Vars_C4_at_tick_fixed_offset(b), __VA_ARGS__)
#define Vars_C4_at_menu_time_saved(b) ((gaddr)(b) + 0x5914u)
#define Vars_C4_get_menu_time_saved(b) rd_u32(Vars_C4_at_menu_time_saved(b))
#define Vars_C4_set_menu_time_saved(b, ...) wr_u32(Vars_C4_at_menu_time_saved(b), __VA_ARGS__)
#define Vars_C4_at_redraw_state_long(b) ((gaddr)(b) + 0x5918u)
#define Vars_C4_get_redraw_state_long(b) rd_u32(Vars_C4_at_redraw_state_long(b))
#define Vars_C4_set_redraw_state_long(b, ...) wr_u32(Vars_C4_at_redraw_state_long(b), __VA_ARGS__)
#define Vars_C4_at_menu_table_status(b) ((gaddr)(b) + 0x5928u)
#define Vars_C4_get_menu_table_status(b) rd_u16(Vars_C4_at_menu_table_status(b))
#define Vars_C4_set_menu_table_status(b, ...) wr_u16(Vars_C4_at_menu_table_status(b), __VA_ARGS__)
#define Vars_C4_at_origin_angle_history(b) ((gaddr)(b) + 0x592Au)
#define Vars_C4_get_origin_angle_history(b) rd_u16(Vars_C4_at_origin_angle_history(b))
#define Vars_C4_set_origin_angle_history(b, ...) wr_u16(Vars_C4_at_origin_angle_history(b), __VA_ARGS__)
#define Vars_C4_at_recorder_count(b) ((gaddr)(b) + 0x592Cu)
#define Vars_C4_get_recorder_count(b) rd_u16(Vars_C4_at_recorder_count(b))
#define Vars_C4_set_recorder_count(b, ...) wr_u16(Vars_C4_at_recorder_count(b), __VA_ARGS__)
#define Vars_C4_at_playback_count(b) ((gaddr)(b) + 0x5930u)
#define Vars_C4_get_playback_count(b) rd_u16(Vars_C4_at_playback_count(b))
#define Vars_C4_set_playback_count(b, ...) wr_u16(Vars_C4_at_playback_count(b), __VA_ARGS__)
#define Vars_C4_at_extra(b) ((gaddr)(b) + 0x5932u)
#define Vars_C4_get_extra(b) rd_u32(Vars_C4_at_extra(b))
#define Vars_C4_set_extra(b, ...) wr_u32(Vars_C4_at_extra(b), __VA_ARGS__)
#define Vars_C4_at_target_mark(b) ((gaddr)(b) + 0x5936u)
#define Vars_C4_get_target_mark(b) rd_u32(Vars_C4_at_target_mark(b))
#define Vars_C4_set_target_mark(b, ...) wr_u32(Vars_C4_at_target_mark(b), __VA_ARGS__)
#define Vars_C4_at_target_mark_word(b) ((gaddr)(b) + 0x5936u)
#define Vars_C4_get_target_mark_word(b) rd_u16(Vars_C4_at_target_mark_word(b))
#define Vars_C4_set_target_mark_word(b, ...) wr_u16(Vars_C4_at_target_mark_word(b), __VA_ARGS__)
#define Vars_C4_at_selection_marker(b) ((gaddr)(b) + 0x593Au)
#define Vars_C4_get_selection_marker(b) rd_u32(Vars_C4_at_selection_marker(b))
#define Vars_C4_set_selection_marker(b, ...) wr_u32(Vars_C4_at_selection_marker(b), __VA_ARGS__)
#define Vars_C4_at_selection_marker_word(b) ((gaddr)(b) + 0x593Au)
#define Vars_C4_get_selection_marker_word(b) rd_s16(Vars_C4_at_selection_marker_word(b))
#define Vars_C4_set_selection_marker_word(b, ...) wr_s16(Vars_C4_at_selection_marker_word(b), __VA_ARGS__)
#define Vars_C4_at_selection_marker_02(b) ((gaddr)(b) + 0x593Cu)
#define Vars_C4_get_selection_marker_02(b) rd_s16(Vars_C4_at_selection_marker_02(b))
#define Vars_C4_set_selection_marker_02(b, ...) wr_s16(Vars_C4_at_selection_marker_02(b), __VA_ARGS__)
#define Vars_C4_at_postflight_mark(b) ((gaddr)(b) + 0x593Eu)
#define Vars_C4_get_postflight_mark(b) rd_u16(Vars_C4_at_postflight_mark(b))
#define Vars_C4_set_postflight_mark(b, ...) wr_u16(Vars_C4_at_postflight_mark(b), __VA_ARGS__)
#define Vars_C4_at_postflight_mark_02(b) ((gaddr)(b) + 0x5940u)
#define Vars_C4_get_postflight_mark_02(b) rd_u16(Vars_C4_at_postflight_mark_02(b))
#define Vars_C4_set_postflight_mark_02(b, ...) wr_u16(Vars_C4_at_postflight_mark_02(b), __VA_ARGS__)
#define Vars_C4_at_load_trim(b) ((gaddr)(b) + 0x5946u)
#define Vars_C4_get_load_trim(b) rd_u16(Vars_C4_at_load_trim(b))
#define Vars_C4_set_load_trim(b, ...) wr_u16(Vars_C4_at_load_trim(b), __VA_ARGS__)
#define Vars_C4_at_condition_key_a(b) ((gaddr)(b) + 0x5948u)
#define Vars_C4_get_condition_key_a(b) rd_s16(Vars_C4_at_condition_key_a(b))
#define Vars_C4_set_condition_key_a(b, ...) wr_s16(Vars_C4_at_condition_key_a(b), __VA_ARGS__)
#define Vars_C4_at_condition_key_b(b) ((gaddr)(b) + 0x594Au)
#define Vars_C4_get_condition_key_b(b) rd_s16(Vars_C4_at_condition_key_b(b))
#define Vars_C4_set_condition_key_b(b, ...) wr_s16(Vars_C4_at_condition_key_b(b), __VA_ARGS__)
#define Vars_C4_at_grid_origin_x(b) ((gaddr)(b) + 0x594Cu)
#define Vars_C4_get_grid_origin_x(b) rd_u16(Vars_C4_at_grid_origin_x(b))
#define Vars_C4_set_grid_origin_x(b, ...) wr_u16(Vars_C4_at_grid_origin_x(b), __VA_ARGS__)
#define Vars_C4_at_grid_origin_z(b) ((gaddr)(b) + 0x594Eu)
#define Vars_C4_get_grid_origin_z(b) rd_u16(Vars_C4_at_grid_origin_z(b))
#define Vars_C4_set_grid_origin_z(b, ...) wr_u16(Vars_C4_at_grid_origin_z(b), __VA_ARGS__)
#define Vars_C4_at_stick_raw(b) ((gaddr)(b) + 0x5950u)
#define Vars_C4_get_stick_raw(b) rd_u16(Vars_C4_at_stick_raw(b))
#define Vars_C4_set_stick_raw(b, ...) wr_u16(Vars_C4_at_stick_raw(b), __VA_ARGS__)
#define Vars_C4_at_message_colour(b) ((gaddr)(b) + 0x5952u)
#define Vars_C4_get_message_colour(b) rd_u16(Vars_C4_at_message_colour(b))
#define Vars_C4_set_message_colour(b, ...) wr_u16(Vars_C4_at_message_colour(b), __VA_ARGS__)
#define Vars_C4_at_current_colour(b) ((gaddr)(b) + 0x5954u)
#define Vars_C4_get_current_colour(b) rd_u16(Vars_C4_at_current_colour(b))
#define Vars_C4_set_current_colour(b, ...) wr_u16(Vars_C4_at_current_colour(b), __VA_ARGS__)
#define Vars_C4_at_current_colour_01(b) ((gaddr)(b) + 0x5955u)
#define Vars_C4_get_current_colour_01(b) rd_u8(Vars_C4_at_current_colour_01(b))
#define Vars_C4_set_current_colour_01(b, ...) wr_u8(Vars_C4_at_current_colour_01(b), __VA_ARGS__)
#define Vars_C4_at_poly_plane_bits(b) ((gaddr)(b) + 0x5956u)
#define Vars_C4_get_poly_plane_bits(b) rd_u16(Vars_C4_at_poly_plane_bits(b))
#define Vars_C4_set_poly_plane_bits(b, ...) wr_u16(Vars_C4_at_poly_plane_bits(b), __VA_ARGS__)
#define Vars_C4_at_poly_plane_bits_01(b) ((gaddr)(b) + 0x5957u)
#define Vars_C4_get_poly_plane_bits_01(b) rd_u8(Vars_C4_at_poly_plane_bits_01(b))
#define Vars_C4_set_poly_plane_bits_01(b, ...) wr_u8(Vars_C4_at_poly_plane_bits_01(b), __VA_ARGS__)
#define Vars_C4_at_projected_pair(b) ((gaddr)(b) + 0x5958u)
#define Vars_C4_get_projected_pair(b) rd_u16(Vars_C4_at_projected_pair(b))
#define Vars_C4_set_projected_pair(b, ...) wr_u16(Vars_C4_at_projected_pair(b), __VA_ARGS__)
#define Vars_C4_at_projected_pair_02(b) ((gaddr)(b) + 0x595Au)
#define Vars_C4_get_projected_pair_02(b) rd_u16(Vars_C4_at_projected_pair_02(b))
#define Vars_C4_set_projected_pair_02(b, ...) wr_u16(Vars_C4_at_projected_pair_02(b), __VA_ARGS__)
#define Vars_C4_at_poly_mask_end(b) ((gaddr)(b) + 0x5960u)
#define Vars_C4_get_poly_mask_end(b) rd_u32(Vars_C4_at_poly_mask_end(b))
#define Vars_C4_set_poly_mask_end(b, ...) wr_u32(Vars_C4_at_poly_mask_end(b), __VA_ARGS__)
#define Vars_C4_at_poly_mask_source(b) ((gaddr)(b) + 0x5964u)
#define Vars_C4_get_poly_mask_source(b) rd_u32(Vars_C4_at_poly_mask_source(b))
#define Vars_C4_set_poly_mask_source(b, ...) wr_u32(Vars_C4_at_poly_mask_source(b), __VA_ARGS__)
#define Vars_C4_at_poly_plane_offset(b) ((gaddr)(b) + 0x5968u)
#define Vars_C4_get_poly_plane_offset(b) rd_u32(Vars_C4_at_poly_plane_offset(b))
#define Vars_C4_set_poly_plane_offset(b, ...) wr_u32(Vars_C4_at_poly_plane_offset(b), __VA_ARGS__)
#define Vars_C4_at_poly_blit_size(b) ((gaddr)(b) + 0x596Eu)
#define Vars_C4_get_poly_blit_size(b) rd_u16(Vars_C4_at_poly_blit_size(b))
#define Vars_C4_set_poly_blit_size(b, ...) wr_u16(Vars_C4_at_poly_blit_size(b), __VA_ARGS__)
#define Vars_C4_at_poly_edges_left(b) ((gaddr)(b) + 0x5970u)
#define Vars_C4_get_poly_edges_left(b) rd_s16(Vars_C4_at_poly_edges_left(b))
#define Vars_C4_set_poly_edges_left(b, ...) wr_s16(Vars_C4_at_poly_edges_left(b), __VA_ARGS__)
#define Vars_C4_at_poly_min_x(b) ((gaddr)(b) + 0x597Cu)
#define Vars_C4_get_poly_min_x(b) rd_s16(Vars_C4_at_poly_min_x(b))
#define Vars_C4_set_poly_min_x(b, ...) wr_s16(Vars_C4_at_poly_min_x(b), __VA_ARGS__)
#define Vars_C4_at_poly_max_x(b) ((gaddr)(b) + 0x597Eu)
#define Vars_C4_get_poly_max_x(b) rd_s16(Vars_C4_at_poly_max_x(b))
#define Vars_C4_set_poly_max_x(b, ...) wr_s16(Vars_C4_at_poly_max_x(b), __VA_ARGS__)
#define Vars_C4_at_poly_min_y(b) ((gaddr)(b) + 0x5980u)
#define Vars_C4_get_poly_min_y(b) rd_u16(Vars_C4_at_poly_min_y(b))
#define Vars_C4_set_poly_min_y(b, ...) wr_u16(Vars_C4_at_poly_min_y(b), __VA_ARGS__)
#define Vars_C4_at_poly_max_y(b) ((gaddr)(b) + 0x5982u)
#define Vars_C4_get_poly_max_y(b) rd_u16(Vars_C4_at_poly_max_y(b))
#define Vars_C4_set_poly_max_y(b, ...) wr_u16(Vars_C4_at_poly_max_y(b), __VA_ARGS__)
#define Vars_C4_at_line_last_row(b) ((gaddr)(b) + 0x5984u)
#define Vars_C4_get_line_last_row(b) rd_u16(Vars_C4_at_line_last_row(b))
#define Vars_C4_set_line_last_row(b, ...) wr_u16(Vars_C4_at_line_last_row(b), __VA_ARGS__)
#define Vars_C4_at_span_origin(b) ((gaddr)(b) + 0x5986u)
#define Vars_C4_get_span_origin(b) rd_u16(Vars_C4_at_span_origin(b))
#define Vars_C4_set_span_origin(b, ...) wr_u16(Vars_C4_at_span_origin(b), __VA_ARGS__)
#define Vars_C4_at_span_origin_y(b) ((gaddr)(b) + 0x5988u)
#define Vars_C4_get_span_origin_y(b) rd_s16(Vars_C4_at_span_origin_y(b))
#define Vars_C4_set_span_origin_y(b, ...) wr_s16(Vars_C4_at_span_origin_y(b), __VA_ARGS__)
#define Vars_C4_at_hud_centre_x(b) ((gaddr)(b) + 0x598Cu)
#define Vars_C4_get_hud_centre_x(b) rd_s16(Vars_C4_at_hud_centre_x(b))
#define Vars_C4_set_hud_centre_x(b, ...) wr_s16(Vars_C4_at_hud_centre_x(b), __VA_ARGS__)
#define Vars_C4_at_record_word_a(b) ((gaddr)(b) + 0x5996u)
#define Vars_C4_get_record_word_a(b) rd_u16(Vars_C4_at_record_word_a(b))
#define Vars_C4_set_record_word_a(b, ...) wr_u16(Vars_C4_at_record_word_a(b), __VA_ARGS__)
#define Vars_C4_at_record_word_b(b) ((gaddr)(b) + 0x5998u)
#define Vars_C4_get_record_word_b(b) rd_u16(Vars_C4_at_record_word_b(b))
#define Vars_C4_set_record_word_b(b, ...) wr_u16(Vars_C4_at_record_word_b(b), __VA_ARGS__)
#define Vars_C4_at_event_flag_byte(b) ((gaddr)(b) + 0x599Au)
#define Vars_C4_get_event_flag_byte(b) rd_u16(Vars_C4_at_event_flag_byte(b))
#define Vars_C4_set_event_flag_byte(b, ...) wr_u16(Vars_C4_at_event_flag_byte(b), __VA_ARGS__)
#define Vars_C4_at_event_flag_byte_byte(b) ((gaddr)(b) + 0x599Au)
#define Vars_C4_get_event_flag_byte_byte(b) rd_u8(Vars_C4_at_event_flag_byte_byte(b))
#define Vars_C4_set_event_flag_byte_byte(b, ...) wr_u8(Vars_C4_at_event_flag_byte_byte(b), __VA_ARGS__)
#define Vars_C4_at_pending_command_word_b(b) ((gaddr)(b) + 0x599Cu)
#define Vars_C4_get_pending_command_word_b(b) rd_u16(Vars_C4_at_pending_command_word_b(b))
#define Vars_C4_set_pending_command_word_b(b, ...) wr_u16(Vars_C4_at_pending_command_word_b(b), __VA_ARGS__)
#define Vars_C4_at_pending_command_word_b_byte(b) ((gaddr)(b) + 0x599Cu)
#define Vars_C4_get_pending_command_word_b_byte(b) rd_u8(Vars_C4_at_pending_command_word_b_byte(b))
#define Vars_C4_set_pending_command_word_b_byte(b, ...) wr_u8(Vars_C4_at_pending_command_word_b_byte(b), __VA_ARGS__)
#define Vars_C4_at_error_code(b) ((gaddr)(b) + 0x599Eu)
#define Vars_C4_get_error_code(b) rd_u16(Vars_C4_at_error_code(b))
#define Vars_C4_set_error_code(b, ...) wr_u16(Vars_C4_at_error_code(b), __VA_ARGS__)
#define Vars_C4_at_compass_degrees(b) ((gaddr)(b) + 0x59A0u)
#define Vars_C4_get_compass_degrees(b) rd_u16(Vars_C4_at_compass_degrees(b))
#define Vars_C4_set_compass_degrees(b, ...) wr_u16(Vars_C4_at_compass_degrees(b), __VA_ARGS__)
#define Vars_C4_at_tape_shown(b) ((gaddr)(b) + 0x59A2u)
#define Vars_C4_get_tape_shown(b) rd_u16(Vars_C4_at_tape_shown(b))
#define Vars_C4_set_tape_shown(b, ...) wr_u16(Vars_C4_at_tape_shown(b), __VA_ARGS__)
#define Vars_C4_at_gauge_shown(b) ((gaddr)(b) + 0x59A4u)
#define Vars_C4_get_gauge_shown(b) rd_s16(Vars_C4_at_gauge_shown(b))
#define Vars_C4_set_gauge_shown(b, ...) wr_s16(Vars_C4_at_gauge_shown(b), __VA_ARGS__)
#define Vars_C4_at_gauge_shown_02(b) ((gaddr)(b) + 0x59A6u)
#define Vars_C4_get_gauge_shown_02(b) rd_u16(Vars_C4_at_gauge_shown_02(b))
#define Vars_C4_set_gauge_shown_02(b, ...) wr_u16(Vars_C4_at_gauge_shown_02(b), __VA_ARGS__)
#define Vars_C4_at_gauge_shown_04(b) ((gaddr)(b) + 0x59A8u)
#define Vars_C4_get_gauge_shown_04(b) rd_u16(Vars_C4_at_gauge_shown_04(b))
#define Vars_C4_set_gauge_shown_04(b, ...) wr_u16(Vars_C4_at_gauge_shown_04(b), __VA_ARGS__)
#define Vars_C4_at_hud_line_index(b) ((gaddr)(b) + 0x59AAu)
#define Vars_C4_get_hud_line_index(b) rd_u16(Vars_C4_at_hud_line_index(b))
#define Vars_C4_set_hud_line_index(b, ...) wr_u16(Vars_C4_at_hud_line_index(b), __VA_ARGS__)
#define Vars_C4_at_primary_offset(b) ((gaddr)(b) + 0x59ACu)
#define Vars_C4_get_primary_offset(b) rd_u16(Vars_C4_at_primary_offset(b))
#define Vars_C4_set_primary_offset(b, ...) wr_u16(Vars_C4_at_primary_offset(b), __VA_ARGS__)
#define Vars_C4_at_alternate_offset(b) ((gaddr)(b) + 0x59AEu)
#define Vars_C4_get_alternate_offset(b) rd_u16(Vars_C4_at_alternate_offset(b))
#define Vars_C4_set_alternate_offset(b, ...) wr_u16(Vars_C4_at_alternate_offset(b), __VA_ARGS__)
#define Vars_C4_at_alternate_offset_59B0(b) ((gaddr)(b) + 0x59B0u)
#define Vars_C4_get_alternate_offset_59B0(b) rd_u16(Vars_C4_at_alternate_offset_59B0(b))
#define Vars_C4_set_alternate_offset_59B0(b, ...) wr_u16(Vars_C4_at_alternate_offset_59B0(b), __VA_ARGS__)
#define Vars_C4_at_comparison(b) ((gaddr)(b) + 0x59B2u)
#define Vars_C4_get_comparison(b) rd_s16(Vars_C4_at_comparison(b))
#define Vars_C4_set_comparison(b, ...) wr_s16(Vars_C4_at_comparison(b), __VA_ARGS__)
#define Vars_C4_at_stream_mode(b) ((gaddr)(b) + 0x59B4u)
#define Vars_C4_get_stream_mode(b) rd_u16(Vars_C4_at_stream_mode(b))
#define Vars_C4_set_stream_mode(b, ...) wr_u16(Vars_C4_at_stream_mode(b), __VA_ARGS__)
#define Vars_C4_at_stream_mode_01(b) ((gaddr)(b) + 0x59B5u)
#define Vars_C4_get_stream_mode_01(b) rd_u8(Vars_C4_at_stream_mode_01(b))
#define Vars_C4_set_stream_mode_01(b, ...) wr_u8(Vars_C4_at_stream_mode_01(b), __VA_ARGS__)
#define Vars_C4_at_script_record(b) ((gaddr)(b) + 0x59B6u)
#define Vars_C4_get_script_record(b) rd_u16(Vars_C4_at_script_record(b))
#define Vars_C4_set_script_record(b, ...) wr_u16(Vars_C4_at_script_record(b), __VA_ARGS__)
#define Vars_C4_at_script_record_02(b) ((gaddr)(b) + 0x59B8u)
#define Vars_C4_get_script_record_02(b) rd_u16(Vars_C4_at_script_record_02(b))
#define Vars_C4_set_script_record_02(b, ...) wr_u16(Vars_C4_at_script_record_02(b), __VA_ARGS__)
#define Vars_C4_at_origin_selected_offset(b) ((gaddr)(b) + 0x59BAu)
#define Vars_C4_get_origin_selected_offset(b) rd_u16(Vars_C4_at_origin_selected_offset(b))
#define Vars_C4_set_origin_selected_offset(b, ...) wr_u16(Vars_C4_at_origin_selected_offset(b), __VA_ARGS__)
#define Vars_C4_at_cell_packet(b) ((gaddr)(b) + 0x59BCu)
#define Vars_C4_get_cell_packet(b) rd_u32(Vars_C4_at_cell_packet(b))
#define Vars_C4_set_cell_packet(b, ...) wr_u32(Vars_C4_at_cell_packet(b), __VA_ARGS__)
#define Vars_C4_at_cell_packet_word(b) ((gaddr)(b) + 0x59BCu)
#define Vars_C4_get_cell_packet_word(b) rd_u16(Vars_C4_at_cell_packet_word(b))
#define Vars_C4_set_cell_packet_word(b, ...) wr_u16(Vars_C4_at_cell_packet_word(b), __VA_ARGS__)
#define Vars_C4_at_selected_record(b) ((gaddr)(b) + 0x59C0u)
#define Vars_C4_get_selected_record(b) rd_s16(Vars_C4_at_selected_record(b))
#define Vars_C4_set_selected_record(b, ...) wr_s16(Vars_C4_at_selected_record(b), __VA_ARGS__)
#define Vars_C4_at_context_record(b) ((gaddr)(b) + 0x59C2u)
#define Vars_C4_get_context_record(b) rd_u16(Vars_C4_at_context_record(b))
#define Vars_C4_set_context_record(b, ...) wr_u16(Vars_C4_at_context_record(b), __VA_ARGS__)
#define Vars_C4_at_info_page(b) ((gaddr)(b) + 0x59C4u)
#define Vars_C4_get_info_page(b) rd_u16(Vars_C4_at_info_page(b))
#define Vars_C4_set_info_page(b, ...) wr_u16(Vars_C4_at_info_page(b), __VA_ARGS__)
#define Vars_C4_at_last_placement(b) ((gaddr)(b) + 0x59C6u)
#define Vars_C4_get_last_placement(b) rd_u32(Vars_C4_at_last_placement(b))
#define Vars_C4_set_last_placement(b, ...) wr_u32(Vars_C4_at_last_placement(b), __VA_ARGS__)
#define Vars_C4_at_list_write(b) ((gaddr)(b) + 0x59CAu)
#define Vars_C4_get_list_write(b) rd_u32(Vars_C4_at_list_write(b))
#define Vars_C4_set_list_write(b, ...) wr_u32(Vars_C4_at_list_write(b), __VA_ARGS__)
#define Vars_C4_at_list_end(b) ((gaddr)(b) + 0x5A2Eu)
#define Vars_C4_get_list_end(b) rd_u32(Vars_C4_at_list_end(b))
#define Vars_C4_set_list_end(b, ...) wr_u32(Vars_C4_at_list_end(b), __VA_ARGS__)
#define Vars_C4_at_bound_record(b) ((gaddr)(b) + 0x5A32u)
#define Vars_C4_get_bound_record(b) rd_u32(Vars_C4_at_bound_record(b))
#define Vars_C4_set_bound_record(b, ...) wr_u32(Vars_C4_at_bound_record(b), __VA_ARGS__)
#define Vars_C4_at_control_stream(b) ((gaddr)(b) + 0x5A36u)
#define Vars_C4_get_control_stream(b) rd_u32(Vars_C4_at_control_stream(b))
#define Vars_C4_set_control_stream(b, ...) wr_u32(Vars_C4_at_control_stream(b), __VA_ARGS__)
#define Vars_C4_at_aux(b) ((gaddr)(b) + 0x5A3Au)
#define Vars_C4_get_aux(b) rd_u32(Vars_C4_at_aux(b))
#define Vars_C4_set_aux(b, ...) wr_u32(Vars_C4_at_aux(b), __VA_ARGS__)
#define Vars_C4_at_matrix_row_scales(b) ((gaddr)(b) + 0x5A3Eu)
#define Vars_C4_get_matrix_row_scales(b) rd_u16(Vars_C4_at_matrix_row_scales(b))
#define Vars_C4_set_matrix_row_scales(b, ...) wr_u16(Vars_C4_at_matrix_row_scales(b), __VA_ARGS__)
#define Vars_C4_at_matrix_row_scales_02(b) ((gaddr)(b) + 0x5A40u)
#define Vars_C4_get_matrix_row_scales_02(b) rd_u16(Vars_C4_at_matrix_row_scales_02(b))
#define Vars_C4_set_matrix_row_scales_02(b, ...) wr_u16(Vars_C4_at_matrix_row_scales_02(b), __VA_ARGS__)
#define Vars_C4_at_zoom_scale(b) ((gaddr)(b) + 0x5A42u)
#define Vars_C4_get_zoom_scale(b) rd_u16(Vars_C4_at_zoom_scale(b))
#define Vars_C4_set_zoom_scale(b, ...) wr_u16(Vars_C4_at_zoom_scale(b), __VA_ARGS__)
#define Vars_C4_at_normalized(b) ((gaddr)(b) + 0x5A4Cu)
#define Vars_C4_get_normalized(b) rd_u16(Vars_C4_at_normalized(b))
#define Vars_C4_set_normalized(b, ...) wr_u16(Vars_C4_at_normalized(b), __VA_ARGS__)
#define Vars_C4_at_normalized_02(b) ((gaddr)(b) + 0x5A4Eu)
#define Vars_C4_get_normalized_02(b) rd_u16(Vars_C4_at_normalized_02(b))
#define Vars_C4_set_normalized_02(b, ...) wr_u16(Vars_C4_at_normalized_02(b), __VA_ARGS__)
#define Vars_C4_at_normalized_04(b) ((gaddr)(b) + 0x5A50u)
#define Vars_C4_get_normalized_04(b) rd_u16(Vars_C4_at_normalized_04(b))
#define Vars_C4_set_normalized_04(b, ...) wr_u16(Vars_C4_at_normalized_04(b), __VA_ARGS__)
#define Vars_C4_at_control_vector(b) ((gaddr)(b) + 0x5A52u)
#define Vars_C4_get_control_vector(b) rd_u32(Vars_C4_at_control_vector(b))
#define Vars_C4_set_control_vector(b, ...) wr_u32(Vars_C4_at_control_vector(b), __VA_ARGS__)
#define Vars_C4_at_control_vector_08(b) ((gaddr)(b) + 0x5A5Au)
#define Vars_C4_get_control_vector_08(b) rd_u32(Vars_C4_at_control_vector_08(b))
#define Vars_C4_set_control_vector_08(b, ...) wr_u32(Vars_C4_at_control_vector_08(b), __VA_ARGS__)
#define Vars_C4_at_control_vector_0c(b) ((gaddr)(b) + 0x5A5Eu)
#define Vars_C4_get_control_vector_0c(b) rd_u16(Vars_C4_at_control_vector_0c(b))
#define Vars_C4_set_control_vector_0c(b, ...) wr_u16(Vars_C4_at_control_vector_0c(b), __VA_ARGS__)
#define Vars_C4_at_tracked_view(b) ((gaddr)(b) + 0x5A60u)
#define Vars_C4_get_tracked_view(b) rd_u16(Vars_C4_at_tracked_view(b))
#define Vars_C4_set_tracked_view(b, ...) wr_u16(Vars_C4_at_tracked_view(b), __VA_ARGS__)
#define Vars_C4_at_position_bias(b) ((gaddr)(b) + 0x5A66u)
#define Vars_C4_get_position_bias(b) rd_u32(Vars_C4_at_position_bias(b))
#define Vars_C4_set_position_bias(b, ...) wr_u32(Vars_C4_at_position_bias(b), __VA_ARGS__)
#define Vars_C4_at_position_bias_word(b) ((gaddr)(b) + 0x5A66u)
#define Vars_C4_get_position_bias_word(b) rd_s16(Vars_C4_at_position_bias_word(b))
#define Vars_C4_set_position_bias_word(b, ...) wr_s16(Vars_C4_at_position_bias_word(b), __VA_ARGS__)
#define Vars_C4_at_position_bias_08(b) ((gaddr)(b) + 0x5A6Eu)
#define Vars_C4_get_position_bias_08(b) rd_u32(Vars_C4_at_position_bias_08(b))
#define Vars_C4_set_position_bias_08(b, ...) wr_u32(Vars_C4_at_position_bias_08(b), __VA_ARGS__)
#define Vars_C4_at_projection_words(b) ((gaddr)(b) + 0x5A72u)
#define Vars_C4_get_projection_words(b) rd_u16(Vars_C4_at_projection_words(b))
#define Vars_C4_set_projection_words(b, ...) wr_u16(Vars_C4_at_projection_words(b), __VA_ARGS__)
#define Vars_C4_at_projection_words_04(b) ((gaddr)(b) + 0x5A76u)
#define Vars_C4_get_projection_words_04(b) rd_u16(Vars_C4_at_projection_words_04(b))
#define Vars_C4_set_projection_words_04(b, ...) wr_u16(Vars_C4_at_projection_words_04(b), __VA_ARGS__)
#define Vars_C4_at_projection_y(b) ((gaddr)(b) + 0x5A78u)
#define Vars_C4_get_projection_y(b) rd_s32(Vars_C4_at_projection_y(b))
#define Vars_C4_set_projection_y(b, ...) wr_s32(Vars_C4_at_projection_y(b), __VA_ARGS__)
#define Vars_C4_at_projection_origin(b) ((gaddr)(b) + 0x5A7Cu)
#define Vars_C4_get_projection_origin(b) rd_u32(Vars_C4_at_projection_origin(b))
#define Vars_C4_set_projection_origin(b, ...) wr_u32(Vars_C4_at_projection_origin(b), __VA_ARGS__)
#define Vars_C4_at_projection_origin_04(b) ((gaddr)(b) + 0x5A80u)
#define Vars_C4_get_projection_origin_04(b) rd_u32(Vars_C4_at_projection_origin_04(b))
#define Vars_C4_set_projection_origin_04(b, ...) wr_u32(Vars_C4_at_projection_origin_04(b), __VA_ARGS__)
#define Vars_C4_at_projection_origin_08(b) ((gaddr)(b) + 0x5A84u)
#define Vars_C4_get_projection_origin_08(b) rd_u32(Vars_C4_at_projection_origin_08(b))
#define Vars_C4_set_projection_origin_08(b, ...) wr_u32(Vars_C4_at_projection_origin_08(b), __VA_ARGS__)
#define Vars_C4_at_attitude_a(b) ((gaddr)(b) + 0x5A88u)
#define Vars_C4_get_attitude_a(b) rd_s32(Vars_C4_at_attitude_a(b))
#define Vars_C4_set_attitude_a(b, ...) wr_s32(Vars_C4_at_attitude_a(b), __VA_ARGS__)
#define Vars_C4_at_display_mode_zero_threshold(b) ((gaddr)(b) + 0x5A8Au)
#define Vars_C4_get_display_mode_zero_threshold(b) rd_u16(Vars_C4_at_display_mode_zero_threshold(b))
#define Vars_C4_set_display_mode_zero_threshold(b, ...) wr_u16(Vars_C4_at_display_mode_zero_threshold(b), __VA_ARGS__)
#define Vars_C4_at_heading_angle(b) ((gaddr)(b) + 0x5A8Cu)
#define Vars_C4_get_heading_angle(b) rd_u32(Vars_C4_at_heading_angle(b))
#define Vars_C4_set_heading_angle(b, ...) wr_u32(Vars_C4_at_heading_angle(b), __VA_ARGS__)
#define Vars_C4_at_heading_angle_02(b) ((gaddr)(b) + 0x5A8Eu)
#define Vars_C4_get_heading_angle_02(b) rd_u16(Vars_C4_at_heading_angle_02(b))
#define Vars_C4_set_heading_angle_02(b, ...) wr_u16(Vars_C4_at_heading_angle_02(b), __VA_ARGS__)
#define Vars_C4_at_attitude_b(b) ((gaddr)(b) + 0x5A90u)
#define Vars_C4_get_attitude_b(b) rd_s32(Vars_C4_at_attitude_b(b))
#define Vars_C4_set_attitude_b(b, ...) wr_s32(Vars_C4_at_attitude_b(b), __VA_ARGS__)
#define Vars_C4_at_display_selection_threshold(b) ((gaddr)(b) + 0x5A92u)
#define Vars_C4_get_display_selection_threshold(b) rd_u16(Vars_C4_at_display_selection_threshold(b))
#define Vars_C4_set_display_selection_threshold(b, ...) wr_u16(Vars_C4_at_display_selection_threshold(b), __VA_ARGS__)
#define Vars_C4_at_view_pan(b) ((gaddr)(b) + 0x5A94u)
#define Vars_C4_get_view_pan(b) rd_u16(Vars_C4_at_view_pan(b))
#define Vars_C4_set_view_pan(b, ...) wr_u16(Vars_C4_at_view_pan(b), __VA_ARGS__)
#define Vars_C4_at_view_rotate(b) ((gaddr)(b) + 0x5A96u)
#define Vars_C4_get_view_rotate(b) rd_u16(Vars_C4_at_view_rotate(b))
#define Vars_C4_set_view_rotate(b, ...) wr_u16(Vars_C4_at_view_rotate(b), __VA_ARGS__)
#define Vars_C4_at_view_rotate_0a(b) ((gaddr)(b) + 0x5AA0u)
#define Vars_C4_get_view_rotate_0a(b) rd_u16(Vars_C4_at_view_rotate_0a(b))
#define Vars_C4_set_view_rotate_0a(b, ...) wr_u16(Vars_C4_at_view_rotate_0a(b), __VA_ARGS__)
#define Vars_C4_at_view_rotate_0c(b) ((gaddr)(b) + 0x5AA2u)
#define Vars_C4_get_view_rotate_0c(b) rd_u16(Vars_C4_at_view_rotate_0c(b))
#define Vars_C4_set_view_rotate_0c(b, ...) wr_u16(Vars_C4_at_view_rotate_0c(b), __VA_ARGS__)
#define Vars_C4_at_view_rotate_0e(b) ((gaddr)(b) + 0x5AA4u)
#define Vars_C4_get_view_rotate_0e(b) rd_u16(Vars_C4_at_view_rotate_0e(b))
#define Vars_C4_set_view_rotate_0e(b, ...) wr_u16(Vars_C4_at_view_rotate_0e(b), __VA_ARGS__)
#define Vars_C4_at_view_depth(b) ((gaddr)(b) + 0x5AB6u)
#define Vars_C4_get_view_depth(b) rd_u16(Vars_C4_at_view_depth(b))
#define Vars_C4_set_view_depth(b, ...) wr_u16(Vars_C4_at_view_depth(b), __VA_ARGS__)
#define Vars_C4_at_bound_shift(b) ((gaddr)(b) + 0x5AB8u)
#define Vars_C4_get_bound_shift(b) rd_s16(Vars_C4_at_bound_shift(b))
#define Vars_C4_set_bound_shift(b, ...) wr_s16(Vars_C4_at_bound_shift(b), __VA_ARGS__)
#define Vars_C4_at_distance_gate(b) ((gaddr)(b) + 0x5ABAu)
#define Vars_C4_get_distance_gate(b) rd_u16(Vars_C4_at_distance_gate(b))
#define Vars_C4_set_distance_gate(b, ...) wr_u16(Vars_C4_at_distance_gate(b), __VA_ARGS__)
#define Vars_C4_at_tracked_pitch(b) ((gaddr)(b) + 0x5AC0u)
#define Vars_C4_get_tracked_pitch(b) rd_u16(Vars_C4_at_tracked_pitch(b))
#define Vars_C4_set_tracked_pitch(b, ...) wr_u16(Vars_C4_at_tracked_pitch(b), __VA_ARGS__)
#define Vars_C4_at_tracked_heading(b) ((gaddr)(b) + 0x5AC2u)
#define Vars_C4_get_tracked_heading(b) rd_u16(Vars_C4_at_tracked_heading(b))
#define Vars_C4_set_tracked_heading(b, ...) wr_u16(Vars_C4_at_tracked_heading(b), __VA_ARGS__)
#define Vars_C4_at_clip_point_04(b) ((gaddr)(b) + 0x5ACAu)
#define Vars_C4_get_clip_point_04(b) rd_s16(Vars_C4_at_clip_point_04(b))
#define Vars_C4_set_clip_point_04(b, ...) wr_s16(Vars_C4_at_clip_point_04(b), __VA_ARGS__)
#define Vars_C4_at_divide_numerator(b) ((gaddr)(b) + 0x5ACCu)
#define Vars_C4_get_divide_numerator(b) rd_s32(Vars_C4_at_divide_numerator(b))
#define Vars_C4_set_divide_numerator(b, ...) wr_s32(Vars_C4_at_divide_numerator(b), __VA_ARGS__)
#define Vars_C4_at_divide_denominator(b) ((gaddr)(b) + 0x5AD0u)
#define Vars_C4_get_divide_denominator(b) rd_s16(Vars_C4_at_divide_denominator(b))
#define Vars_C4_set_divide_denominator(b, ...) wr_s16(Vars_C4_at_divide_denominator(b), __VA_ARGS__)
#define Vars_C4_at_divide_quotient(b) ((gaddr)(b) + 0x5AD2u)
#define Vars_C4_get_divide_quotient(b) rd_s16(Vars_C4_at_divide_quotient(b))
#define Vars_C4_set_divide_quotient(b, ...) wr_s16(Vars_C4_at_divide_quotient(b), __VA_ARGS__)
#define Vars_C4_at_cell_timer(b) ((gaddr)(b) + 0x5AD4u)
#define Vars_C4_get_cell_timer(b) rd_u16(Vars_C4_at_cell_timer(b))
#define Vars_C4_set_cell_timer(b, ...) wr_u16(Vars_C4_at_cell_timer(b), __VA_ARGS__)
#define Vars_C4_at_post_input_countdown(b) ((gaddr)(b) + 0x5AD6u)
#define Vars_C4_get_post_input_countdown(b) rd_u16(Vars_C4_at_post_input_countdown(b))
#define Vars_C4_set_post_input_countdown(b, ...) wr_u16(Vars_C4_at_post_input_countdown(b), __VA_ARGS__)
#define Vars_C4_at_message_shown(b) ((gaddr)(b) + 0x5ADEu)
#define Vars_C4_get_message_shown(b) rd_u16(Vars_C4_at_message_shown(b))
#define Vars_C4_set_message_shown(b, ...) wr_u16(Vars_C4_at_message_shown(b), __VA_ARGS__)
#define Vars_C4_at_message_code(b) ((gaddr)(b) + 0x5AE0u)
#define Vars_C4_get_message_code(b) rd_u16(Vars_C4_at_message_code(b))
#define Vars_C4_set_message_code(b, ...) wr_u16(Vars_C4_at_message_code(b), __VA_ARGS__)
#define Vars_C4_at_message_loaded(b) ((gaddr)(b) + 0x5AE2u)
#define Vars_C4_get_message_loaded(b) rd_u16(Vars_C4_at_message_loaded(b))
#define Vars_C4_set_message_loaded(b, ...) wr_u16(Vars_C4_at_message_loaded(b), __VA_ARGS__)
#define Vars_C4_at_message_drawn(b) ((gaddr)(b) + 0x5AE4u)
#define Vars_C4_get_message_drawn(b) rd_u16(Vars_C4_at_message_drawn(b))
#define Vars_C4_set_message_drawn(b, ...) wr_u16(Vars_C4_at_message_drawn(b), __VA_ARGS__)
#define Vars_C4_at_readout_value(b) ((gaddr)(b) + 0x5AE6u)
#define Vars_C4_get_readout_value(b) rd_u16(Vars_C4_at_readout_value(b))
#define Vars_C4_set_readout_value(b, ...) wr_u16(Vars_C4_at_readout_value(b), __VA_ARGS__)
#define Vars_C4_at_readout_minimum(b) ((gaddr)(b) + 0x5AE8u)
#define Vars_C4_get_readout_minimum(b) rd_u16(Vars_C4_at_readout_minimum(b))
#define Vars_C4_set_readout_minimum(b, ...) wr_u16(Vars_C4_at_readout_minimum(b), __VA_ARGS__)
#define Vars_C4_at_readout_sample(b) ((gaddr)(b) + 0x5AF2u)
#define Vars_C4_get_readout_sample(b) rd_u32(Vars_C4_at_readout_sample(b))
#define Vars_C4_set_readout_sample(b, ...) wr_u32(Vars_C4_at_readout_sample(b), __VA_ARGS__)
#define Vars_C4_at_sample_fraction(b) ((gaddr)(b) + 0x5AF6u)
#define Vars_C4_get_sample_fraction(b) rd_u32(Vars_C4_at_sample_fraction(b))
#define Vars_C4_set_sample_fraction(b, ...) wr_u32(Vars_C4_at_sample_fraction(b), __VA_ARGS__)
#define Vars_C4_at_scene_dispatch_bits(b) ((gaddr)(b) + 0x5AF8u)
#define Vars_C4_get_scene_dispatch_bits(b) rd_u16(Vars_C4_at_scene_dispatch_bits(b))
#define Vars_C4_set_scene_dispatch_bits(b, ...) wr_u16(Vars_C4_at_scene_dispatch_bits(b), __VA_ARGS__)
#define Vars_C4_at_scene_dispatch_bits_01(b) ((gaddr)(b) + 0x5AF9u)
#define Vars_C4_get_scene_dispatch_bits_01(b) rd_u8(Vars_C4_at_scene_dispatch_bits_01(b))
#define Vars_C4_set_scene_dispatch_bits_01(b, ...) wr_u8(Vars_C4_at_scene_dispatch_bits_01(b), __VA_ARGS__)
#define Vars_C4_at_readout_source_valid(b) ((gaddr)(b) + 0x5AFAu)
#define Vars_C4_get_readout_source_valid(b) rd_u32(Vars_C4_at_readout_source_valid(b))
#define Vars_C4_set_readout_source_valid(b, ...) wr_u32(Vars_C4_at_readout_source_valid(b), __VA_ARGS__)
#define Vars_C4_at_previous_seconds(b) ((gaddr)(b) + 0x5B02u)
#define Vars_C4_get_previous_seconds(b) rd_u32(Vars_C4_at_previous_seconds(b))
#define Vars_C4_set_previous_seconds(b, ...) wr_u32(Vars_C4_at_previous_seconds(b), __VA_ARGS__)
#define Vars_C4_at_readout_divisor(b) ((gaddr)(b) + 0x5B0Au)
#define Vars_C4_get_readout_divisor(b) rd_u32(Vars_C4_at_readout_divisor(b))
#define Vars_C4_set_readout_divisor(b, ...) wr_u32(Vars_C4_at_readout_divisor(b), __VA_ARGS__)
#define Vars_C4_at_partial_total(b) ((gaddr)(b) + 0x5B0Eu)
#define Vars_C4_get_partial_total(b) rd_u16(Vars_C4_at_partial_total(b))
#define Vars_C4_set_partial_total(b, ...) wr_u16(Vars_C4_at_partial_total(b), __VA_ARGS__)
#define Vars_C4_at_elapsed_total(b) ((gaddr)(b) + 0x5B10u)
#define Vars_C4_get_elapsed_total(b) rd_u32(Vars_C4_at_elapsed_total(b))
#define Vars_C4_set_elapsed_total(b, ...) wr_u32(Vars_C4_at_elapsed_total(b), __VA_ARGS__)
#define Vars_C4_at_notified_total(b) ((gaddr)(b) + 0x5B14u)
#define Vars_C4_get_notified_total(b) rd_u32(Vars_C4_at_notified_total(b))
#define Vars_C4_set_notified_total(b, ...) wr_u32(Vars_C4_at_notified_total(b), __VA_ARGS__)
#define Vars_C4_at_scene_dispatch_shift_x(b) ((gaddr)(b) + 0x5B18u)
#define Vars_C4_get_scene_dispatch_shift_x(b) rd_s16(Vars_C4_at_scene_dispatch_shift_x(b))
#define Vars_C4_set_scene_dispatch_shift_x(b, ...) wr_s16(Vars_C4_at_scene_dispatch_shift_x(b), __VA_ARGS__)
#define Vars_C4_at_scene_dispatch_shift_z(b) ((gaddr)(b) + 0x5B1Au)
#define Vars_C4_get_scene_dispatch_shift_z(b) rd_s16(Vars_C4_at_scene_dispatch_shift_z(b))
#define Vars_C4_set_scene_dispatch_shift_z(b, ...) wr_s16(Vars_C4_at_scene_dispatch_shift_z(b), __VA_ARGS__)
#define Vars_C4_at_scene_dispatch_variant(b) ((gaddr)(b) + 0x5B1Cu)
#define Vars_C4_get_scene_dispatch_variant(b) rd_s16(Vars_C4_at_scene_dispatch_variant(b))
#define Vars_C4_set_scene_dispatch_variant(b, ...) wr_s16(Vars_C4_at_scene_dispatch_variant(b), __VA_ARGS__)
#define Vars_C4_at_display_value(b) ((gaddr)(b) + 0x5B1Eu)
#define Vars_C4_get_display_value(b) rd_u32(Vars_C4_at_display_value(b))
#define Vars_C4_set_display_value(b, ...) wr_u32(Vars_C4_at_display_value(b), __VA_ARGS__)
#define Vars_C4_at_display_value_bcd(b) ((gaddr)(b) + 0x5B22u)
#define Vars_C4_get_display_value_bcd(b) rd_u32(Vars_C4_at_display_value_bcd(b))
#define Vars_C4_set_display_value_bcd(b, ...) wr_u32(Vars_C4_at_display_value_bcd(b), __VA_ARGS__)
#define Vars_C4_at_display_value_bcd_byte(b) ((gaddr)(b) + 0x5B22u)
#define Vars_C4_get_display_value_bcd_byte(b) rd_u8(Vars_C4_at_display_value_bcd_byte(b))
#define Vars_C4_set_display_value_bcd_byte(b, ...) wr_u8(Vars_C4_at_display_value_bcd_byte(b), __VA_ARGS__)
#define Vars_C4_at_display_value_bcd_02(b) ((gaddr)(b) + 0x5B24u)
#define Vars_C4_get_display_value_bcd_02(b) rd_u16(Vars_C4_at_display_value_bcd_02(b))
#define Vars_C4_set_display_value_bcd_02(b, ...) wr_u16(Vars_C4_at_display_value_bcd_02(b), __VA_ARGS__)
#define Vars_C4_at_display_value_bcd_03(b) ((gaddr)(b) + 0x5B25u)
#define Vars_C4_get_display_value_bcd_03(b) rd_u8(Vars_C4_at_display_value_bcd_03(b))
#define Vars_C4_set_display_value_bcd_03(b, ...) wr_u8(Vars_C4_at_display_value_bcd_03(b), __VA_ARGS__)
#define Vars_C4_at_postflight_bcd_tick(b) ((gaddr)(b) + 0x5B26u)
#define Vars_C4_get_postflight_bcd_tick(b) rd_u32(Vars_C4_at_postflight_bcd_tick(b))
#define Vars_C4_set_postflight_bcd_tick(b, ...) wr_u32(Vars_C4_at_postflight_bcd_tick(b), __VA_ARGS__)
#define Vars_C4_at_bound_offset_x(b) ((gaddr)(b) + 0x5B2Au)
#define Vars_C4_get_bound_offset_x(b) rd_s16(Vars_C4_at_bound_offset_x(b))
#define Vars_C4_set_bound_offset_x(b, ...) wr_s16(Vars_C4_at_bound_offset_x(b), __VA_ARGS__)
#define Vars_C4_at_bound_offset_z(b) ((gaddr)(b) + 0x5B2Eu)
#define Vars_C4_get_bound_offset_z(b) rd_u16(Vars_C4_at_bound_offset_z(b))
#define Vars_C4_set_bound_offset_z(b, ...) wr_u16(Vars_C4_at_bound_offset_z(b), __VA_ARGS__)
#define Vars_C4_at_shadow_offset_x(b) ((gaddr)(b) + 0x5B30u)
#define Vars_C4_get_shadow_offset_x(b) rd_u32(Vars_C4_at_shadow_offset_x(b))
#define Vars_C4_set_shadow_offset_x(b, ...) wr_u32(Vars_C4_at_shadow_offset_x(b), __VA_ARGS__)
#define Vars_C4_at_shadow_offset_y(b) ((gaddr)(b) + 0x5B34u)
#define Vars_C4_get_shadow_offset_y(b) rd_s32(Vars_C4_at_shadow_offset_y(b))
#define Vars_C4_set_shadow_offset_y(b, ...) wr_s32(Vars_C4_at_shadow_offset_y(b), __VA_ARGS__)
#define Vars_C4_at_shadow_offset_z(b) ((gaddr)(b) + 0x5B38u)
#define Vars_C4_get_shadow_offset_z(b) rd_s32(Vars_C4_at_shadow_offset_z(b))
#define Vars_C4_set_shadow_offset_z(b, ...) wr_s32(Vars_C4_at_shadow_offset_z(b), __VA_ARGS__)
#define Vars_C4_at_position_level(b) ((gaddr)(b) + 0x5B3Cu)
#define Vars_C4_get_position_level(b) rd_s32(Vars_C4_at_position_level(b))
#define Vars_C4_set_position_level(b, ...) wr_s32(Vars_C4_at_position_level(b), __VA_ARGS__)
#define Vars_C4_at_magnitude(b) ((gaddr)(b) + 0x5B40u)
#define Vars_C4_get_magnitude(b) rd_s16(Vars_C4_at_magnitude(b))
#define Vars_C4_set_magnitude(b, ...) wr_s16(Vars_C4_at_magnitude(b), __VA_ARGS__)
#define Vars_C4_at_player_limit(b) ((gaddr)(b) + 0x5B42u)
#define Vars_C4_get_player_limit(b) rd_u16(Vars_C4_at_player_limit(b))
#define Vars_C4_set_player_limit(b, ...) wr_u16(Vars_C4_at_player_limit(b), __VA_ARGS__)
#define Vars_C4_at_postflight_range_last(b) ((gaddr)(b) + 0x5B44u)
#define Vars_C4_get_postflight_range_last(b) rd_s16(Vars_C4_at_postflight_range_last(b))
#define Vars_C4_set_postflight_range_last(b, ...) wr_s16(Vars_C4_at_postflight_range_last(b), __VA_ARGS__)
#define Vars_C4_at_range_rate(b) ((gaddr)(b) + 0x5B46u)
#define Vars_C4_get_range_rate(b) rd_s16(Vars_C4_at_range_rate(b))
#define Vars_C4_set_range_rate(b, ...) wr_s16(Vars_C4_at_range_rate(b), __VA_ARGS__)
#define Vars_C4_at_warning_causes(b) ((gaddr)(b) + 0x5B50u)
#define Vars_C4_get_warning_causes(b) rd_u32(Vars_C4_at_warning_causes(b))
#define Vars_C4_set_warning_causes(b, ...) wr_u32(Vars_C4_at_warning_causes(b), __VA_ARGS__)
#define Vars_C4_at_matrix_side_status(b) ((gaddr)(b) + 0x5B53u)
#define Vars_C4_get_matrix_side_status(b) rd_u8(Vars_C4_at_matrix_side_status(b))
#define Vars_C4_set_matrix_side_status(b, ...) wr_u8(Vars_C4_at_matrix_side_status(b), __VA_ARGS__)
#define Vars_C4_at_event_bits(b) ((gaddr)(b) + 0x5B54u)
#define Vars_C4_get_event_bits(b) rd_u32(Vars_C4_at_event_bits(b))
#define Vars_C4_set_event_bits(b, ...) wr_u32(Vars_C4_at_event_bits(b), __VA_ARGS__)
#define Vars_C4_at_event_bits_02(b) ((gaddr)(b) + 0x5B56u)
#define Vars_C4_get_event_bits_02(b) rd_u8(Vars_C4_at_event_bits_02(b))
#define Vars_C4_set_event_bits_02(b, ...) wr_u8(Vars_C4_at_event_bits_02(b), __VA_ARGS__)
#define Vars_C4_at_matrix_side_event_status(b) ((gaddr)(b) + 0x5B57u)
#define Vars_C4_get_matrix_side_event_status(b) rd_u8(Vars_C4_at_matrix_side_event_status(b))
#define Vars_C4_set_matrix_side_event_status(b, ...) wr_u8(Vars_C4_at_matrix_side_event_status(b), __VA_ARGS__)
#define Vars_C4_at_command_gear_gate(b) ((gaddr)(b) + 0x5B58u)
#define Vars_C4_get_command_gear_gate(b) rd_u32(Vars_C4_at_command_gear_gate(b))
#define Vars_C4_set_command_gear_gate(b, ...) wr_u32(Vars_C4_at_command_gear_gate(b), __VA_ARGS__)
#define Vars_C4_at_command_gear_gate_02(b) ((gaddr)(b) + 0x5B5Au)
#define Vars_C4_get_command_gear_gate_02(b) rd_u8(Vars_C4_at_command_gear_gate_02(b))
#define Vars_C4_set_command_gear_gate_02(b, ...) wr_u8(Vars_C4_at_command_gear_gate_02(b), __VA_ARGS__)
#define Vars_C4_at_sound_flags(b) ((gaddr)(b) + 0x5B5Bu)
#define Vars_C4_get_sound_flags(b) rd_u8(Vars_C4_at_sound_flags(b))
#define Vars_C4_set_sound_flags(b, ...) wr_u8(Vars_C4_at_sound_flags(b), __VA_ARGS__)
#define Vars_C4_at_matrix_side_target_x(b) ((gaddr)(b) + 0x5B5Eu)
#define Vars_C4_get_matrix_side_target_x(b) rd_u16(Vars_C4_at_matrix_side_target_x(b))
#define Vars_C4_set_matrix_side_target_x(b, ...) wr_u16(Vars_C4_at_matrix_side_target_x(b), __VA_ARGS__)
#define Vars_C4_at_matrix_side_target_y(b) ((gaddr)(b) + 0x5B60u)
#define Vars_C4_get_matrix_side_target_y(b) rd_u16(Vars_C4_at_matrix_side_target_y(b))
#define Vars_C4_set_matrix_side_target_y(b, ...) wr_u16(Vars_C4_at_matrix_side_target_y(b), __VA_ARGS__)
#define Vars_C4_at_matrix_side_target_z(b) ((gaddr)(b) + 0x5B62u)
#define Vars_C4_get_matrix_side_target_z(b) rd_u16(Vars_C4_at_matrix_side_target_z(b))
#define Vars_C4_set_matrix_side_target_z(b, ...) wr_u16(Vars_C4_at_matrix_side_target_z(b), __VA_ARGS__)
#define Vars_C4_at_sqrt_input(b) ((gaddr)(b) + 0x5B64u)
#define Vars_C4_get_sqrt_input(b) rd_u32(Vars_C4_at_sqrt_input(b))
#define Vars_C4_set_sqrt_input(b, ...) wr_u32(Vars_C4_at_sqrt_input(b), __VA_ARGS__)
#define Vars_C4_at_sqrt_result(b) ((gaddr)(b) + 0x5B68u)
#define Vars_C4_get_sqrt_result(b) rd_u16(Vars_C4_at_sqrt_result(b))
#define Vars_C4_set_sqrt_result(b, ...) wr_u16(Vars_C4_at_sqrt_result(b), __VA_ARGS__)
#define Vars_C4_at_posted_time(b) ((gaddr)(b) + 0x5B74u)
#define Vars_C4_get_posted_time(b) rd_u8(Vars_C4_at_posted_time(b))
#define Vars_C4_set_posted_time(b, ...) wr_u8(Vars_C4_at_posted_time(b), __VA_ARGS__)
#define Vars_C4_at_matrix_transform_rotation(b) ((gaddr)(b) + 0x5B90u)
#define Vars_C4_get_matrix_transform_rotation(b) rd_s16(Vars_C4_at_matrix_transform_rotation(b))
#define Vars_C4_set_matrix_transform_rotation(b, ...) wr_s16(Vars_C4_at_matrix_transform_rotation(b), __VA_ARGS__)
#define Vars_C4_at_bound_matrix(b) ((gaddr)(b) + 0x5BC6u)
#define Vars_C4_get_bound_matrix(b) rd_s16(Vars_C4_at_bound_matrix(b))
#define Vars_C4_set_bound_matrix(b, ...) wr_s16(Vars_C4_at_bound_matrix(b), __VA_ARGS__)
#define Vars_C4_at_view_angle_matrix(b) ((gaddr)(b) + 0x5BD8u)
#define Vars_C4_get_view_angle_matrix(b) rd_u16(Vars_C4_at_view_angle_matrix(b))
#define Vars_C4_set_view_angle_matrix(b, ...) wr_u16(Vars_C4_at_view_angle_matrix(b), __VA_ARGS__)
#define Vars_C4_at_selector_origin(b) ((gaddr)(b) + 0x5C3Eu)
#define Vars_C4_get_selector_origin(b) rd_u32(Vars_C4_at_selector_origin(b))
#define Vars_C4_set_selector_origin(b, ...) wr_u32(Vars_C4_at_selector_origin(b), __VA_ARGS__)
#define Vars_C4_at_selector_origin_middle(b) ((gaddr)(b) + 0x5C42u)
#define Vars_C4_get_selector_origin_middle(b) rd_u32(Vars_C4_at_selector_origin_middle(b))
#define Vars_C4_set_selector_origin_middle(b, ...) wr_u32(Vars_C4_at_selector_origin_middle(b), __VA_ARGS__)
#define Vars_C4_at_selector_origin_third(b) ((gaddr)(b) + 0x5C46u)
#define Vars_C4_get_selector_origin_third(b) rd_u32(Vars_C4_at_selector_origin_third(b))
#define Vars_C4_set_selector_origin_third(b, ...) wr_u32(Vars_C4_at_selector_origin_third(b), __VA_ARGS__)
#define Vars_C4_at_origin_smoothed_delta(b) ((gaddr)(b) + 0x5C4Au)
#define Vars_C4_get_origin_smoothed_delta(b) rd_s32(Vars_C4_at_origin_smoothed_delta(b))
#define Vars_C4_set_origin_smoothed_delta(b, ...) wr_s32(Vars_C4_at_origin_smoothed_delta(b), __VA_ARGS__)
#define Vars_C4_at_origin_auxiliary_delta(b) ((gaddr)(b) + 0x5C4Eu)
#define Vars_C4_get_origin_auxiliary_delta(b) rd_u32(Vars_C4_at_origin_auxiliary_delta(b))
#define Vars_C4_set_origin_auxiliary_delta(b, ...) wr_u32(Vars_C4_at_origin_auxiliary_delta(b), __VA_ARGS__)
#define Vars_C4_at_origin_auxiliary_delta_04(b) ((gaddr)(b) + 0x5C52u)
#define Vars_C4_get_origin_auxiliary_delta_04(b) rd_u32(Vars_C4_at_origin_auxiliary_delta_04(b))
#define Vars_C4_set_origin_auxiliary_delta_04(b, ...) wr_u32(Vars_C4_at_origin_auxiliary_delta_04(b), __VA_ARGS__)
#define Vars_C4_at_origin_candidate_triple(b) ((gaddr)(b) + 0x5C56u)
#define Vars_C4_get_origin_candidate_triple(b) rd_u32(Vars_C4_at_origin_candidate_triple(b))
#define Vars_C4_set_origin_candidate_triple(b, ...) wr_u32(Vars_C4_at_origin_candidate_triple(b), __VA_ARGS__)
#define Vars_C4_at_slot_table(b) ((gaddr)(b) + 0x5C72u)
#define Vars_C4_get_slot_table(b) rd_u16(Vars_C4_at_slot_table(b))
#define Vars_C4_set_slot_table(b, ...) wr_u16(Vars_C4_at_slot_table(b), __VA_ARGS__)
#define Vars_C4_at_slot_table_08(b) ((gaddr)(b) + 0x5C7Au)
#define Vars_C4_get_slot_table_08(b) rd_u32(Vars_C4_at_slot_table_08(b))
#define Vars_C4_set_slot_table_08(b, ...) wr_u32(Vars_C4_at_slot_table_08(b), __VA_ARGS__)
#define Vars_C4_at_var_C46180(b) ((gaddr)(b) + 0x6180u)
#define Vars_C4_get_var_C46180(b) rd_u16(Vars_C4_at_var_C46180(b))
#define Vars_C4_set_var_C46180(b, ...) wr_u16(Vars_C4_at_var_C46180(b), __VA_ARGS__)
#define Vars_C4_at_list_count(b) ((gaddr)(b) + 0x6182u)
#define Vars_C4_get_list_count(b) rd_u16(Vars_C4_at_list_count(b))
#define Vars_C4_set_list_count(b, ...) wr_u16(Vars_C4_at_list_count(b), __VA_ARGS__)
#define Vars_C4_at_control_records(b) ((gaddr)(b) + 0x6184u)
#define Vars_C4_get_control_records(b) rd_u16(Vars_C4_at_control_records(b))
#define Vars_C4_set_control_records(b, ...) wr_u16(Vars_C4_at_control_records(b), __VA_ARGS__)
#define Vars_C4_at_button_command_flags(b) ((gaddr)(b) + 0x6186u)
#define Vars_C4_get_button_command_flags(b) rd_u16(Vars_C4_at_button_command_flags(b))
#define Vars_C4_set_button_command_flags(b, ...) wr_u16(Vars_C4_at_button_command_flags(b), __VA_ARGS__)
#define Vars_C4_at_button_command_flags_04(b) ((gaddr)(b) + 0x618Au)
#define Vars_C4_get_button_command_flags_04(b) rd_u16(Vars_C4_at_button_command_flags_04(b))
#define Vars_C4_set_button_command_flags_04(b, ...) wr_u16(Vars_C4_at_button_command_flags_04(b), __VA_ARGS__)
#define Vars_C4_at_button_command_flags_06(b) ((gaddr)(b) + 0x618Cu)
#define Vars_C4_get_button_command_flags_06(b) rd_u16(Vars_C4_at_button_command_flags_06(b))
#define Vars_C4_set_button_command_flags_06(b, ...) wr_u16(Vars_C4_at_button_command_flags_06(b), __VA_ARGS__)
#define Vars_C4_at_origin_root_preset(b) ((gaddr)(b) + 0x6198u)
#define Vars_C4_get_origin_root_preset(b) rd_u32(Vars_C4_at_origin_root_preset(b))
#define Vars_C4_set_origin_root_preset(b, ...) wr_u32(Vars_C4_at_origin_root_preset(b), __VA_ARGS__)
#define Vars_C4_at_origin_root_preset_02(b) ((gaddr)(b) + 0x619Au)
#define Vars_C4_get_origin_root_preset_02(b) rd_u16(Vars_C4_at_origin_root_preset_02(b))
#define Vars_C4_set_origin_root_preset_02(b, ...) wr_u16(Vars_C4_at_origin_root_preset_02(b), __VA_ARGS__)
#define Vars_C4_at_origin_root_preset_04(b) ((gaddr)(b) + 0x619Cu)
#define Vars_C4_get_origin_root_preset_04(b) rd_u32(Vars_C4_at_origin_root_preset_04(b))
#define Vars_C4_set_origin_root_preset_04(b, ...) wr_u32(Vars_C4_at_origin_root_preset_04(b), __VA_ARGS__)
#define Vars_C4_at_origin_root_preset_08(b) ((gaddr)(b) + 0x61A0u)
#define Vars_C4_get_origin_root_preset_08(b) rd_u32(Vars_C4_at_origin_root_preset_08(b))
#define Vars_C4_set_origin_root_preset_08(b, ...) wr_u32(Vars_C4_at_origin_root_preset_08(b), __VA_ARGS__)
#define Vars_C4_at_button_command_level(b) ((gaddr)(b) + 0x61AFu)
#define Vars_C4_get_button_command_level(b) rd_u8(Vars_C4_at_button_command_level(b))
#define Vars_C4_set_button_command_level(b, ...) wr_u8(Vars_C4_at_button_command_level(b), __VA_ARGS__)
#define Vars_C4_at_control_cooldown_1b(b) ((gaddr)(b) + 0x61DAu)
#define Vars_C4_get_control_cooldown_1b(b) rd_u16(Vars_C4_at_control_cooldown_1b(b))
#define Vars_C4_set_control_cooldown_1b(b, ...) wr_u16(Vars_C4_at_control_cooldown_1b(b), __VA_ARGS__)
#define Vars_C4_at_control_budget_02(b) ((gaddr)(b) + 0x61E6u)
#define Vars_C4_get_control_budget_02(b) rd_u8(Vars_C4_at_control_budget_02(b))
#define Vars_C4_set_control_budget_02(b, ...) wr_u8(Vars_C4_at_control_budget_02(b), __VA_ARGS__)
#define Vars_C4_at_space_command_mode(b) ((gaddr)(b) + 0x61E7u)
#define Vars_C4_get_space_command_mode(b) rd_u8(Vars_C4_at_space_command_mode(b))
#define Vars_C4_set_space_command_mode(b, ...) wr_u8(Vars_C4_at_space_command_mode(b), __VA_ARGS__)
#define Vars_C4_at_player_stick(b) ((gaddr)(b) + 0x61E9u)
#define Vars_C4_get_player_stick(b) rd_u8(Vars_C4_at_player_stick(b))
#define Vars_C4_set_player_stick(b, ...) wr_u8(Vars_C4_at_player_stick(b), __VA_ARGS__)
#define Vars_C4_at_player_stick_09(b) ((gaddr)(b) + 0x61F2u)
#define Vars_C4_get_player_stick_09(b) rd_u16(Vars_C4_at_player_stick_09(b))
#define Vars_C4_set_player_stick_09(b, ...) wr_u16(Vars_C4_at_player_stick_09(b), __VA_ARGS__)
#define Vars_C4_at_matrix_side_metric(b) ((gaddr)(b) + 0x61F6u)
#define Vars_C4_get_matrix_side_metric(b) rd_s32(Vars_C4_at_matrix_side_metric(b))
#define Vars_C4_set_matrix_side_metric(b, ...) wr_s32(Vars_C4_at_matrix_side_metric(b), __VA_ARGS__)
#define Vars_C4_at_command_block_flags(b) ((gaddr)(b) + 0x6200u)
#define Vars_C4_get_command_block_flags(b) rd_u8(Vars_C4_at_command_block_flags(b))
#define Vars_C4_set_command_block_flags(b, ...) wr_u8(Vars_C4_at_command_block_flags(b), __VA_ARGS__)
#define Vars_C4_at_control_request(b) ((gaddr)(b) + 0x6201u)
#define Vars_C4_get_control_request(b) rd_u8(Vars_C4_at_control_request(b))
#define Vars_C4_set_control_request(b, ...) wr_u8(Vars_C4_at_control_request(b), __VA_ARGS__)
#define Vars_C4_at_control_request_183(b) ((gaddr)(b) + 0x6384u)
#define Vars_C4_get_control_request_183(b) rd_u32(Vars_C4_at_control_request_183(b))
#define Vars_C4_set_control_request_183(b, ...) wr_u32(Vars_C4_at_control_request_183(b), __VA_ARGS__)
#define Vars_C4_at_secondary_request_flags(b) ((gaddr)(b) + 0x6986u)
#define Vars_C4_get_secondary_request_flags(b) rd_u16(Vars_C4_at_secondary_request_flags(b))
#define Vars_C4_set_secondary_request_flags(b, ...) wr_u16(Vars_C4_at_secondary_request_flags(b), __VA_ARGS__)
#define Vars_C4_at_secondary_request_flags_byte(b) ((gaddr)(b) + 0x6986u)
#define Vars_C4_get_secondary_request_flags_byte(b) rd_u8(Vars_C4_at_secondary_request_flags_byte(b))
#define Vars_C4_set_secondary_request_flags_byte(b, ...) wr_u8(Vars_C4_at_secondary_request_flags_byte(b), __VA_ARGS__)
#define Vars_C4_at_workspace_records(b) ((gaddr)(b) + 0x8184u)
#define Vars_C4_get_workspace_records(b) rd_u32(Vars_C4_at_workspace_records(b))
#define Vars_C4_set_workspace_records(b, ...) wr_u32(Vars_C4_at_workspace_records(b), __VA_ARGS__)
#define Vars_C4_at_workspace_records_word(b) ((gaddr)(b) + 0x8184u)
#define Vars_C4_get_workspace_records_word(b) rd_s16(Vars_C4_at_workspace_records_word(b))
#define Vars_C4_set_workspace_records_word(b, ...) wr_s16(Vars_C4_at_workspace_records_word(b), __VA_ARGS__)
#define Vars_C4_at_display_vertex_base(b) ((gaddr)(b) + 0x8390u)
#define Vars_C4_get_display_vertex_base(b) rd_s16(Vars_C4_at_display_vertex_base(b))
#define Vars_C4_set_display_vertex_base(b, ...) wr_s16(Vars_C4_at_display_vertex_base(b), __VA_ARGS__)
#define Vars_C4_at_display_vertex_base_byte(b) ((gaddr)(b) + 0x8390u)
#define Vars_C4_get_display_vertex_base_byte(b) rd_u8(Vars_C4_at_display_vertex_base_byte(b))
#define Vars_C4_set_display_vertex_base_byte(b, ...) wr_u8(Vars_C4_at_display_vertex_base_byte(b), __VA_ARGS__)
#define Vars_C4_at_display_vertex_base_06(b) ((gaddr)(b) + 0x8396u)
#define Vars_C4_get_display_vertex_base_06(b) rd_s16(Vars_C4_at_display_vertex_base_06(b))
#define Vars_C4_set_display_vertex_base_06(b, ...) wr_s16(Vars_C4_at_display_vertex_base_06(b), __VA_ARGS__)
#define Vars_C4_at_display_vertex_base_08(b) ((gaddr)(b) + 0x8398u)
#define Vars_C4_get_display_vertex_base_08(b) rd_s16(Vars_C4_at_display_vertex_base_08(b))
#define Vars_C4_set_display_vertex_base_08(b, ...) wr_s16(Vars_C4_at_display_vertex_base_08(b), __VA_ARGS__)
#define Vars_C4_at_display_vertex_base_0a(b) ((gaddr)(b) + 0x839Au)
#define Vars_C4_get_display_vertex_base_0a(b) rd_s16(Vars_C4_at_display_vertex_base_0a(b))
#define Vars_C4_set_display_vertex_base_0a(b, ...) wr_s16(Vars_C4_at_display_vertex_base_0a(b), __VA_ARGS__)
#define Vars_C4_at_strip_points(b) ((gaddr)(b) + 0xAD90u)
#define Vars_C4_get_strip_points(b) rd_u32(Vars_C4_at_strip_points(b))
#define Vars_C4_set_strip_points(b, ...) wr_u32(Vars_C4_at_strip_points(b), __VA_ARGS__)
#define Vars_C4_at_strip_points_0c(b) ((gaddr)(b) + 0xAD9Cu)
#define Vars_C4_get_strip_points_0c(b) rd_u32(Vars_C4_at_strip_points_0c(b))
#define Vars_C4_set_strip_points_0c(b, ...) wr_u32(Vars_C4_at_strip_points_0c(b), __VA_ARGS__)
#define Vars_C4_at_poly_vertices(b) ((gaddr)(b) + 0xB390u)
#define Vars_C4_get_poly_vertices(b) rd_u32(Vars_C4_at_poly_vertices(b))
#define Vars_C4_set_poly_vertices(b, ...) wr_u32(Vars_C4_at_poly_vertices(b), __VA_ARGS__)
#define Vars_C4_at_poly_vertices_word(b) ((gaddr)(b) + 0xB390u)
#define Vars_C4_get_poly_vertices_word(b) rd_u16(Vars_C4_at_poly_vertices_word(b))
#define Vars_C4_set_poly_vertices_word(b, ...) wr_u16(Vars_C4_at_poly_vertices_word(b), __VA_ARGS__)
#define Vars_C4_at_poly_vertices_02(b) ((gaddr)(b) + 0xB392u)
#define Vars_C4_get_poly_vertices_02(b) rd_u32(Vars_C4_at_poly_vertices_02(b))
#define Vars_C4_set_poly_vertices_02(b, ...) wr_u32(Vars_C4_at_poly_vertices_02(b), __VA_ARGS__)
#define Vars_C4_at_poly_vertices_02_word(b) ((gaddr)(b) + 0xB392u)
#define Vars_C4_get_poly_vertices_02_word(b) rd_s16(Vars_C4_at_poly_vertices_02_word(b))
#define Vars_C4_set_poly_vertices_02_word(b, ...) wr_s16(Vars_C4_at_poly_vertices_02_word(b), __VA_ARGS__)
#define Vars_C4_at_poly_vertices_04(b) ((gaddr)(b) + 0xB394u)
#define Vars_C4_get_poly_vertices_04(b) rd_u32(Vars_C4_at_poly_vertices_04(b))
#define Vars_C4_set_poly_vertices_04(b, ...) wr_u32(Vars_C4_at_poly_vertices_04(b), __VA_ARGS__)
#define Vars_C4_at_poly_vertices_04_word(b) ((gaddr)(b) + 0xB394u)
#define Vars_C4_get_poly_vertices_04_word(b) rd_s16(Vars_C4_at_poly_vertices_04_word(b))
#define Vars_C4_set_poly_vertices_04_word(b, ...) wr_s16(Vars_C4_at_poly_vertices_04_word(b), __VA_ARGS__)
#define Vars_C4_at_poly_vertices_06(b) ((gaddr)(b) + 0xB396u)
#define Vars_C4_get_poly_vertices_06(b) rd_s16(Vars_C4_at_poly_vertices_06(b))
#define Vars_C4_set_poly_vertices_06(b, ...) wr_s16(Vars_C4_at_poly_vertices_06(b), __VA_ARGS__)
#define Vars_C4_at_poly_vertices_08(b) ((gaddr)(b) + 0xB398u)
#define Vars_C4_get_poly_vertices_08(b) rd_s16(Vars_C4_at_poly_vertices_08(b))
#define Vars_C4_set_poly_vertices_08(b, ...) wr_s16(Vars_C4_at_poly_vertices_08(b), __VA_ARGS__)
#define Vars_C4_at_display_secondary_record(b) ((gaddr)(b) + 0xB432u)
#define Vars_C4_get_display_secondary_record(b) rd_u16(Vars_C4_at_display_secondary_record(b))
#define Vars_C4_set_display_secondary_record(b, ...) wr_u16(Vars_C4_at_display_secondary_record(b), __VA_ARGS__)
#define Vars_C4_at_display_secondary_record_02(b) ((gaddr)(b) + 0xB434u)
#define Vars_C4_get_display_secondary_record_02(b) rd_u32(Vars_C4_at_display_secondary_record_02(b))
#define Vars_C4_set_display_secondary_record_02(b, ...) wr_u32(Vars_C4_at_display_secondary_record_02(b), __VA_ARGS__)
#define Vars_C4_at_clip_input(b) ((gaddr)(b) + 0xBF90u)
#define Vars_C4_get_clip_input(b) rd_u16(Vars_C4_at_clip_input(b))
#define Vars_C4_set_clip_input(b, ...) wr_u16(Vars_C4_at_clip_input(b), __VA_ARGS__)
#define Vars_C4_at_segment_points(b) ((gaddr)(b) + 0xC592u)
#define Vars_C4_get_segment_points(b) rd_u16(Vars_C4_at_segment_points(b))
#define Vars_C4_set_segment_points(b, ...) wr_u16(Vars_C4_at_segment_points(b), __VA_ARGS__)
#define Vars_C4_at_segment_points_02(b) ((gaddr)(b) + 0xC594u)
#define Vars_C4_get_segment_points_02(b) rd_u16(Vars_C4_at_segment_points_02(b))
#define Vars_C4_set_segment_points_02(b, ...) wr_u16(Vars_C4_at_segment_points_02(b), __VA_ARGS__)
#define Vars_C4_at_segment_points_04(b) ((gaddr)(b) + 0xC596u)
#define Vars_C4_get_segment_points_04(b) rd_u16(Vars_C4_at_segment_points_04(b))
#define Vars_C4_set_segment_points_04(b, ...) wr_u16(Vars_C4_at_segment_points_04(b), __VA_ARGS__)
#define Vars_C4_at_descriptor_pointers(b) ((gaddr)(b) + 0xD790u)
#define Vars_C4_get_descriptor_pointers(b) rd_u32(Vars_C4_at_descriptor_pointers(b))
#define Vars_C4_set_descriptor_pointers(b, ...) wr_u32(Vars_C4_at_descriptor_pointers(b), __VA_ARGS__)
#define Vars_C4_at_list_buffer(b) ((gaddr)(b) + 0xE2BCu)
#define Vars_C4_get_list_buffer(b) rd_s32(Vars_C4_at_list_buffer(b))
#define Vars_C4_set_list_buffer(b, ...) wr_s32(Vars_C4_at_list_buffer(b), __VA_ARGS__)
#define Vars_C4_at_list_buffer_word(b) ((gaddr)(b) + 0xE2BCu)
#define Vars_C4_get_list_buffer_word(b) rd_u16(Vars_C4_at_list_buffer_word(b))
#define Vars_C4_set_list_buffer_word(b, ...) wr_u16(Vars_C4_at_list_buffer_word(b), __VA_ARGS__)
#define Vars_C4_at_postflight_point_table(b) ((gaddr)(b) + 0xE71Cu)
#define Vars_C4_get_postflight_point_table(b) rd_u16(Vars_C4_at_postflight_point_table(b))
#define Vars_C4_set_postflight_point_table(b, ...) wr_u16(Vars_C4_at_postflight_point_table(b), __VA_ARGS__)
#define Vars_C4_at_postflight_point_table_28(b) ((gaddr)(b) + 0xE744u)
#define Vars_C4_get_postflight_point_table_28(b) rd_u16(Vars_C4_at_postflight_point_table_28(b))
#define Vars_C4_set_postflight_point_table_28(b, ...) wr_u16(Vars_C4_at_postflight_point_table_28(b), __VA_ARGS__)
#define Vars_C4_at_depth_keys_source(b) ((gaddr)(b) + 0xE778u)
#define Vars_C4_get_depth_keys_source(b) rd_u32(Vars_C4_at_depth_keys_source(b))
#define Vars_C4_set_depth_keys_source(b, ...) wr_u32(Vars_C4_at_depth_keys_source(b), __VA_ARGS__)
#define Vars_C4_at_depth_keys_source_word(b) ((gaddr)(b) + 0xE778u)
#define Vars_C4_get_depth_keys_source_word(b) rd_u16(Vars_C4_at_depth_keys_source_word(b))
#define Vars_C4_set_depth_keys_source_word(b, ...) wr_u16(Vars_C4_at_depth_keys_source_word(b), __VA_ARGS__)
#define Vars_C4_at_depth_keys(b) ((gaddr)(b) + 0xE7A4u)
#define Vars_C4_get_depth_keys(b) rd_u32(Vars_C4_at_depth_keys(b))
#define Vars_C4_set_depth_keys(b, ...) wr_u32(Vars_C4_at_depth_keys(b), __VA_ARGS__)
#define Vars_C4_at_depth_values(b) ((gaddr)(b) + 0xE7D0u)
#define Vars_C4_get_depth_values(b) rd_u16(Vars_C4_at_depth_values(b))
#define Vars_C4_set_depth_values(b, ...) wr_u16(Vars_C4_at_depth_values(b), __VA_ARGS__)
#define Vars_C4_at_depth_order(b) ((gaddr)(b) + 0xE828u)
#define Vars_C4_get_depth_order(b) rd_s16(Vars_C4_at_depth_order(b))
#define Vars_C4_set_depth_order(b, ...) wr_s16(Vars_C4_at_depth_order(b), __VA_ARGS__)
#define Vars_C4_at_crossing_counts(b) ((gaddr)(b) + 0xE854u)
#define Vars_C4_get_crossing_counts(b) rd_u32(Vars_C4_at_crossing_counts(b))
#define Vars_C4_set_crossing_counts(b, ...) wr_u32(Vars_C4_at_crossing_counts(b), __VA_ARGS__)
#define Vars_C4_at_crossing_counts_word(b) ((gaddr)(b) + 0xE854u)
#define Vars_C4_get_crossing_counts_word(b) rd_s16(Vars_C4_at_crossing_counts_word(b))
#define Vars_C4_set_crossing_counts_word(b, ...) wr_s16(Vars_C4_at_crossing_counts_word(b), __VA_ARGS__)
#define Vars_C4_at_crossing_last(b) ((gaddr)(b) + 0xE85Cu)
#define Vars_C4_get_crossing_last(b) rd_u16(Vars_C4_at_crossing_last(b))
#define Vars_C4_set_crossing_last(b, ...) wr_u16(Vars_C4_at_crossing_last(b), __VA_ARGS__)
#define Vars_C4_at_clip_flags(b) ((gaddr)(b) + 0xE874u)
#define Vars_C4_get_clip_flags(b) rd_u8(Vars_C4_at_clip_flags(b))
#define Vars_C4_set_clip_flags(b, ...) wr_u8(Vars_C4_at_clip_flags(b), __VA_ARGS__)
#define Vars_C4_at_clip_flags_04(b) ((gaddr)(b) + 0xE878u)
#define Vars_C4_get_clip_flags_04(b) rd_u8(Vars_C4_at_clip_flags_04(b))
#define Vars_C4_set_clip_flags_04(b, ...) wr_u8(Vars_C4_at_clip_flags_04(b), __VA_ARGS__)
#define Vars_C4_at_cache_count(b) ((gaddr)(b) + 0xE988u)
#define Vars_C4_get_cache_count(b) rd_u16(Vars_C4_at_cache_count(b))
#define Vars_C4_set_cache_count(b, ...) wr_u16(Vars_C4_at_cache_count(b), __VA_ARGS__)
#define Vars_C4_at_selected_list(b) ((gaddr)(b) + 0xE98Au)
#define Vars_C4_get_selected_list(b) rd_s16(Vars_C4_at_selected_list(b))
#define Vars_C4_set_selected_list(b, ...) wr_s16(Vars_C4_at_selected_list(b), __VA_ARGS__)
#define Vars_C4_at_alternate_list(b) ((gaddr)(b) + 0xF6CAu)
#define Vars_C4_get_alternate_list(b) rd_s16(Vars_C4_at_alternate_list(b))
#define Vars_C4_set_alternate_list(b, ...) wr_s16(Vars_C4_at_alternate_list(b), __VA_ARGS__)
#define Vars_C4_at_anchor_index(b) ((gaddr)(b) + 0xFD5Au)
#define Vars_C4_get_anchor_index(b) rd_s16(Vars_C4_at_anchor_index(b))
#define Vars_C4_set_anchor_index(b, ...) wr_s16(Vars_C4_at_anchor_index(b), __VA_ARGS__)
#define Vars_C4_at_suffix_index(b) ((gaddr)(b) + 0xFD5Cu)
#define Vars_C4_get_suffix_index(b) rd_s16(Vars_C4_at_suffix_index(b))
#define Vars_C4_set_suffix_index(b, ...) wr_s16(Vars_C4_at_suffix_index(b), __VA_ARGS__)
#define Vars_C4_at_classified_count(b) ((gaddr)(b) + 0xFD5Eu)
#define Vars_C4_get_classified_count(b) rd_s16(Vars_C4_at_classified_count(b))
#define Vars_C4_set_classified_count(b, ...) wr_s16(Vars_C4_at_classified_count(b), __VA_ARGS__)
#define Vars_C4_at_classified_count_42(b) ((gaddr)(b) + 0xFDA0u)
#define Vars_C4_get_classified_count_42(b) rd_u16(Vars_C4_at_classified_count_42(b))
#define Vars_C4_set_classified_count_42(b, ...) wr_u16(Vars_C4_at_classified_count_42(b), __VA_ARGS__)
#define Vars_C4_at_menu_return_word(b) ((gaddr)(b) + 0xFDA2u)
#define Vars_C4_get_menu_return_word(b) rd_u16(Vars_C4_at_menu_return_word(b))
#define Vars_C4_set_menu_return_word(b, ...) wr_u16(Vars_C4_at_menu_return_word(b), __VA_ARGS__)
#define Vars_C4_at_recorder_start(b) ((gaddr)(b) + 0xFDA4u)
#define Vars_C4_get_recorder_start(b) rd_u32(Vars_C4_at_recorder_start(b))
#define Vars_C4_set_recorder_start(b, ...) wr_u32(Vars_C4_at_recorder_start(b), __VA_ARGS__)
#define Vars_C4_at_recorder_size(b) ((gaddr)(b) + 0xFDA8u)
#define Vars_C4_get_recorder_size(b) rd_u32(Vars_C4_at_recorder_size(b))
#define Vars_C4_set_recorder_size(b, ...) wr_u32(Vars_C4_at_recorder_size(b), __VA_ARGS__)
#define Vars_C4_at_recorder_cursor(b) ((gaddr)(b) + 0xFDACu)
#define Vars_C4_get_recorder_cursor(b) rd_u32(Vars_C4_at_recorder_cursor(b))
#define Vars_C4_set_recorder_cursor(b, ...) wr_u32(Vars_C4_at_recorder_cursor(b), __VA_ARGS__)
#define Vars_C4_at_recorder_words(b) ((gaddr)(b) + 0xFDB0u)
#define Vars_C4_get_recorder_words(b) rd_u32(Vars_C4_at_recorder_words(b))
#define Vars_C4_set_recorder_words(b, ...) wr_u32(Vars_C4_at_recorder_words(b), __VA_ARGS__)
#define Vars_C4_at_recorder_word_cursor(b) ((gaddr)(b) + 0xFDB4u)
#define Vars_C4_get_recorder_word_cursor(b) rd_u32(Vars_C4_at_recorder_word_cursor(b))
#define Vars_C4_set_recorder_word_cursor(b, ...) wr_u32(Vars_C4_at_recorder_word_cursor(b), __VA_ARGS__)
#define Vars_C4_at_playback_words(b) ((gaddr)(b) + 0xFDB8u)
#define Vars_C4_get_playback_words(b) rd_u32(Vars_C4_at_playback_words(b))
#define Vars_C4_set_playback_words(b, ...) wr_u32(Vars_C4_at_playback_words(b), __VA_ARGS__)
#define Vars_C4_at_playback_bytes(b) ((gaddr)(b) + 0xFDBCu)
#define Vars_C4_get_playback_bytes(b) rd_u32(Vars_C4_at_playback_bytes(b))
#define Vars_C4_set_playback_bytes(b, ...) wr_u32(Vars_C4_at_playback_bytes(b), __VA_ARGS__)
#define Vars_C4_at_mode_file_info_pointer(b) ((gaddr)(b) + 0xFDC4u)
#define Vars_C4_get_mode_file_info_pointer(b) rd_u32(Vars_C4_at_mode_file_info_pointer(b))
#define Vars_C4_set_mode_file_info_pointer(b, ...) wr_u32(Vars_C4_at_mode_file_info_pointer(b), __VA_ARGS__)
#define Vars_C4_at_history_count(b) ((gaddr)(b) + 0xFDD0u)
#define Vars_C4_get_history_count(b) rd_u8(Vars_C4_at_history_count(b))
#define Vars_C4_set_history_count(b, ...) wr_u8(Vars_C4_at_history_count(b), __VA_ARGS__)
#define Vars_C4_at_history_next(b) ((gaddr)(b) + 0xFDD1u)
#define Vars_C4_get_history_next(b) rd_u8(Vars_C4_at_history_next(b))
#define Vars_C4_set_history_next(b, ...) wr_u8(Vars_C4_at_history_next(b), __VA_ARGS__)
#define Vars_C4_at_history_record(b) ((gaddr)(b) + 0xFDD2u)
#define Vars_C4_get_history_record(b) rd_u16(Vars_C4_at_history_record(b))
#define Vars_C4_set_history_record(b, ...) wr_u16(Vars_C4_at_history_record(b), __VA_ARGS__)
#define Vars_C4_at_circle_spans_ptr(b) ((gaddr)(b) + 0xFE1Cu)
#define Vars_C4_get_circle_spans_ptr(b) rd_u32(Vars_C4_at_circle_spans_ptr(b))
#define Vars_C4_set_circle_spans_ptr(b, ...) wr_u32(Vars_C4_at_circle_spans_ptr(b), __VA_ARGS__)
#define Vars_C4_at_voice_table(b) ((gaddr)(b) + 0xFE28u)
#define Vars_C4_get_voice_table(b) rd_u32(Vars_C4_at_voice_table(b))
#define Vars_C4_set_voice_table(b, ...) wr_u32(Vars_C4_at_voice_table(b), __VA_ARGS__)
#define Vars_C4_at_voice_slots(b) ((gaddr)(b) + 0xFE38u)
#define Vars_C4_get_voice_slots(b) rd_u32(Vars_C4_at_voice_slots(b))
#define Vars_C4_set_voice_slots(b, ...) wr_u32(Vars_C4_at_voice_slots(b), __VA_ARGS__)
#define Vars_C4_at_voice_slots_04(b) ((gaddr)(b) + 0xFE3Cu)
#define Vars_C4_get_voice_slots_04(b) rd_u32(Vars_C4_at_voice_slots_04(b))
#define Vars_C4_set_voice_slots_04(b, ...) wr_u32(Vars_C4_at_voice_slots_04(b), __VA_ARGS__)
#define Vars_C4_at_master_volume(b) ((gaddr)(b) + 0xFF26u)
#define Vars_C4_get_master_volume(b) rd_u32(Vars_C4_at_master_volume(b))
#define Vars_C4_set_master_volume(b, ...) wr_u32(Vars_C4_at_master_volume(b), __VA_ARGS__)
#define Vars_C4_at_master_volume_word(b) ((gaddr)(b) + 0xFF26u)
#define Vars_C4_get_master_volume_word(b) rd_s16(Vars_C4_at_master_volume_word(b))
#define Vars_C4_set_master_volume_word(b, ...) wr_s16(Vars_C4_at_master_volume_word(b), __VA_ARGS__)

/* Game variables in the 64 KB page at $C50000, one field per address the code reads or writes. */
#define Vars_C5_base 0xC50000u
typedef struct GAME_PACKED Vars_C5 {
    uint8_t unknown_00[1042];
    uint16_t var_C50412; /* +412 */
    uint8_t unknown_414[1896];
    int32_t program_4_values; /* +B7C: long[]: sound 4 program values, 8 bytes apart */
    uint8_t unknown_B80[4];
    int32_t program_4_values_08; /* +B84 */
    uint8_t unknown_B88[4];
    uint32_t program_4_values_10; /* +B8C */
    uint8_t unknown_B90[4];
    uint32_t program_4_values_18; /* +B94 */
    uint8_t unknown_B98[4];
    int32_t program_4_values_20; /* +B9C */
    uint8_t unknown_BA0[4];
    uint32_t program_4_values_28; /* +BA4 */
    uint8_t unknown_BA8[4];
    uint32_t program_4_values_30; /* +BAC */
    uint8_t unknown_BB0[4];
    int32_t program_4_values_38; /* +BB4 */
    uint8_t unknown_BB8[12];
    int32_t program_4_values_48; /* +BC4 */
    uint8_t unknown_BC8[20];
    uint32_t program_4_values_60; /* +BDC */
    uint8_t unknown_BE0[4];
    int32_t program_4_values_68; /* +BE4 */
    uint8_t unknown_BE8[4];
    int32_t program_4_values_70; /* +BEC */
    uint8_t unknown_BF0[92];
    uint32_t scripted_sound_program_4c; /* +C4C */
    uint8_t unknown_C50[4];
    int32_t scripted_sound_program_54; /* +C54 */
} Vars_C5;
GAME_RECORD_SIZE(Vars_C5, 0xC58);
GAME_FIELD_AT(Vars_C5, var_C50412, var_C50412, 0x412);
GAME_FIELD_AT(Vars_C5, program_4_values, program_4_values, 0xB7C);
GAME_FIELD_AT(Vars_C5, program_4_values_08, program_4_values_08, 0xB84);
GAME_FIELD_AT(Vars_C5, program_4_values_10, program_4_values_10, 0xB8C);
GAME_FIELD_AT(Vars_C5, program_4_values_18, program_4_values_18, 0xB94);
GAME_FIELD_AT(Vars_C5, program_4_values_20, program_4_values_20, 0xB9C);
GAME_FIELD_AT(Vars_C5, program_4_values_28, program_4_values_28, 0xBA4);
GAME_FIELD_AT(Vars_C5, program_4_values_30, program_4_values_30, 0xBAC);
GAME_FIELD_AT(Vars_C5, program_4_values_38, program_4_values_38, 0xBB4);
GAME_FIELD_AT(Vars_C5, program_4_values_48, program_4_values_48, 0xBC4);
GAME_FIELD_AT(Vars_C5, program_4_values_60, program_4_values_60, 0xBDC);
GAME_FIELD_AT(Vars_C5, program_4_values_68, program_4_values_68, 0xBE4);
GAME_FIELD_AT(Vars_C5, program_4_values_70, program_4_values_70, 0xBEC);
GAME_FIELD_AT(Vars_C5, scripted_sound_program_4c, scripted_sound_program_4c, 0xC4C);
GAME_FIELD_AT(Vars_C5, scripted_sound_program_54, scripted_sound_program_54, 0xC54);
#define Vars_C5_at_var_C50412(b) ((gaddr)(b) + 0x412u)
#define Vars_C5_get_var_C50412(b) rd_u16(Vars_C5_at_var_C50412(b))
#define Vars_C5_set_var_C50412(b, ...) wr_u16(Vars_C5_at_var_C50412(b), __VA_ARGS__)
#define Vars_C5_at_program_4_values(b) ((gaddr)(b) + 0xB7Cu)
#define Vars_C5_get_program_4_values(b) rd_s32(Vars_C5_at_program_4_values(b))
#define Vars_C5_set_program_4_values(b, ...) wr_s32(Vars_C5_at_program_4_values(b), __VA_ARGS__)
#define Vars_C5_at_program_4_values_08(b) ((gaddr)(b) + 0xB84u)
#define Vars_C5_get_program_4_values_08(b) rd_s32(Vars_C5_at_program_4_values_08(b))
#define Vars_C5_set_program_4_values_08(b, ...) wr_s32(Vars_C5_at_program_4_values_08(b), __VA_ARGS__)
#define Vars_C5_at_program_4_values_10(b) ((gaddr)(b) + 0xB8Cu)
#define Vars_C5_get_program_4_values_10(b) rd_u32(Vars_C5_at_program_4_values_10(b))
#define Vars_C5_set_program_4_values_10(b, ...) wr_u32(Vars_C5_at_program_4_values_10(b), __VA_ARGS__)
#define Vars_C5_at_program_4_values_18(b) ((gaddr)(b) + 0xB94u)
#define Vars_C5_get_program_4_values_18(b) rd_u32(Vars_C5_at_program_4_values_18(b))
#define Vars_C5_set_program_4_values_18(b, ...) wr_u32(Vars_C5_at_program_4_values_18(b), __VA_ARGS__)
#define Vars_C5_at_program_4_values_20(b) ((gaddr)(b) + 0xB9Cu)
#define Vars_C5_get_program_4_values_20(b) rd_s32(Vars_C5_at_program_4_values_20(b))
#define Vars_C5_set_program_4_values_20(b, ...) wr_s32(Vars_C5_at_program_4_values_20(b), __VA_ARGS__)
#define Vars_C5_at_program_4_values_28(b) ((gaddr)(b) + 0xBA4u)
#define Vars_C5_get_program_4_values_28(b) rd_u32(Vars_C5_at_program_4_values_28(b))
#define Vars_C5_set_program_4_values_28(b, ...) wr_u32(Vars_C5_at_program_4_values_28(b), __VA_ARGS__)
#define Vars_C5_at_program_4_values_30(b) ((gaddr)(b) + 0xBACu)
#define Vars_C5_get_program_4_values_30(b) rd_u32(Vars_C5_at_program_4_values_30(b))
#define Vars_C5_set_program_4_values_30(b, ...) wr_u32(Vars_C5_at_program_4_values_30(b), __VA_ARGS__)
#define Vars_C5_at_program_4_values_38(b) ((gaddr)(b) + 0xBB4u)
#define Vars_C5_get_program_4_values_38(b) rd_s32(Vars_C5_at_program_4_values_38(b))
#define Vars_C5_set_program_4_values_38(b, ...) wr_s32(Vars_C5_at_program_4_values_38(b), __VA_ARGS__)
#define Vars_C5_at_program_4_values_48(b) ((gaddr)(b) + 0xBC4u)
#define Vars_C5_get_program_4_values_48(b) rd_s32(Vars_C5_at_program_4_values_48(b))
#define Vars_C5_set_program_4_values_48(b, ...) wr_s32(Vars_C5_at_program_4_values_48(b), __VA_ARGS__)
#define Vars_C5_at_program_4_values_60(b) ((gaddr)(b) + 0xBDCu)
#define Vars_C5_get_program_4_values_60(b) rd_u32(Vars_C5_at_program_4_values_60(b))
#define Vars_C5_set_program_4_values_60(b, ...) wr_u32(Vars_C5_at_program_4_values_60(b), __VA_ARGS__)
#define Vars_C5_at_program_4_values_68(b) ((gaddr)(b) + 0xBE4u)
#define Vars_C5_get_program_4_values_68(b) rd_s32(Vars_C5_at_program_4_values_68(b))
#define Vars_C5_set_program_4_values_68(b, ...) wr_s32(Vars_C5_at_program_4_values_68(b), __VA_ARGS__)
#define Vars_C5_at_program_4_values_70(b) ((gaddr)(b) + 0xBECu)
#define Vars_C5_get_program_4_values_70(b) rd_s32(Vars_C5_at_program_4_values_70(b))
#define Vars_C5_set_program_4_values_70(b, ...) wr_s32(Vars_C5_at_program_4_values_70(b), __VA_ARGS__)
#define Vars_C5_at_scripted_sound_program_4c(b) ((gaddr)(b) + 0xC4Cu)
#define Vars_C5_get_scripted_sound_program_4c(b) rd_u32(Vars_C5_at_scripted_sound_program_4c(b))
#define Vars_C5_set_scripted_sound_program_4c(b, ...) wr_u32(Vars_C5_at_scripted_sound_program_4c(b), __VA_ARGS__)
#define Vars_C5_at_scripted_sound_program_54(b) ((gaddr)(b) + 0xC54u)
#define Vars_C5_get_scripted_sound_program_54(b) rd_s32(Vars_C5_at_scripted_sound_program_54(b))
#define Vars_C5_set_scripted_sound_program_54(b, ...) wr_s32(Vars_C5_at_scripted_sound_program_54(b), __VA_ARGS__)

#endif
