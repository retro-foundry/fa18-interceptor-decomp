#ifndef FA18_MENU_FRAME_LAYOUTS_H
#define FA18_MENU_FRAME_LAYOUTS_H

/* Stack-frame layouts of the original routines in menu/: arguments above the frame pointer, locals below it. */

#include "game/record.h"

/* The stack frame queue_cursor works in (menu/menu_context_finish.c):
 * arguments above the frame base, locals below it. */
typedef struct GAME_PACKED QueueCursorFrame {
    uint32_t l04; /* +00 */
} QueueCursorFrame;
GAME_RECORD_SIZE(QueueCursorFrame, 0x04);
/* The base address points 0x4 bytes into QueueCursorFrame: locals lie below it. */
GAME_FIELD_AT(QueueCursorFrame, l04, l04, 0x00);
#define QueueCursorFrame_at_l04(b) ((gaddr)(b) - 0x04u)
#define QueueCursorFrame_get_l04(b) rd_u32(QueueCursorFrame_at_l04(b))
#define QueueCursorFrame_set_l04(b, ...) wr_u32(QueueCursorFrame_at_l04(b), __VA_ARGS__)

/* The stack frame queue_menu_context_command works in
 * (menu/menu_context_finish.c): arguments above the frame base, locals below
 * it. */
typedef struct GAME_PACKED QueueMenuContextCommandFrame {
    uint8_t l05; /* +00 */
    uint32_t l04; /* +01 */
} QueueMenuContextCommandFrame;
GAME_RECORD_SIZE(QueueMenuContextCommandFrame, 0x05);
/* The base address points 0x5 bytes into QueueMenuContextCommandFrame: locals lie below it. */
GAME_FIELD_AT(QueueMenuContextCommandFrame, l05, l05, 0x00);
GAME_FIELD_AT(QueueMenuContextCommandFrame, l04, l04, 0x01);
#define QueueMenuContextCommandFrame_at_l05(b) ((gaddr)(b) - 0x05u)
#define QueueMenuContextCommandFrame_get_l05(b) rd_u8(QueueMenuContextCommandFrame_at_l05(b))
#define QueueMenuContextCommandFrame_set_l05(b, ...) wr_u8(QueueMenuContextCommandFrame_at_l05(b), __VA_ARGS__)
#define QueueMenuContextCommandFrame_at_l04(b) ((gaddr)(b) - 0x04u)
#define QueueMenuContextCommandFrame_get_l04(b) rd_u32(QueueMenuContextCommandFrame_at_l04(b))
#define QueueMenuContextCommandFrame_set_l04(b, ...) wr_u32(QueueMenuContextCommandFrame_at_l04(b), __VA_ARGS__)

/* The stack frame queue_word works in (menu/menu_context_finish.c):
 * arguments above the frame base, locals below it. */
typedef struct GAME_PACKED QueueWordFrame {
    uint32_t l04; /* +00 */
} QueueWordFrame;
GAME_RECORD_SIZE(QueueWordFrame, 0x04);
/* The base address points 0x4 bytes into QueueWordFrame: locals lie below it. */
GAME_FIELD_AT(QueueWordFrame, l04, l04, 0x00);
#define QueueWordFrame_at_l04(b) ((gaddr)(b) - 0x04u)
#define QueueWordFrame_get_l04(b) rd_u32(QueueWordFrame_at_l04(b))
#define QueueWordFrame_set_l04(b, ...) wr_u32(QueueWordFrame_at_l04(b), __VA_ARGS__)

/* The stack frame update_menu_context works in (menu/menu_context_finish.c):
 * arguments above the frame base, locals below it. */
typedef struct GAME_PACKED UpdateMenuContextFrame {
    uint8_t l01; /* +00 */
} UpdateMenuContextFrame;
GAME_RECORD_SIZE(UpdateMenuContextFrame, 0x01);
/* The base address points 0x1 bytes into UpdateMenuContextFrame: locals lie below it. */
GAME_FIELD_AT(UpdateMenuContextFrame, l01, l01, 0x00);
#define UpdateMenuContextFrame_at_l01(b) ((gaddr)(b) - 0x01u)
#define UpdateMenuContextFrame_get_l01(b) rd_u8(UpdateMenuContextFrame_at_l01(b))
#define UpdateMenuContextFrame_set_l01(b, ...) wr_u8(UpdateMenuContextFrame_at_l01(b), __VA_ARGS__)

