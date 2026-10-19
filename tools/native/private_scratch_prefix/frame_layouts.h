#ifndef FA18____TOOLS_NATIVE_PRIVATE_SCRATCH_PREFIX_FRAME_LAYOUTS_H
#define FA18____TOOLS_NATIVE_PRIVATE_SCRATCH_PREFIX_FRAME_LAYOUTS_H

/* Stack-frame layouts of the original routines in ../tools/native/private_scratch_prefix/: arguments above the frame pointer, locals below it. */

#include "game/record.h"

/* The stack frame setup works in
 * (../tools/native/private_scratch_prefix/model_worker.c): arguments above
 * the frame base, locals below it. */
typedef struct GAME_PACKED SetupFrame {
    uint16_t l34; /* +00 */
    uint16_t l32; /* +02 */
} SetupFrame;
GAME_RECORD_SIZE(SetupFrame, 0x04);
/* The base address points 0x34 bytes into SetupFrame: locals lie below it. */
GAME_FIELD_AT(SetupFrame, l34, l34, 0x00);
GAME_FIELD_AT(SetupFrame, l32, l32, 0x02);
#define SetupFrame_at_l34(b) ((gaddr)(b) - 0x34u)
#define SetupFrame_get_l34(b) rd_u16(SetupFrame_at_l34(b))
#define SetupFrame_set_l34(b, ...) wr_u16(SetupFrame_at_l34(b), __VA_ARGS__)
#define SetupFrame_at_l32(b) ((gaddr)(b) - 0x32u)
#define SetupFrame_get_l32(b) rd_u16(SetupFrame_at_l32(b))
#define SetupFrame_set_l32(b, ...) wr_u16(SetupFrame_at_l32(b), __VA_ARGS__)

#endif
