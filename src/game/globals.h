#ifndef FA18_GAME_GLOBALS_H
#define FA18_GAME_GLOBALS_H
#include "game/stage_routines.h"

/* Game variables at their original addresses (see memory.h). Names follow
 * the observed use; the routine or capture that established each one is noted
 * beside it. */

/* ---- polygon renderer ------------------------------------------------------
 * A filled polygon is drawn once as a one-bit mask in a scratch buffer, then
 * composited into each bitplane of the draw page according to its colour
 * (run075 frame 393 blit sequence; $C30466, $C304B2). */
#define POLY_MASK_PLANE    0xC456E2u /* long: row 0 of the one-plane mask buffer ($C305AA) */
#define MATRIX_TRANSFORM_ROTATION 0xC45B90u /* nine-word rotation built by $C2DEE0 */
#define MATRIX_TRANSFORM_PRODUCT 0xC45BA2u /* nine-long signed product workspace */
#define MATRIX_ANGLE_TABLE_FINE 0xC3DD92u /* signed angle lookup in $C2DEE0 */
#define MATRIX_ANGLE_TABLE_MID  ((uint8_t *)&native_game_image.matrix_angle_table_mid.at[0]) /* middle magnitude lookup */
#define MATRIX_ANGLE_TABLE_COARSE ((uint8_t *)&native_game_image.matrix_angle_table_coarse.at[0]) /* large magnitude lookup */
#define MATRIX_ROUTE_TABLE 0xC2DCC2u /* six-byte angle tuples selected by $C2DB18 */
#define MATRIX_ROUTE_SPECIAL_TABLE 0xC2DD04u /* alternate tuples for record class $30 */
#define MATRIX_ROUTE_SELECTOR 0xC457B1u /* signed byte selector for the default route */
#define PAGE_PLANE_TABLE   0xC456B6u /* long: address of the draw page's plane-pointer table */
#define PAGE_POINTER_TABLE 0xC456BAu /* long: address of the draw page's second table ($C2F558) */
#define DRAW_PAGE          0xC4566Cu /* word: nonzero when page 1 is the draw page */
#define PAGE0_PLANE_TABLE  0xC4566Eu /* long[4] per page, page 1 follows */
#define PAGE0_POINTER_TABLE ((uint8_t *)&native_game_image.page.c4.vars.at_C4568E) /* long[5] per page, page 1 follows */
#define POLY_PLANE_BITS    0xC45956u /* word: colour bits still to composite, one per plane */
#define POLY_MASK_END      0xC45960u /* long: last word of the mask buffer (descending blits) */
#define POLY_MASK_SOURCE   0xC45964u /* long: mask word the compositing blit starts from */
#define POLY_PLANE_OFFSET  0xC45968u /* long: byte offset of the same word within a plane */
#define POLY_BLIT_SIZE     0xC4596Eu /* word: BLTSIZE covering the polygon's bounding box */

/* ---- lines ($C2FA7E) -------------------------------------------------------- */
#define CURRENT_COLOUR     0xC45954u /* word: colour bits of the object being drawn */
#define CIRCLE_SPANS_PTR   0xC4FE1Cu /* long: work table of left/right extents by row */
#define PROJECTED_PAIR     0xC45958u /* two words: reflected screen position, or -1 */
#define DISPLAY_VERTEX_BASE ((uint8_t *)&native_game_image.page.c4.vars.u8390.display_vertex_base_byte) /* packed view-space triplets for display stream */
#define LINE_LAST_ROW      0xC45984u /* word: last row lines may reach */
#define LINE_PLANES        0xC456E7u /* byte: planes a line is drawn into (bit n: table entry 3-n) */
#define LINE_COLOUR        0xC456E8u /* word: line colour in the low byte; negative: CURRENT_COLOUR */

/* ---- trigonometry ---------------------------------------------------------- */
#define SINE_TABLE         0xC3E5E8u /* word[901]: sin(i/10 degree), 2.14 ($C2E6DA) */
#define MATRIX_DEPTH_SCALE_TABLE 0xC2DEC2u /* word scale table selected by $C2DD4E */

/* ---- sound ---------------------------------------------------------------- */
#define MASTER_VOLUME        ((uint8_t *)&native_game_image.page.c4.vars.uFF26.master_volume_word) /* long: 0-63, 16.16; limits every voice ($C501E0) */
#define MASTER_VOLUME_TARGET 0xC45668u /* long: level the master volume fades toward ($C24FE8) */
#define VOLUME_FADING        0xC457D7u /* byte: nonzero while the master volume fades */

/* ---- numerals ------------------------------------------------------------ */
#define DISPLAY_VALUE      0xC45B1Eu /* long: value to show ($C25A08) */
#define DISPLAY_VALUE_BCD  ((uint8_t *)&native_game_image.page.c4.vars.u5B22.s5B22.display_value_bcd_byte) /* long: the same as eight packed BCD digits */
#define POST_INPUT_RECORD_LIST 0xC4573Au /* long: signed-word-terminated 10-byte entries scanned by $C25070 */
#define POST_INPUT_HEADING_TEXT ((uint8_t *)&native_game_image.page.c4.vars.at_C40E7F) /* three output bytes from $C25070 (base $C40E6E + $11) */

/* ---- input ---------------------------------------------------------------- */
#define CIAA_PORT_COPY     0xC1839Au /* byte: last CIA-A port A; bit 6 = /FIR0 ($C1715C) */

/* ---- control records ------------------------------------------------------
 * Sixteen 512-byte records at $C46184, selected by index << 9 (memory map). */