/* The stack frame check_volume works in (menu/postflight_file_callers.c):
 * arguments above the frame base, locals below it. */
typedef struct GAME_PACKED CheckVolumeFrame {
    uint32_t l04; /* +00 */
} CheckVolumeFrame;
GAME_RECORD_SIZE(CheckVolumeFrame, 0x04);
/* The base address points 0x4 bytes into CheckVolumeFrame: locals lie below it. */
GAME_FIELD_AT(CheckVolumeFrame, l04, l04, 0x00);
#define CheckVolumeFrame_at_l04(b) ((gaddr)(b) - 0x04u)
#define CheckVolumeFrame_get_l04(b) rd_u32(CheckVolumeFrame_at_l04(b))
#define CheckVolumeFrame_set_l04(b, ...) wr_u32(CheckVolumeFrame_at_l04(b), __VA_ARGS__)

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
#define FormatPostflightHexFrameFrame_at_l02(b) ((gaddr)(b) - 0x02u)
#define FormatPostflightHexFrameFrame_get_l02(b) rd_u8(FormatPostflightHexFrameFrame_at_l02(b))
#define FormatPostflightHexFrameFrame_set_l02(b, ...) wr_u8(FormatPostflightHexFrameFrame_at_l02(b), __VA_ARGS__)
#define FormatPostflightHexFrameFrame_at_f08(b) ((gaddr)(b) + 0x08u)
#define FormatPostflightHexFrameFrame_get_f08(b) rd_u32(FormatPostflightHexFrameFrame_at_f08(b))
#define FormatPostflightHexFrameFrame_set_f08(b, ...) wr_u32(FormatPostflightHexFrameFrame_at_f08(b), __VA_ARGS__)
#define FormatPostflightHexFrameFrame_at_f13(b) ((gaddr)(b) + 0x13u)
#define FormatPostflightHexFrameFrame_get_f13(b) rd_u8(FormatPostflightHexFrameFrame_at_f13(b))
#define FormatPostflightHexFrameFrame_set_f13(b, ...) wr_u8(FormatPostflightHexFrameFrame_at_f13(b), __VA_ARGS__)

/* The stack frame read_postflight_mode_file works in
 * (menu/postflight_file_callers.c): arguments above the frame base, locals
 * below it. */
