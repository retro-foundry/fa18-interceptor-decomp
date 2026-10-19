#ifndef FA18_WORLD_FRAME_LAYOUTS_H
#define FA18_WORLD_FRAME_LAYOUTS_H

/* Stack-frame layouts of the original routines in world/: arguments above the frame pointer, locals below it. */

#include "game/record.h"

/* The stack frame prepare_map_packet_depth works in (world/map_packet.c):
 * arguments above the frame base, locals below it. */
typedef struct GAME_PACKED PrepareMapPacketDepthFrame {
    int32_t l28; /* +00 */
} PrepareMapPacketDepthFrame;
GAME_RECORD_SIZE(PrepareMapPacketDepthFrame, 0x04);
/* The base address points 0x28 bytes into PrepareMapPacketDepthFrame: locals lie below it. */
GAME_FIELD_AT(PrepareMapPacketDepthFrame, l28, l28, 0x00);
#define PrepareMapPacketDepthFrame_at_l28(b) ((gaddr)(b) - 0x28u)
#define PrepareMapPacketDepthFrame_get_l28(b) rd_s32(PrepareMapPacketDepthFrame_at_l28(b))
#define PrepareMapPacketDepthFrame_set_l28(b, ...) wr_s32(PrepareMapPacketDepthFrame_at_l28(b), __VA_ARGS__)

/* The stack frame publish_origin works in (world/map_packet.c): arguments
 * above the frame base, locals below it. */
typedef struct GAME_PACKED PublishOriginFrame {
    int16_t l08; /* +00 */
} PublishOriginFrame;
GAME_RECORD_SIZE(PublishOriginFrame, 0x02);
/* The base address points 0x8 bytes into PublishOriginFrame: locals lie below it. */
GAME_FIELD_AT(PublishOriginFrame, l08, l08, 0x00);
#define PublishOriginFrame_at_l08(b) ((gaddr)(b) - 0x08u)
#define PublishOriginFrame_get_l08(b) rd_s16(PublishOriginFrame_at_l08(b))
#define PublishOriginFrame_set_l08(b, ...) wr_s16(PublishOriginFrame_at_l08(b), __VA_ARGS__)

/* The stack frame run_map_packet_pass works in (world/map_packet.c):
 * arguments above the frame base, locals below it. */