#define SCENE_POINTER_TABLE 0xC22048u /* scene pointer triplets, $C22048-$C22C74 */
#define SCENE_POINTERS     0xC22188u /* long[5]: the scene's pointers, copied from that table */
#define SCENE_DISPATCH_ADMITTED 0xC458AAu /* signed byte: must exceed SCENE_DISPATCH_CREATED ($C28BC2) */
#define SCENE_DISPATCH_CREATED  0xC458A9u /* signed byte: incremented for created class-$10 records ($C28C4A) */
#define SCENE_DISPATCH_AUX      0xC458ABu /* byte: non-transient enemy aircraft expiries (C25B66); reset at C2872E, compared with mission quota by C0A364 */
#define SCENE_DISPATCH_GATE     0xC45782u /* word: cleared at scene dispatch entry ($C28734) */
#define SCENE_DISPATCH_LIMIT    0xC458A7u /* byte: maximum low-seven-bit stream selector ($C287A6) */
#define SCENE_DISPATCH_LIMIT_PREVIOUS 0xC458A8u /* byte: saved before scene initialization ($C0FAA4) */
#define SCENE_DISPATCH_TABLE    ((uint8_t *)&native_game_image.page.c2.vars.u97D2.scene_dispatch_table_byte) /* mode/variant stream-offset table ($C28760) */
#define SCENE_DISPATCH_VARIANT  0xC45B1Cu /* word: retained variant when SEQUENCE_FLAG is set ($C2877A) */
#define SCENE_DISPATCH_BITS     0xC45AF8u /* word: two small signed coordinate adjustments ($C28CAE) */
#define SCENE_DISPATCH_SHIFT_X  0xC45B18u /* word: first coordinate adjustment ($C28CA6/$C28CC6) */
#define SCENE_DISPATCH_SHIFT_Z  0xC45B1Au /* word: second coordinate adjustment ($C28CA8/$C28CEE) */
#define TEMPLATE_SELECTOR_X 0xC42290u /* signed-relative 128-word template directory ($C1C40C) */
#define TEMPLATE_SELECTOR_Y 0xC42390u
#define TEMPLATE_SELECTOR_Z 0xC42490u
#define TEMPLATE_GATES_X    0xC1929Cu /* 128 rows of four long bit words ($C1C40C) */
#define TEMPLATE_GATES_Y    0xC19A9Cu
#define TEMPLATE_GATES_Z    0xC1A29Cu
#define SCENE_POSE_TABLE   0xC42A02u /* 16-byte scene pose entries ($C093A2) */
#define SCENE_POSE_ENTRY   0xC45848u /* byte: which SCENE_POSE_TABLE entry the root takes */
#define GRID_ADJUST_WORDS  0xC1D7E2u /* 61 signed word pairs, $C1D7E2-$C1D8D5 ($C0941C) */
#define GRID_ADJUST_BYTES  0xC1D8D6u /* 129 signed byte pairs, $C1D8D6-$C1D9D7 ($C093E0) */
#define RECORDER_COUNT     0xC4592Cu /* word: cleared when the recorder is reset ($C09266) */
#define PLAYBACK_COUNT     0xC45930u /* word: cleared with it */
#define SCENE_ROOT_READY   0xC457A0u /* byte: cleared as the scene root is placed ($C092A0) */
#define VIEW_PARAMETER_TABLE 0xC295E0u /* word offsets to five-word view parameter sets ($C28800) */
#define CONTROL_RECORDS    0xC46184u
#define CONTROL_RECORD_BYTES 512
#define SELECTED_RECORD    0xC459C0u /* word: byte offset of the selected record, or -1 ($C230B0) */
#define SELECTION_ACTIVE   0xC45868u /* byte: cleared with the selection */
#define SELECTION_MARKER   0xC4593Au /* word: set to -1 with the selection */
#define SELECTION_MARKER_Y (SELECTION_MARKER + 2u) /* word: marker's second screen coordinate */
#define POSTFLIGHT_MARK    0xC4593Eu /* two words: postflight projected screen position */

/* ---- notifications ($C11B44) ----------------------------------------------- */
#define NOTIFY_COUNTDOWN   0xC45890u /* byte: 8..1 cadence counter */
#define NOTIFY_CODE        0xC4588Eu /* byte: code for this step ($86, $06, $04 or 0) */

/* ---- renderer spans ($C310E2) ----------------------------------------------- */
#define SPAN_ORIGIN        0xC45986u /* word: added to a span position (default $32) */

/* ---- screen frame lists ($C0DAA0) ------------------------------------------ */
#define FRAME_POINTS       0xC4B990u /* (x, y) word pairs, 8 bytes apart */

/* ---- view zoom (memory map) --------------------------------------------- */
#define ZOOM_SCALE         0xC45A42u /* word: $20 (wide) .. $80 */
#define ZOOM_FLAGS         0xC457DDu /* byte: bit 7 = zoom at $80 */
#define DISPLAY_UPDATE     0xC4583Du /* byte: display update request */

/* ---- misc ------------------------------------------------------------------ */
#define RECORD_RATE        0xC458BCu /* byte: 5, 3 or 1 from classify_record_rate ($C1C7F6) */
#define LIST_COUNT         0xC46182u /* word: entries in the list at LIST_BUFFER ($C25864) */
#define LIST_WRITE         0xC459CAu /* long: next free entry */
#define LIST_BUFFER        0xC4E2BCu
#define VOICE_TABLE        0xC4FE28u /* long[4]: voice record per channel ($C4FFB4) */

#define CURRENT_RECORD     0xC18210u /* long: address of the current control record (memory map) */

/* ---- post-input sequence (earlier port: post_input_followup) --------------- */
#define POST_INPUT_COUNTDOWN 0xC45AD6u /* word: negative once expired */
#define POST_INPUT_AUX       0xC45795u /* byte */
#define POST_INPUT_EVENT     0xC457AEu /* byte: event flag cleared on completion */
#define POSTFLIGHT_VECTOR_CURRENT  0xC45716u /* three longs: last postflight transformed record vector */
#define POSTFLIGHT_VECTOR_PREVIOUS 0xC45722u /* three longs: vector before POSTFLIGHT_VECTOR_CURRENT */
#define VIEWPORT_MODE        0xC458A0u /* byte: current viewport mode */
#define VIEWPORT_TARGET      0xC458A1u /* byte: mode being changed to */
#define STAGE_CALLBACK       0xC1820Cu /* long: routine run by the next update */

/* The routines stored in STAGE_CALLBACK are named in game/stage_routines.h. */

/* ---- rounded division ($C25980) ------------------------------------------ */
#define DIVIDE_NUMERATOR   0xC45ACCu /* long */
#define DIVIDE_DENOMINATOR 0xC45AD0u /* word */
#define DIVIDE_QUOTIENT    0xC45AD2u /* word: rounded to nearest, halves away from zero */

/* ---- cockpit display redraw requests (memory map) ------------------------- */
/* One byte per cockpit display (radar range, ECM, weapons, zoom, ...): set to
 * 3 when it must be redrawn. */
#define REDRAW_FIRST       0xC45836u
#define REDRAW_KEEP_STATE  0xC457C0u /* byte: nonzero keeps the two values below */
#define REDRAW_STATE_WORD  0xC458D8u /* word */
#define REDRAW_STATE_LONG  0xC45918u /* long */

/* ---- workspace records (earlier port: context_workspace_flags) ------------ */
#define WORKSPACE_RECORDS  0xC48184u /* sixteen 32-byte records */
#define WORKSPACE_RECORD_BYTES 32

/* ---- player view ---------------------------------------------------------- */
#define VIEW_RECORD        0xC458DEu /* word: offset of the viewed control record */
#define VIEW_MATRIX        0xC45C0Eu /* 3x3 2.14 heading matrix of the viewed record */
#define COMPASS_DEGREES    0xC459A0u /* word: heading in whole degrees */
#define COMPASS_TAPE       0xC458C4u /* word: compass tape position, 0-95 */

/* ---- depth sort ($C1E4A6) -------------------------------------------------- */
#define DEPTH_KEYS_SOURCE  0xC4E778u /* 22 words: keys of this frame, negative = unused */
#define DEPTH_KEYS         0xC4E7A4u /* working copy; values follow at +$2C */
#define DEPTH_VALUES       0xC4E7D0u
#define DEPTH_ORDER        0xC4E828u /* output: values, far to near */

#define SORT_LISTS_ON      0xC457A5u /* byte: sort the lists at SORT_LISTS */
#define SORT_LISTS         0xC459CEu /* 6 bytes each: long list of 24-byte entries, word count */
#define SORT_LIST_COUNT    0xC4585Cu /* byte: lists to sort */
#define SORT_LIST_NEXT     0xC4585Du /* byte: the next list, counting down */

