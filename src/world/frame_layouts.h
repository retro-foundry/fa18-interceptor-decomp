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

/* The stack frame publish_origin works in (world/map_packet.c): arguments
 * above the frame base, locals below it. */
typedef struct GAME_PACKED PublishOriginFrame {
    int16_t l08; /* +00 */
} PublishOriginFrame;
GAME_RECORD_SIZE(PublishOriginFrame, 0x02);
/* The base address points 0x8 bytes into PublishOriginFrame: locals lie below it. */
GAME_FIELD_AT(PublishOriginFrame, l08, l08, 0x00);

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

/* The stack frame scene_child works in (world/scene.c): arguments above the
 * frame base, locals below it. */
typedef struct GAME_PACKED SceneChildFrame {
    int32_t l28; /* +00 */
} SceneChildFrame;
GAME_RECORD_SIZE(SceneChildFrame, 0x04);
/* The base address points 0x28 bytes into SceneChildFrame: locals lie below it. */
GAME_FIELD_AT(SceneChildFrame, l28, l28, 0x00);

#endif
