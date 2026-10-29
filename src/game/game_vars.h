#ifndef FA18_GAME_GAME_VARS_H
#define FA18_GAME_GAME_VARS_H

/* Game variables, by 64 KB page of RAM. Each struct names the variables the code
 * touches (docs from globals.h) and is read and written as native_game_image. */

#include "game/record.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/player_log.h"
#include "game/model_data.h"
#include "audio/audio_records.h"
#include "flight/record_layouts.h"

/* The game's variables and tables, in address order from $C00000 to $C7FFFF. */
GAME_PACK_BEGIN
typedef struct GAME_PACKED GameImage {
    /* $C00000 */
    uint8_t image_start[27632]; /* +0: the start of the game image ($C00000); zeros (the original's code is not kept here), and the base that raster.c compares CPU addresses against */
    uint8_t unused_C06BF0[200]; /* +6BF0: the original's runtime stubs ($C06BF0 a jmp target, $C06C02 called from about 45 places) */
    uint8_t audio_allocation_map[1]; /* +6CB8: $0F, the channel allocation map the audio request points at (IO_DATA, set at $C50304) */
    uint8_t unused_C06CB9[17];
    char audio_port_name[8]; /* +6CCA: "abcdefg", passed by address at $C502CE */
    char audio_device_name[13]; /* +6CD2: "audio.device", passed to OpenDevice at $C50324 */
    uint8_t unused_C06CDF[1449];
    uint32_t random_seed; /* +7288: long: 31-bit shift register */
    uint8_t unused_C0728C[3416];
    char volume_name[8]; /* +7FE4: "df0:" */
    char input_device_name[16]; /* +7FEC: "input.device" */
    char graphics_library_name[20]; /* +7FFC: "graphics.library" */
    uint16_t menu_file_ready; /* +8010: word gate checked before the source file open */
    char config_names[3][11]; /* +8012: "df0:config" three times: opened for writing [0] and for reading [1]; [2] is the name passed to the menu's DOS Open (MENU_FILE_NAME) */
    char text_names[8][17]; /* +8033: "df0:text/textply" and "df0:text/textctl" in the order the original opens them */
    uint8_t text_names_pad; /* +80BB */
    uint16_t wheel_table_1[16]; /* +80BC */
    uint16_t wheel_table_2[16]; /* +80DC */
    uint16_t wheel_table_3[28]; /* +80FC */
    uint32_t keyboard_release_handle; /* +8134 */
    uint8_t unused_C08138[36];
    uint32_t keyboard_input_handle; /* +815C */
    uint8_t unused_C08160[34];
    uint16_t raw_key_latch; /* +8182 */
    uint8_t unused_C08184[40];
    int16_t input_min_x[1]; /* +81AC */
    int16_t input_min_y[1]; /* +81AE */
    int16_t input_max_x[1]; /* +81B0 */
    int16_t input_max_y[1]; /* +81B2 */
    char interrupt_name[4]; /* +81B4: "vb", the name of the vblank server */
    /* The text file names the original loads by DOS name; the native loads its text files by name in audio_assets.c. */
    char text_name_201[17]; /* +81B8: "df0:text/text201" */
    char text_name_i0a[17]; /* +81C9: "df0:text/texti0a" */
    char text_name_i0b[17]; /* +81DA: "df0:text/texti0b" */
    char text_name_i1[16]; /* +81EB: "df0:text/texti1" */
    char text_name_i2[16]; /* +81FB: "df0:text/texti2" */
    char text_name_i3[16]; /* +820B: "df0:text/texti3" */
    char text_name_i4[16]; /* +821B: "df0:text/texti4" */
    char text_name_i5[16]; /* +822B: "df0:text/texti5" */
    char text_name_egn[17]; /* +823B: "df0:text/textegn" */
    char text_name_egn2[18]; /* +824C: "df0:text/textegn2" */
    char text_name_tre[17]; /* +825E: "df0:text/texttre" */
    char text_name_ger[17]; /* +826F: "df0:text/textger" */
    char text_name_cpt[17]; /* +8280: "df0:text/textcpt" */
    char text_name_wnd[17]; /* +8291: "df0:text/textwnd" */
    uint8_t unused_C082A2[494]; /* zeros, then original code up to the screen palette */
    uint16_t screen_palette[32]; /* $C08490 */
    int16_t static_palette[32]; /* $C084D0 */
    uint16_t fade_palettes[256]; /* $C08510: sixteen rows of sixteen RGB4 colours */
    uint8_t unused_C08710[8]; /* $C08710 */
    ModelData8 model_data_8; /* $C08718: models in a code gap */
    uint8_t unused_C089F0[56]; /* original code: a small string-length routine at $C089F8 */
    uint32_t runtime_file_count; /* $C08A28: 20, the C runtime's number of file slots ($C50E24 and $C522D8 loop over them; the native uses host files) */
    uint8_t unused_C08A2C[4380]; /* original code and zeros */
    uint8_t conditions_a[560]; /* $C09B48 */
    uint8_t conditions_b[92]; /* $C09D78 */
    uint8_t unused_C09DD4[1636]; /* +9DD4: code and pointer-bearing bytes of the original that the native does not use */
    uint8_t *sound_voices[37]; /* +A438: long[]: voice record of each sound */
    uint8_t unused_C0A4CC[12884];
    int16_t display_candidate_inputs[8]; /* +D720: four source word pairs ($C0D752) */
    uint8_t unused_C0D730[1056];
    ModelDataB model_data_b; /* $C0DB50: models in a code gap */
    uint8_t unused_C0DDAE[10]; /* zeros */
    uint32_t runtime_heap[4]; /* $C0DDB8: the original C runtime's allocator state, all cleared together by the routine at $C51E3C: two list heads, the free-list base header's next pointer (its address, $C0DDC0, is used as the list head) and the heap size in 8-byte units ($C0DDC4); the native allocates on the host and never touches them */
    uint8_t unused_C0DDC8[232]; /* zeros */
    uint8_t unused_C0DEB0[8494]; /* original code: the matrix product routines, the map drawing helpers and the like */
    /* +FFDE: C0FECE's table of mode keys (9, 7D, 3, 2, 1, 7F), each with the BRA to its arm; scanned from the last */
    struct GAME_PACKED { uint32_t key; uint16_t branch; int16_t displacement; } mode_branch[6];
    /* $C1000E */
    uint8_t unused_C1000E[2];
    uint8_t unused_C10010[2072]; /* +10010: code and pointer-bearing bytes of the original that the native does not use */
    uint32_t menu_outcome_case_table[8]; /* +828: four original long keys followed by branch instructions */
    uint8_t unused_C10848[5096]; /* original code after menu_outcome_case_table */
    uint8_t unused_C11C30[2];
    uint16_t wheel_a; /* +1C32 */
    uint16_t wheel_b; /* +1C34 */
    uint16_t wheel_c; /* +1C36 */
    uint16_t wheel_d; /* +1C38 */
    uint16_t wheel_length; /* +1C3A */
    uint8_t unused_C11C3C[26064];
    uint32_t stage_callback; /* +820C: long: routine run by the next update */
    uint8_t *current_record; /* +8210: long: address of the current control record (memory map) */
    uint8_t *selected_control; /* +8214 */
    uint8_t unused_C18218[4];
    uint32_t saved_view[5]; /* +821C */
    uint8_t saved_view_0014[2];
    uint32_t saved_palette[34]; /* +8232 */
    uint32_t view_save_table[2]; /* +82BA */
    uint32_t palette_save_table[54]; /* +82C2 */
    uint8_t ciaa_port_copy; /* +839A: byte: last CIA-A port A; bit 6 = /FIR0 ($C1715C) */
    uint8_t unused_C1839B[3841];
    uint32_t template_gates_x[512]; /* +929C */
    uint32_t template_gates_y[512]; /* +9A9C */
    uint32_t template_gates_z[512]; /* +A29C */
    uint16_t instrument_palette[54]; /* +AA9C */
    uint8_t *instrument_object; /* +AB08 */
    IlbmHeader instrument_header; /* $C1AB0C */
    uint8_t *instrument_planes[5]; /* +AB20 */
    uint8_t *panel_mask; /* +AB34 */
    uint8_t *frame_object; /* +AB38 */
    IlbmHeader frame_header; /* $C1AB3C */
    uint8_t *frame_planes[4]; /* +AB50 */
    uint8_t *panel_workspace; /* +AB60 */
    uint8_t *panel_subimages[4]; /* +AB64 */
    PlayerLog *player_log; /* +AB74: long: address of the pilot log */
    uint8_t mode_file_read_result[10]; /* +AB78 */
    int16_t expected_length; /* +AB82: word: its length less 2 */
    uint8_t menu_time_request[8]; /* +AB84 */
    uint8_t menu_time_request_08; /* +AB8C */
    uint8_t menu_time_request_09[19]; /* +AB8D: the rest of the request record, up to +1C */
    uint16_t menu_time_request_1c; /* +ABA0 */
    uint8_t unused_C1ABA2[2];
    uint32_t menu_time_request_20; /* +ABA4 */
    uint32_t menu_time_request_24; /* +ABA8 */
    uint8_t *keyboard_input_descriptor; /* +ABAC */
    uint8_t unused_C1ABB0[24];
    uint16_t raw_key_word; /* +ABC8 */
    uint8_t *external_input_descriptor; /* +ABCA */
    uint32_t external_input_release_handle; /* +ABCE */
    uint8_t unused_C1ABD2[22];
    uint32_t gameport_buffer; /* +ABE8 */
    uint32_t external_input_handle; /* +ABEC */
    ExecInterrupt vblank_server; /* +ABF0: the Interrupt node the input device code adds as a vertical-blank server */
    uint16_t counter_x; /* +AC06 */
    uint16_t counter_y; /* +AC08 */
    uint8_t unused_C1AC0A[3786];
    int8_t view_span_offsets[14]; /* $C1BAD4 */
    uint8_t unused_C1BAE2[7298]; /* original code after view_span_offsets */
    uint8_t control_deltas[42]; /* $C1D764 */
    uint16_t origin_pairs_a[42]; /* $C1D78E */
    int16_t grid_adjust_words[32]; /* $C1D7E2 */
    uint16_t origin_pairs_b[42]; /* $C1D822 */
    uint16_t translation_pairs_b[32]; /* $C1D876 */
    uint8_t template_pairs[32]; /* $C1D8B6 */
    uint8_t grid_adjust_bytes[32]; /* +D8D6: 129 signed byte pairs, $C1D8D6-$C1D9D7 ($C093E0) */
    uint8_t unused_C1D8F6[226]; /* original code after grid_adjust_bytes */
    uint16_t magnitude_table[257]; /* +D9D8: word[]: sqrt(1 + (i/256)^2), 2.14 */
    uint8_t unused_C1DBDA[876]; /* original code after magnitude_table */
    int8_t shift_table[472]; /* +DF46 */
    int16_t cache_thresholds[8]; /* +E11E */
    uint8_t unused_C1E12E[7890]; /* original code and data the native does not read */
    /* $C20000 */
    int16_t unused_C20000[2];
    uint8_t unused_C20004[2256]; /* +20004: code and pointer-bearing bytes of the original that the native does not use */
    int16_t alignment_near[12]; /* +8D4 */
    int16_t alignment_far[20]; /* +8EC */
    uint8_t unused_C20914[5940]; /* +20914: code and pointer-bearing bytes of the original that the native does not use */
    ModelDescriptor model_descriptors[134]; /* $C22048: 20-byte descriptors; 0-15 the scene table, 16 the current scene, 20 a scratch copy */
    uint8_t unused_C22AC0[1700]; /* original code after model_descriptors */
    uint8_t unused_C23164[16];
    int16_t programmed_sound_words[599]; /* $C23174 */
    int16_t maneuver_messages[36]; /* $C23622 */
    int32_t maneuver_streams[17]; /* $C2366A */
    uint8_t unused_C236AE[888]; /* +236AE: code and pointer-bearing bytes of the original that the native does not use */
    int16_t spawn_points_type_3x[6]; /* $C23A26: x, y, z of the spawn points of records of type $30 (made by command 3, speed 40: (0,3,20)) and $31 (command 14 and above, speed 220: (0,-3,0)); neither uses up a store */
    int16_t station_points_type_10[18]; /* $C23A32: x, y, z of the six wing stations of a type $10 aircraft */
    int16_t station_points_player[21]; /* $C23A56: the same six wing stations for any other source (the player); the last three words belong to the table after it */
    uint8_t unused_C23A80[5000]; /* +23A80: code and pointer-bearing bytes of the original that the native does not use */
    uint8_t month_names[36]; /* $C24E08 */
    uint8_t unused_CC24E2C[514]; /* original code after month_names */
    uint16_t reciprocal_1000[30]; /* +502E: 1000 / n for n = 1 to 29 (65535 for n = 0); sample_main_loop_readout compares the elapsed time against the entry for the visit clock */
    uint8_t unused_C2506A[520]; /* original code after reciprocal_1000 */
    uint8_t unused_C25272[1];
    uint8_t protection_check_off; /* +5273 */
    uint8_t unused_C25274[730];
    uint8_t slide_step_bytes[36]; /* +554E: the bytes the first four slide_table entries point at: per step a limit pair (04 00) and its row offsets */
    uint8_t slide_table[32]; /* +5572 */
    uint8_t unused_C25592[3594]; /* original code after slide_table */
    int16_t speed_offset_target_table[32]; /* +639C */
    int16_t speed_offset_limit_table[39]; /* +63DC */
    uint8_t unused_C2642A[6394]; /* +2642A: code and pointer-bearing bytes of the original that the native does not use */
    int8_t grid_bounds[1024]; /* $C27D24 */
    /* The grid projection tables: a record count, a bounds limit and (x, y, kind) word triples, by distance. */
    struct GAME_PACKED { int16_t count, bounds_limit; int16_t records[96][3]; } grid_table_near; /* $C28124 */
    struct GAME_PACKED { int16_t count, bounds_limit; int16_t records[80][3]; } grid_table_mid; /* $C28368 */
    struct GAME_PACKED { int16_t count, bounds_limit; int16_t records[64][3]; } grid_table_far; /* $C2854C */
    int16_t grid_pairs[40]; /* $C286D0: the corner offset pairs the negative record kinds select */
    uint8_t unused_C28720[2096]; /* original code after grid_pairs */
    int16_t origin_matrix_table[30]; /* +8F50: six-byte rows of three words */
    int16_t origin_matrix_class_11[30]; /* +8F8C */
    int16_t origin_matrix_class_14[30]; /* +8FC8 */
    int16_t origin_matrix_class_30[30]; /* +9004 */
    uint8_t unused_C29040[1440]; /* +9040: original code */
    int16_t view_parameter_table[160]; /* +95E0: word offsets to five-word view parameter sets ($C28800) */
    uint8_t *zone_areas[4]; /* +9720: the zone area table, four pointers (+9720 .. +972C) */
    int16_t zone_boxes[81]; /* the zone boxes and exits, words */
    struct GAME_PACKED {
        SceneModeEntry mode_entries[10][3]; /* +0000: per mode (the last is the 0x7E and 0x7F modes) and variant, the offset of its scene block and its "admitted" word */
        int16_t scene_blocks[859]; /* +0078: the scene blocks the entries point at: per block a table of stream offsets, then the streams of SceneStreamEntry */
        int8_t cell_offsets[9][2]; /* +072E: nine (dx, dz) byte pairs: the 3x3 neighbourhood (no code names it by address; it is reached through offsets in scene_blocks) */
        int8_t cell_offsets_ring[16][2]; /* +0740: sixteen (dx, dz) pairs: the outer ring of the 5x5 neighbourhood */
        uint8_t visible_cell_lists[2922]; /* +0760: byte lists of small indices (0..$18; bit 7 marks the last of some lists, $FF ends others), reached through offsets in scene_blocks: probably the cells in view per viewer position and heading */
        uint8_t unused_code_12CA[524]; /* +12CA: original code */
        uint8_t map_packet_low_filter_rows[336]; /* +14D6 ($C2ACA8): four-byte rows of low-metric selector data (fa18_resolve_map_packet_low_filter_row) */
        uint8_t map_packet_visibility_limits[36]; /* +1626 ($C2ADF8): big-endian words, indexed by a signed doubled index (fa18_resolve_map_packet_visibility_limit) */
        uint8_t unused_code_164A[1450]; /* +164A: original code up to the marker routines */
        uint8_t unused_code_1BF4[1054]; /* +1BF4: original code up to the marker shape offsets */
        int16_t marker_shape_offsets[16]; /* +2012: C2B952's marker shapes, offsets from the table start to byte-triple streams */
        uint8_t b_2032[294];
        uint8_t unused_code_2158[462]; /* +2158: original code up to the end of the scene tables */
    } scene_data; /* +97D2: scene tables and the mode/variant stream-offset table ($C28760), as the pieces the code addresses */
    uint32_t action_table[40]; /* +BAF8: action index -> transfer target ($C2BAF8) */
    int16_t route_table[152]; /* +BB98 */
    uint8_t unused_C2BCC8[3938]; /* original code after route_table */
    int16_t turn_rate_tables[5][11]; /* +CC2A: five 11-word rate tables ($C2CC2A, $C2CC40, $C2CC56, $C2CC6C, $C2CC82) */
    uint8_t unused_C2CC98[454];
    int16_t record_pair_template[18]; /* +CE5E */
    uint8_t unused_CC2CE82[60]; /* original code after record_pair_template */
    uint32_t shape_point_lists[8]; /* +CEBE: pointers to the point lists below */
    int16_t shape_point_data[72]; /* +CEDE: the lists' (x, y, z) word points */
    uint8_t marker_offsets_kind1[39]; /* +CF6E */
    uint8_t marker_offsets_kind5[39]; /* +CF95 */
    uint8_t marker_offsets_kind4[39]; /* +CFBC */
    uint8_t marker_offsets_kind3[30]; /* +CFE3 */
    uint8_t marker_colours_kind1[12]; /* +D001 */
    uint8_t marker_colours_kind2[12]; /* +D00D */
    uint8_t marker_colours_kind3[12]; /* +D019 */
    uint8_t marker_colours_kind4[12]; /* +D025 */
    uint8_t marker_colours_kind5[13]; /* +D031 */
    uint16_t shape_point_sets[32]; /* $C2D03E */
    uint8_t unused_C2D07E[3140]; /* original code after shape_point_sets */
    int16_t matrix_route_table[33]; /* $C2DCC2 */
    int16_t matrix_route_special_table[223]; /* $C2DD04 */
    int16_t matrix_depth_scale_table[15]; /* +DEC2: word scale table selected by $C2DD4E */
    uint8_t unused_CC2DEE0[5218]; /* original code after matrix_depth_scale_table */
    uint16_t span_start_masks[36]; /* +F342 */
    uint16_t span_end_masks[16]; /* +F38A */
    uint8_t unused_C2F3AA[956]; /* original code after span_end_masks */
    uint16_t pixel_masks[16]; /* +F766: one pixel at x & 15 */
    uint8_t unused_C2F786[64];
    uint16_t pair_masks[16]; /* $C2F7C6: two pixels ending at x & 15 */
    uint8_t unused_C2F7E6[2074];
    /* $C30000 */
    uint8_t unused_C30000[1874];
    GamePointer *frame_plane_images[4]; /* $C30752: pointers to the instrument plane-pointer cells */
    uint8_t unused_CC30762[576]; /* original code after frame_plane_images */
    uint8_t *panel_image; /* +9A2 */
    uint8_t panel_plane_images[60]; /* +9A6 */
    int16_t stores_icons_high[5]; /* +9E2 */
    int16_t stores_icons_low[11]; /* +9EC */
    uint8_t unused_C30A02[800]; /* +30A02: code and pointer-bearing bytes of the original that the native does not use */
    uint32_t mode_masks[4]; /* $C30D22 */
    uint8_t unused_CC30D32[1368]; /* original code after mode_masks */
    int16_t postflight_tuples[10]; /* $C3128A */
    uint8_t unused_C3129E[1634]; /* +3129E: code and pointer-bearing bytes of the original that the native does not use */
    uint8_t layout_load[12]; /* $C31900 */
    int16_t layout_load_g[6]; /* $C3190C */
    int16_t layout_g[2]; /* $C31918 */
    int16_t layout_status[6]; /* $C3191C */
    int16_t layout_altitude[16]; /* $C31928 */
    int16_t layout_speed[8]; /* $C31948 */
    int16_t layout_speed_c[14]; /* $C31958 */
    int16_t layout_heading[12]; /* $C31974 */
    int16_t layout_three[4]; /* $C3198C */
    int16_t layout_five[2]; /* $C31994 */
    int16_t layout_eight[66]; /* $C31998 */
    int16_t layout_zoom[4]; /* $C31A1C */
    int16_t layout_grid_x[10]; /* $C31A24 */
    int16_t layout_grid_z[10]; /* $C31A38 */
    int16_t digit_pointers[12]; /* $C31A4C */
    uint8_t unused_CC31A64[1018]; /* original code after digit_pointers */
    uint8_t text_g[1]; /* $C31E5E */
    uint8_t text_in_range[6]; /* $C31E5F */
    char text_shoot[7]; /* $C31E65 */
    uint8_t unused_CC31E6C[2124]; /* original code after text_shoot */
    char text_blank[27]; /* $C326B8 */
    char text_alt[5]; /* $C326D3 */
    char text_hdg[5]; /* $C326D8 */
    char text_spd[5]; /* $C326DD */
    char text_mig29[7]; /* $C326E2 */
    char text_mig25[7]; /* $C326E9 */
    char text_af1[7]; /* $C326F0 */
    char text_f16[7]; /* $C326F7 */
    char text_cruise[7]; /* $C326FE */
    char text_no_sig[7]; /* $C32705 */
    char text_707[7]; /* $C3270C */
    char text_767[7]; /* $C32713: " 767  " */
    uint8_t unused_C3271A[2740]; /* original code after text_767 */
    uint8_t key_table[138]; /* $C331CE */
    uint8_t layout_altitude_tick[12]; /* $C33258 */
    uint8_t layout_speed_tick[12]; /* $C33264 */
    int16_t layout_altitude_value[14]; /* $C33270 */
    int16_t layout_altitude_label[4]; /* $C3328C */
    int16_t layout_speed_value[10]; /* $C33294 */
    int16_t layout_speed_label[7]; /* $C332A8 */
    uint8_t unused_C332B6[354]; /* +332B6: code and pointer-bearing bytes of the original that the native does not use */
    uint8_t altitude_label[2]; /* $C33418: "FT" */
    uint8_t unused_C3341A[552]; /* original code after altitude_label */
    uint8_t speed_label[2]; /* $C33642: "KT" */
    uint8_t unused_C33644[788]; /* original code after speed_label */
    int16_t heading_tape_layout[95]; /* $C33958: layout words (per character, a byte column and a mode word) that the heading tape reaches by negative offsets from layout_heading_tick */
    int16_t layout_heading_tick[97]; /* $C33A16 */
    uint8_t unused_C33AD8[2664]; /* +33AD8: code and pointer-bearing bytes of the original that the native does not use */
    OffsetPair jitter_steps[8]; /* $C34540: the target box's jitter offsets */
    int16_t hud_frame_points[6][2]; /* $C34560: six (x, y) points; the frame is the box through points 0 and 4 */
    uint16_t hud_frame_colours[10]; /* $C34578 */
    OffsetPair box_corners[5]; /* $C3458C: the target box's corners, a closed square of (x, y) offsets around the mark */
    uint8_t unused_C345A0[938]; /* code, up to the range ring */
    int16_t range_ring_terminator; /* $C3494A: -1, the word before the ring's first point */
    uint8_t range_ring[42]; /* $C3494C */
    uint8_t range_point[90]; /* $C34976 */
    uint8_t symbol_small[26]; /* $C349D0 */
    uint8_t symbol_large[102]; /* $C349EA */
    ModelData model_data; /* $C34A50: the models */
    MessageEntry message_table[54]; /* $C3D0A0 */
    uint8_t unused_C3D688[8]; /* $C3D688 */
    int16_t matrix_side_zero_targets[62]; /* $C3D690: word table up to the alternate table, indexed by the control lane */
    int16_t matrix_side_alt_targets[66]; /* +D70C */
    int16_t small_glyphs[64]; /* $C3D790: glyph offsets from the table start */
    uint8_t small_glyph_rows[236]; /* $C3D810: five rows of one byte per glyph */
    int16_t large_glyphs[64]; /* $C3D8FC: glyph offsets from the table start */
    uint8_t large_glyph_rows[388]; /* $C3D97C: seven rows of one byte per glyph */
    int16_t arctan_table[329]; /* +DB00: word[257]: atan(i / 256) in tenths of a degree; the lookup can read the 72 words after it */
    int16_t matrix_angle_table_fine[259]; /* $C3DD92 */
    int16_t matrix_angle_table_mid[552]; /* $C3DF98 */
    int16_t matrix_angle_table_coarse[255]; /* $C3E3E8 */
    uint8_t matrix_angle_table_coarse_01FE[2];
    int16_t sine_table[908]; /* $C3E5E8 */
    uint16_t menu_available_codes[5]; /* $C3ED00: native words for the F2-F6 selectors */
    int16_t message_directory[110]; /* +ED0A */
    int16_t menu_selector_directory[37]; /* +EDE6: signed relative words in C24FA4 */
    /* The message texts the sequencer plays (game/main_loop_control_messages.c): per message a row byte and a signed column byte, then
     * lines of (flags, colour, text, NUL, wait), then a byte with bit 7 set that ends it ($FF here; a message whose last line is
     * followed by the next message's row, which is also >= $80, has no end byte of its own). message_directory addresses them. */
    struct GAME_PACKED { uint8_t row; int8_t column; uint8_t end; } message_blank; /* $C3EE30 */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(27) line0; uint8_t end; } message_no_log_disk_present; /* $C3EE33 */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(30) line0; uint8_t end; } message_uninitialized_log_disk_in; /* $C3EE55 */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(31) line0; uint8_t end; } message_log_disk_df0_not; /* $C3EE7A */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(26) line0; MSG_LINE(25) line1; MSG_LINE(28) line2; MSG_LINE(17) line3; MSG_LINE(0) line4; MSG_LINE(25) line5; uint8_t end; } message_if_you_wish_to; /* $C3EEA0 */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(30) line0; MSG_LINE(30) line1; MSG_LINE(21) line2; uint8_t end; } message_security_has_been_compromised; /* $C3EF34 */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(25) line0; uint8_t end; } message_defensenet_security_check; /* $C3EF94 */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(35) line0; uint8_t end; } message_cracked_by_a_ha; /* $C3EFB4 */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(7) line0; uint8_t end; } message_code_entry; /* $C3EFDE */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(22) line0; MSG_LINE(28) line1; MSG_LINE(0) line2; MSG_LINE(15) line3; uint8_t end; } message_unauthorized_clearance; /* $C3EFEC */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(24) line0; uint8_t end; } message_checksum_error; /* $C3F040 */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(23) line0; MSG_LINE(0) line1; MSG_LINE(38) line2; uint8_t end; } message_hey_rookie_f16; /* $C3F05F */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(23) line0; MSG_LINE(0) line1; MSG_LINE(38) line2; uint8_t end; } message_hey_rookie_f18; /* $C3F0AB */
    uint8_t message_pad_F0F7; /* $C3F0F7: a stray $FF before a message that the directory also addresses one byte later */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(23) line0; MSG_LINE(20) line1; uint8_t end; } message_select_your_free_flight; /* $C3F0F8 */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(35) line0; MSG_LINE(0) line1; MSG_LINE(20) line2; MSG_LINE(20) line3; MSG_LINE(0) line4; uint8_t end; } message_welcome_first_tour; /* $C3F12E */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(35) line0; MSG_LINE(0) line1; MSG_LINE(31) line2; uint8_t end; } message_you_are_now_officially; /* $C3F190 */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(39) line0; MSG_LINE(0) line1; MSG_LINE(32) line2; uint8_t end; } message_welcome_continuing; /* $C3F1E1 */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(31) line0; uint8_t end; } message_f_a_18_interceptor; /* $C3F237 */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(7) line0; uint8_t end; } message_select; /* $C3F25D */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(10) line0; uint8_t end; } message_1_demo; /* $C3F26B */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(41) line0; uint8_t end; } message_2_free_flight_no; /* $C3F27C */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(34) line0; uint8_t end; } message_3_training_demo_of; /* $C3F2AC */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(35) line0; uint8_t end; } message_4_training_practice_maneuvers; /* $C3F2D5 */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(42) line0; uint8_t end; } message_5_qualification_required_for; /* $C3F2FF */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(25) line0; uint8_t end; } message_6_selectable_missions; /* $C3F330 */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(34) line0; uint8_t end; } message_7_next_active_advanced; /* $C3F350 */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(40) line0; } message_8_your_current_flight; /* $C3F379 */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(37) line0; MSG_LINE(38) line1; uint8_t end; } message_esc_restarts_your_selection; /* $C3F3A7 */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(26) line0; MSG_LINE(29) line1; MSG_LINE(0) line2; MSG_LINE(0) line3; MSG_LINE(33) line4; uint8_t end; } message_selectable_missions; /* $C3F3FD */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(33) line0; uint8_t end; } message_f2_emergency_defense_operation; /* $C3F46C */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(31) line0; uint8_t end; } message_f3_intercept_stolen_aircraft; /* $C3F494 */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(33) line0; uint8_t end; } message_f4_search_and_rescue; /* $C3F4BA */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(39) line0; uint8_t end; } message_f5_intercept_incoming_cruise; /* $C3F4E2 */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(25) line0; uint8_t end; } message_f6_carrier_sub_mission; /* $C3F510 */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(30) line0; MSG_LINE(0) line1; MSG_LINE(39) line2; MSG_LINE(39) line3; MSG_LINE(0) line4; MSG_LINE(35) line5; MSG_LINE(36) line6; MSG_LINE(36) line7; MSG_LINE(36) line8; MSG_LINE(0) line9; MSG_LINE(38) line10; MSG_LINE(26) line11; MSG_LINE(26) line12; MSG_LINE(0) line13; MSG_LINE(0) line14; MSG_LINE(24) line15; MSG_LINE(40) line16; MSG_LINE(21) line17; uint8_t end; } message_flight_log_statistics; /* $C3F530 */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(0) line0; MSG_LINE(25) line1; uint8_t end; } message_esc_to_main_menu; /* $C3F725 */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(0) line0; MSG_LINE(36) line1; uint8_t end; } message_shift_esc_to_return; /* $C3F749 */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(0) line0; MSG_LINE(35) line1; uint8_t end; } message_shift_esc_to_return_2; /* $C3F778 */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(37) line0; MSG_LINE(0) line1; MSG_LINE(31) line2; MSG_LINE(0) line3; MSG_LINE(34) line4; MSG_LINE(39) line5; MSG_LINE(0) line6; MSG_LINE(0) line7; MSG_LINE(39) line8; MSG_LINE(37) line9; MSG_LINE(0) line10; MSG_LINE(30) line11; MSG_LINE(36) line12; MSG_LINE(40) line13; uint8_t end; } message_basic_flight_maneuvers_part; /* $C3F7A6 */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(37) line0; MSG_LINE(0) line1; MSG_LINE(0) line2; MSG_LINE(20) line3; MSG_LINE(21) line4; MSG_LINE(0) line5; MSG_LINE(13) line6; MSG_LINE(22) line7; MSG_LINE(0) line8; MSG_LINE(21) line9; MSG_LINE(43) line10; MSG_LINE(40) line11; MSG_LINE(40) line12; MSG_LINE(42) line13; MSG_LINE(43) line14; MSG_LINE(0) line15; MSG_LINE(45) line16; uint8_t end; } message_basic_flight_maneuvers_part_2; /* $C3F924 */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(26) line0; MSG_LINE(0) line1; MSG_LINE(32) line2; MSG_LINE(36) line3; MSG_LINE(17) line4; MSG_LINE(0) line5; MSG_LINE(28) line6; MSG_LINE(28) line7; MSG_LINE(42) line8; MSG_LINE(0) line9; MSG_LINE(37) line10; MSG_LINE(33) line11; uint8_t end; } message_qualification; /* $C3FAEE */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(27) line0; MSG_LINE(0) line1; MSG_LINE(35) line2; MSG_LINE(0) line3; MSG_LINE(0) line4; MSG_LINE(31) line5; uint8_t end; } message_landing_successful; /* $C3FC38 */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(28) line0; MSG_LINE(30) line1; MSG_LINE(0) line2; MSG_LINE(26) line3; uint8_t end; } message_your_log_now_reflects; /* $C3FCB0 */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(22) line0; uint8_t end; } message_return_to_base; /* $C3FD17 */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(25) line0; uint8_t end; } message_return_to_carrier; /* $C3FD34 */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(29) line0; MSG_LINE(0) line1; MSG_LINE(23) line2; MSG_LINE(28) line3; MSG_LINE(0) line4; MSG_LINE(0) line5; uint8_t end; } message_norad_strategic_command; /* $C3FD54 */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(29) line0; MSG_LINE(13) line1; MSG_LINE(0) line2; MSG_LINE(32) line3; MSG_LINE(36) line4; uint8_t end; } message_visual_confirmation_operation; /* $C3FDBF */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(29) line0; MSG_LINE(13) line1; MSG_LINE(0) line2; MSG_LINE(33) line3; MSG_LINE(35) line4; MSG_LINE(31) line5; uint8_t end; } message_visual_confirmation_operation_2; /* $C3FE44 */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(31) line0; uint8_t end; } message_clearance_confirmed; /* $C3FEEC */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(21) line0; MSG_LINE(36) line1; MSG_LINE(25) line2; MSG_LINE(19) line3; MSG_LINE(32) line4; MSG_LINE(38) line5; uint8_t end; } message_scramble_immediately; /* $C3FF12 */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(0) line0; uint8_t end; } message_blank_2; /* $C3FFD8 */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(0) line0; MSG_LINE(33) line1; MSG_LINE(26) line2; uint8_t end; } message_you_now_have_confirmed; /* $C3FFDF */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(27) line0; MSG_LINE(0) line1; MSG_LINE(39) line2; MSG_LINE(40) line3; MSG_LINE(0) line4; MSG_LINE(38) line5; MSG_LINE(12) line6; uint8_t end; } message_emergency_defense_status; /* $C40029 */
    uint8_t message_pad_00E4; /* $C400E4: a stray $FF before a message that the directory also addresses one byte later */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(25) line0; MSG_LINE(0) line1; MSG_LINE(33) line2; MSG_LINE(36) line3; MSG_LINE(0) line4; MSG_LINE(35) line5; uint8_t end; } message_emergency_defense_status_2; /* $C400E5 */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(21) line0; MSG_LINE(42) line1; MSG_LINE(43) line2; uint8_t end; } message_scramble_immediately_2; /* $C40181 */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(0) line0; MSG_LINE(33) line1; MSG_LINE(0) line2; MSG_LINE(32) line3; MSG_LINE(0) line4; MSG_LINE(28) line5; MSG_LINE(0) line6; MSG_LINE(0) line7; MSG_LINE(21) line8; uint8_t end; } message_air_force_one_has; /* $C401FA */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(0) line0; MSG_LINE(34) line1; MSG_LINE(0) line2; MSG_LINE(34) line3; MSG_LINE(0) line4; MSG_LINE(29) line5; MSG_LINE(0) line6; MSG_LINE(0) line7; MSG_LINE(25) line8; MSG_LINE(15) line9; uint8_t end; } message_air_force_one_has_2; /* $C40293 */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(0) line0; MSG_LINE(34) line1; MSG_LINE(0) line2; MSG_LINE(34) line3; MSG_LINE(0) line4; MSG_LINE(33) line5; uint8_t end; } message_air_force_one_has_3; /* $C40347 */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(0) line0; MSG_LINE(37) line1; MSG_LINE(0) line2; MSG_LINE(31) line3; MSG_LINE(0) line4; MSG_LINE(21) line5; uint8_t end; } message_you_have_destroyed_air; /* $C403C7 */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(13) line0; MSG_LINE(0) line1; MSG_LINE(41) line2; MSG_LINE(39) line3; MSG_LINE(39) line4; MSG_LINE(0) line5; MSG_LINE(36) line6; uint8_t end; } message_alert_status; /* $C4043B */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(20) line0; MSG_LINE(37) line1; MSG_LINE(38) line2; MSG_LINE(29) line3; MSG_LINE(42) line4; MSG_LINE(39) line5; uint8_t end; } message_scramble_immediately_3; /* $C40502 */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(0) line0; uint8_t end; } message_blank_3; /* $C405EA */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(0) line0; MSG_LINE(30) line1; MSG_LINE(0) line2; MSG_LINE(15) line3; MSG_LINE(0) line4; MSG_LINE(22) line5; uint8_t end; } message_stolen_aircraft_are_now; /* $C405F1 */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(17) line0; MSG_LINE(0) line1; MSG_LINE(23) line2; MSG_LINE(29) line3; MSG_LINE(41) line4; MSG_LINE(36) line5; uint8_t end; } message_rescue_operation; /* $C4064F */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(17) line0; MSG_LINE(0) line1; MSG_LINE(25) line2; MSG_LINE(28) line3; MSG_LINE(32) line4; uint8_t end; } message_rescue_operation_2; /* $C406FC */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(41) line0; MSG_LINE(24) line1; MSG_LINE(27) line2; MSG_LINE(31) line3; MSG_LINE(42) line4; MSG_LINE(38) line5; uint8_t end; } message_scramble_immediately_for_rescue; /* $C40779 */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(22) line0; MSG_LINE(38) line1; MSG_LINE(0) line2; MSG_LINE(20) line3; uint8_t end; } message_emerygency_rescue_pod; /* $C4085F */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(22) line0; MSG_LINE(35) line1; uint8_t end; } message_emerygency_rescue_pod_2; /* $C408C2 */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(33) line0; MSG_LINE(0) line1; MSG_LINE(31) line2; MSG_LINE(31) line3; MSG_LINE(0) line4; MSG_LINE(41) line5; MSG_LINE(41) line6; uint8_t end; } message_alert_norad_has_entered; /* $C40906 */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(33) line0; MSG_LINE(0) line1; MSG_LINE(33) line2; MSG_LINE(27) line3; uint8_t end; } message_alert_norad_has_entered_2; /* $C409D6 */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(37) line0; MSG_LINE(8) line1; MSG_LINE(40) line2; MSG_LINE(0) line3; MSG_LINE(27) line4; uint8_t end; } message_scramble_immediately_for_interception; /* $C40A46 */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(0) line0; MSG_LINE(37) line1; MSG_LINE(0) line2; MSG_LINE(27) line3; uint8_t end; } message_enemy_cruise_missile_has; /* $C40ACD */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(35) line0; MSG_LINE(0) line1; MSG_LINE(0) line2; MSG_LINE(27) line3; MSG_LINE(17) line4; uint8_t end; } message_nuclear_destruction_widespread; /* $C40B20 */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(32) line0; uint8_t end; } message_no_nuclear_detonation_occured; /* $C40B86 */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(28) line0; MSG_LINE(0) line1; MSG_LINE(26) line2; MSG_LINE(29) line3; MSG_LINE(33) line4; MSG_LINE(26) line5; uint8_t end; } message_alert_shadow_sub_detection; /* $C40BAD */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(33) line0; MSG_LINE(34) line1; MSG_LINE(30) line2; MSG_LINE(8) line3; MSG_LINE(39) line4; uint8_t end; } message_scramble_and_intercept_shadow; /* $C40C56 */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(21) line0; uint8_t end; } message_well_done; /* $C40CFD */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(0) line0; MSG_LINE(37) line1; MSG_LINE(0) line2; MSG_LINE(33) line3; MSG_LINE(0) line4; MSG_LINE(28) line5; MSG_LINE(0) line6; MSG_LINE(0) line7; MSG_LINE(36) line8; MSG_LINE(33) line9; uint8_t end; } message_the_lead_aircraft_has; /* $C40D19 */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(10) line0; MSG_LINE(0) line1; MSG_LINE(20) line2; MSG_LINE(0) line3; MSG_LINE(20) line4; uint8_t end; } message_select_2; /* $C40DEB */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(34) line0; uint8_t end; } message_you_have_survived_your; /* $C40E34 */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(10) line0; uint8_t end; } message_paused; /* $C40E5D */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(26) line0; uint8_t end; } message_your_vector_xxx_for; /* $C40E6E */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(18) line0; uint8_t end; } message_ready_for_takeoff; /* $C40E8F */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(16) line0; uint8_t end; } message_ready_to_launch; /* $C40EA8 */
    uint8_t message_pad_0EBF; /* $C40EBF: a stray $FF before a message that the directory also addresses one byte later */
    uint8_t message_pad_0EC0; /* $C40EC0: a stray $FF before a message that the directory also addresses one byte later */
    uint8_t message_pad_0EC1; /* $C40EC1: a stray $FF before a message that the directory also addresses one byte later */
    uint8_t message_pad_0EC2; /* $C40EC2: a stray $FF before a message that the directory also addresses one byte later */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(15) line0; uint8_t end; } message_key_p_starts; /* $C40EC3 */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(29) line0; MSG_LINE(27) line1; MSG_LINE(0) line2; MSG_LINE(33) line3; MSG_LINE(25) line4; MSG_LINE(0) line5; MSG_LINE(30) line6; MSG_LINE(22) line7; MSG_LINE(0) line8; MSG_LINE(29) line9; MSG_LINE(24) line10; MSG_LINE(0) line11; MSG_LINE(25) line12; MSG_LINE(35) line13; MSG_LINE(0) line14; MSG_LINE(0) line15; MSG_LINE(25) line16; uint8_t end; } message_f_a_18_interceptor_2; /* $C40ED9 */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(0) line0; uint8_t end; } message_blank_4; /* $C41050 */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(0) line0; uint8_t end; } message_blank_5; /* $C41057 */
    struct GAME_PACKED { uint8_t row; int8_t column; MSG_LINE(0) line0; uint8_t end; } message_blank_6; /* $C4105E */
    uint8_t message_stream_pad; /* $C41065: the byte after the last message */
    int16_t message_positions[101]; /* +1066 */
    int8_t depth_table[64]; /* $C41130 */
    uint8_t selector_map[16]; /* $C41170 */
    RowHelperRow row_helpers[4]; /* $C41180 */
    uint8_t cursor_map[16]; /* $C411A0 */
    GroupHelperRow group_helpers[4]; /* $C411B0 */
    struct GAME_PACKED {
        TranslateRow row[3];
        uint8_t last_row[22]; /* the fourth row is cut short by root_route */
    } control_translate; /* $C411F0 */
    /* Each root table is a directory of word offsets (the first offset is the directory's own size) followed by the
     * byte streams of band types, skip counts and cell selectors those offsets reach. */
    struct GAME_PACKED { uint16_t offsets[4]; uint8_t streams[602]; } root_route; /* $C4124E */
    struct GAME_PACKED { uint16_t offsets[32]; uint8_t streams[2978]; } root_normal; /* $C414B0 */
    struct GAME_PACKED { uint16_t offsets[64]; uint8_t streams[382]; } root_derived; /* $C42092 */
    uint8_t unused_C42290[1906]; /* the template directories, now typed data in src/data/template_cells.c */
    int16_t scene_pose_table[41]; /* $C42A02 */
    int16_t context_position_presets[33]; /* $C42A54 */
    int16_t region_shape_table[265]; /* $C42A96 */
    uint8_t map_packet_directory[452]; /* $C42CA8: read by initialize_normal_map_packet_directory */
    uint8_t map_packet_payload[5780]; /* +2E6C: the map packet payload: bytes, parsed big-endian by world/map_packet_*.c */
    ModelDataC model_data_c; /* +4500: models among the variables */
    uint8_t matrix_product_tuple[52]; /* +5624: written by build_fixed_matrix_product_tuple, read by initialize_callback_text_state */
    uint32_t fixed_readout_altitude; /* +5658: long: set at startup from C53B60(2); the altitude readout shows it (capped at 99999) while fixed_readouts is set */
    int32_t fixed_altitude; /* +565C: long: the altitude shown while FIXED_READOUTS is set */
    uint8_t *long_table; /* +5660: long: address of a 16-long table */
    uint32_t context_map_middle_cache; /* +5664 */
    uint32_t master_volume_target; /* +5668: long: level the master volume fades toward ($C24FE8) */
    uint16_t draw_page; /* +566C: word: nonzero when page 1 is the draw page */
    uint8_t *plane_table[2][4]; /* +566E: the four plane pointers of each page (long[4] per page, page 1 follows) */
    uint32_t pointer_table[2][5]; /* +568E: each page's five-entry table ($C2F558) */
    const PlaneTable *page_plane_table; /* +56B6: long: address of the draw page's plane-pointer table */
    uint8_t *page_pointer_table; /* +56BA: long: address of the draw page's second table ($C2F558) */
    uint8_t *render_buffers_a[5]; /* +56BE: long[5]: work buffers, the fifth optional */
    uint8_t *render_buffers_b[5]; /* +56D2: long[5]: work buffers */
    uint32_t line_style; /* +56E6: long: line planes (word at +56E6, low byte at +56E7: bit n, table entry 3-n) and colour (word at +56E8, low byte; negative: CURRENT_COLOUR) */
    uint32_t poly_complement; /* +56EA: long: word at +56EA, its low byte at +56EB: bit n complements plane entry 3-n (planes toggled instead of drawn when the colour is >= 0); word at +56EC: nonzero: blit the mask between planes instead */
    int32_t work_x; /* +56EE */
    uint16_t work_y; /* +56F2 */
    uint8_t unused_C456F4[2];
    int32_t work_z; /* +56F6 */
    uint32_t reference_18; /* +56FA: long: compared with record field +$18 */
    uint8_t message_live_cursor[4]; /* +56FE */
    uint32_t message_live_cursor_04; /* +5702 */
    uint32_t message_live_cursor_08; /* +5706 */
    uint32_t message_restart_cursor[3]; /* +570A */
    Point3L postflight_vector_current; /* merged */
    Point3L postflight_vector_previous; /* merged */
    uint8_t unused_C4572E[12];
    uint8_t *post_input_record_list; /* +573A: long: signed-word-terminated 10-byte entries scanned by $C25070 */
    uint32_t message_timer; /* +573E: long */
    uint8_t unused_C45742[2];
    uint16_t message_delay; /* +5744 */
    int16_t message_wait[1]; /* +5746 */
    int16_t message_repeat[1]; /* +5748 */
    uint16_t message_queue[21]; /* +574A: the whole queue, +574A..+5773: message codes, 0 ends it */
    uint16_t input_ticks[3]; /* +5774 */
    uint8_t unused_C4577A[2];
    uint16_t control_accumulator_companion; /* +577C: word: cleared by $C1B602 */
    uint16_t input_state_word; /* +577E */
    uint16_t input_state_mirror; /* +5780 */
    int16_t scene_dispatch_gate; /* +5782: word: cleared at scene dispatch entry ($C28734) */
    uint8_t record_updates_on; /* +5784: byte */
    uint8_t context_select; /* +5785: byte: dispatcher context (memory map) */
    uint8_t attitude_latch; /* +5786: byte: set while angle A is in (60, 315) degrees */
    uint8_t command_mode_gate; /* +5787 */
    uint8_t context_aux; /* +5788: byte */
    uint8_t record_action_inactive; /* +5789: byte tested by the record-action dispatcher (C23xxx) */
    uint8_t record_view_flag; /* +578A: byte: selected viewer +$16 bit 2 at $C24150 */
    uint8_t flag_block_pad_578B[1]; /* never referenced by the original; cleared with the neighbouring flags by the loop at $C090F2 */
    uint8_t menu_context_flag; /* +578C: byte tested by C10DAE's bit-nine route */
    uint8_t flag_block_pad_578D[1]; /* as 578B */
    uint8_t menu_context_flag_02; /* +578E */
    uint8_t menu_context_flag_03; /* +578F */
    uint8_t schedule_blocked; /* +5790: byte: active recorder blocks dispatch */
    uint8_t command_enable_gate; /* +5791 */
    uint8_t menu_table_action; /* +5792: byte consumed by C0FE36: 1 load, 2 clear */
    uint8_t text_always; /* +5793: byte: draw text even while a context runs */
    uint8_t unused_C45794[1];
    uint8_t post_input_aux; /* +5795: byte */
    uint8_t mode_messages_off; /* +5796: byte: skips the mode messages once (cleared after) */
    uint8_t fire_alert_countdown; /* +5797: byte: set to 8 for the viewed selected-fire record ($C237E8) */
    uint8_t player_phase; /* +5798: byte: set to 4 when nonzero */
    uint8_t player_phase_01; /* +5799 */
    uint8_t command_status_byte; /* +579A: byte: sign tested by $C0833E */
    uint8_t unused_C4579B[1];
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
    uint8_t unused_C457AA[1];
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
    uint8_t unused_C457BF[1];
    uint8_t redraw_keep_state; /* +57C0: byte: nonzero keeps the two values below */
    uint8_t tick_clock; /* +57C1 */
    uint8_t unused_C457C2[1];
    uint8_t message_state_b; /* +57C3: byte */
    uint8_t unused_C457C4[1];
    uint8_t mode_table_changed; /* +57C5: byte: mode-table counter changed ($C23832/$C23852) */
    uint8_t message_state_a; /* +57C6: byte */
    uint8_t challenge[4]; /* +57C7 */
    uint8_t expected_code[8]; /* +57CB: the code to type; a byte <= 0 ends it */
    uint8_t command_return_state; /* +57D3 */
    uint8_t command_return_state_01; /* +57D4 */
    uint8_t command_event_counter; /* +57D5 */
    uint8_t fifth_buffer_used; /* +57D6: byte: clear the fifth A buffer too */
    uint8_t volume_fading; /* +57D7: byte: nonzero while the master volume fades */
    uint8_t player_ready; /* +57D8: byte: set to 1 */
    uint8_t context_readouts; /* +57D9: byte: with COCKPIT_FLAGS bit 6, readouts are drawn in a context */
    uint8_t unused_C457DA[1];
    uint8_t message_pace[1]; /* +57DB */
    uint8_t message_flags; /* +57DC */
    uint8_t zoom_flags; /* +57DD: byte: bit 7 = zoom at $80 */
    uint8_t message_ready; /* +57DE */
    uint8_t message_segment_delay[1]; /* +57DF */
    uint8_t message_state_c; /* +57E0: byte */
    uint8_t key_raw[10]; /* +57E1: byte[10]: raw key codes */
    uint8_t key_translated[10]; /* +57EB: byte[]: translated keys */
    uint8_t message_buffer_space; /* +57F5 */
    uint8_t key_translated_write; /* +57F6: byte: KEY_TRANSLATED slot */
    uint8_t key_write; /* +57F7: byte: next KEY_RAW slot */
    uint8_t message_event_cursor; /* +57F8 */
    uint8_t key_count; /* +57F9: byte: keys queued */
    uint8_t text_line[1]; /* $C457FA */
    uint8_t numeric_field_stream[15]; /* $C457FB */
    uint8_t message_line[32]; /* +580A: 26 characters: the message line as drawn */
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
    uint8_t saved_context_select[1]; /* +5834 */
    uint8_t menu_context_saved_select_01; /* +5835 */
    uint8_t redraw_first; /* +5836 */
    int8_t gauge_refresh; /* +5837: byte: positive redraws the gauge bar */
    uint8_t postflight_prefix_gate; /* +5838 */
    uint8_t grid_z_redraws; /* +5839: byte: passes left to redraw the grid row readout */
    uint8_t grid_x_redraws; /* +583A: byte: passes left to redraw the grid column readout */
    uint8_t scale_redraws; /* +583B: byte: passes left to redraw the scale readout */
    uint8_t info_redraws; /* +583C: byte: passes left to redraw the message line */
    uint8_t display_update; /* +583D: byte: display update request */
    uint8_t bar_redraws_a; /* +583E: byte: passes left to redraw the $C30B5C marker line */
    uint8_t bar_redraws_b; /* +583F: byte: ... its first bar (record word 0 bit 11) */
    uint8_t bar_redraws_c; /* +5840: byte: ... its second bar (PLAYER_FLAGS_G) */
    uint8_t bar_redraws_41; /* +5841: byte: written with the neighbouring bar counters */
    uint8_t bar_redraws_e; /* +5842: byte: ... its third bar, flashing with BAR_E_FLAG */
    uint8_t stores_redraws; /* +5843: byte: stores mark draw count ($C30A00) */
    uint8_t weapon_redraws; /* +5844: byte: passes left to redraw the weapon status */
    uint8_t bar_redraws_d; /* +5845: byte: passes left to redraw the $C30D34 image */
    uint8_t bar_redraws_f; /* +5846: byte: positive sets the $C30D34 bar (with DISPLAY_FORCE bit 1) */
    uint8_t script_count; /* +5847: byte: bit 7 is a flag; bits 0-6 a repeat count */
    uint8_t scene_pose_entry; /* +5848: byte: which SCENE_POSE_TABLE entry the root takes */
    uint8_t postflight_failure_input; /* +5849: byte: $10 selects queue code $62 ($C118A0) */
    uint8_t unused_C4584A[1];
    uint8_t recorder_mode; /* +584B: byte: 0 records, 1 plays back, 4 full */
    uint8_t mission_level_a; /* +584C: byte: reset to $10 */
    uint8_t mission_level_b; /* +584D: byte: reset to $10 */
    uint8_t command_chaff_timer; /* +584E */
    uint8_t command_flare_timer; /* +584F */
    int8_t condition_byte_a; /* +5850: byte: matched against the first byte list */
    uint8_t selector_b; /* +5851 */
    uint8_t unused_C45852[2];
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
    uint8_t unused_C45872[6];
    uint8_t key_state; /* +5878: byte[3]: cleared after a key */
    uint8_t key_state_01; /* +5879 */
    uint8_t key_state_02; /* +587A */
    uint8_t unused_C4587B[8];
    uint8_t postflight_prefix_tick; /* +5883 */
    uint8_t zoom_readout_flags; /* +5884: byte: bit 0 clears the zoom readout instead */
    uint8_t command_gear_message; /* +5885 */
    uint8_t info_request; /* +5886: byte: negative asks for the next info page, bit 0 the same page */
    uint8_t info_delay; /* +5887: byte: passes before the target info takes the line */
    uint8_t magnitude_alert_latch; /* +5888: byte: set while the magnitude alert has fired */
    uint8_t player_flags_e; /* +5889 */
    uint8_t tone_mute; /* +588A: byte: > 0 suppresses tones ($C3316A) */
    uint8_t mission_flags_a; /* +588B */
    uint8_t mission_flags_b[1]; /* $C4588C */
    uint8_t mission_flags_c[10]; /* $C4588D */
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
    uint8_t unused_C458A2[1];
    uint8_t viewport_countdown; /* +58A3: byte: passes before the viewport palette steps */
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
    uint8_t unused_C458B6[5];
    uint8_t position_valid; /* +58BB: byte: set to 1 */
    uint8_t record_rate; /* +58BC: byte: 5, 3 or 1 from classify_record_rate ($C1C7F6) */
    uint8_t visit_clock; /* +58BD */
    uint8_t visit_clock_01; /* +58BE */
    uint8_t unused_C458BF[1];
    uint16_t phase_word; /* +58C0: word: cleared with phase 3 */
    uint16_t mission_counter; /* +58C2: word */
    int16_t compass_tape; /* +58C4: word: compass tape position, 0-95 */
    uint16_t command_word; /* +58C6: word: bit 3 cleared by $C08394 */
    uint16_t crash_flags; /* +58C8: word: bit 15 crash imminent */
    uint16_t status_ca; /* +58CA: word: bit 1 = exactly one angle past 90 degrees */
    uint16_t cockpit_flags; /* +58CC: word: bit 0 posted message held, 2 keep message, 7 threat message, 10 slide animation started */ /* +58CC */
    uint16_t message_state; /* +58CE: word: bit 13 timing started, bit 5 flash in its second phase */
    uint16_t render_flags_58D0; /* +58D0: word: bit 4 set while the matrix side metric is below its limit */
    uint16_t update_display_flags; /* +58D2 */
    uint8_t player_status_word[2]; /* +58D4 */
    uint16_t posted_flags; /* +58D6: word: bit 5 a message was posted with its own time */
    int16_t redraw_state_word; /* +58D8: word */
    uint16_t stream_skip; /* +58DA: word: low 4 bits = 52-byte records to skip */ /* +58DA */
    uint16_t target_record; /* +58DC: word: index of the targeted record, 0 = none */
    int16_t view_record; /* +58DE: word: offset of the viewed control record */
    uint16_t readout_maximum; /* +58E0: word */
    uint8_t unused_C458E2[10];
    uint16_t clip_errors; /* +58EC: word: polygons dropped for a degenerate closing edge */
    uint8_t unused_C458EE[2];
    uint16_t matrix_side_response; /* +58F0: word: $C1342C changes negative to 2 */
    uint8_t unused_C458F2[4];
    uint16_t gauge_source; /* +58F6: word: bits 10-14 are the gauge bar's level */
    uint16_t speed_shown; /* +58F8: word: the speed readout's cache (bit 15 drawn) */
    uint8_t unused_C458FA[2];
    uint16_t byte_2b_shown; /* +58FC: word: the record +$2B readout's cache */
    uint8_t unused_C458FE[2];
    uint32_t altitude_shown; /* +5900: long: the altitude readout's cache (bit 31 drawn) */
    uint32_t menu_time_pending; /* +5904: long: saved sample, then elapsed delta in C11A50 */
    uint32_t menu_time_total; /* +5908: long: accumulated by C11A50 */
    uint32_t menu_time_optional; /* +590C: long: accumulated when nonzero */
    uint32_t tick_fixed_offset; /* +5910 */
    uint32_t menu_time_saved; /* +5914: long: sample copied by C10CFE */
    uint32_t redraw_state_long; /* +5918: long */
    uint32_t blitter_waits[3]; /* +591C: per blit group, the busy-wait count in the low word and the largest seen in the high word (C2FDFE..C2FED0 count passes of the blitter-busy loop) */
    uint16_t menu_table_status; /* +5928: word returned by the source volume-info check */
    uint16_t origin_angle_history; /* +592A */
    uint16_t recorder_count; /* +592C: word: cleared when the recorder is reset ($C09266) */
    uint8_t unused_C4592E[2];
    uint16_t playback_count; /* +5930: word: cleared with it */
    uint32_t extra; /* +5932 */
    ScreenPair target_mark; /* merged */
    ScreenPair selection_marker; /* +593A: the marker's x and y (memory order, as copied from TARGET_MARK); x set to -1 with the selection */
    ScreenPair postflight_mark; /* merged */
    ScreenPair seeker_mark; /* $C45942 */
    uint16_t load_trim; /* +5946: word: added to the load readout when beyond +-1 */
    int16_t condition_key_a; /* +5948: word: first key of the condition tables */
    int16_t condition_key_b; /* +594A: word: second key */
    uint16_t grid_origin_x; /* +594C: word: low byte = grid column */
    uint16_t grid_origin_z; /* +594E: word: low byte = grid row */
    uint16_t stick_raw; /* +5950: word: last JOY1DAT */
    uint16_t message_colour; /* +5952 */
    uint16_t current_colour; /* +5954: word: colour bits of the object being drawn */ /* +5954 */
    uint16_t poly_plane_bits; /* +5956: word: colour bits still to composite, one per plane */ /* +5956 */
    ScreenPair projected_pair; /* merged */
    uint16_t grid_z_shown; /* +595C: word: the grid row readout's value */
    uint16_t grid_x_shown; /* +595E: word: the grid column readout's value */
    uint8_t *poly_mask_end; /* +5960: long: last word of the mask buffer (descending blits) */
    uint8_t *poly_mask_source; /* +5964: long: mask word the compositing blit starts from */
    uint32_t poly_plane_offset; /* +5968: long: byte offset of the same word within a plane */
    uint8_t unused_C4596C[2];
    uint16_t poly_blit_size; /* +596E: word: BLTSIZE covering the polygon's bounding box */
    int16_t poly_edges_left; /* +5970: word: edge counter */
    uint8_t unused_C45972[10];
    int16_t poly_min_x; /* +597C: word: left column less one */
    int16_t poly_max_x; /* +597E: word: polygon bounds, right column */
    uint16_t poly_min_y; /* +5980: word: polygon bounds, top row */
    uint16_t poly_max_y; /* +5982: word: polygon bounds, bottom row ($C301F6) */
    uint16_t line_last_row; /* +5984: word: last row lines may reach */
    uint16_t span_origin; /* +5986: word: added to a span position (default $32) */
    int16_t span_origin_y; /* +5988: word */
    uint8_t unused_C4598A[2];
    int16_t hud_centre_x; /* +598C: word: the HUD's centre column */
    uint8_t unused_C4598E[8];
    uint16_t record_word_a; /* +5996: word: accumulated since the last pass */
    uint16_t record_word_b; /* +5998: word */
    uint8_t event_flag_bytes[2]; /* +599A: the word of event flags, high byte first, as the 68000 holds it; bit 3 of the first set by $C08394 */
    uint8_t pending_command_bytes[2]; /* +599C: the pending command word, high byte first */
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
    uint16_t stream_mode; /* +59B4: word: $57 skips a word in the face stream */ /* +59B4 */
    uint16_t script_record; /* +59B6: word: offset of the record the script shows */
    uint16_t script_record_02; /* +59B8 */
    uint16_t origin_selected_offset; /* +59BA */
    uint32_t cell_packet; /* +59BC */
    int16_t selected_record; /* +59C0: word: byte offset of the selected record, or -1 ($C230B0) */
    uint16_t context_record; /* +59C2: word: offset of the record a context view may follow */
    uint16_t info_page; /* +59C4: word: 1 altitude, 2 heading, 3 speed of the selected record (bit 15 new); 0 or -1 none */
    uint8_t *last_placement; /* +59C6 */
    uint8_t *list_write; /* +59CA: long: next free entry */
    int16_t group_list[48]; /* +59CE */
    uint8_t *list_end; /* +5A2E: long: end of the level list being scanned */
    uint8_t *bound_record; /* +5A32: long: record whose component is tested */
    const uint8_t *control_stream; /* +5A36 */
    const uint8_t *aux; /* +5A3A */
    uint16_t matrix_row_scales; /* +5A3E: word[3]: per-row scale, 8 fraction bits */
    uint16_t matrix_row_scales_02; /* +5A40 */
    uint16_t zoom_scale; /* +5A42: word: $20 (wide) .. $80 */
    uint8_t unused_C45A44[8];
    int16_t normalized[3]; /* merged: the normalised vector, x y z */
    uint32_t control_vector[3]; /* +5A52 */
    uint16_t control_vector_0c; /* +5A5E */
    uint16_t tracked_view; /* +5A60: word: VIEW_RECORD | VIEW_SIDE last aimed at */
    Point3L target_point; /* merged */
    uint32_t position_bias_08; /* +5A6E */
    int16_t projection_words[3]; /* merged: x y z words */
    int32_t projection_y; /* +5A78: long: its y */
    Point3L projection_origin; /* merged */
    int32_t attitude[3]; /* +5A88: the three angles, 1/80 degree (>> 3 = tenths); the low words are the mode-zero fallback limit (+5A8A), the heading outside contexts (+5A8C) and the branch-five selector limit (+5A92) */
    uint16_t view_pan; /* +5A94: word: 1/80 degree, limited to 270..90 through 0 */
    uint16_t view_rotate; /* +5A96: word: 1/80 degree, full circle */
    uint8_t unused_C45A98[8];
    uint16_t view_rotate_0a; /* +5AA0 */
    uint16_t view_rotate_0c; /* +5AA2 */
    uint16_t view_rotate_0e; /* +5AA4 */
    uint8_t unused_C45AA6[16];
    uint16_t view_depth; /* +5AB6: word: the last view-rotated point's depth (row 3) */
    int16_t bound_shift; /* +5AB8: word: shift for the bound offsets */
    uint16_t distance_gate; /* +5ABA */
    uint8_t unused_C45ABC[4];
    uint16_t tracked_pitch; /* +5AC0: word: track_direction's elevation angle */
    uint16_t tracked_heading; /* +5AC2: word: track_direction's azimuth angle */
    uint8_t unused_C45AC4[2];
    Point3 clip_point; /* $C45AC6 */
    int32_t divide_numerator; /* +5ACC: long */
    int16_t divide_denominator; /* +5AD0: word */
    int16_t divide_quotient; /* +5AD2: word: rounded to nearest, halves away from zero */
    uint16_t cell_timer; /* +5AD4: word: set to $50 by the check */
    uint16_t post_input_countdown; /* +5AD6: word: negative once expired */
    uint8_t unused_C45AD8[6];
    uint16_t message_shown; /* +5ADE: word: entry shown this step (flashing alternates it) */
    uint16_t message_code; /* +5AE0: word: message wanted; low byte = entry, bit 15 flashes, 14 times out, 12 flashes slowly */
    uint16_t message_loaded; /* +5AE2: word: the code whose entry is loaded */
    uint16_t message_drawn; /* +5AE4: word: the MESSAGE_TABLE entry last copied to MESSAGE_LINE */
    uint16_t readout_value; /* +5AE6: word: 800000 / divisor, 9999 above $7FFF */
    uint16_t readout_minimum; /* +5AE8: word */
    int16_t unused_C45AEA[4];
    uint32_t readout_sample; /* +5AF2: two longs, copied to READOUT_SOURCE_VALID.. */
    uint32_t sample_fraction; /* +5AF6: long; its low word is the scene dispatch bits at +5AF8 (two small signed coordinate adjustments, $C28CAE) */
    uint32_t readout_source_valid; /* +5AFA: long: negative until a first sample */
    uint32_t poll_fraction[1]; /* +5AFE */
    uint32_t previous_seconds; /* +5B02 */
    uint32_t previous_fraction[1]; /* +5B06 */
    uint32_t readout_divisor; /* +5B0A: long */
    uint16_t partial_total; /* +5B0E */
    uint32_t elapsed_total; /* +5B10 */
    uint32_t notified_total; /* +5B14 */
    int16_t scene_dispatch_shift_x; /* +5B18: word: first coordinate adjustment ($C28CA6/$C28CC6) */
    int16_t scene_dispatch_shift_z; /* +5B1A: word: second coordinate adjustment ($C28CA8/$C28CEE) */
    int16_t scene_dispatch_variant; /* +5B1C: word: retained variant when SEQUENCE_FLAG is set ($C2877A) */
    uint32_t display_value; /* +5B1E: long: value to show ($C25A08) */
    uint32_t display_value_bcd; /* +5B22: long: the value as eight packed BCD digits */
    uint32_t postflight_bcd_tick; /* +5B26: long: postflight tape's BCD tick scratch */
    int16_t bound_offset_x[3]; /* +5B2A: word */
    int32_t shadow_offset[3]; /* +5B30: longs added (scaled) to a shadow's x, y and z */
    int32_t position_level; /* +5B3C: long: (+$18 + POSITION_BIAS) >> shift */
    int16_t magnitude; /* +5B40: word: the last magnitude3 result */
    uint16_t player_limit; /* +5B42: word: reset to $7FFF */
    int16_t postflight_range_last; /* +5B44: word: previous record +$4A used by the postflight rate */
    int16_t range_rate; /* +5B46: word: the change in the target's range (record +$4A) */
    uint8_t unused_C45B48[8];
    uint32_t warning_causes; /* +5B50: long: low byte bit 0 low fuel, 1 fuel critical, 6 fuel exhausted, 7 stall */ /* +5B50 */
    uint32_t event_bits; /* +5B54: long: event bits; low byte bit 2 message sound, bit 3 its flash-off sound */ /* +5B54 */
    uint32_t command_gear_gate; /* +5B58 */
    uint8_t unused_C45B5C[2];
    uint16_t matrix_side_target_x; /* +5B5E: word: first table target */
    uint16_t matrix_side_target_y; /* +5B60: word: second table target */
    uint16_t matrix_side_target_z; /* +5B62: word: third table target */
    uint32_t sqrt_input; /* +5B64: long */
    uint16_t sqrt_result; /* +5B68: word */
    uint8_t unused_C45B6A[10];
    uint8_t posted_time; /* +5B74: byte: that message's time */
    uint8_t unused_C45B75[27];
    Matrix3 matrix_transform_rotation; /* merged */
    Matrix3L matrix_transform_product; /* $C45BA2 */
    int16_t bound_matrix[9]; /* +5BC6: word[9]: the bound record's own rotation (8 fraction bits) */
    Matrix3 view_angle_matrix; /* merged */
    Matrix3 display_candidate_matrix_wide; /* $C45BEA */
    Matrix3 list_matrix; /* $C45BFC */
    Matrix3 view_matrix; /* $C45C0E */
    Matrix3 camera_matrix; /* $C45C20 */
    Observer observer; /* $C45C32 */
    int32_t origin_smoothed_delta; /* +5C4A */
    uint32_t origin_auxiliary_delta; /* +5C4E */
    uint32_t origin_auxiliary_delta_04; /* +5C52 */
    uint32_t origin_candidate_triple[7]; /* +5C56 */
    RecordSlot slot_table[20]; /* +5C72: the motion slots, one per control record index */
    uint8_t motion_reference_words[6]; /* +6172 */
    uint8_t slot_velocity_shifted[8]; /* +6178 */
    uint16_t motion_extent; /* +6180: the fourth word of the motion reference block; collide_scene_motion keeps it as its "extent" local */
    uint16_t list_count; /* +6182: word: entries in the list at LIST_BUFFER ($C25864) */
    ControlRecord control[16]; /* $C46184: the sixteen control records */
    uint8_t workspace_bytes[524]; /* +8184: the sixteen 32-byte workspace records and what follows ($C48184-$C4838F) */
    uint8_t view_vertex_bytes[10752]; /* +8390: the view-space vertex workspace ($C48390-$C4AD8F); packed view-space triplets for the display stream */
    uint32_t strip_points[3]; /* +AD90 */
    uint32_t strip_points_0c[381]; /* +AD9C */
    int16_t poly_vertex_words[81]; /* +B390: the polygon-vertex buffer ($B390-$B431): word count, then (x, y) word pairs */
    uint16_t display_secondary_record; /* +B432: selected wide record copy ($C2FF2E) */
    uint32_t display_secondary_record_02[343]; /* $C4B434 */
    int16_t corner_screen[768]; /* $C4B990 */
    ClipInput clip_input; /* $C4BF90: word shift, word count, then the vertices */
    int16_t unused_C4C58E[2];
    SegmentPoints segment_points; /* $C4C592: two view-space points of a segment */
    int16_t unused_C4C59E[2297];
    uint8_t *descriptor_pointers[11]; /* +D790: the eleven packet pointers */
    DescriptorPacket descriptor_packets[11]; /* $C4D7BC */
    uint8_t list_buffer_bytes[1120]; /* +E2BC: the level list buffer ($E2BC-$E71B) */
    uint16_t postflight_point_table[2][20]; /* +E71C: one 0x28-byte table of points per draw page */
    uint8_t unused_C4E76C[12];
    uint16_t depth_keys_source[22]; /* +E778: keys of this frame, negative = unused */
    uint32_t depth_keys[11]; /* +E7A4: working copy; values follow at +$2C */
    uint16_t depth_values[44]; /* +E7D0 */
    int16_t depth_order[22]; /* +E828: output: values, far to near */
    int16_t crossing_counts[8]; /* +E854: word[4] crossings through y = z, x = z, y = -z, x = -z, then the corner of each plane's last crossing */
    uint8_t unused_C4E864[16];
    uint8_t clip_flags[8]; /* +E874: byte[4] started, byte[4] passed, per stage */
    uint8_t unused_C4E87C[148];
    int16_t unused_C4E879_0097[60];
    uint16_t cache_count; /* +E988 */
    int16_t selected_list[16]; /* +E98A: the list being built, up to the primary list at +E9AA */
    int16_t primary_list[840]; /* +E9AA */
    int16_t alternate_list_at[840]; /* +F03A */
    int16_t alternate_list[840]; /* +F6CA */
    int16_t anchor_index; /* +FD5A */
    int16_t suffix_index; /* +FD5C */
    int16_t classified_count; /* +FD5E */
    uint8_t unused_C4FD60[64];
    uint16_t classified_count_42; /* +FDA0 */
    uint16_t menu_return_word; /* +FDA2: word cleared by C10362's non-125 return path */
    uint8_t *recorder_start; /* +FDA4: long: stick byte buffer */
    uint32_t recorder_size; /* +FDA8: long */
    uint8_t *recorder_cursor; /* +FDAC: long */
    uint8_t *recorder_words; /* +FDB0: long: word pair buffer */
    uint8_t *recorder_word_cursor; /* +FDB4: long */
    uint8_t *playback_words; /* +FDB8: long: word pair being played back */
    uint8_t *playback_bytes; /* +FDBC: long: stick byte being played back */
    uint8_t unused_C4FDC0[4];
    uint8_t *mode_file_info_pointer; /* +FDC4: source C0EF08's allocated volume-info buffer */
    uint8_t unused_C4FDC8[8];
    uint8_t history_count; /* +FDD0: byte: 0-6 entries filled */
    uint8_t history_next; /* +FDD1: byte: 0-5 next slot */
    uint16_t history_record; /* +FDD2: word: record offset the history follows */
    uint8_t history_slots[72]; /* +FDD4 */
    uint8_t *circle_spans_ptr; /* +FE1C: long: work table of left/right extents by row */
    uint8_t unused_C4FE20[8];
    uint8_t *voice_table[4]; /* +FE28: long[4]: voice record per channel ($C4FFB4) */
    uint8_t *voice_slots[4]; /* +FE38: long[4]: the voice playing on each channel */
    ChannelRecord channel_records[4]; /* $C4FE48 */
    uint8_t unused_C4FEB8[110];
    uint32_t master_volume; /* +FF26: long: 0-63, 16.16; limits every voice ($C501E0) */
    uint8_t unused_C4FF2A[214]; /* the sound system's channel stubs (original code) */
    /* $C50000 */
    uint8_t unused_C50000[1042];
    uint16_t allocation_mask_word; /* +412: the low word of the immediate in `andi.l #$FFFFFFFC,d0` at $C5040E (the sound loader rounds an allocation up to a long); C08EE4 stores $FFFC here at startup, which the image already holds */
    uint8_t unused_C50414[1892];
    VoiceStep sound_programs[43]; /* $C50B78: the voice programs (sounds 4, 6, 10, 11, 12); several operands are set at run time */
    uint8_t unused_C50CD0[17200];
    uint8_t sample_bank_a[0xB000]; /* $C55000: sound samples read from the disk */
    uint8_t loaded_files_c60000[0x1E000]; /* $C60000: zero in the image; the native reads loaded file data here (943 bytes at +1D0B0 in the info-page path) */
    uint8_t sample_bank_b[0x2000]; /* $C7E000 */
} GameData;
GAME_RECORD_SIZE(GameData, 0x80000);
GAME_FIELD_AT(GameData, model_data, model_data, 0x34A50);
GAME_FIELD_AT(GameData, grid_table_near, grid_table_near, 0x28124);
GAME_FIELD_AT(GameData, grid_pairs, grid_pairs, 0x286D0);
GAME_FIELD_AT(GameData, sound_programs, sound_programs, 0x50B78);
GAME_FIELD_AT(GameData, channel_records, channel_records, 0x4FE48);
GAME_FIELD_AT(GameData, instrument_header, instrument_header, 0x1AB0C);
GAME_FIELD_AT(GameData, frame_header, frame_header, 0x1AB3C);
GAME_FIELD_AT(GameData, hud_frame_points, hud_frame_points, 0x34560);
GAME_FIELD_AT(GameData, model_descriptors, model_descriptors, 0x22048);
GAME_FIELD_AT(GameData, control, control, 0x46184);
GAME_FIELD_AT(GameData, pair_masks, pair_masks, 0x2F7C6);
GAME_FIELD_AT(GameData, descriptor_packets, descriptor_packets, 0x4D7BC);
GAME_FIELD_AT(GameData, sample_bank_a, sample_bank_a, 0x55000);
GAME_FIELD_AT(GameData, sample_bank_b, sample_bank_b, 0x7E000);
GAME_FIELD_AT(GameData, observer, observer, 0x45C32);
GAME_FIELD_AT(GameData, static_palette, static_palette, 0x84D0);
GAME_FIELD_AT(GameData, fade_palettes, fade_palettes, 0x8510);
GAME_FIELD_AT(GameData, model_data_8, model_data_8, 0x8718);
GAME_FIELD_AT(GameData, runtime_file_count, runtime_file_count, 0x8A28);
GAME_FIELD_AT(GameData, model_data_b, model_data_b, 0xDB50);
GAME_FIELD_AT(GameData, runtime_heap, runtime_heap, 0xDDB8);
GAME_FIELD_AT(GameData, conditions_a, conditions_a, 0x9B48);
GAME_FIELD_AT(GameData, conditions_b, conditions_b, 0x9D78);
GAME_FIELD_AT(GameData, control_deltas, control_deltas, 0x1D764);
GAME_FIELD_AT(GameData, origin_pairs_a, origin_pairs_a, 0x1D78E);
GAME_FIELD_AT(GameData, origin_pairs_b, origin_pairs_b, 0x1D822);
GAME_FIELD_AT(GameData, translation_pairs_b, translation_pairs_b, 0x1D876);
GAME_FIELD_AT(GameData, template_pairs, template_pairs, 0x1D8B6);
GAME_FIELD_AT(GameData, maneuver_messages, maneuver_messages, 0x23622);
GAME_FIELD_AT(GameData, maneuver_streams, maneuver_streams, 0x2366A);
GAME_FIELD_AT(GameData, spawn_points_type_3x, spawn_points_type_3x, 0x23A26);
GAME_FIELD_AT(GameData, station_points_type_10, station_points_type_10, 0x23A32);
GAME_FIELD_AT(GameData, station_points_player, station_points_player, 0x23A56);
GAME_FIELD_AT(GameData, month_names, month_names, 0x24E08);
GAME_FIELD_AT(GameData, matrix_route_table, matrix_route_table, 0x2DCC2);
GAME_FIELD_AT(GameData, matrix_route_special_table, matrix_route_special_table, 0x2DD04);
GAME_FIELD_AT(GameData, postflight_tuples, postflight_tuples, 0x3128A);
GAME_FIELD_AT(GameData, layout_load, layout_load, 0x31900);
GAME_FIELD_AT(GameData, layout_load_g, layout_load_g, 0x3190C);
GAME_FIELD_AT(GameData, layout_g, layout_g, 0x31918);
GAME_FIELD_AT(GameData, layout_status, layout_status, 0x3191C);
GAME_FIELD_AT(GameData, layout_altitude, layout_altitude, 0x31928);
GAME_FIELD_AT(GameData, layout_speed, layout_speed, 0x31948);
GAME_FIELD_AT(GameData, layout_speed_c, layout_speed_c, 0x31958);
GAME_FIELD_AT(GameData, layout_heading, layout_heading, 0x31974);
GAME_FIELD_AT(GameData, layout_three, layout_three, 0x3198C);
GAME_FIELD_AT(GameData, layout_five, layout_five, 0x31994);
GAME_FIELD_AT(GameData, layout_eight, layout_eight, 0x31998);
GAME_FIELD_AT(GameData, layout_zoom, layout_zoom, 0x31A1C);
GAME_FIELD_AT(GameData, layout_grid_x, layout_grid_x, 0x31A24);
GAME_FIELD_AT(GameData, layout_grid_z, layout_grid_z, 0x31A38);
GAME_FIELD_AT(GameData, digit_pointers, digit_pointers, 0x31A4C);
GAME_FIELD_AT(GameData, text_g, text_g, 0x31E5E);
GAME_FIELD_AT(GameData, text_in_range, text_in_range, 0x31E5F);
GAME_FIELD_AT(GameData, text_shoot, text_shoot, 0x31E65);
GAME_FIELD_AT(GameData, text_blank, text_blank, 0x326B8);
GAME_FIELD_AT(GameData, text_alt, text_alt, 0x326D3);
GAME_FIELD_AT(GameData, text_hdg, text_hdg, 0x326D8);
GAME_FIELD_AT(GameData, text_spd, text_spd, 0x326DD);
GAME_FIELD_AT(GameData, text_mig29, text_mig29, 0x326E2);
GAME_FIELD_AT(GameData, text_mig25, text_mig25, 0x326E9);
GAME_FIELD_AT(GameData, text_af1, text_af1, 0x326F0);
GAME_FIELD_AT(GameData, text_f16, text_f16, 0x326F7);
GAME_FIELD_AT(GameData, text_cruise, text_cruise, 0x326FE);
GAME_FIELD_AT(GameData, text_no_sig, text_no_sig, 0x32705);
GAME_FIELD_AT(GameData, text_707, text_707, 0x3270C);
GAME_FIELD_AT(GameData, text_767, text_767, 0x32713);
GAME_FIELD_AT(GameData, layout_altitude_tick, layout_altitude_tick, 0x33258);
GAME_FIELD_AT(GameData, layout_speed_tick, layout_speed_tick, 0x33264);
GAME_FIELD_AT(GameData, layout_altitude_value, layout_altitude_value, 0x33270);
GAME_FIELD_AT(GameData, layout_altitude_label, layout_altitude_label, 0x3328C);
GAME_FIELD_AT(GameData, layout_speed_value, layout_speed_value, 0x33294);
GAME_FIELD_AT(GameData, layout_speed_label, layout_speed_label, 0x332A8);
GAME_FIELD_AT(GameData, altitude_label, altitude_label, 0x33418);
GAME_FIELD_AT(GameData, speed_label, speed_label, 0x33642);
GAME_FIELD_AT(GameData, layout_heading_tick, layout_heading_tick, 0x33A16);
GAME_FIELD_AT(GameData, jitter_steps, jitter_steps, 0x34540);
GAME_FIELD_AT(GameData, box_corners, box_corners, 0x3458C);
GAME_FIELD_AT(GameData, range_ring, range_ring, 0x3494C);
GAME_FIELD_AT(GameData, range_point, range_point, 0x34976);
GAME_FIELD_AT(GameData, symbol_small, symbol_small, 0x349D0);
GAME_FIELD_AT(GameData, message_table, message_table, 0x3D0A0);
GAME_FIELD_AT(GameData, matrix_side_zero_targets, matrix_side_zero_targets, 0x3D690);
GAME_FIELD_AT(GameData, large_glyphs, large_glyphs, 0x3D8FC);
GAME_FIELD_AT(GameData, large_glyph_rows, large_glyph_rows, 0x3D97C);
GAME_FIELD_AT(GameData, matrix_angle_table_mid, matrix_angle_table_mid, 0x3DF98);
GAME_FIELD_AT(GameData, matrix_angle_table_coarse, matrix_angle_table_coarse, 0x3E3E8);
GAME_FIELD_AT(GameData, menu_available_codes, menu_available_codes, 0x3ED00);
GAME_FIELD_AT(GameData, selector_map, selector_map, 0x41170);
GAME_FIELD_AT(GameData, row_helpers, row_helpers, 0x41180);
GAME_FIELD_AT(GameData, cursor_map, cursor_map, 0x411A0);
GAME_FIELD_AT(GameData, group_helpers, group_helpers, 0x411B0);
GAME_FIELD_AT(GameData, control_translate, control_translate, 0x411F0);
GAME_FIELD_AT(GameData, root_route, root_route, 0x4124E);
GAME_FIELD_AT(GameData, root_normal, root_normal, 0x414B0);
GAME_FIELD_AT(GameData, root_derived, root_derived, 0x42092);
GAME_FIELD_AT(GameData, context_position_presets, context_position_presets, 0x42A54);
GAME_FIELD_AT(GameData, region_shape_table, region_shape_table, 0x42A96);
GAME_FIELD_AT(GameData, numeric_field_stream, numeric_field_stream, 0x457FB);
GAME_FIELD_AT(GameData, mission_flags_c, mission_flags_c, 0x4588D);
GAME_FIELD_AT(GameData, seeker_mark, seeker_mark, 0x45942);
GAME_FIELD_AT(GameData, matrix_transform_product, matrix_transform_product, 0x45BA2);
GAME_FIELD_AT(GameData, display_candidate_matrix_wide, display_candidate_matrix_wide, 0x45BEA);
GAME_FIELD_AT(GameData, list_matrix, list_matrix, 0x45BFC);
GAME_FIELD_AT(GameData, camera_matrix, camera_matrix, 0x45C20);
GAME_FIELD_AT(GameData, corner_screen, corner_screen, 0x4B990);
GAME_FIELD_AT(GameData, random_seed, random_seed, 0x7288);
GAME_FIELD_AT(GameData, config_names, config_names, 0x8012);
GAME_FIELD_AT(GameData, text_names, text_names, 0x8033);
GAME_FIELD_AT(GameData, text_name_201, text_name_201, 0x81B8);
GAME_FIELD_AT(GameData, text_name_wnd, text_name_wnd, 0x8291);
GAME_FIELD_AT(GameData, menu_file_ready, menu_file_ready, 0x8010);
GAME_FIELD_AT(GameData, wheel_table_1, wheel_table_1, 0x80BC);
GAME_FIELD_AT(GameData, wheel_table_2, wheel_table_2, 0x80DC);
GAME_FIELD_AT(GameData, wheel_table_3, wheel_table_3, 0x80FC);
GAME_FIELD_AT(GameData, keyboard_release_handle, keyboard_release_handle, 0x8134);
GAME_FIELD_AT(GameData, keyboard_input_handle, keyboard_input_handle, 0x815C);
GAME_FIELD_AT(GameData, raw_key_latch, raw_key_latch, 0x8182);
GAME_FIELD_AT(GameData, screen_palette, screen_palette, 0x8490);
GAME_FIELD_AT(GameData, sound_voices, sound_voices, 0xA438);
GAME_FIELD_AT(GameData, display_candidate_inputs, display_candidate_inputs, 0xD720);
GAME_FIELD_AT(GameData, mode_branch, mode_branch, 0xFFDE);
GAME_FIELD_AT(GameData, image_start, image_start, 0x0);
GAME_FIELD_AT(GameData, input_min_x, input_min_x, 0x81AC);
GAME_FIELD_AT(GameData, input_min_y, input_min_y, 0x81AE);
GAME_FIELD_AT(GameData, input_max_x, input_max_x, 0x81B0);
GAME_FIELD_AT(GameData, menu_outcome_case_table, menu_outcome_case_table, 0x10828);
GAME_FIELD_AT(GameData, wheel_a, wheel_a, 0x11C32);
GAME_FIELD_AT(GameData, wheel_b, wheel_b, 0x11C34);
GAME_FIELD_AT(GameData, wheel_c, wheel_c, 0x11C36);
GAME_FIELD_AT(GameData, wheel_d, wheel_d, 0x11C38);
GAME_FIELD_AT(GameData, wheel_length, wheel_length, 0x11C3A);
GAME_FIELD_AT(GameData, stage_callback, stage_callback, 0x1820C);
GAME_FIELD_AT(GameData, current_record, current_record, 0x18210);
GAME_FIELD_AT(GameData, selected_control, selected_control, 0x18214);
GAME_FIELD_AT(GameData, ciaa_port_copy, ciaa_port_copy, 0x1839A);
GAME_FIELD_AT(GameData, instrument_object, instrument_object, 0x1AB08);
GAME_FIELD_AT(GameData, instrument_planes, instrument_planes, 0x1AB20);
GAME_FIELD_AT(GameData, panel_mask, panel_mask, 0x1AB34);
GAME_FIELD_AT(GameData, frame_object, frame_object, 0x1AB38);
GAME_FIELD_AT(GameData, frame_planes, frame_planes, 0x1AB50);
GAME_FIELD_AT(GameData, panel_workspace, panel_workspace, 0x1AB60);
GAME_FIELD_AT(GameData, panel_subimages, panel_subimages, 0x1AB64);
GAME_FIELD_AT(GameData, player_log, player_log, 0x1AB74);
GAME_FIELD_AT(GameData, expected_length, expected_length, 0x1AB82);
GAME_FIELD_AT(GameData, menu_time_request_08, menu_time_request_08, 0x1AB8C);
GAME_FIELD_AT(GameData, menu_time_request_1c, menu_time_request_1c, 0x1ABA0);
GAME_FIELD_AT(GameData, menu_time_request_20, menu_time_request_20, 0x1ABA4);
GAME_FIELD_AT(GameData, menu_time_request_24, menu_time_request_24, 0x1ABA8);
GAME_FIELD_AT(GameData, keyboard_input_descriptor, keyboard_input_descriptor, 0x1ABAC);
GAME_FIELD_AT(GameData, raw_key_word, raw_key_word, 0x1ABC8);
GAME_FIELD_AT(GameData, external_input_descriptor, external_input_descriptor, 0x1ABCA);
GAME_FIELD_AT(GameData, external_input_release_handle, external_input_release_handle, 0x1ABCE);
GAME_FIELD_AT(GameData, gameport_buffer, gameport_buffer, 0x1ABE8);
GAME_FIELD_AT(GameData, external_input_handle, external_input_handle, 0x1ABEC);
GAME_FIELD_AT(GameData, counter_x, counter_x, 0x1AC06);
GAME_FIELD_AT(GameData, counter_y, counter_y, 0x1AC08);
GAME_FIELD_AT(GameData, grid_adjust_words, grid_adjust_words, 0x1D7E2);
GAME_FIELD_AT(GameData, grid_adjust_bytes, grid_adjust_bytes, 0x1D8D6);
GAME_FIELD_AT(GameData, magnitude_table, magnitude_table, 0x1D9D8);
GAME_FIELD_AT(GameData, shift_table, shift_table, 0x1DF46);
GAME_FIELD_AT(GameData, cache_thresholds, cache_thresholds, 0x1E11E);
GAME_FIELD_AT(GameData, saved_view, saved_view, 0x1821C);
GAME_FIELD_AT(GameData, saved_palette, saved_palette, 0x18232);
GAME_FIELD_AT(GameData, palette_save_table, palette_save_table, 0x182C2);
GAME_FIELD_AT(GameData, template_gates_x, template_gates_x, 0x1929C);
GAME_FIELD_AT(GameData, template_gates_y, template_gates_y, 0x19A9C);
GAME_FIELD_AT(GameData, template_gates_z, template_gates_z, 0x1A29C);
GAME_FIELD_AT(GameData, mode_file_read_result, mode_file_read_result, 0x1AB78);
GAME_FIELD_AT(GameData, menu_time_request, menu_time_request, 0x1AB84);
GAME_FIELD_AT(GameData, action_table, action_table, 0x2BAF8);
GAME_FIELD_AT(GameData, turn_rate_tables, turn_rate_tables, 0x2CC2A);
GAME_FIELD_AT(GameData, reciprocal_1000, reciprocal_1000, 0x2502E);
GAME_FIELD_AT(GameData, shape_point_lists, shape_point_lists, 0x2CEBE);
GAME_FIELD_AT(GameData, shape_point_sets, shape_point_sets, 0x2D03E);
GAME_FIELD_AT(GameData, matrix_depth_scale_table, matrix_depth_scale_table, 0x2DEC2);
GAME_FIELD_AT(GameData, pixel_masks, pixel_masks, 0x2F766);
GAME_FIELD_AT(GameData, route_table, route_table, 0x2BB98);
GAME_FIELD_AT(GameData, marker_offsets_kind1, marker_offsets_kind1, 0x2CF6E);
GAME_FIELD_AT(GameData, marker_offsets_kind5, marker_offsets_kind5, 0x2CF95);
GAME_FIELD_AT(GameData, marker_offsets_kind4, marker_offsets_kind4, 0x2CFBC);
GAME_FIELD_AT(GameData, marker_offsets_kind3, marker_offsets_kind3, 0x2CFE3);
GAME_FIELD_AT(GameData, marker_colours_kind1, marker_colours_kind1, 0x2D001);
GAME_FIELD_AT(GameData, marker_colours_kind2, marker_colours_kind2, 0x2D00D);
GAME_FIELD_AT(GameData, marker_colours_kind3, marker_colours_kind3, 0x2D019);
GAME_FIELD_AT(GameData, marker_colours_kind4, marker_colours_kind4, 0x2D025);
GAME_FIELD_AT(GameData, marker_colours_kind5, marker_colours_kind5, 0x2D031);
GAME_FIELD_AT(GameData, alignment_near, alignment_near, 0x208D4);
GAME_FIELD_AT(GameData, alignment_far, alignment_far, 0x208EC);
GAME_FIELD_AT(GameData, slide_table, slide_table, 0x25572);
GAME_FIELD_AT(GameData, speed_offset_target_table, speed_offset_target_table, 0x2639C);
GAME_FIELD_AT(GameData, speed_offset_limit_table, speed_offset_limit_table, 0x263DC);
GAME_FIELD_AT(GameData, origin_matrix_table, origin_matrix_table, 0x28F50);
GAME_FIELD_AT(GameData, origin_matrix_class_11, origin_matrix_class_11, 0x28F8C);
GAME_FIELD_AT(GameData, origin_matrix_class_14, origin_matrix_class_14, 0x28FC8);
GAME_FIELD_AT(GameData, origin_matrix_class_30, origin_matrix_class_30, 0x29004);
GAME_FIELD_AT(GameData, record_pair_template, record_pair_template, 0x2CE5E);
GAME_FIELD_AT(GameData, frame_plane_images, frame_plane_images, 0x30752);
GAME_FIELD_AT(GameData, panel_image, panel_image, 0x309A2);
GAME_FIELD_AT(GameData, mode_masks, mode_masks, 0x30D22);
GAME_FIELD_AT(GameData, key_table, key_table, 0x331CE);
GAME_FIELD_AT(GameData, hud_frame_colours, hud_frame_colours, 0x34578);
GAME_FIELD_AT(GameData, small_glyphs, small_glyphs, 0x3D790);
GAME_FIELD_AT(GameData, small_glyph_rows, small_glyph_rows, 0x3D810);
GAME_FIELD_AT(GameData, arctan_table, arctan_table, 0x3DB00);
GAME_FIELD_AT(GameData, matrix_angle_table_fine, matrix_angle_table_fine, 0x3DD92);
GAME_FIELD_AT(GameData, sine_table, sine_table, 0x3E5E8);
GAME_FIELD_AT(GameData, menu_selector_directory, menu_selector_directory, 0x3EDE6);
GAME_FIELD_AT(GameData, stores_icons_high, stores_icons_high, 0x309E2);
GAME_FIELD_AT(GameData, stores_icons_low, stores_icons_low, 0x309EC);
GAME_FIELD_AT(GameData, message_directory, message_directory, 0x3ED0A);
GAME_FIELD_AT(GameData, panel_plane_images, panel_plane_images, 0x309A6);
GAME_FIELD_AT(GameData, matrix_side_alt_targets, matrix_side_alt_targets, 0x3D70C);
GAME_FIELD_AT(GameData, depth_table, depth_table, 0x41130);
GAME_FIELD_AT(GameData, scene_pose_table, scene_pose_table, 0x42A02);
GAME_FIELD_AT(GameData, map_packet_payload, map_packet_payload, 0x42E6C);
GAME_FIELD_AT(GameData, fixed_altitude, fixed_altitude, 0x4565C);
GAME_FIELD_AT(GameData, long_table, long_table, 0x45660);
GAME_FIELD_AT(GameData, context_map_middle_cache, context_map_middle_cache, 0x45664);
GAME_FIELD_AT(GameData, master_volume_target, master_volume_target, 0x45668);
GAME_FIELD_AT(GameData, draw_page, draw_page, 0x4566C);
GAME_FIELD_AT(GameData, page_plane_table, page_plane_table, 0x456B6);
GAME_FIELD_AT(GameData, page_pointer_table, page_pointer_table, 0x456BA);
GAME_FIELD_AT(GameData, render_buffers_a, render_buffers_a, 0x456BE);
GAME_FIELD_AT(GameData, render_buffers_b, render_buffers_b, 0x456D2);
GAME_FIELD_AT(GameData, line_style, line_style, 0x456E6);
GAME_FIELD_AT(GameData, poly_complement, poly_complement, 0x456EA);
GAME_FIELD_AT(GameData, work_x, work_x, 0x456EE);
GAME_FIELD_AT(GameData, work_y, work_y, 0x456F2);
GAME_FIELD_AT(GameData, work_z, work_z, 0x456F6);
GAME_FIELD_AT(GameData, reference_18, reference_18, 0x456FA);
GAME_FIELD_AT(GameData, post_input_record_list, post_input_record_list, 0x4573A);
GAME_FIELD_AT(GameData, message_queue, message_queue, 0x4574A);
GAME_ELEMENT_AT(GameData, message_queue_28, message_queue, 20, 0x45772);
GAME_FIELD_AT(GameData, input_ticks, input_ticks, 0x45774);
GAME_FIELD_AT(GameData, control_accumulator_companion, control_accumulator_companion, 0x4577C);
GAME_FIELD_AT(GameData, input_state_word, input_state_word, 0x4577E);
GAME_FIELD_AT(GameData, input_state_mirror, input_state_mirror, 0x45780);
GAME_FIELD_AT(GameData, scene_dispatch_gate, scene_dispatch_gate, 0x45782);
GAME_FIELD_AT(GameData, record_updates_on, record_updates_on, 0x45784);
GAME_FIELD_AT(GameData, context_select, context_select, 0x45785);
GAME_FIELD_AT(GameData, attitude_latch, attitude_latch, 0x45786);
GAME_FIELD_AT(GameData, command_mode_gate, command_mode_gate, 0x45787);
GAME_FIELD_AT(GameData, context_aux, context_aux, 0x45788);
GAME_FIELD_AT(GameData, record_view_flag, record_view_flag, 0x4578A);
GAME_FIELD_AT(GameData, menu_context_flag_02, menu_context_flag_02, 0x4578E);
GAME_FIELD_AT(GameData, menu_context_flag_03, menu_context_flag_03, 0x4578F);
GAME_FIELD_AT(GameData, schedule_blocked, schedule_blocked, 0x45790);
GAME_FIELD_AT(GameData, command_enable_gate, command_enable_gate, 0x45791);
GAME_FIELD_AT(GameData, menu_table_action, menu_table_action, 0x45792);
GAME_FIELD_AT(GameData, text_always, text_always, 0x45793);
GAME_FIELD_AT(GameData, post_input_aux, post_input_aux, 0x45795);
GAME_FIELD_AT(GameData, mode_messages_off, mode_messages_off, 0x45796);
GAME_FIELD_AT(GameData, fire_alert_countdown, fire_alert_countdown, 0x45797);
GAME_FIELD_AT(GameData, player_phase, player_phase, 0x45798);
GAME_FIELD_AT(GameData, player_phase_01, player_phase_01, 0x45799);
GAME_FIELD_AT(GameData, command_status_byte, command_status_byte, 0x4579A);
GAME_FIELD_AT(GameData, command_status_byte_02, command_status_byte_02, 0x4579C);
GAME_FIELD_AT(GameData, command_status_byte_03, command_status_byte_03, 0x4579D);
GAME_FIELD_AT(GameData, command_status_byte_04, command_status_byte_04, 0x4579E);
GAME_FIELD_AT(GameData, command_status_byte_05, command_status_byte_05, 0x4579F);
GAME_FIELD_AT(GameData, scene_root_ready, scene_root_ready, 0x457A0);
GAME_FIELD_AT(GameData, post_input_expired, post_input_expired, 0x457A1);
GAME_FIELD_AT(GameData, keep_line_style, keep_line_style, 0x457A2);
GAME_FIELD_AT(GameData, key_taken, key_taken, 0x457A3);
GAME_FIELD_AT(GameData, fixed_readouts, fixed_readouts, 0x457A4);
GAME_FIELD_AT(GameData, sort_lists_on, sort_lists_on, 0x457A5);
GAME_FIELD_AT(GameData, track_started, track_started, 0x457A6);
GAME_FIELD_AT(GameData, bar_e_flag, bar_e_flag, 0x457AB);
GAME_FIELD_AT(GameData, target_enabled, target_enabled, 0x457AC);
GAME_FIELD_AT(GameData, pause_a, pause_a, 0x457AD);
GAME_FIELD_AT(GameData, post_input_event, post_input_event, 0x457AE);
GAME_FIELD_AT(GameData, post_input_event_01, post_input_event_01, 0x457AF);
GAME_FIELD_AT(GameData, update_map_override, update_map_override, 0x457B0);
GAME_FIELD_AT(GameData, matrix_route_selector, matrix_route_selector, 0x457B1);
GAME_FIELD_AT(GameData, update_tail_condition, update_tail_condition, 0x457B2);
GAME_FIELD_AT(GameData, update_tail_condition_01, update_tail_condition_01, 0x457B3);
GAME_FIELD_AT(GameData, context_started, context_started, 0x457B4);
GAME_FIELD_AT(GameData, context_smooth, context_smooth, 0x457B5);
GAME_FIELD_AT(GameData, origin_adjustment_mode, origin_adjustment_mode, 0x457B6);
GAME_FIELD_AT(GameData, fire_record_pending, fire_record_pending, 0x457B7);
GAME_FIELD_AT(GameData, fire_record_pending_01, fire_record_pending_01, 0x457B8);
GAME_FIELD_AT(GameData, command_next_target_flag, command_next_target_flag, 0x457B9);
GAME_FIELD_AT(GameData, space_command_latch, space_command_latch, 0x457BA);
GAME_FIELD_AT(GameData, space_command_latch_01, space_command_latch_01, 0x457BB);
GAME_FIELD_AT(GameData, pair_override, pair_override, 0x457BC);
GAME_FIELD_AT(GameData, pair_override_01, pair_override_01, 0x457BD);
GAME_FIELD_AT(GameData, schedule_saved_view, schedule_saved_view, 0x457BE);
GAME_FIELD_AT(GameData, redraw_keep_state, redraw_keep_state, 0x457C0);
GAME_FIELD_AT(GameData, tick_clock, tick_clock, 0x457C1);
GAME_FIELD_AT(GameData, mode_table_changed, mode_table_changed, 0x457C5);
GAME_FIELD_AT(GameData, challenge, challenge, 0x457C7);
GAME_FIELD_AT(GameData, expected_code, expected_code, 0x457CB);
GAME_FIELD_AT(GameData, command_return_state, command_return_state, 0x457D3);
GAME_FIELD_AT(GameData, command_return_state_01, command_return_state_01, 0x457D4);
GAME_FIELD_AT(GameData, command_event_counter, command_event_counter, 0x457D5);
GAME_FIELD_AT(GameData, fifth_buffer_used, fifth_buffer_used, 0x457D6);
GAME_FIELD_AT(GameData, player_ready, player_ready, 0x457D8);
GAME_FIELD_AT(GameData, context_readouts, context_readouts, 0x457D9);
GAME_FIELD_AT(GameData, zoom_flags, zoom_flags, 0x457DD);
GAME_FIELD_AT(GameData, key_raw, key_raw, 0x457E1);
GAME_FIELD_AT(GameData, key_translated, key_translated, 0x457EB);
GAME_FIELD_AT(GameData, key_translated_write, key_translated_write, 0x457F6);
GAME_FIELD_AT(GameData, key_write, key_write, 0x457F7);
GAME_FIELD_AT(GameData, key_count, key_count, 0x457F9);
GAME_FIELD_AT(GameData, text_line, text_line, 0x457FA);
GAME_FIELD_AT(GameData, message_line, message_line, 0x4580A);
GAME_FIELD_AT(GameData, sequence_phase, sequence_phase, 0x4582A);
GAME_FIELD_AT(GameData, sequence_flag, sequence_flag, 0x4582B);
GAME_FIELD_AT(GameData, sequence_step, sequence_step, 0x4582C);
GAME_FIELD_AT(GameData, external_input_latch, external_input_latch, 0x4582D);
GAME_FIELD_AT(GameData, stick_y, stick_y, 0x4582E);
GAME_FIELD_AT(GameData, command_trim_input, command_trim_input, 0x4582F);
GAME_FIELD_AT(GameData, stick_x, stick_x, 0x45830);
GAME_FIELD_AT(GameData, stick_y_held, stick_y_held, 0x45831);
GAME_FIELD_AT(GameData, stick_x_held, stick_x_held, 0x45832);
GAME_FIELD_AT(GameData, context_publish_return_mode, context_publish_return_mode, 0x45833);
GAME_FIELD_AT(GameData, menu_context_saved_select_01, menu_context_saved_select_01, 0x45835);
GAME_FIELD_AT(GameData, redraw_first, redraw_first, 0x45836);
GAME_FIELD_AT(GameData, gauge_refresh, gauge_refresh, 0x45837);
GAME_FIELD_AT(GameData, postflight_prefix_gate, postflight_prefix_gate, 0x45838);
GAME_FIELD_AT(GameData, scale_redraws, scale_redraws, 0x4583B);
GAME_FIELD_AT(GameData, info_redraws, info_redraws, 0x4583C);
GAME_FIELD_AT(GameData, display_update, display_update, 0x4583D);
GAME_FIELD_AT(GameData, grid_z_redraws, grid_z_redraws, 0x45839);
GAME_FIELD_AT(GameData, grid_x_redraws, grid_x_redraws, 0x4583A);
GAME_FIELD_AT(GameData, grid_z_shown, grid_z_shown, 0x4595C);
GAME_FIELD_AT(GameData, grid_x_shown, grid_x_shown, 0x4595E);
GAME_FIELD_AT(GameData, record_action_inactive, record_action_inactive, 0x45789);
GAME_FIELD_AT(GameData, magnitude_alert_latch, magnitude_alert_latch, 0x45888);
GAME_FIELD_AT(GameData, menu_context_flag, menu_context_flag, 0x4578C);
GAME_FIELD_AT(GameData, bar_redraws_a, bar_redraws_a, 0x4583E);
GAME_FIELD_AT(GameData, bar_redraws_b, bar_redraws_b, 0x4583F);
GAME_FIELD_AT(GameData, bar_redraws_c, bar_redraws_c, 0x45840);
GAME_FIELD_AT(GameData, bar_redraws_41, bar_redraws_41, 0x45841);
GAME_FIELD_AT(GameData, bar_redraws_e, bar_redraws_e, 0x45842);
GAME_FIELD_AT(GameData, stores_redraws, stores_redraws, 0x45843);
GAME_FIELD_AT(GameData, weapon_redraws, weapon_redraws, 0x45844);
GAME_FIELD_AT(GameData, bar_redraws_d, bar_redraws_d, 0x45845);
GAME_FIELD_AT(GameData, bar_redraws_f, bar_redraws_f, 0x45846);
GAME_FIELD_AT(GameData, script_count, script_count, 0x45847);
GAME_FIELD_AT(GameData, scene_pose_entry, scene_pose_entry, 0x45848);
GAME_FIELD_AT(GameData, postflight_failure_input, postflight_failure_input, 0x45849);
GAME_FIELD_AT(GameData, recorder_mode, recorder_mode, 0x4584B);
GAME_FIELD_AT(GameData, mission_level_a, mission_level_a, 0x4584C);
GAME_FIELD_AT(GameData, mission_level_b, mission_level_b, 0x4584D);
GAME_FIELD_AT(GameData, command_chaff_timer, command_chaff_timer, 0x4584E);
GAME_FIELD_AT(GameData, command_flare_timer, command_flare_timer, 0x4584F);
GAME_FIELD_AT(GameData, condition_byte_a, condition_byte_a, 0x45850);
GAME_FIELD_AT(GameData, selector_b, selector_b, 0x45851);
GAME_FIELD_AT(GameData, derived_root, derived_root, 0x45856);
GAME_FIELD_AT(GameData, menu_transition_flag, menu_transition_flag, 0x45857);
GAME_FIELD_AT(GameData, update_mask, update_mask, 0x45858);
GAME_FIELD_AT(GameData, refresh_prepared, refresh_prepared, 0x45859);
GAME_FIELD_AT(GameData, item_flags, item_flags, 0x4585A);
GAME_FIELD_AT(GameData, header_byte, header_byte, 0x4585B);
GAME_FIELD_AT(GameData, sort_list_count, sort_list_count, 0x4585C);
GAME_FIELD_AT(GameData, sort_list_next, sort_list_next, 0x4585D);
GAME_FIELD_AT(GameData, emitted_count, emitted_count, 0x4585E);
GAME_FIELD_AT(GameData, reverse_count, reverse_count, 0x4585F);
GAME_FIELD_AT(GameData, cell_checks, cell_checks, 0x45864);
GAME_FIELD_AT(GameData, refresh_alternate, refresh_alternate, 0x45865);
GAME_FIELD_AT(GameData, retain_context, retain_context, 0x45866);
GAME_FIELD_AT(GameData, retain_context_01, retain_context_01, 0x45867);
GAME_FIELD_AT(GameData, selection_active, selection_active, 0x45868);
GAME_FIELD_AT(GameData, selection_active_01, selection_active_01, 0x45869);
GAME_FIELD_AT(GameData, selection_active_02, selection_active_02, 0x4586A);
GAME_FIELD_AT(GameData, attitude_band, attitude_band, 0x4586B);
GAME_FIELD_AT(GameData, attitude_near, attitude_near, 0x4586C);
GAME_FIELD_AT(GameData, postflight_prefix_bits, postflight_prefix_bits, 0x4586D);
GAME_FIELD_AT(GameData, threat_events, threat_events, 0x4586E);
GAME_FIELD_AT(GameData, player_flags_f, player_flags_f, 0x4586F);
GAME_FIELD_AT(GameData, function_key_level, function_key_level, 0x45870);
GAME_FIELD_AT(GameData, key_state, key_state, 0x45878);
GAME_FIELD_AT(GameData, key_state_01, key_state_01, 0x45879);
GAME_FIELD_AT(GameData, key_state_02, key_state_02, 0x4587A);
GAME_FIELD_AT(GameData, postflight_prefix_tick, postflight_prefix_tick, 0x45883);
GAME_FIELD_AT(GameData, zoom_readout_flags, zoom_readout_flags, 0x45884);
GAME_FIELD_AT(GameData, command_gear_message, command_gear_message, 0x45885);
GAME_FIELD_AT(GameData, info_request, info_request, 0x45886);
GAME_FIELD_AT(GameData, info_delay, info_delay, 0x45887);
GAME_FIELD_AT(GameData, player_flags_e, player_flags_e, 0x45889);
GAME_FIELD_AT(GameData, tone_mute, tone_mute, 0x4588A);
GAME_FIELD_AT(GameData, mission_flags_a, mission_flags_a, 0x4588B);
GAME_FIELD_AT(GameData, mission_flags_b, mission_flags_b, 0x4588C);
GAME_FIELD_AT(GameData, postflight_reset_remaining, postflight_reset_remaining, 0x45897);
GAME_FIELD_AT(GameData, attempts_left, attempts_left, 0x45898);
GAME_FIELD_AT(GameData, player_flags_a, player_flags_a, 0x45899);
GAME_FIELD_AT(GameData, player_flags_b, player_flags_b, 0x4589A);
GAME_FIELD_AT(GameData, condition_met_a, condition_met_a, 0x4589B);
GAME_FIELD_AT(GameData, condition_met_b, condition_met_b, 0x4589C);
GAME_FIELD_AT(GameData, condition_met_b_01, condition_met_b_01, 0x4589D);
GAME_FIELD_AT(GameData, display_selection_flag, display_selection_flag, 0x4589E);
GAME_FIELD_AT(GameData, display_selection_flag_01, display_selection_flag_01, 0x4589F);
GAME_FIELD_AT(GameData, table_clear_mode, table_clear_mode, 0x458A4);
GAME_FIELD_AT(GameData, origin_detail_counter, origin_detail_counter, 0x458A5);
GAME_FIELD_AT(GameData, mode_select, mode_select, 0x458A6);
GAME_FIELD_AT(GameData, scene_dispatch_limit, scene_dispatch_limit, 0x458A7);
GAME_FIELD_AT(GameData, scene_dispatch_limit_previous, scene_dispatch_limit_previous, 0x458A8);
GAME_FIELD_AT(GameData, scene_dispatch_created, scene_dispatch_created, 0x458A9);
GAME_FIELD_AT(GameData, scene_dispatch_admitted, scene_dispatch_admitted, 0x458AA);
GAME_FIELD_AT(GameData, scene_dispatch_aux, scene_dispatch_aux, 0x458AB);
GAME_FIELD_AT(GameData, context_request, context_request, 0x458AC);
GAME_FIELD_AT(GameData, context_gate, context_gate, 0x458AD);
GAME_FIELD_AT(GameData, context_state, context_state, 0x458AE);
GAME_FIELD_AT(GameData, origin_auxiliary_flag, origin_auxiliary_flag, 0x458AF);
GAME_FIELD_AT(GameData, fire_state, fire_state, 0x458B0);
GAME_FIELD_AT(GameData, player_flags_d, player_flags_d, 0x458B1);
GAME_FIELD_AT(GameData, player_flags_c, player_flags_c, 0x458B3);
GAME_FIELD_AT(GameData, shoot_cue, shoot_cue, 0x458B4);
GAME_FIELD_AT(GameData, player_flags_g, player_flags_g, 0x458B5);
GAME_FIELD_AT(GameData, position_valid, position_valid, 0x458BB);
GAME_FIELD_AT(GameData, record_rate, record_rate, 0x458BC);
GAME_FIELD_AT(GameData, phase_word, phase_word, 0x458C0);
GAME_FIELD_AT(GameData, mission_counter, mission_counter, 0x458C2);
GAME_FIELD_AT(GameData, compass_tape, compass_tape, 0x458C4);
GAME_FIELD_AT(GameData, command_word, command_word, 0x458C6);
GAME_FIELD_AT(GameData, crash_flags, crash_flags, 0x458C8);
GAME_FIELD_AT(GameData, status_ca, status_ca, 0x458CA);
GAME_FIELD_AT(GameData, cockpit_flags, cockpit_flags, 0x458CC);
GAME_FIELD_AT(GameData, message_state, message_state, 0x458CE);
GAME_FIELD_AT(GameData, render_flags_58D0, render_flags_58D0, 0x458D0);
GAME_FIELD_AT(GameData, update_display_flags, update_display_flags, 0x458D2);
GAME_FIELD_AT(GameData, posted_flags, posted_flags, 0x458D6);
GAME_FIELD_AT(GameData, redraw_state_word, redraw_state_word, 0x458D8);
GAME_FIELD_AT(GameData, stream_skip, stream_skip, 0x458DA);
GAME_FIELD_AT(GameData, target_record, target_record, 0x458DC);
GAME_FIELD_AT(GameData, readout_maximum, readout_maximum, 0x458E0);
GAME_FIELD_AT(GameData, clip_errors, clip_errors, 0x458EC);
GAME_FIELD_AT(GameData, matrix_side_response, matrix_side_response, 0x458F0);
GAME_FIELD_AT(GameData, gauge_source, gauge_source, 0x458F6);
GAME_FIELD_AT(GameData, speed_shown, speed_shown, 0x458F8);
GAME_FIELD_AT(GameData, byte_2b_shown, byte_2b_shown, 0x458FC);
GAME_FIELD_AT(GameData, altitude_shown, altitude_shown, 0x45900);
GAME_FIELD_AT(GameData, menu_time_pending, menu_time_pending, 0x45904);
GAME_FIELD_AT(GameData, menu_time_total, menu_time_total, 0x45908);
GAME_FIELD_AT(GameData, menu_time_optional, menu_time_optional, 0x4590C);
GAME_FIELD_AT(GameData, tick_fixed_offset, tick_fixed_offset, 0x45910);
GAME_FIELD_AT(GameData, menu_time_saved, menu_time_saved, 0x45914);
GAME_FIELD_AT(GameData, redraw_state_long, redraw_state_long, 0x45918);
GAME_FIELD_AT(GameData, blitter_waits, blitter_waits, 0x4591C);
GAME_FIELD_AT(GameData, menu_table_status, menu_table_status, 0x45928);
GAME_FIELD_AT(GameData, origin_angle_history, origin_angle_history, 0x4592A);
GAME_FIELD_AT(GameData, recorder_count, recorder_count, 0x4592C);
GAME_FIELD_AT(GameData, playback_count, playback_count, 0x45930);
GAME_FIELD_AT(GameData, extra, extra, 0x45932);
GAME_FIELD_AT(GameData, selection_marker, selection_marker, 0x4593A);
GAME_FIELD_AT(GameData, load_trim, load_trim, 0x45946);
GAME_FIELD_AT(GameData, condition_key_a, condition_key_a, 0x45948);
GAME_FIELD_AT(GameData, condition_key_b, condition_key_b, 0x4594A);
GAME_FIELD_AT(GameData, grid_origin_x, grid_origin_x, 0x4594C);
GAME_FIELD_AT(GameData, grid_origin_z, grid_origin_z, 0x4594E);
GAME_FIELD_AT(GameData, stick_raw, stick_raw, 0x45950);
GAME_FIELD_AT(GameData, current_colour, current_colour, 0x45954);
GAME_FIELD_AT(GameData, poly_plane_bits, poly_plane_bits, 0x45956);
GAME_FIELD_AT(GameData, poly_mask_end, poly_mask_end, 0x45960);
GAME_FIELD_AT(GameData, poly_mask_source, poly_mask_source, 0x45964);
GAME_FIELD_AT(GameData, poly_plane_offset, poly_plane_offset, 0x45968);
GAME_FIELD_AT(GameData, poly_blit_size, poly_blit_size, 0x4596E);
GAME_FIELD_AT(GameData, poly_edges_left, poly_edges_left, 0x45970);
GAME_FIELD_AT(GameData, poly_min_x, poly_min_x, 0x4597C);
GAME_FIELD_AT(GameData, poly_max_x, poly_max_x, 0x4597E);
GAME_FIELD_AT(GameData, poly_min_y, poly_min_y, 0x45980);
GAME_FIELD_AT(GameData, poly_max_y, poly_max_y, 0x45982);
GAME_FIELD_AT(GameData, line_last_row, line_last_row, 0x45984);
GAME_FIELD_AT(GameData, span_origin, span_origin, 0x45986);
GAME_FIELD_AT(GameData, span_origin_y, span_origin_y, 0x45988);
GAME_FIELD_AT(GameData, hud_centre_x, hud_centre_x, 0x4598C);
GAME_FIELD_AT(GameData, record_word_a, record_word_a, 0x45996);
GAME_FIELD_AT(GameData, record_word_b, record_word_b, 0x45998);
GAME_FIELD_AT(GameData, error_code, error_code, 0x4599E);
GAME_FIELD_AT(GameData, compass_degrees, compass_degrees, 0x459A0);
GAME_FIELD_AT(GameData, tape_shown, tape_shown, 0x459A2);
GAME_FIELD_AT(GameData, gauge_shown, gauge_shown, 0x459A4);
GAME_FIELD_AT(GameData, gauge_shown_02, gauge_shown_02, 0x459A6);
GAME_FIELD_AT(GameData, gauge_shown_04, gauge_shown_04, 0x459A8);
GAME_FIELD_AT(GameData, hud_line_index, hud_line_index, 0x459AA);
GAME_FIELD_AT(GameData, primary_offset, primary_offset, 0x459AC);
GAME_FIELD_AT(GameData, alternate_offset, alternate_offset, 0x459AE);
GAME_FIELD_AT(GameData, alternate_offset_59B0, alternate_offset_59B0, 0x459B0);
GAME_FIELD_AT(GameData, comparison, comparison, 0x459B2);
GAME_FIELD_AT(GameData, stream_mode, stream_mode, 0x459B4);
GAME_FIELD_AT(GameData, script_record, script_record, 0x459B6);
GAME_FIELD_AT(GameData, script_record_02, script_record_02, 0x459B8);
GAME_FIELD_AT(GameData, origin_selected_offset, origin_selected_offset, 0x459BA);
GAME_FIELD_AT(GameData, cell_packet, cell_packet, 0x459BC);
GAME_FIELD_AT(GameData, selected_record, selected_record, 0x459C0);
GAME_FIELD_AT(GameData, context_record, context_record, 0x459C2);
GAME_FIELD_AT(GameData, info_page, info_page, 0x459C4);
GAME_FIELD_AT(GameData, last_placement, last_placement, 0x459C6);
GAME_FIELD_AT(GameData, list_write, list_write, 0x459CA);
GAME_FIELD_AT(GameData, list_end, list_end, 0x45A2E);
GAME_FIELD_AT(GameData, bound_record, bound_record, 0x45A32);
GAME_FIELD_AT(GameData, control_stream, control_stream, 0x45A36);
GAME_FIELD_AT(GameData, aux, aux, 0x45A3A);
GAME_FIELD_AT(GameData, matrix_row_scales, matrix_row_scales, 0x45A3E);
GAME_FIELD_AT(GameData, matrix_row_scales_02, matrix_row_scales_02, 0x45A40);
GAME_FIELD_AT(GameData, zoom_scale, zoom_scale, 0x45A42);
GAME_FIELD_AT(GameData, control_vector, control_vector, 0x45A52);
GAME_FIELD_AT(GameData, control_vector_0c, control_vector_0c, 0x45A5E);
GAME_FIELD_AT(GameData, tracked_view, tracked_view, 0x45A60);
GAME_FIELD_AT(GameData, position_bias_08, position_bias_08, 0x45A6E);
GAME_FIELD_AT(GameData, projection_y, projection_y, 0x45A78);
GAME_FIELD_AT(GameData, bound_shift, bound_shift, 0x45AB8);
GAME_FIELD_AT(GameData, distance_gate, distance_gate, 0x45ABA);
GAME_FIELD_AT(GameData, tracked_pitch, tracked_pitch, 0x45AC0);
GAME_FIELD_AT(GameData, tracked_heading, tracked_heading, 0x45AC2);
GAME_FIELD_AT(GameData, divide_numerator, divide_numerator, 0x45ACC);
GAME_FIELD_AT(GameData, divide_denominator, divide_denominator, 0x45AD0);
GAME_FIELD_AT(GameData, divide_quotient, divide_quotient, 0x45AD2);
GAME_FIELD_AT(GameData, cell_timer, cell_timer, 0x45AD4);
GAME_FIELD_AT(GameData, post_input_countdown, post_input_countdown, 0x45AD6);
GAME_FIELD_AT(GameData, readout_value, readout_value, 0x45AE6);
GAME_FIELD_AT(GameData, readout_minimum, readout_minimum, 0x45AE8);
GAME_FIELD_AT(GameData, readout_sample, readout_sample, 0x45AF2);
GAME_FIELD_AT(GameData, sample_fraction, sample_fraction, 0x45AF6);
GAME_FIELD_AT(GameData, readout_source_valid, readout_source_valid, 0x45AFA);
GAME_FIELD_AT(GameData, previous_seconds, previous_seconds, 0x45B02);
GAME_FIELD_AT(GameData, readout_divisor, readout_divisor, 0x45B0A);
GAME_FIELD_AT(GameData, partial_total, partial_total, 0x45B0E);
GAME_FIELD_AT(GameData, elapsed_total, elapsed_total, 0x45B10);
GAME_FIELD_AT(GameData, notified_total, notified_total, 0x45B14);
GAME_FIELD_AT(GameData, scene_dispatch_shift_x, scene_dispatch_shift_x, 0x45B18);
GAME_FIELD_AT(GameData, scene_dispatch_shift_z, scene_dispatch_shift_z, 0x45B1A);
GAME_FIELD_AT(GameData, scene_dispatch_variant, scene_dispatch_variant, 0x45B1C);
GAME_FIELD_AT(GameData, display_value, display_value, 0x45B1E);
GAME_FIELD_AT(GameData, display_value_bcd, display_value_bcd, 0x45B22);
GAME_FIELD_AT(GameData, postflight_bcd_tick, postflight_bcd_tick, 0x45B26);
GAME_FIELD_AT(GameData, bound_offset_x, bound_offset_x, 0x45B2A);
GAME_FIELD_AT(GameData, position_level, position_level, 0x45B3C);
GAME_FIELD_AT(GameData, magnitude, magnitude, 0x45B40);
GAME_FIELD_AT(GameData, player_limit, player_limit, 0x45B42);
GAME_FIELD_AT(GameData, postflight_range_last, postflight_range_last, 0x45B44);
GAME_FIELD_AT(GameData, range_rate, range_rate, 0x45B46);
GAME_FIELD_AT(GameData, warning_causes, warning_causes, 0x45B50);
GAME_FIELD_AT(GameData, event_bits, event_bits, 0x45B54);
GAME_FIELD_AT(GameData, command_gear_gate, command_gear_gate, 0x45B58);
GAME_FIELD_AT(GameData, matrix_side_target_x, matrix_side_target_x, 0x45B5E);
GAME_FIELD_AT(GameData, matrix_side_target_y, matrix_side_target_y, 0x45B60);
GAME_FIELD_AT(GameData, matrix_side_target_z, matrix_side_target_z, 0x45B62);
GAME_FIELD_AT(GameData, sqrt_input, sqrt_input, 0x45B64);
GAME_FIELD_AT(GameData, sqrt_result, sqrt_result, 0x45B68);
GAME_FIELD_AT(GameData, posted_time, posted_time, 0x45B74);
GAME_FIELD_AT(GameData, bound_matrix, bound_matrix, 0x45BC6);
GAME_FIELD_AT(GameData, origin_smoothed_delta, origin_smoothed_delta, 0x45C4A);
GAME_FIELD_AT(GameData, origin_auxiliary_delta, origin_auxiliary_delta, 0x45C4E);
GAME_FIELD_AT(GameData, origin_auxiliary_delta_04, origin_auxiliary_delta_04, 0x45C52);
GAME_FIELD_AT(GameData, origin_candidate_triple, origin_candidate_triple, 0x45C56);
GAME_FIELD_AT(GameData, slot_table, slot_table, 0x45C72);
GAME_FIELD_AT(GameData, list_count, list_count, 0x46182);
GAME_FIELD_AT(GameData, strip_points, strip_points, 0x4AD90);
GAME_FIELD_AT(GameData, strip_points_0c, strip_points_0c, 0x4AD9C);
GAME_FIELD_AT(GameData, display_secondary_record, display_secondary_record, 0x4B432);
GAME_FIELD_AT(GameData, display_secondary_record_02, display_secondary_record_02, 0x4B434);
GAME_FIELD_AT(GameData, clip_input, clip_input, 0x4BF90);
GAME_FIELD_AT(GameData, segment_points, segment_points, 0x4C592);
GAME_FIELD_AT(GameData, descriptor_pointers, descriptor_pointers, 0x4D790);
GAME_FIELD_AT(GameData, postflight_point_table, postflight_point_table, 0x4E71C);
GAME_FIELD_AT(GameData, depth_keys_source, depth_keys_source, 0x4E778);
GAME_FIELD_AT(GameData, depth_keys, depth_keys, 0x4E7A4);
GAME_FIELD_AT(GameData, depth_values, depth_values, 0x4E7D0);
GAME_FIELD_AT(GameData, depth_order, depth_order, 0x4E828);
GAME_FIELD_AT(GameData, crossing_counts, crossing_counts, 0x4E854);
GAME_FIELD_AT(GameData, clip_flags, clip_flags, 0x4E874);
GAME_FIELD_AT(GameData, cache_count, cache_count, 0x4E988);
GAME_FIELD_AT(GameData, selected_list, selected_list, 0x4E98A);
GAME_FIELD_AT(GameData, alternate_list, alternate_list, 0x4F6CA);
GAME_FIELD_AT(GameData, anchor_index, anchor_index, 0x4FD5A);
GAME_FIELD_AT(GameData, suffix_index, suffix_index, 0x4FD5C);
GAME_FIELD_AT(GameData, classified_count, classified_count, 0x4FD5E);
GAME_FIELD_AT(GameData, classified_count_42, classified_count_42, 0x4FDA0);
GAME_FIELD_AT(GameData, menu_return_word, menu_return_word, 0x4FDA2);
GAME_FIELD_AT(GameData, recorder_start, recorder_start, 0x4FDA4);
GAME_FIELD_AT(GameData, recorder_size, recorder_size, 0x4FDA8);
GAME_FIELD_AT(GameData, recorder_cursor, recorder_cursor, 0x4FDAC);
GAME_FIELD_AT(GameData, recorder_words, recorder_words, 0x4FDB0);
GAME_FIELD_AT(GameData, recorder_word_cursor, recorder_word_cursor, 0x4FDB4);
GAME_FIELD_AT(GameData, playback_words, playback_words, 0x4FDB8);
GAME_FIELD_AT(GameData, playback_bytes, playback_bytes, 0x4FDBC);
GAME_FIELD_AT(GameData, mode_file_info_pointer, mode_file_info_pointer, 0x4FDC4);
GAME_FIELD_AT(GameData, history_count, history_count, 0x4FDD0);
GAME_FIELD_AT(GameData, history_next, history_next, 0x4FDD1);
GAME_FIELD_AT(GameData, history_record, history_record, 0x4FDD2);
GAME_FIELD_AT(GameData, circle_spans_ptr, circle_spans_ptr, 0x4FE1C);
GAME_FIELD_AT(GameData, master_volume, master_volume, 0x4FF26);
GAME_FIELD_AT(GameData, message_blank, message_blank, 0x3EE30);
GAME_FIELD_AT(GameData, message_no_log_disk_present, message_no_log_disk_present, 0x3EE33);
GAME_FIELD_AT(GameData, message_uninitialized_log_disk_in, message_uninitialized_log_disk_in, 0x3EE55);
GAME_FIELD_AT(GameData, message_log_disk_df0_not, message_log_disk_df0_not, 0x3EE7A);
GAME_FIELD_AT(GameData, message_if_you_wish_to, message_if_you_wish_to, 0x3EEA0);
GAME_FIELD_AT(GameData, message_security_has_been_compromised, message_security_has_been_compromised, 0x3EF34);
GAME_FIELD_AT(GameData, message_defensenet_security_check, message_defensenet_security_check, 0x3EF94);
GAME_FIELD_AT(GameData, message_cracked_by_a_ha, message_cracked_by_a_ha, 0x3EFB4);
GAME_FIELD_AT(GameData, message_code_entry, message_code_entry, 0x3EFDE);
GAME_FIELD_AT(GameData, message_unauthorized_clearance, message_unauthorized_clearance, 0x3EFEC);
GAME_FIELD_AT(GameData, message_checksum_error, message_checksum_error, 0x3F040);
GAME_FIELD_AT(GameData, message_hey_rookie_f16, message_hey_rookie_f16, 0x3F05F);
GAME_FIELD_AT(GameData, message_hey_rookie_f18, message_hey_rookie_f18, 0x3F0AB);
GAME_FIELD_AT(GameData, message_pad_F0F7, message_pad_F0F7, 0x3F0F7);
GAME_FIELD_AT(GameData, message_select_your_free_flight, message_select_your_free_flight, 0x3F0F8);
GAME_FIELD_AT(GameData, message_welcome_first_tour, message_welcome_first_tour, 0x3F12E);
GAME_FIELD_AT(GameData, message_you_are_now_officially, message_you_are_now_officially, 0x3F190);
GAME_FIELD_AT(GameData, message_welcome_continuing, message_welcome_continuing, 0x3F1E1);
GAME_FIELD_AT(GameData, message_f_a_18_interceptor, message_f_a_18_interceptor, 0x3F237);
GAME_FIELD_AT(GameData, message_select, message_select, 0x3F25D);
GAME_FIELD_AT(GameData, message_1_demo, message_1_demo, 0x3F26B);
GAME_FIELD_AT(GameData, message_2_free_flight_no, message_2_free_flight_no, 0x3F27C);
GAME_FIELD_AT(GameData, message_3_training_demo_of, message_3_training_demo_of, 0x3F2AC);
GAME_FIELD_AT(GameData, message_4_training_practice_maneuvers, message_4_training_practice_maneuvers, 0x3F2D5);
GAME_FIELD_AT(GameData, message_5_qualification_required_for, message_5_qualification_required_for, 0x3F2FF);
GAME_FIELD_AT(GameData, message_6_selectable_missions, message_6_selectable_missions, 0x3F330);
GAME_FIELD_AT(GameData, message_7_next_active_advanced, message_7_next_active_advanced, 0x3F350);
GAME_FIELD_AT(GameData, message_8_your_current_flight, message_8_your_current_flight, 0x3F379);
GAME_FIELD_AT(GameData, message_esc_restarts_your_selection, message_esc_restarts_your_selection, 0x3F3A7);
GAME_FIELD_AT(GameData, message_selectable_missions, message_selectable_missions, 0x3F3FD);
GAME_FIELD_AT(GameData, message_f2_emergency_defense_operation, message_f2_emergency_defense_operation, 0x3F46C);
GAME_FIELD_AT(GameData, message_f3_intercept_stolen_aircraft, message_f3_intercept_stolen_aircraft, 0x3F494);
GAME_FIELD_AT(GameData, message_f4_search_and_rescue, message_f4_search_and_rescue, 0x3F4BA);
GAME_FIELD_AT(GameData, message_f5_intercept_incoming_cruise, message_f5_intercept_incoming_cruise, 0x3F4E2);
GAME_FIELD_AT(GameData, message_f6_carrier_sub_mission, message_f6_carrier_sub_mission, 0x3F510);
GAME_FIELD_AT(GameData, message_flight_log_statistics, message_flight_log_statistics, 0x3F530);
GAME_FIELD_AT(GameData, message_esc_to_main_menu, message_esc_to_main_menu, 0x3F725);
GAME_FIELD_AT(GameData, message_shift_esc_to_return, message_shift_esc_to_return, 0x3F749);
GAME_FIELD_AT(GameData, message_shift_esc_to_return_2, message_shift_esc_to_return_2, 0x3F778);
GAME_FIELD_AT(GameData, message_basic_flight_maneuvers_part, message_basic_flight_maneuvers_part, 0x3F7A6);
GAME_FIELD_AT(GameData, message_basic_flight_maneuvers_part_2, message_basic_flight_maneuvers_part_2, 0x3F924);
GAME_FIELD_AT(GameData, message_qualification, message_qualification, 0x3FAEE);
GAME_FIELD_AT(GameData, message_landing_successful, message_landing_successful, 0x3FC38);
GAME_FIELD_AT(GameData, message_your_log_now_reflects, message_your_log_now_reflects, 0x3FCB0);
GAME_FIELD_AT(GameData, message_return_to_base, message_return_to_base, 0x3FD17);
GAME_FIELD_AT(GameData, message_return_to_carrier, message_return_to_carrier, 0x3FD34);
GAME_FIELD_AT(GameData, message_norad_strategic_command, message_norad_strategic_command, 0x3FD54);
GAME_FIELD_AT(GameData, message_visual_confirmation_operation, message_visual_confirmation_operation, 0x3FDBF);
GAME_FIELD_AT(GameData, message_visual_confirmation_operation_2, message_visual_confirmation_operation_2, 0x3FE44);
GAME_FIELD_AT(GameData, message_clearance_confirmed, message_clearance_confirmed, 0x3FEEC);
GAME_FIELD_AT(GameData, message_scramble_immediately, message_scramble_immediately, 0x3FF12);
GAME_FIELD_AT(GameData, message_blank_2, message_blank_2, 0x3FFD8);
GAME_FIELD_AT(GameData, message_you_now_have_confirmed, message_you_now_have_confirmed, 0x3FFDF);
GAME_FIELD_AT(GameData, message_emergency_defense_status, message_emergency_defense_status, 0x40029);
GAME_FIELD_AT(GameData, message_pad_00E4, message_pad_00E4, 0x400E4);
GAME_FIELD_AT(GameData, message_emergency_defense_status_2, message_emergency_defense_status_2, 0x400E5);
GAME_FIELD_AT(GameData, message_scramble_immediately_2, message_scramble_immediately_2, 0x40181);
GAME_FIELD_AT(GameData, message_air_force_one_has, message_air_force_one_has, 0x401FA);
GAME_FIELD_AT(GameData, message_air_force_one_has_2, message_air_force_one_has_2, 0x40293);
GAME_FIELD_AT(GameData, message_air_force_one_has_3, message_air_force_one_has_3, 0x40347);
GAME_FIELD_AT(GameData, message_you_have_destroyed_air, message_you_have_destroyed_air, 0x403C7);
GAME_FIELD_AT(GameData, message_alert_status, message_alert_status, 0x4043B);
GAME_FIELD_AT(GameData, message_scramble_immediately_3, message_scramble_immediately_3, 0x40502);
GAME_FIELD_AT(GameData, message_blank_3, message_blank_3, 0x405EA);
GAME_FIELD_AT(GameData, message_stolen_aircraft_are_now, message_stolen_aircraft_are_now, 0x405F1);
GAME_FIELD_AT(GameData, message_rescue_operation, message_rescue_operation, 0x4064F);
GAME_FIELD_AT(GameData, message_rescue_operation_2, message_rescue_operation_2, 0x406FC);
GAME_FIELD_AT(GameData, message_scramble_immediately_for_rescue, message_scramble_immediately_for_rescue, 0x40779);
GAME_FIELD_AT(GameData, message_emerygency_rescue_pod, message_emerygency_rescue_pod, 0x4085F);
GAME_FIELD_AT(GameData, message_emerygency_rescue_pod_2, message_emerygency_rescue_pod_2, 0x408C2);
GAME_FIELD_AT(GameData, message_alert_norad_has_entered, message_alert_norad_has_entered, 0x40906);
GAME_FIELD_AT(GameData, message_alert_norad_has_entered_2, message_alert_norad_has_entered_2, 0x409D6);
GAME_FIELD_AT(GameData, message_scramble_immediately_for_interception, message_scramble_immediately_for_interception, 0x40A46);
GAME_FIELD_AT(GameData, message_enemy_cruise_missile_has, message_enemy_cruise_missile_has, 0x40ACD);
GAME_FIELD_AT(GameData, message_nuclear_destruction_widespread, message_nuclear_destruction_widespread, 0x40B20);
GAME_FIELD_AT(GameData, message_no_nuclear_detonation_occured, message_no_nuclear_detonation_occured, 0x40B86);
GAME_FIELD_AT(GameData, message_alert_shadow_sub_detection, message_alert_shadow_sub_detection, 0x40BAD);
GAME_FIELD_AT(GameData, message_scramble_and_intercept_shadow, message_scramble_and_intercept_shadow, 0x40C56);
GAME_FIELD_AT(GameData, message_well_done, message_well_done, 0x40CFD);
GAME_FIELD_AT(GameData, message_the_lead_aircraft_has, message_the_lead_aircraft_has, 0x40D19);
GAME_FIELD_AT(GameData, message_select_2, message_select_2, 0x40DEB);
GAME_FIELD_AT(GameData, message_you_have_survived_your, message_you_have_survived_your, 0x40E34);
GAME_FIELD_AT(GameData, message_paused, message_paused, 0x40E5D);
GAME_FIELD_AT(GameData, message_your_vector_xxx_for, message_your_vector_xxx_for, 0x40E6E);
GAME_FIELD_AT(GameData, message_ready_for_takeoff, message_ready_for_takeoff, 0x40E8F);
GAME_FIELD_AT(GameData, message_ready_to_launch, message_ready_to_launch, 0x40EA8);
GAME_FIELD_AT(GameData, message_pad_0EBF, message_pad_0EBF, 0x40EBF);
GAME_FIELD_AT(GameData, message_pad_0EC0, message_pad_0EC0, 0x40EC0);
GAME_FIELD_AT(GameData, message_pad_0EC1, message_pad_0EC1, 0x40EC1);
GAME_FIELD_AT(GameData, message_pad_0EC2, message_pad_0EC2, 0x40EC2);
GAME_FIELD_AT(GameData, message_key_p_starts, message_key_p_starts, 0x40EC3);
GAME_FIELD_AT(GameData, message_f_a_18_interceptor_2, message_f_a_18_interceptor_2, 0x40ED9);
GAME_FIELD_AT(GameData, message_blank_4, message_blank_4, 0x41050);
GAME_FIELD_AT(GameData, message_blank_5, message_blank_5, 0x41057);
GAME_FIELD_AT(GameData, message_blank_6, message_blank_6, 0x4105E);
GAME_FIELD_AT(GameData, message_stream_pad, message_stream_pad, 0x41065);
GAME_FIELD_AT(GameData, message_live_cursor_04, message_live_cursor_04, 0x45702);
GAME_FIELD_AT(GameData, message_live_cursor_08, message_live_cursor_08, 0x45706);
GAME_FIELD_AT(GameData, message_timer, message_timer, 0x4573E);
GAME_FIELD_AT(GameData, message_delay, message_delay, 0x45744);
GAME_FIELD_AT(GameData, message_state_b, message_state_b, 0x457C3);
GAME_FIELD_AT(GameData, message_state_a, message_state_a, 0x457C6);
GAME_FIELD_AT(GameData, message_flags, message_flags, 0x457DC);
GAME_FIELD_AT(GameData, message_ready, message_ready, 0x457DE);
GAME_FIELD_AT(GameData, message_state_c, message_state_c, 0x457E0);
GAME_FIELD_AT(GameData, message_buffer_space, message_buffer_space, 0x457F5);
GAME_FIELD_AT(GameData, message_event_cursor, message_event_cursor, 0x457F8);
GAME_FIELD_AT(GameData, message_kind, message_kind, 0x45860);
GAME_FIELD_AT(GameData, message_redraws, message_redraws, 0x45861);
GAME_FIELD_AT(GameData, message_flags_5862, message_flags_5862, 0x45862);
GAME_FIELD_AT(GameData, message_sound, message_sound, 0x45863);
GAME_FIELD_AT(GameData, message_state_d, message_state_d, 0x45871);
GAME_FIELD_AT(GameData, message_colour, message_colour, 0x45952);
GAME_FIELD_AT(GameData, message_shown, message_shown, 0x45ADE);
GAME_FIELD_AT(GameData, message_code, message_code, 0x45AE0);
GAME_FIELD_AT(GameData, message_loaded, message_loaded, 0x45AE2);
GAME_FIELD_AT(GameData, message_drawn, message_drawn, 0x45AE4);
GAME_FIELD_AT(GameData, message_live_cursor, message_live_cursor, 0x456FE);
GAME_FIELD_AT(GameData, message_restart_cursor, message_restart_cursor, 0x4570A);
GAME_FIELD_AT(GameData, message_wait, message_wait, 0x45746);
GAME_FIELD_AT(GameData, message_repeat, message_repeat, 0x45748);
GAME_FIELD_AT(GameData, message_pace, message_pace, 0x457DB);
GAME_FIELD_AT(GameData, message_segment_delay, message_segment_delay, 0x457DF);
GAME_FIELD_AT(GameData, message_positions, message_positions, 0x41066);
GAME_FIELD_AT(GameData, model_data_c, model_data_c, 0x44500);
GAME_FIELD_AT(GameData, matrix_product_tuple, matrix_product_tuple, 0x45624);
GAME_FIELD_AT(GameData, saved_context_select, saved_context_select, 0x45834);
GAME_FIELD_AT(GameData, motion_reference_words, motion_reference_words, 0x46172);
GAME_FIELD_AT(GameData, slot_velocity_shifted, slot_velocity_shifted, 0x46178);
GAME_FIELD_AT(GameData, player_status_word, player_status_word, 0x458D4);
GAME_FIELD_AT(GameData, group_list, group_list, 0x459CE);
GAME_FIELD_AT(GameData, poll_fraction, poll_fraction, 0x45AFE);
GAME_FIELD_AT(GameData, previous_fraction, previous_fraction, 0x45B06);
GAME_FIELD_AT(GameData, primary_list, primary_list, 0x4E9AA);
GAME_FIELD_AT(GameData, alternate_list_at, alternate_list_at, 0x4F03A);
GAME_FIELD_AT(GameData, history_slots, history_slots, 0x4FDD4);

GAME_PACK_END
#endif