/* ---- command and control state (observed leaf routines) ----------------- */
#define EVENT_FLAG_BYTE    0xC4599Au /* byte: bit 3 set by $C08394 */
#define COMMAND_WORD       0xC458C6u /* word: bit 3 cleared by $C08394 */
#define COMMAND_STATUS_BYTE 0xC4579Au /* byte: sign tested by $C0833E */
#define SECONDARY_REQUEST_FLAGS ((uint8_t *)&native_game_image.page.c4.vars.u6986.secondary_request_flags_byte) /* byte: bit 3 set by $C0833E */
#define SPACE_COMMAND_MODE 0xC461E7u /* byte: high nibble tested by $C0833E */
#define SPACE_COMMAND_LATCH 0xC457BAu /* byte: set by $C0833E */
#define FIRE_RECORD_PENDING 0xC457B7u /* byte: set by selected-fire record initializer ($C23752) */
#define RECORD_VIEW_FLAG    0xC4578Au /* byte: selected viewer +$16 bit 2 at $C24150 */
#define FIRE_ALERT_COUNTDOWN 0xC45797u /* byte: set to 8 for the viewed selected-fire record ($C237E8) */
#define MODE_TABLE_CHANGED  0xC457C5u /* byte: mode-table counter changed ($C23832/$C23852) */
#define MENU_TABLE_ACTION   0xC45792u /* byte consumed by C0FE36: 1 load, 2 clear */
#define MENU_TABLE_STATUS   0xC45928u /* word returned by the source volume-info check */
#define MODE_FILE_INFO_POINTER 0xC4FDC4u /* source C0EF08's allocated volume-info buffer */
#define MENU_AVAILABLE_CODES ((uint8_t *)&native_game_image.menu_available_codes.at[0]) /* word queue codes, advanced only for enabled modes */
#define MENU_FILE_READY     0xC08010u /* word gate checked before the source file open */
#define MENU_FILE_NAME      ((uint8_t *)&native_game_image.menu_file_name.at[0]) /* original filename passed to DOS Open */
#define MENU_TRANSITION_FLAG 0xC45857u /* byte set/cleared by alternate menu callbacks */
#define MENU_OUTCOME_CASE_TABLE 0xC10828u /* four original long keys followed by branch instructions */
#define MENU_RETURN_WORD    0xC4FDA2u /* word cleared by C10362's non-125 return path */
#define MENU_CONTEXT_FLAG 0xC4578Cu /* byte tested by C10DAE's bit-nine route */
#define MENU_CONTEXT_SAVED_SELECT ((uint8_t *)&native_game_image.page.c4.vars.at_C45834) /* byte restored into CONTEXT_SELECT by C10DAE */
#define MENU_TIME_REQUEST 0xC1AB84u /* timer request consumed by C16D04 */
#define MENU_TIME_PENDING 0xC45904u /* long: saved sample, then elapsed delta in C11A50 */
#define MENU_TIME_TOTAL 0xC45908u /* long: accumulated by C11A50 */
#define MENU_TIME_OPTIONAL 0xC4590Cu /* long: accumulated when nonzero */
#define MENU_TIME_SAVED 0xC45914u /* long: sample copied by C10CFE */
#define STORES_REDRAWS    0xC45843u /* byte: stores mark draw count ($C30A00) */
#define CONTROL_ACCUMULATOR_Y         0xC45778u /* word: cleared by $C1B602 */
#define CONTROL_ACCUMULATOR_COMPANION 0xC4577Cu /* word: cleared by $C1B602 */

/* ---- post-input sequence, continued --------------------------------------- */
#define CONTEXT_SELECT     0xC45785u /* byte: dispatcher context (memory map) */
#define CONTEXT_STARTED    0xC457B4u /* byte */
#define CONTEXT_STATE      0xC458AEu /* byte */
#define CONTEXT_GATE       0xC458ADu /* byte */
#define CONTEXT_PUBLISH_RETURN_MODE 0xC45833u /* byte: copied to CONTEXT_SELECT by C1BF1E */
#define CONTEXT_AUX        0xC45788u /* byte */

/* ---- misc ------------------------------------------------------------------ */
#define TABLE_CLEAR_MODE   0xC458A4u /* byte: set to 2 by clear_long_table */
#define LONG_TABLE         0xC45660u /* long: address of a 16-long table */

/* ---- random numbers ($C50AB4) --------------------------------------------- */
#define RANDOM_SEED        0xC07288u /* long: 31-bit shift register */

/* ---- voices, continued ---------------------------------------------------- */
#define VOICE_SLOTS        0xC4FE38u /* long[4]: the voice playing on each channel */

/* ---- readouts ($C2548A) ---------------------------------------------------- */
#define READOUT_SOURCE_VALID 0xC45AFAu /* long: negative until a first sample */
#define READOUT_DIVISOR    0xC45B0Au /* long */
#define READOUT_VALUE      0xC45AE6u /* word: 800000 / divisor, 9999 above $7FFF */
#define READOUT_MINIMUM    0xC45AE8u /* word */
#define READOUT_MAXIMUM    0xC458E0u /* word */
#define READOUT_SAMPLE     0xC45AF2u /* two longs, copied to READOUT_SOURCE_VALID.. */

/* ---- view panning ($C258C8) ---------------------------------------------- */
#define VIEW_PAN           0xC45A94u /* word: 1/80 degree, limited to 270..90 through 0 */
#define VIEW_ROTATE        0xC45A96u /* word: 1/80 degree, full circle */
#define STICK_Y            0xC4582Eu /* byte: joystick up $10, down $20 (pans the view) */
#define STICK_X            0xC45830u /* byte: joystick left $08, right $04 (rotates the view) */
#define PAUSE_A            0xC457ADu /* byte: nonzero blocks panning */

/* ---- mission objects ($C0840E) ------------------------------------------- */
#define MISSION_FLAGS_A    0xC4588Bu
#define MISSION_FLAGS_B    0xC4588Cu
#define MISSION_FLAGS_C    0xC4588Du
#define MISSION_COUNTER    0xC458C2u /* word */
#define MISSION_LEVEL_A    0xC4584Cu /* byte: reset to $10 */
#define MISSION_LEVEL_B    0xC4584Du /* byte: reset to $10 */

/* ---- message sequence (earlier port: message_sequence) -------------------- */
#define MESSAGE_QUEUE      ((uint8_t *)&native_game_image.page.c4.vars.u574A.s574A.message_queue_word) /* words: queued message codes */
#define MENU_SELECTOR_RECORDS ((uint8_t *)&native_game_image.page.c3.vars.at_C3ED0A) /* word tables selected by C24FA4 */
#define MENU_SELECTOR_DIRECTORY 0xC3EDE6u /* signed relative words in C24FA4 */
#define POSTFLIGHT_FAILURE_INPUT 0xC45849u /* byte: $10 selects queue code $62 ($C118A0) */
#define MESSAGE_TIMER      0xC4573Eu /* long */
#define MESSAGE_STATE_A    0xC457C6u /* byte */
#define MESSAGE_STATE_B    0xC457C3u /* byte */
#define MESSAGE_STATE_C    0xC457E0u /* byte */
#define MESSAGE_STATE_D    0xC45871u /* byte */