typedef struct GAME_PACKED RunMapPacketPassFrame {
    uint16_t l44; /* +00 */
    uint8_t unknown_02[2];
    uint16_t l40; /* +04 */
    uint16_t l3E; /* +06 */
    uint8_t unknown_08[8];
    uint32_t l34; /* +10 */
    uint16_t l30; /* +14 */
    uint16_t l2E; /* +16 */
    int16_t l2C; /* +18 */
    int16_t l2A; /* +1A */
    int32_t l28; /* +1C */
    uint8_t unknown_20[34];
    int16_t l02; /* +42 */
} RunMapPacketPassFrame;
GAME_RECORD_SIZE(RunMapPacketPassFrame, 0x44);
/* The base address points 0x44 bytes into RunMapPacketPassFrame: locals lie below it. */
GAME_FIELD_AT(RunMapPacketPassFrame, l44, l44, 0x00);
GAME_FIELD_AT(RunMapPacketPassFrame, l40, l40, 0x04);
GAME_FIELD_AT(RunMapPacketPassFrame, l3E, l3E, 0x06);
GAME_FIELD_AT(RunMapPacketPassFrame, l34, l34, 0x10);
GAME_FIELD_AT(RunMapPacketPassFrame, l30, l30, 0x14);
GAME_FIELD_AT(RunMapPacketPassFrame, l2E, l2E, 0x16);
GAME_FIELD_AT(RunMapPacketPassFrame, l2C, l2C, 0x18);
GAME_FIELD_AT(RunMapPacketPassFrame, l2A, l2A, 0x1A);
GAME_FIELD_AT(RunMapPacketPassFrame, l28, l28, 0x1C);
GAME_FIELD_AT(RunMapPacketPassFrame, l02, l02, 0x42);
#define RunMapPacketPassFrame_at_l44(b) ((gaddr)(b) - 0x44u)
#define RunMapPacketPassFrame_get_l44(b) rd_u16(RunMapPacketPassFrame_at_l44(b))
#define RunMapPacketPassFrame_set_l44(b, ...) wr_u16(RunMapPacketPassFrame_at_l44(b), __VA_ARGS__)
#define RunMapPacketPassFrame_at_l40(b) ((gaddr)(b) - 0x40u)
#define RunMapPacketPassFrame_get_l40(b) rd_u16(RunMapPacketPassFrame_at_l40(b))
#define RunMapPacketPassFrame_set_l40(b, ...) wr_u16(RunMapPacketPassFrame_at_l40(b), __VA_ARGS__)
#define RunMapPacketPassFrame_at_l3E(b) ((gaddr)(b) - 0x3Eu)
#define RunMapPacketPassFrame_get_l3E(b) rd_u16(RunMapPacketPassFrame_at_l3E(b))
#define RunMapPacketPassFrame_set_l3E(b, ...) wr_u16(RunMapPacketPassFrame_at_l3E(b), __VA_ARGS__)
#define RunMapPacketPassFrame_at_l34(b) ((gaddr)(b) - 0x34u)
#define RunMapPacketPassFrame_get_l34(b) rd_u32(RunMapPacketPassFrame_at_l34(b))
#define RunMapPacketPassFrame_set_l34(b, ...) wr_u32(RunMapPacketPassFrame_at_l34(b), __VA_ARGS__)
#define RunMapPacketPassFrame_at_l30(b) ((gaddr)(b) - 0x30u)
#define RunMapPacketPassFrame_get_l30(b) rd_u16(RunMapPacketPassFrame_at_l30(b))
#define RunMapPacketPassFrame_set_l30(b, ...) wr_u16(RunMapPacketPassFrame_at_l30(b), __VA_ARGS__)
#define RunMapPacketPassFrame_at_l2E(b) ((gaddr)(b) - 0x2Eu)
#define RunMapPacketPassFrame_get_l2E(b) rd_u16(RunMapPacketPassFrame_at_l2E(b))
#define RunMapPacketPassFrame_set_l2E(b, ...) wr_u16(RunMapPacketPassFrame_at_l2E(b), __VA_ARGS__)
#define RunMapPacketPassFrame_at_l2C(b) ((gaddr)(b) - 0x2Cu)
#define RunMapPacketPassFrame_get_l2C(b) rd_s16(RunMapPacketPassFrame_at_l2C(b))
#define RunMapPacketPassFrame_set_l2C(b, ...) wr_s16(RunMapPacketPassFrame_at_l2C(b), __VA_ARGS__)
#define RunMapPacketPassFrame_at_l2A(b) ((gaddr)(b) - 0x2Au)
#define RunMapPacketPassFrame_get_l2A(b) rd_s16(RunMapPacketPassFrame_at_l2A(b))
#define RunMapPacketPassFrame_set_l2A(b, ...) wr_s16(RunMapPacketPassFrame_at_l2A(b), __VA_ARGS__)
#define RunMapPacketPassFrame_at_l28(b) ((gaddr)(b) - 0x28u)
#define RunMapPacketPassFrame_get_l28(b) rd_s32(RunMapPacketPassFrame_at_l28(b))
#define RunMapPacketPassFrame_set_l28(b, ...) wr_s32(RunMapPacketPassFrame_at_l28(b), __VA_ARGS__)
#define RunMapPacketPassFrame_at_l02(b) ((gaddr)(b) - 0x02u)
#define RunMapPacketPassFrame_get_l02(b) rd_s16(RunMapPacketPassFrame_at_l02(b))
#define RunMapPacketPassFrame_set_l02(b, ...) wr_s16(RunMapPacketPassFrame_at_l02(b), __VA_ARGS__)