typedef struct GAME_PACKED ReadPostflightModeFileFrame {
    uint32_t l08; /* +00 */
} ReadPostflightModeFileFrame;
GAME_RECORD_SIZE(ReadPostflightModeFileFrame, 0x04);
/* The base address points 0x8 bytes into ReadPostflightModeFileFrame: locals lie below it. */
GAME_FIELD_AT(ReadPostflightModeFileFrame, l08, l08, 0x00);
#define ReadPostflightModeFileFrame_at_l08(b) ((gaddr)(b) - 0x08u)
#define ReadPostflightModeFileFrame_get_l08(b) rd_u32(ReadPostflightModeFileFrame_at_l08(b))
#define ReadPostflightModeFileFrame_set_l08(b, ...) wr_u32(ReadPostflightModeFileFrame_at_l08(b), __VA_ARGS__)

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
#define CopyPostflightTextFrame_at_l0E(b) ((gaddr)(b) - 0x0Eu)
#define CopyPostflightTextFrame_get_l0E(b) rd_u32(CopyPostflightTextFrame_at_l0E(b))
#define CopyPostflightTextFrame_set_l0E(b, ...) wr_u32(CopyPostflightTextFrame_at_l0E(b), __VA_ARGS__)
#define CopyPostflightTextFrame_at_l08(b) ((gaddr)(b) - 0x08u)
#define CopyPostflightTextFrame_get_l08(b) rd_u32(CopyPostflightTextFrame_at_l08(b))
#define CopyPostflightTextFrame_set_l08(b, ...) wr_u32(CopyPostflightTextFrame_at_l08(b), __VA_ARGS__)
#define CopyPostflightTextFrame_at_l04(b) ((gaddr)(b) - 0x04u)
#define CopyPostflightTextFrame_get_l04(b) rd_u32(CopyPostflightTextFrame_at_l04(b))
#define CopyPostflightTextFrame_set_l04(b, ...) wr_u32(CopyPostflightTextFrame_at_l04(b), __VA_ARGS__)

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
#define PreparePostflightRetryFrame_at_l0A(b) ((gaddr)(b) - 0x0Au)
#define PreparePostflightRetryFrame_get_l0A(b) rd_u32(PreparePostflightRetryFrame_at_l0A(b))
#define PreparePostflightRetryFrame_set_l0A(b, ...) wr_u32(PreparePostflightRetryFrame_at_l0A(b), __VA_ARGS__)
#define PreparePostflightRetryFrame_at_l06(b) ((gaddr)(b) - 0x06u)
#define PreparePostflightRetryFrame_get_l06(b) rd_u32(PreparePostflightRetryFrame_at_l06(b))
#define PreparePostflightRetryFrame_set_l06(b, ...) wr_u32(PreparePostflightRetryFrame_at_l06(b), __VA_ARGS__)
#define PreparePostflightRetryFrame_at_l02(b) ((gaddr)(b) - 0x02u)
#define PreparePostflightRetryFrame_get_l02(b) rd_u16(PreparePostflightRetryFrame_at_l02(b))
#define PreparePostflightRetryFrame_set_l02(b, ...) wr_u16(PreparePostflightRetryFrame_at_l02(b), __VA_ARGS__)

/* The stack frame prepare_postflight_status works in
 * (menu/postflight_messages.c): arguments above the frame base, locals below
 * it. */
typedef struct GAME_PACKED PreparePostflightStatusFrame {
    uint32_t l04; /* +00 */
} PreparePostflightStatusFrame;
GAME_RECORD_SIZE(PreparePostflightStatusFrame, 0x04);
/* The base address points 0x4 bytes into PreparePostflightStatusFrame: locals lie below it. */
GAME_FIELD_AT(PreparePostflightStatusFrame, l04, l04, 0x00);
#define PreparePostflightStatusFrame_at_l04(b) ((gaddr)(b) - 0x04u)
#define PreparePostflightStatusFrame_get_l04(b) rd_u32(PreparePostflightStatusFrame_at_l04(b))
#define PreparePostflightStatusFrame_set_l04(b, ...) wr_u32(PreparePostflightStatusFrame_at_l04(b), __VA_ARGS__)

/* The stack frame prepare_result_messages works in
 * (menu/postflight_messages.c): arguments above the frame base, locals below
 * it. */
typedef struct GAME_PACKED PrepareResultMessagesFrame {
    uint16_t l02; /* +00 */
} PrepareResultMessagesFrame;
GAME_RECORD_SIZE(PrepareResultMessagesFrame, 0x02);
/* The base address points 0x2 bytes into PrepareResultMessagesFrame: locals lie below it. */
GAME_FIELD_AT(PrepareResultMessagesFrame, l02, l02, 0x00);
#define PrepareResultMessagesFrame_at_l02(b) ((gaddr)(b) - 0x02u)
#define PrepareResultMessagesFrame_get_l02(b) rd_u16(PrepareResultMessagesFrame_at_l02(b))
#define PrepareResultMessagesFrame_set_l02(b, ...) wr_u16(PrepareResultMessagesFrame_at_l02(b), __VA_ARGS__)

/* The stack frame record_result works in (menu/postflight_messages.c):
 * arguments above the frame base, locals below it. */