/* ---- misc lookups ---------------------------------------------------------- */
#define MODE_SELECT        0xC458A6u /* byte: $7E/$7F have no table entry */
#define MODE_TABLE         0xC1AB74u /* long: address of a table; bytes from +$12 */
#define STREAM_SKIP        0xC458DAu /* word: low 4 bits = 52-byte records to skip */
#define GRID_ORIGIN_X      0xC4594Cu /* word: low byte = grid column */
#define GRID_ORIGIN_Z      0xC4594Eu /* word: low byte = grid row */
#define DISPLAY_FORCE      0xC458DBu /* byte: bit 0 forces display updates */

/* ---- cockpit display script ------------------------------------------------ */
#define SCRIPT_RECORD      0xC459B6u /* word: offset of the record the script shows */
#define SCRIPT_COUNT       0xC45847u /* byte: bit 7 is a flag; bits 0-6 a repeat count */

/* ---- player record setup ($C09620) ------------------------------------------ */
#define PLAYER_FLAGS_A     0xC45899u
#define PLAYER_FLAGS_B     0xC4589Au
#define POSTFLIGHT_RESET_REMAINING 0xC45897u /* byte: decremented by $C11788; positive value repeats at $C11830 */
#define PLAYER_STATUS_D4   ((uint8_t *)&native_game_image.page.c4.vars.at_C458D4) /* word: bit 10 cleared by $C11788 */
#define PLAYER_FLAGS_C     0xC458B3u
#define PLAYER_FLAGS_D     0xC458B1u
#define PLAYER_FLAGS_E     0xC45889u
#define PLAYER_FLAGS_F     0xC4586Fu
#define PLAYER_FLAGS_G     0xC458B5u
#define PLAYER_LIMIT       0xC45B42u /* word: reset to $7FFF */
#define PLAYER_READY       0xC457D8u /* byte: set to 1 */
#define PLAYER_PHASE       0xC45798u /* byte: set to 4 when nonzero */
/* Complete postflight scheduler, C09E06-C0A42A. These are source roles;
 * SCHEDULE_TARGET aliases the mode-dependent MISSION_COUNTER word. */
#define SCHEDULE_STATUS     ((uint8_t *)&native_game_image.page.c4.vars.u58CC.s58CC.schedule_status) /* byte: bit 6 enables C09E06 mode dispatch */
#define SCHEDULE_BLOCKED    0xC45790u /* byte: active recorder blocks dispatch */
#define SCHEDULE_TARGET     0xC458C2u /* signed word: record offset in mode 6 */
#define SCHEDULE_SAVED_VIEW 0xC457BEu /* byte: saved VIEW_SIDE, bit 7 marks it taken */

/* ---- view octant ($C254E8; earlier port: angle_octant) ---------------------- */
#define VIEW_OCTANT        0xC45854u /* byte: 0-7, 45-degree sector of the view angle */
#define HEADING_ANGLE      0xC45A8Cu /* long: low word is the heading used outside contexts */

/* ---- paired records ($C231A2) ---------------------------------------------- */
#define PAIR_OVERRIDE      0xC457BCu /* byte: one-shot "ready" override, consumed */

/* ---- attitude term ($C148E2) ----------------------------------------------- */
#define REFERENCE_18       0xC456FAu /* long: compared with record field +$18 */

/* ---- cockpit slide animation ($C2559A) ------------------------------------ */
#define SLIDE_ANIMATION    0xC457C0u /* byte: 1-based animation number, 0 = none (also REDRAW_KEEP_STATE) */
#define SLIDE_STEP         0xC4588Fu /* byte: current step */
#define COCKPIT_FLAGS      ((uint8_t *)&native_game_image.page.c4.vars.u58CC.s58CC.cockpit_flags_byte) /* word: bit 0 posted message held, 2 keep message, 7 threat message, 10 slide animation started */
#define SLIDE_TABLE        0xC25572u /* per animation: long -> step count byte, long -> offsets */

/* ---- position history ($C2651E) ------------------------------------------ */
#define HISTORY_RECORD     0xC4FDD2u /* word: record offset the history follows */
#define HISTORY_COUNT      0xC4FDD0u /* byte: 0-6 entries filled */
#define HISTORY_NEXT       0xC4FDD1u /* byte: 0-5 next slot */
#define HISTORY_SLOTS      ((uint8_t *)&native_game_image.page.c4.vars.at_C4FDD4) /* 12-byte slots: record +$14, +$18, +$1C */

/* ---- square root ($C2564E) ------------------------------------------------ */
#define SQRT_INPUT         0xC45B64u /* long */
#define SQRT_RESULT        0xC45B68u /* word */

/* ---- cell occupancy ($C1D520) --------------------------------------------- */
#define CELL_CHECKS        0xC45864u /* byte: nonzero enables the cell check */
#define CELL_TIMER         0xC45AD4u /* word: set to $50 by the check */

/* ---- record position accumulation ($C1D0B6) ------------------------------- */
#define POSITION_BIAS      0xC45A66u /* long: added to +$18 before scaling */
#define POSITION_LEVEL     0xC45B3Cu /* long: (+$18 + POSITION_BIAS) >> shift */
#define POSITION_VALID     0xC458BBu /* byte: set to 1 */

/* ---- record update tables ($C26428) --------------------------------------- */
#define RECORD_UPDATES_ON  0xC45784u /* byte */
#define TABLE_78_LIMIT     ((uint8_t *)&native_game_image.page.c2.vars.at_C263DC) /* word[31]: by |+$6C| >> 7 */
#define TABLE_76_TARGET    ((uint8_t *)&native_game_image.page.c2.vars.at_C2639C) /* word[31]: by |+$6E| >> 7 */

/* ---- small text ($C32794) -------------------------------------------------- */
#define SMALL_GLYPHS       0xC3D790u /* word offsets from here, per character from ' ' */
#define ERROR_CODE         0xC4599Eu /* word: set to $46 on a misaligned glyph */
#define TEXT_ALWAYS        0xC45793u /* byte: draw text even while a context runs */

/* ---- sounds ($C17B2C, $C1803C) ------------------------------------------- */
#define SOUND_VOICES       0xC0A438u /* long[]: voice record of each sound */
#define SOUND_FLAGS        0xC45B5Bu /* byte: enables: bit 1 engine, 2 alert tone, 4 noise, 6 scripted */
#define SOUND_ALERT        5         /* the alert tone's sound number */

/* ---- joystick ($C16F1C) --------------------------------------------------- */
#define STICK_RAW          0xC45950u /* word: last JOY1DAT */
#define STICK_Y_HELD       0xC45831u /* byte: an up/down direction is latched */
#define STICK_X_HELD       0xC45832u /* byte: a left/right direction is latched */
#define PLAYER_STICK       0xC461E9u /* byte: player record +$65; bits 4-5 Y, 2-3 X, while paused */

/* ---- matrices ($C2E5AC) ------------------------------------------------- */
#define MATRIX_ROW_SCALES  0xC45A3Eu /* word[3]: per-row scale, 8 fraction bits */

