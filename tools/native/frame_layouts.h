#ifndef FA18____TOOLS_NATIVE_FRAME_LAYOUTS_H
#define FA18____TOOLS_NATIVE_FRAME_LAYOUTS_H

/* Stack-frame layouts of the original routines in ../tools/native/: arguments above the frame pointer, locals below it. */

#include "game/record.h"

/* The stack frame configure works in
 * (../tools/native/native_record_transform_test.c): arguments above the
 * frame base, locals below it. */
typedef struct GAME_PACKED ConfigureFrame {
    uint8_t l88; /* +00 */
    uint8_t unknown_01[8];
    uint8_t l7F; /* +09 */
    uint8_t unknown_0A[28];
    uint16_t l62; /* +26 */
    uint8_t unknown_28[64];
    int32_t l20; /* +68 */
    uint8_t unknown_6C[4];
    int32_t l18; /* +70 */
    uint8_t unknown_74[12];
    int16_t l08; /* +80 */
    uint16_t l06; /* +82 */
} ConfigureFrame;
GAME_RECORD_SIZE(ConfigureFrame, 0x84);
/* The base address points 0x88 bytes into ConfigureFrame: locals lie below it. */
GAME_FIELD_AT(ConfigureFrame, l88, l88, 0x00);
GAME_FIELD_AT(ConfigureFrame, l7F, l7F, 0x09);
GAME_FIELD_AT(ConfigureFrame, l62, l62, 0x26);
GAME_FIELD_AT(ConfigureFrame, l20, l20, 0x68);
GAME_FIELD_AT(ConfigureFrame, l18, l18, 0x70);
GAME_FIELD_AT(ConfigureFrame, l08, l08, 0x80);
GAME_FIELD_AT(ConfigureFrame, l06, l06, 0x82);
#define ConfigureFrame_at_l88(b) ((gaddr)(b) - 0x88u)
#define ConfigureFrame_get_l88(b) rd_u8(ConfigureFrame_at_l88(b))
#define ConfigureFrame_set_l88(b, ...) wr_u8(ConfigureFrame_at_l88(b), __VA_ARGS__)
#define ConfigureFrame_at_l7F(b) ((gaddr)(b) - 0x7Fu)
#define ConfigureFrame_get_l7F(b) rd_u8(ConfigureFrame_at_l7F(b))
#define ConfigureFrame_set_l7F(b, ...) wr_u8(ConfigureFrame_at_l7F(b), __VA_ARGS__)
#define ConfigureFrame_at_l62(b) ((gaddr)(b) - 0x62u)
#define ConfigureFrame_get_l62(b) rd_u16(ConfigureFrame_at_l62(b))
#define ConfigureFrame_set_l62(b, ...) wr_u16(ConfigureFrame_at_l62(b), __VA_ARGS__)
#define ConfigureFrame_at_l20(b) ((gaddr)(b) - 0x20u)
#define ConfigureFrame_get_l20(b) rd_s32(ConfigureFrame_at_l20(b))
#define ConfigureFrame_set_l20(b, ...) wr_s32(ConfigureFrame_at_l20(b), __VA_ARGS__)
#define ConfigureFrame_at_l18(b) ((gaddr)(b) - 0x18u)
#define ConfigureFrame_get_l18(b) rd_s32(ConfigureFrame_at_l18(b))
#define ConfigureFrame_set_l18(b, ...) wr_s32(ConfigureFrame_at_l18(b), __VA_ARGS__)
#define ConfigureFrame_at_l08(b) ((gaddr)(b) - 0x08u)
#define ConfigureFrame_get_l08(b) rd_s16(ConfigureFrame_at_l08(b))
#define ConfigureFrame_set_l08(b, ...) wr_s16(ConfigureFrame_at_l08(b), __VA_ARGS__)
#define ConfigureFrame_at_l06(b) ((gaddr)(b) - 0x06u)
#define ConfigureFrame_get_l06(b) rd_u16(ConfigureFrame_at_l06(b))
#define ConfigureFrame_set_l06(b, ...) wr_u16(ConfigureFrame_at_l06(b), __VA_ARGS__)

#endif