typedef struct GAME_PACKED RecordResultFrame {
    uint32_t l04; /* +00 */
} RecordResultFrame;
GAME_RECORD_SIZE(RecordResultFrame, 0x04);
/* The base address points 0x4 bytes into RecordResultFrame: locals lie below it. */
GAME_FIELD_AT(RecordResultFrame, l04, l04, 0x00);
#define RecordResultFrame_at_l04(b) ((gaddr)(b) - 0x04u)
#define RecordResultFrame_get_l04(b) rd_u32(RecordResultFrame_at_l04(b))
#define RecordResultFrame_set_l04(b, ...) wr_u32(RecordResultFrame_at_l04(b), __VA_ARGS__)

/* The stack frame result_advance works in (menu/postflight_messages.c):
 * arguments above the frame base, locals below it. */
typedef struct GAME_PACKED ResultAdvanceFrame {
    uint32_t l06; /* +00 */
} ResultAdvanceFrame;
GAME_RECORD_SIZE(ResultAdvanceFrame, 0x04);
/* The base address points 0x6 bytes into ResultAdvanceFrame: locals lie below it. */
GAME_FIELD_AT(ResultAdvanceFrame, l06, l06, 0x00);
#define ResultAdvanceFrame_at_l06(b) ((gaddr)(b) - 0x06u)
#define ResultAdvanceFrame_get_l06(b) rd_u32(ResultAdvanceFrame_at_l06(b))
#define ResultAdvanceFrame_set_l06(b, ...) wr_u32(ResultAdvanceFrame_at_l06(b), __VA_ARGS__)

/* The stack frame result_cursor works in (menu/postflight_messages.c):
 * arguments above the frame base, locals below it. */
typedef struct GAME_PACKED ResultCursorFrame {
    uint32_t l06; /* +00 */
} ResultCursorFrame;
GAME_RECORD_SIZE(ResultCursorFrame, 0x04);
/* The base address points 0x6 bytes into ResultCursorFrame: locals lie below it. */
GAME_FIELD_AT(ResultCursorFrame, l06, l06, 0x00);
#define ResultCursorFrame_at_l06(b) ((gaddr)(b) - 0x06u)
#define ResultCursorFrame_get_l06(b) rd_u32(ResultCursorFrame_at_l06(b))
#define ResultCursorFrame_set_l06(b, ...) wr_u32(ResultCursorFrame_at_l06(b), __VA_ARGS__)

/* The stack frame result_mode works in (menu/postflight_messages.c):
 * arguments above the frame base, locals below it. */
typedef struct GAME_PACKED ResultModeFrame {
    uint16_t l02; /* +00 */
} ResultModeFrame;
GAME_RECORD_SIZE(ResultModeFrame, 0x02);
/* The base address points 0x2 bytes into ResultModeFrame: locals lie below it. */
GAME_FIELD_AT(ResultModeFrame, l02, l02, 0x00);
#define ResultModeFrame_at_l02(b) ((gaddr)(b) - 0x02u)
#define ResultModeFrame_get_l02(b) rd_u16(ResultModeFrame_at_l02(b))
#define ResultModeFrame_set_l02(b, ...) wr_u16(ResultModeFrame_at_l02(b), __VA_ARGS__)

/* The stack frame result_store_cursor works in (menu/postflight_messages.c):
 * arguments above the frame base, locals below it. */
typedef struct GAME_PACKED ResultStoreCursorFrame {
    uint32_t l06; /* +00 */
} ResultStoreCursorFrame;
GAME_RECORD_SIZE(ResultStoreCursorFrame, 0x04);
/* The base address points 0x6 bytes into ResultStoreCursorFrame: locals lie below it. */
GAME_FIELD_AT(ResultStoreCursorFrame, l06, l06, 0x00);
#define ResultStoreCursorFrame_at_l06(b) ((gaddr)(b) - 0x06u)
#define ResultStoreCursorFrame_get_l06(b) rd_u32(ResultStoreCursorFrame_at_l06(b))
#define ResultStoreCursorFrame_set_l06(b, ...) wr_u32(ResultStoreCursorFrame_at_l06(b), __VA_ARGS__)

#endif