/* ---- attitude ($C122A2) ---------------------------------------------------- */
#define ATTITUDE_A         0xC45A88u /* long: angle, 1/80 degree (>> 3 = tenths) */
#define ATTITUDE_B         0xC45A90u /* long: angle, 1/80 degree */
#define ATTITUDE_LATCH     0xC45786u /* byte: set while angle A is in (60, 315) degrees */
#define ATTITUDE_NEAR      0xC4586Cu /* byte: 1 while angle A is in (45, 320) degrees */
#define ATTITUDE_BAND      0xC4586Bu /* byte: 0-3 by how far angle A is from level */
#define UPDATE_MASK        0xC45858u /* byte: bits $0B set when the latch changes */
#define STATUS_CA          0xC458CAu /* word: bit 1 = exactly one angle past 90 degrees */

/* ---- interrupt server ($C06132) ------------------------------------------ */
#define SERVER_COUNT       0x20      /* word in the server's data: calls so far */

/* ---- clipping and view transform ($C2EA5A, $C1F2EE) --------------------- */
#define CLIP_POINT         0xC45AC6u /* word[3]: where a segment met a side plane */
#define CAMERA_MATRIX      0xC45C20u /* word[9]: camera rotation, 8 fraction bits ($C1F2EE) */

/* ---- magnitude ($C1D974) ------------------------------------------------- */
#define MAGNITUDE_TABLE    0xC1D9D8u /* word[]: sqrt(1 + (i/256)^2), 2.14 */
#define MAGNITUDE          0xC45B40u /* word: the last magnitude3 result */

/* ---- sound programs ($C17EF2, $C18096) ---------------------------------- */
#define PROGRAM_4_VALUES       0xC50B7Cu /* long[]: sound 4 program values, 8 bytes apart */
#define SCRIPTED_SOUND_PROGRAM 0xC50C00u /* sound 11's voice program */

/* ---- world transforms and slots ($C091E0, $C265E8, $C25754) ------------- */
#define RECORD_POSITION    0x14      /* long[3] in a control record: world x, y, z */
#define RECORD_INVERSE     0x92      /* word[9] in a control record: inverse orientation */
#define OBSERVER           0xC45C32u /* observer; long[3] position at +$0C */
#define SLOT_TABLE         0xC45C72u /* 20 slots of 64 bytes */
#define SLOT_COUNT         20
#define SLOT_SIZE          64
#define WORKSPACES         0xC48390u /* renderer workspaces, offset by stream words */
#define NORMALIZED         0xC45A4Cu /* word[3]: normalize_vector's result */

/* ---- renderer buffers, sound mute, point list ($C2FD22, $C3316A, $C25876) */
#define RENDER_BUFFERS_A   0xC456BEu /* long[5]: work buffers, the fifth optional */
#define RENDER_BUFFERS_B   0xC456D2u /* long[5]: work buffers */
#define RENDER_BUFFER_LONGS 2000     /* longs in each */
#define FIFTH_BUFFER_USED  0xC457D6u /* byte: clear the fifth A buffer too */
#define TONE_MUTE          0xC4588Au /* byte: > 0 suppresses tones ($C3316A) */
#define LIST_MATRIX        0xC45BFCu /* word[9]: rotation for list points, 8 fraction bits */

/* ---- target point, record range, lane blit ($C1C2C8, $C24568, $C304FA) -- */
#define TARGET_ENABLED     0xC457ACu /* byte: compute TARGET_POINT */
#define TARGET_POINT       0xC45A62u /* long[3]: $C1C2C8's point */
#define POLY_MAX_Y         0xC45982u /* word: polygon bounds, bottom row ($C301F6) */
#define POLY_MIN_X         0xC4597Cu /* word: left column less one */
#define LANE_PATTERN       0x12ADCu  /* Chip RAM pattern the lane blit reads through C */

/* ---- projection seed, post-input expiry, condition tables ---------------- */
#define POST_INPUT_EXPIRED 0xC457A1u /* byte: set once POST_INPUT_COUNTDOWN runs out */
#define PROJECTION_ORIGIN  0xC45A7Cu /* long[3]: where the projection is seen from */
#define PROJECTION_WORDS   0xC45A72u /* word[3]: TARGET_POINT >> 8 */
#define PROJECTION_Y       0xC45A78u /* long: its y */
#define CONDITION_KEY_A    0xC45948u /* word: first key of the condition tables */
#define CONDITION_KEY_B    0xC4594Au /* word: second key */
#define CONDITION_VALUE    0xC45A78u /* long: compared (negated) with the thresholds */
#define CONDITION_BYTE_A   0xC45850u /* byte: matched against the first byte list */
#define CONDITION_BYTE_B   0xC45854u /* byte: matched against the second */

/* ---- key queue, component bound ($C1BA86, $C1FC42) ----------------------- */
#define VIEW_MODE          0xC457A7u /* byte: selects LINE_LAST_ROW */
#define KEY_TAKEN          0xC457A3u /* byte: a key was queued this update */
#define KEY_RAW            0xC457E1u /* byte[10]: raw key codes */
#define KEY_TRANSLATED     0xC457EBu /* byte[]: translated keys */
#define KEY_WRITE          0xC457F7u /* byte: next KEY_RAW slot */
#define KEY_TRANSLATED_WRITE 0xC457F6u /* byte: KEY_TRANSLATED slot */
#define KEY_COUNT          0xC457F9u /* byte: keys queued */
#define KEY_TABLE          0xC331CEu /* byte[128]: raw key -> translated */
#define KEY_STATE          0xC45878u /* byte[3]: cleared after a key */
#define BOUND_RECORD       0xC45A32u /* long: record whose component is tested */
#define BOUND_SHIFT        0xC45AB8u /* word: shift for the bound offsets */
#define BOUND_OFFSET_X     0xC45B2Au /* word */
#define BOUND_OFFSET_Z     0xC45B2Eu /* word */

/* ---- date line ($C24E2C) --------------------------------------------------- */
#define DATE_LINE          ((uint8_t *)&native_game_image.date_line.at[0]) /* text: the month name (reversed) and day */
#define MONTH_NAMES        ((uint8_t *)&native_game_image.month_names.at[0]) /* char[4][9] */

/* ---- conditions and selection ($C09A78, $C09A98, $C12242) --------------- */
#define CONDITIONS_A       ((uint8_t *)&native_game_image.conditions_a.at[0]) /* condition table for CONDITION_MET_A */
#define CONDITIONS_B       ((uint8_t *)&native_game_image.conditions_b.at[0]) /* condition table for CONDITION_MET_B */
#define CONDITION_MET_A    0xC4589Bu /* byte: 1 when CONDITIONS_A matches */
#define CONDITION_MET_B    0xC4589Cu /* byte */
#define TARGET_RECORD      0xC458DCu /* word: index of the targeted record, 0 = none */
#define SPAN_ORIGIN_Y      0xC45988u /* word */

/* ---- level lists ($C1D5D8) ------------------------------------------------ */
#define LIST_END           0xC45A2Eu /* long: end of the level list being scanned */

