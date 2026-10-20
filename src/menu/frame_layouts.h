#ifndef FA18_MENU_FRAME_LAYOUTS_H
#define FA18_MENU_FRAME_LAYOUTS_H

/* Stack-frame layouts of the original routines in menu/: arguments above the frame pointer, locals below it. */

#include "game/record.h"

/* The stack frame check_volume works in (menu/postflight_file_callers.c):
 * arguments above the frame base, locals below it. */
typedef struct GAME_PACKED CheckVolumeFrame {
    uint32_t l04; /* +00 */
} CheckVolumeFrame;
GAME_RECORD_SIZE(CheckVolumeFrame, 0x04);
/* The base address points 0x4 bytes into CheckVolumeFrame: locals lie below it. */
GAME_FIELD_AT(CheckVolumeFrame, l04, l04, 0x00);

/* The stack frame format_postflight_hex_frame works in
 * (menu/postflight_file_callers.c): arguments above the frame base, locals
 * below it. */
typedef struct GAME_PACKED FormatPostflightHexFrameFrame {
    uint8_t l02; /* +00 */
    uint8_t unknown_01[9];
    uint32_t f08; /* +0A */
    uint8_t unknown_0E[7];
    uint8_t f13; /* +15 */
} FormatPostflightHexFrameFrame;
GAME_RECORD_SIZE(FormatPostflightHexFrameFrame, 0x16);
/* The base address points 0x2 bytes into FormatPostflightHexFrameFrame: locals lie below it. */
GAME_FIELD_AT(FormatPostflightHexFrameFrame, l02, l02, 0x00);
GAME_FIELD_AT(FormatPostflightHexFrameFrame, f08, f08, 0x0A);
GAME_FIELD_AT(FormatPostflightHexFrameFrame, f13, f13, 0x15);

/* The stack frame read_postflight_mode_file works in
 * (menu/postflight_file_callers.c): arguments above the frame base, locals
 * below it. */
typedef struct GAME_PACKED ReadPostflightModeFileFrame {
    uint32_t l08; /* +00 */
} ReadPostflightModeFileFrame;
GAME_RECORD_SIZE(ReadPostflightModeFileFrame, 0x04);
/* The base address points 0x8 bytes into ReadPostflightModeFileFrame: locals lie below it. */
GAME_FIELD_AT(ReadPostflightModeFileFrame, l08, l08, 0x00);

/* The stack frame copy_postflight_text works in
 * (menu/postflight_messages.c): arguments above the frame base, locals below
 * it. */
typedef struct GAME_PACKED CopyPostflightTextFrame {
    uint32_t l0E; /* +00 */
    uint8_t unknown_04[2];
    uint32_t l08; /* +06 */
    uint32_t l04; /* +0A */
} CopyPostflightTextFrame;
GAME_RECORD_SIZE(CopyPostflightTextFrame, 0x0E);
/* The base address points 0xE bytes into CopyPostflightTextFrame: locals lie below it. */
GAME_FIELD_AT(CopyPostflightTextFrame, l0E, l0E, 0x00);
GAME_FIELD_AT(CopyPostflightTextFrame, l08, l08, 0x06);
GAME_FIELD_AT(CopyPostflightTextFrame, l04, l04, 0x0A);

/* The stack frame prepare_postflight_retry works in
 * (menu/postflight_messages.c): arguments above the frame base, locals below
 * it. */
typedef struct GAME_PACKED PreparePostflightRetryFrame {
    uint32_t l0A; /* +00 */
    uint32_t l06; /* +04 */
    uint16_t l02; /* +08 */
} PreparePostflightRetryFrame;
GAME_RECORD_SIZE(PreparePostflightRetryFrame, 0x0A);
/* The base address points 0xA bytes into PreparePostflightRetryFrame: locals lie below it. */
GAME_FIELD_AT(PreparePostflightRetryFrame, l0A, l0A, 0x00);
GAME_FIELD_AT(PreparePostflightRetryFrame, l06, l06, 0x04);
GAME_FIELD_AT(PreparePostflightRetryFrame, l02, l02, 0x08);

/* The stack frame prepare_postflight_status works in
 * (menu/postflight_messages.c): arguments above the frame base, locals below
 * it. */
typedef struct GAME_PACKED PreparePostflightStatusFrame {
    uint32_t l04; /* +00 */
} PreparePostflightStatusFrame;
GAME_RECORD_SIZE(PreparePostflightStatusFrame, 0x04);
/* The base address points 0x4 bytes into PreparePostflightStatusFrame: locals lie below it. */
GAME_FIELD_AT(PreparePostflightStatusFrame, l04, l04, 0x00);

#endif