/* The stack frame runtime_record works in (world/map_packet.c): arguments
 * above the frame base, locals below it. */
typedef struct GAME_PACKED RuntimeRecordFrame {
    uint16_t l44; /* +00 */
    uint8_t unknown_02[26];
    int32_t l28; /* +1C */
    uint8_t l24; /* +20 */
    uint8_t unknown_21[1];
    uint16_t l22; /* +22 */
    uint16_t l20; /* +24 */
} RuntimeRecordFrame;
GAME_RECORD_SIZE(RuntimeRecordFrame, 0x26);
/* The base address points 0x44 bytes into RuntimeRecordFrame: locals lie below it. */
GAME_FIELD_AT(RuntimeRecordFrame, l44, l44, 0x00);
GAME_FIELD_AT(RuntimeRecordFrame, l28, l28, 0x1C);
GAME_FIELD_AT(RuntimeRecordFrame, l24, l24, 0x20);
GAME_FIELD_AT(RuntimeRecordFrame, l22, l22, 0x22);
GAME_FIELD_AT(RuntimeRecordFrame, l20, l20, 0x24);
#define RuntimeRecordFrame_at_l44(b) ((gaddr)(b) - 0x44u)
#define RuntimeRecordFrame_get_l44(b) rd_u16(RuntimeRecordFrame_at_l44(b))
#define RuntimeRecordFrame_set_l44(b, ...) wr_u16(RuntimeRecordFrame_at_l44(b), __VA_ARGS__)
#define RuntimeRecordFrame_at_l28(b) ((gaddr)(b) - 0x28u)
#define RuntimeRecordFrame_get_l28(b) rd_s32(RuntimeRecordFrame_at_l28(b))
#define RuntimeRecordFrame_set_l28(b, ...) wr_s32(RuntimeRecordFrame_at_l28(b), __VA_ARGS__)
#define RuntimeRecordFrame_at_l24(b) ((gaddr)(b) - 0x24u)
#define RuntimeRecordFrame_get_l24(b) rd_u8(RuntimeRecordFrame_at_l24(b))
#define RuntimeRecordFrame_set_l24(b, ...) wr_u8(RuntimeRecordFrame_at_l24(b), __VA_ARGS__)
#define RuntimeRecordFrame_at_l22(b) ((gaddr)(b) - 0x22u)
#define RuntimeRecordFrame_get_l22(b) rd_u16(RuntimeRecordFrame_at_l22(b))
#define RuntimeRecordFrame_set_l22(b, ...) wr_u16(RuntimeRecordFrame_at_l22(b), __VA_ARGS__)
#define RuntimeRecordFrame_at_l20(b) ((gaddr)(b) - 0x20u)
#define RuntimeRecordFrame_get_l20(b) rd_u16(RuntimeRecordFrame_at_l20(b))
#define RuntimeRecordFrame_set_l20(b, ...) wr_u16(RuntimeRecordFrame_at_l20(b), __VA_ARGS__)

/* The stack frame scene_child works in (world/scene.c): arguments above the
 * frame base, locals below it. */
typedef struct GAME_PACKED SceneChildFrame {
    int32_t l28; /* +00 */
} SceneChildFrame;
GAME_RECORD_SIZE(SceneChildFrame, 0x04);
/* The base address points 0x28 bytes into SceneChildFrame: locals lie below it. */
GAME_FIELD_AT(SceneChildFrame, l28, l28, 0x00);
#define SceneChildFrame_at_l28(b) ((gaddr)(b) - 0x28u)
#define SceneChildFrame_get_l28(b) rd_s32(SceneChildFrame_at_l28(b))
#define SceneChildFrame_set_l28(b, ...) wr_s32(SceneChildFrame_at_l28(b), __VA_ARGS__)

#endif