/* ---- pixel plots ($C2F5F4, $C2F60A, $C2F66E) ------------------------------ */
#define POINT_XOR_PLANES   0xC456EBu /* byte: planes toggled instead of drawn (LINE_COLOUR >= 0) */
#define PIXEL_MASKS        0xC2F766u /* word[16]: one pixel at x & 15 */
#define PAIR_MASKS         ((uint8_t *)&native_game_image.pair_masks.at[0]) /* word[16]: two pixels ending at x & 15 */
#define PLOT_ROWS_1        0xC2F786u /* long[16]: per-colour one-row writers */
#define PLOT_ROWS_2        0xC2F7E6u /* long[16]: per-colour two-row writers */

/* ---- polygon preparation ($C301F6) --------------------------------------- */
#define POLY_MAX_X         0xC4597Eu /* word: polygon bounds, right column */
#define POLY_MIN_Y         0xC45980u /* word: polygon bounds, top row */
#define POLY_VERTICES      0xC4B390u /* word count, then (x, y) word pairs */
#define POLY_EDGES_LEFT    0xC45970u /* word: edge counter */
#define LINE_STYLE         0xC456E6u /* long: $C456E6-$C456E9 (planes, colour) */
#define KEEP_LINE_STYLE    0xC457A2u /* byte: thin polygons keep the line style */

/* ---- polygon submission ($C2FF48) ----------------------------------------- */
#define POLY_COMPLEMENT    0xC456EAu /* word: bit n complements plane entry 3 - n (with LINE_COLOUR) */
#define POLY_MASK_BLIT     0xC456ECu /* word: nonzero: blit the mask between planes instead */

/* ---- polygon clipping ($C2469E) -------------------------------------------- */
#define CLIP_FLAGS         0xC4E874u /* byte[4] started, byte[4] passed, per stage */
#define CLIP_SCRATCH       0xC4E910u /* word[3]: the vertex passed between stages */
#define CLIP_STATES        0xC4E91Au /* per stage ($10 apart): previous, first vertex */
#define CLIP_OUTPUT        0xC4B990u /* word[3] vertices after clipping */

#define CLIP_INPUT         0xC4BF90u /* word shift, word count, then word[3] vertices */
#define CLIP_ERRORS        0xC458ECu /* word: polygons dropped for a degenerate closing edge */
#define GAUGE_SOURCE       0xC458F6u /* word: bits 10-14 are the gauge bar's level */
#define GAUGE_REFRESH      0xC45837u /* byte: positive redraws the gauge bar */
#define GAUGE_SHOWN        0xC459A4u /* word: the gauge level last kept */
#define MESSAGE_TABLE      0xC3D0A0u /* 28-byte cockpit messages: flags (kind bits 6-7, time bits 0-5), 26 characters, sound */
#define MESSAGE_CODE       0xC45AE0u /* word: message wanted; low byte = entry, bit 15 flashes, 14 times out, 12 flashes slowly */
#define MESSAGE_LOADED     0xC45AE2u /* word: the code whose entry is loaded */
#define MESSAGE_SHOWN      0xC45ADEu /* word: entry shown this step (flashing alternates it) */
#define MESSAGE_FLAGS      0xC45862u /* byte: the loaded entry's flags; its kind bits after each update */
#define MESSAGE_SOUND      0xC45863u /* byte: the loaded entry's sound byte */
#define MESSAGE_TIME       0xC45893u /* byte: the loaded entry's time (flag bits 0-5) */
#define MESSAGE_COUNTDOWN  0xC45892u /* byte: steps left to show or flash */
#define MESSAGE_KIND       0xC45860u /* byte: kind bits last shown */
#define MESSAGE_REDRAWS    0xC45861u /* byte: redraw passes for a new kind */
#define MESSAGE_STATE      0xC458CEu /* word: bit 13 timing started, bit 5 flash in its second phase */
#define POSTED_FLAGS       0xC458D6u /* word: bit 5 a message was posted with its own time */
#define POSTED_TIME        0xC45B74u /* byte: that message's time */
#define CRASH_FLAGS        0xC458C8u /* word: bit 15 crash imminent */
#define WARNING_CAUSES     0xC45B50u /* long: low byte bit 0 low fuel, 1 fuel critical, 6 fuel exhausted, 7 stall */
#define EVENT_BITS         0xC45B54u /* long: event bits; low byte bit 2 message sound, bit 3 its flash-off sound */
#define THREAT_EVENTS      0xC4586Eu /* byte: bit 1 friendly near, 2 enemy near, 3 cruise, 4 IR, 5 radar missile */
#define ARCTAN_TABLE       0xC3DB00u /* word[257]: atan(i / 256) in tenths of a degree */
#define TRACKED_PITCH      0xC45AC0u /* word: track_direction's elevation angle */
#define TRACKED_HEADING    0xC45AC2u /* word: track_direction's azimuth angle */
#define TRACK_STARTED      0xC457A6u /* byte: set once tracking has snapped to a direction */
#define CONTEXT_RECORD     0xC459C2u /* word: offset of the record a context view may follow */
#define CONTEXT_SMOOTH     0xC457B5u /* byte: nonzero turns a context view gradually */
#define TRACKED_VIEW       0xC45A60u /* word: VIEW_RECORD | VIEW_SIDE last aimed at */
#define VIEW_SIDE          0xC458B2u /* byte: or'ed into the tracked view identity */
#define VIEW_ANGLE_MATRIX  0xC45BD8u /* word[9]: pan and rotate matrix, rows scaled, 8 fraction bits */

/* ---- post-input stage sequence: STAGE_CALLBACK targets ------------------- */
#define CONTEXT_REQUEST    0xC458ACu /* byte: a context run was asked for (negative: cancelled) */
#define SEQUENCE_PHASE     0xC4582Au /* byte: $FF, 1, 2 or 3 */
#define SEQUENCE_FLAG      0xC4582Bu /* byte */
#define SEQUENCE_STEP      0xC4582Cu /* byte: set to 4 with phase 3 */
#define PHASE_WORD         0xC458C0u /* word: cleared with phase 3 */
#define FIRE_STATE         0xC458B0u /* byte */

#define ATTEMPTS_LEFT      0xC45898u /* byte: decremented by the outcome stage; negative ends it */
#define STREAM_MODE        0xC459B4u /* word: $57 skips a word in the face stream */
/* $C1342C also reads this word as the current matrix-side record index. */
#define MATRIX_SIDE_RECORD STREAM_MODE
#define MATRIX_SIDE_ZERO_TARGETS 0xC3D690u /* word lanes selected by $C1342C */
#define MATRIX_SIDE_ALT_TARGETS  0xC3D70Cu /* alternate word lanes ($C1342C) */
#define MATRIX_SIDE_METRIC       0xC461F6u /* long: thresholded by $C1342C */
#define MATRIX_SIDE_STATUS       0xC45B53u /* byte: $C1342C state bits */
#define MATRIX_SIDE_EVENT_STATUS 0xC45B57u /* byte: $C1342C bit 5 */
#define MATRIX_SIDE_RESPONSE     0xC458F0u /* word: $C1342C changes negative to 2 */
#define MATRIX_SIDE_TARGET_X     0xC45B5Eu /* word: first table target */
#define MATRIX_SIDE_TARGET_Y     0xC45B60u /* word: second table target */
#define MATRIX_SIDE_TARGET_Z     0xC45B62u /* word: third table target */

