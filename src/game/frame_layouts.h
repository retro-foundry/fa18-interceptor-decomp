#ifndef FA18_GAME_FRAME_LAYOUTS_H
#define FA18_GAME_FRAME_LAYOUTS_H

/* Stack-frame layouts of the original routines in game/: arguments above the frame pointer, locals below it. */

#include "game/record.h"

/* The stack frame advance_main_loop_control_records works in
 * (game/main_loop_control_messages.c): arguments above the frame base,
 * locals below it. */
typedef struct GAME_PACKED AdvanceMainLoopControlRecordsFrame {
    uint8_t l16; /* +00 */
    uint8_t unknown_01[1];
    uint32_t l14; /* +02 */
    uint8_t unknown_06[4];
    uint32_t l0C; /* +0A */
    uint32_t l08; /* +0E */
} AdvanceMainLoopControlRecordsFrame;
GAME_RECORD_SIZE(AdvanceMainLoopControlRecordsFrame, 0x12);
/* The base address points 0x16 bytes into AdvanceMainLoopControlRecordsFrame: locals lie below it. */
GAME_FIELD_AT(AdvanceMainLoopControlRecordsFrame, l16, l16, 0x00);
GAME_FIELD_AT(AdvanceMainLoopControlRecordsFrame, l14, l14, 0x02);
GAME_FIELD_AT(AdvanceMainLoopControlRecordsFrame, l0C, l0C, 0x0A);
GAME_FIELD_AT(AdvanceMainLoopControlRecordsFrame, l08, l08, 0x0E);
#define AdvanceMainLoopControlRecordsFrame_at_l16(b) ((gaddr)(b) - 0x16u)
#define AdvanceMainLoopControlRecordsFrame_get_l16(b) rd_u8(AdvanceMainLoopControlRecordsFrame_at_l16(b))
#define AdvanceMainLoopControlRecordsFrame_set_l16(b, ...) wr_u8(AdvanceMainLoopControlRecordsFrame_at_l16(b), __VA_ARGS__)
#define AdvanceMainLoopControlRecordsFrame_at_l14(b) ((gaddr)(b) - 0x14u)
#define AdvanceMainLoopControlRecordsFrame_get_l14(b) rd_u32(AdvanceMainLoopControlRecordsFrame_at_l14(b))
#define AdvanceMainLoopControlRecordsFrame_set_l14(b, ...) wr_u32(AdvanceMainLoopControlRecordsFrame_at_l14(b), __VA_ARGS__)
#define AdvanceMainLoopControlRecordsFrame_at_l0C(b) ((gaddr)(b) - 0x0Cu)
#define AdvanceMainLoopControlRecordsFrame_get_l0C(b) rd_u32(AdvanceMainLoopControlRecordsFrame_at_l0C(b))
#define AdvanceMainLoopControlRecordsFrame_set_l0C(b, ...) wr_u32(AdvanceMainLoopControlRecordsFrame_at_l0C(b), __VA_ARGS__)
#define AdvanceMainLoopControlRecordsFrame_at_l08(b) ((gaddr)(b) - 0x08u)
#define AdvanceMainLoopControlRecordsFrame_get_l08(b) rd_u32(AdvanceMainLoopControlRecordsFrame_at_l08(b))
#define AdvanceMainLoopControlRecordsFrame_set_l08(b, ...) wr_u32(AdvanceMainLoopControlRecordsFrame_at_l08(b), __VA_ARGS__)

#endif