/* ---- flight input recorder ($C25A6A) -------------------------------------- */
#define RECORDER_ON        0xC45790u /* byte */
#define RECORDER_MODE      0xC4584Bu /* byte: 0 records, 1 plays back, 4 full */
#define RECORDER_START     0xC4FDA4u /* long: stick byte buffer */
#define RECORDER_SIZE      0xC4FDA8u /* long */
#define RECORDER_CURSOR    0xC4FDACu /* long */
#define RECORDER_WORDS     0xC4FDB0u /* long: word pair buffer */
#define RECORDER_WORD_CURSOR 0xC4FDB4u /* long */
#define PLAYBACK_WORDS     0xC4FDB8u /* long: word pair being played back */
#define PLAYBACK_BYTES     0xC4FDBCu /* long: stick byte being played back */
#define RECORD_WORD_A      0xC45996u /* word: accumulated since the last pass */
#define RECORD_WORD_B      0xC45998u /* word */
#define FUNCTION_KEY_LEVEL 0xC45870u /* byte: F1-F9 $0C..$6C, F10 $79 */
#define CHOSEN_RECORD      0xC459B6u /* word: offset of a chosen control record */
#define VIEW_DEPTH         0xC45AB6u /* word: the last view-rotated point's depth (row 3) */
#define SEGMENT_POINTS     0xC4C592u /* word[6]: two view-space points of a segment */
#define ALIGNMENT_NEAR     0xC208D4u /* word[12] in code: alignment thresholds by range, low */
#define ALIGNMENT_FAR      0xC208ECu /* word[12]: the same, high */
#define SYMBOL_SMALL       ((uint8_t *)&native_game_image.symbol_small.at[0]) /* dx, dy byte pairs ending 0, 0 */
#define SYMBOL_LARGE       ((uint8_t *)&native_game_image.symbol_large.at[0])
#define ALERT_VOICE        0xC0A44Cu /* long: voice parameters for the chosen-record alert, or 0 */
#define MODE_MESSAGES_OFF  0xC45796u /* byte: skips the mode messages once (cleared after) */
#define EXPECTED_CODE      0xC457CBu /* byte[]: the code to type; a byte <= 0 ends it */
#define EXPECTED_LENGTH    0xC1AB82u /* word: its length less 2 */
#define CORNER_RECORDS     0xC4B390u /* 16-byte records: x, y, z words, ..., +$E word */
#define DISPLAY_CANDIDATE_INPUTS 0xC0D720u /* four source word pairs ($C0D752) */
#define DISPLAY_CANDIDATE_MATRIX 0xC45BD8u /* 3x3 word matrix for $C0D752 */
#define DISPLAY_CANDIDATE_MATRIX_WIDE 0xC45BEAu /* alternate matrix for $C0D74A */
#define DISPLAY_SELECTION_THRESHOLD 0xC45A92u /* branch-five selector limit ($C0D9B2) */
#define DISPLAY_MODE_ZERO_THRESHOLD 0xC45A8Au /* fallback limit in mode zero ($C0DA5A) */
#define DISPLAY_SELECTION_WORD_A 0xC456E6u /* success return of $C0DA70 */
#define DISPLAY_SELECTION_WORD_B 0xC456E8u
#define DISPLAY_SELECTION_LONG   0xC456EAu
#define DISPLAY_SELECTION_FLAG   0xC4589Eu
#define DISPLAY_SECONDARY_RECORD 0xC4B432u /* selected wide record copy ($C2FF2E) */
#define ACTIVE_PLANE_BUSY_1 0xC4591Cu /* long: first counted busy wait ($C2FE0A) */
#define ACTIVE_PLANE_BUSY_2 0xC45920u /* long: second counted busy wait ($C2FE60) */
#define ACTIVE_PLANE_BUSY_3 0xC45924u /* long: third counted busy wait ($C2FEAA) */
#define CROSSING_COUNTS    ((uint8_t *)&native_game_image.page.c4.vars.uE854.crossing_counts_word) /* word[4]: crossings through y = z, x = z, y = -z, x = -z */
#define CROSSING_LAST      0xC4E85Cu /* word[4]: the corner of each plane's last crossing */
#define CORNER_SCREEN      0xC4B990u /* word[2] per corner: its edge's entry point on screen */

/* ---- cockpit readouts ($C31A64-$C32260) ----------------------------------- */
#define TEXT_LINE          0xC457FAu /* bytes: a readout's characters, built for the text plotters */
#define SCALE_REDRAWS      0xC4583Bu /* byte: passes left to redraw the scale readout */
#define ZOOM_READOUT_FLAGS 0xC45884u /* byte: bit 0 clears the zoom readout instead */
#define CONTEXT_READOUTS   0xC457D9u /* byte: with COCKPIT_FLAGS bit 6, readouts are drawn in a context */
#define FIXED_READOUTS     0xC457A4u /* byte: nonzero holds the position readouts and shows FIXED_ALTITUDE */
#define FIXED_ALTITUDE     0xC4565Cu /* long: the altitude shown while FIXED_READOUTS is set */
#define SPEED_SHOWN        0xC458F8u /* word: the speed readout's cache (bit 15 drawn) */
#define ALTITUDE_SHOWN     0xC45900u /* long: the altitude readout's cache (bit 31 drawn) */
#define BYTE_2B_SHOWN      0xC458FCu /* word: the record +$2B readout's cache */
#define GRID_Z_SHOWN       0xC4595Cu /* word: the grid row readout's value */
#define GRID_Z_REDRAWS     0xC45839u /* byte: passes left to redraw it */
#define GRID_X_SHOWN       0xC4595Eu /* word: the grid column readout's value */
#define GRID_X_REDRAWS     0xC4583Au /* byte: passes left to redraw it */
#define WEAPON_REDRAWS     0xC45844u /* byte: passes left to redraw the weapon status */
#define BAR_REDRAWS_A      0xC4583Eu /* byte: passes left to redraw the $C30B5C marker line */
#define BAR_REDRAWS_B      0xC4583Fu /* byte: ... its first bar (record word 0 bit 11) */
#define BAR_REDRAWS_C      0xC45840u /* byte: ... its second bar (PLAYER_FLAGS_G) */
#define BAR_REDRAWS_E      0xC45842u /* byte: ... its third bar, flashing with BAR_E_FLAG */
#define BAR_E_FLAG         0xC457ABu /* byte */
#define BAR_REDRAWS_D      0xC45845u /* byte: passes left to redraw the $C30D34 image */
#define BAR_REDRAWS_F      0xC45846u /* byte: positive sets the $C30D34 bar (with DISPLAY_FORCE bit 1) */
#define TAPE_SHOWN         0xC459A2u /* word: the compass tape's cache (bit 15 drawn) */
#define HUD_CENTRE_X       0xC4598Cu /* word: the HUD's centre column */
#define HUD_LINE_INDEX     0xC459AAu /* word: 4 x the HUD frame line being drawn */
#define TARGET_MARK        0xC45936u /* word x, y: the target's screen position (x -1 none) */
#define SEEKER_MARK        0xC45942u /* word x, y: the seeker mark, slewing toward TARGET_MARK */
#define SHOOT_CUE          0xC458B4u /* byte: 1 target in reach, 2 in reach and closing fast; the cue shows while set */
#define RANGE_RATE         0xC45B46u /* word: the change in the target's range (record +$4A) */
#define POSTFLIGHT_RANGE_LAST 0xC45B44u /* word: previous record +$4A used by the postflight rate */
#define POSTFLIGHT_BCD_TICK  0xC45B26u /* long: postflight tape's BCD tick scratch */
#define POSTFLIGHT_BCD_STEP  0xC45B2Au /* three BCD bytes: postflight tape tick increment */
#define MESSAGE_LINE       0xC4580Au /* 26 characters: the message line as drawn */
#define MESSAGE_DRAWN      0xC45AE4u /* word: the MESSAGE_TABLE entry last copied to MESSAGE_LINE */
#define INFO_DELAY         0xC45887u /* byte: passes before the target info takes the line */
#define INFO_REQUEST       0xC45886u /* byte: negative asks for the next info page, bit 0 the same page */
#define INFO_REDRAWS       0xC4583Cu /* byte: passes left to redraw the message line */
#define INFO_PAGE          0xC459C4u /* word: 1 altitude, 2 heading, 3 speed of the selected record (bit 15 new); 0 or -1 none */
#define SHADOW_OFFSET_X    0xC45B30u /* long: added (scaled) to a shadow's x */
#define SHADOW_OFFSET_Z    0xC45B38u /* long: added (scaled) to a shadow's z */
#define BOUND_MATRIX       0xC45BC6u /* word[9]: the bound record's own rotation (8 fraction bits) */
#define SHADOW_OFFSET_Y    0xC45B34u /* long */
#define LOAD_TRIM          0xC45946u /* word: added to the load readout when beyond +-1 */


/* ---- selector-origin producer and internal candidate policy (C29042) ----
 * Byte-exact source: the terrain-origin ASM modules in source_amiga/observed/.
 * Triples are selector inputs; physical-coordinate meanings stay unassigned. */
#define ORIGIN_ENABLE               0xC45785u
#define ORIGIN_GATE_B               0xC457B5u
#define ORIGIN_GATE_A               0xC457AEu
#define ORIGIN_GATE_MODE            0xC457ADu
#define ORIGIN_DETAIL_MODE          0xC458AEu
#define ORIGIN_DETAIL_INDEX         0xC458B2u
#define ORIGIN_RECORD_OFFSET        0xC458DEu
#define ORIGIN_ANGLE_HISTORY        0xC4592Au
#define ORIGIN_CANDIDATE_TRIPLE     0xC45C56u
#define SELECTOR_ORIGIN             0xC45C3Eu
#define SELECTOR_ORIGIN_MIDDLE      ((uint8_t *)&native_game_image.selector_origin_middle.at[0])
#define SELECTOR_ORIGIN_THIRD       ((uint8_t *)&native_game_image.selector_origin_third.at[0])
#define ORIGIN_NEGATED_COMPANION    0xC45C32u
#define ORIGIN_SMOOTHED_DELTA       0xC45C4Au
#define ORIGIN_AUXILIARY_DELTA      0xC45C4Eu
#define ORIGIN_ADJUSTMENT_MODE      0xC457B6u
#define ORIGIN_THRESHOLD_FLAG       0xC457B4u
#define ORIGIN_AUXILIARY_FLAG       0xC458AFu
#define ORIGIN_VARIANT_SELECTOR     0xC45848u
#define ORIGIN_DETAIL_COUNTER       0xC458A5u
#define ORIGIN_STATUS_WORD          0xC458C6u
#define ORIGIN_RECORD_LIST          0xC4573Au
#define ORIGIN_SELECTED_OFFSET      0xC459BAu
#define ORIGIN_FALLBACK_WORD        0xC4599Eu
#define ORIGIN_MODE_TABLE           0xC28F2Cu
#define ORIGIN_MATRIX_TABLE         0xC28F50u
#define ORIGIN_MATRIX_CLASS_11      0xC28F8Cu
#define ORIGIN_MATRIX_CLASS_14      0xC28FC8u
#define ORIGIN_MATRIX_CLASS_30      ((uint8_t *)&native_game_image.page.c2.vars.at_C29004)
#define ORIGIN_ROOT_PRESET          0xC46198u
#define ORIGIN_ALTERNATE_PRESET     ((uint8_t *)&native_game_image.page.c4.vars.at_C46998)

/* ---- complete update owner and pending input (C0EFD4/C0F3C4) ------------ */
#define UPDATE_ACTIVE              POST_INPUT_AUX
#define UPDATE_STAGE_MARKER        CELL_TIMER
#define UPDATE_TICK                STREAM_SKIP
#define UPDATE_ACTIVITY            GAUGE_REFRESH
#define UPDATE_HUD_MODE            REDRAW_FIRST
#define UPDATE_MAP_OVERRIDE        0xC457B0u
#define UPDATE_MAP_FLAGS           0xC4589Bu
#define UPDATE_TAIL_CONDITION      0xC457B2u
#define UPDATE_DISPLAY_FLAGS       0xC458D2u
#define INPUT_STATE_WORD           0xC4577Eu
#define INPUT_STATE_MIRROR         0xC45780u
#define PENDING_COMMAND_WORD_A     0xC4599Au
#define PENDING_COMMAND_WORD_B     0xC4599Cu

/* Complete event-source and button owners (C16EAE/C16BF2/C16C56/C13D34). */
#define EXTERNAL_INPUT_HANDLE          0xC1ABECu
#define EXTERNAL_INPUT_DESCRIPTOR      0xC1ABCAu
#define EXTERNAL_INPUT_RELEASE_HANDLE  0xC1ABCEu
#define EXTERNAL_INPUT_LATCH           0xC4582Du
#define KEYBOARD_INPUT_HANDLE          0xC0815Cu
#define KEYBOARD_INPUT_DESCRIPTOR      0xC1ABACu
#define KEYBOARD_RELEASE_HANDLE        0xC08134u
#define RAW_KEY_LATCH                  0xC08182u
#define RAW_KEY_WORD                   0xC1ABC8u
#define BUTTON_COMMAND_FLAGS          0xC46186u
#define BUTTON_COMMAND_LEVEL          0xC461AFu

/* C1AD74 dispatch policy; these names describe the proven gate mechanics. */
#define COMMAND_EVENT_COUNTER         0xC457D5u
#define COMMAND_RETURN_STATE          0xC457D3u
#define COMMAND_ENABLE_GATE           0xC45791u
#define COMMAND_MODE_GATE             0xC45787u
#define COMMAND_BLOCK_FLAGS           0xC46200u

/* Shared flight actions (C1B126-C1C23C). */
#define COMMAND_NEXT_TARGET_FLAG      0xC457B9u
#define COMMAND_TRIM_INPUT            0xC4582Fu
#define COMMAND_FLARE_TIMER           0xC4584Fu
#define COMMAND_CHAFF_TIMER           0xC4584Eu
#define COMMAND_WEAPON_MODE_REDRAWS   0xC45843u
#define COMMAND_GEAR_GATE             0xC45B58u
#define COMMAND_GEAR_MESSAGE          0xC45885u
#define COMMAND_SPAWN_GATE            0xC458C2u
#define COMMAND_WEAPON_PAUSE          0xC4579Au

#endif
