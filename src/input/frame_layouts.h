#ifndef FA18_INPUT_FRAME_LAYOUTS_H
#define FA18_INPUT_FRAME_LAYOUTS_H
#include "game/records.h"

/* Stack-frame layouts of the original routines in input/: arguments above the frame pointer, locals below it. */

#include "game/record.h"

/* The stack frame play_control_record_event works in
 * (input/control_readouts.c): arguments above the frame base, locals below
 * it. */
typedef struct GAME_PACKED PlayControlRecordEventFrame {
    uint8_t unknown_00[10];
    uint16_t f0A; /* +0A */
    uint8_t unknown_0C[2];
    uint16_t f0E; /* +0E */
} PlayControlRecordEventFrame;
GAME_RECORD_SIZE(PlayControlRecordEventFrame, 0x10);
GAME_FIELD_AT(PlayControlRecordEventFrame, f0A, f0A, 0x0A);
GAME_FIELD_AT(PlayControlRecordEventFrame, f0E, f0E, 0x0E);

/* The stack frame read_control_record_step works in
 * (input/control_readouts.c): arguments above the frame base, locals below
 * it. */
typedef struct GAME_PACKED ReadControlRecordStepFrame {
    uint16_t l02; /* +00 */
} ReadControlRecordStepFrame;
GAME_RECORD_SIZE(ReadControlRecordStepFrame, 0x02);
/* The base address points 0x2 bytes into ReadControlRecordStepFrame: locals lie below it. */
GAME_FIELD_AT(ReadControlRecordStepFrame, l02, l02, 0x00);

/* The stack frame scale_control_five_eighths works in
 * (input/control_readouts.c): arguments above the frame base, locals below
 * it. */
typedef struct GAME_PACKED ScaleControlFiveEighthsFrame {
    uint8_t unknown_00[10];
    uint16_t f0A; /* +0A */
} ScaleControlFiveEighthsFrame;
GAME_RECORD_SIZE(ScaleControlFiveEighthsFrame, 0x0C);
GAME_FIELD_AT(ScaleControlFiveEighthsFrame, f0A, f0A, 0x0A);

/* The stack frame scale_control_record_magnitude works in
 * (input/control_readouts.c): arguments above the frame base, locals below
 * it. */
typedef struct GAME_PACKED ScaleControlRecordMagnitudeFrame {
    uint16_t l02; /* +00 */
    uint8_t unknown_02[10];
    uint16_t f0A; /* +0C */
} ScaleControlRecordMagnitudeFrame;
GAME_RECORD_SIZE(ScaleControlRecordMagnitudeFrame, 0x0E);
/* The base address points 0x2 bytes into ScaleControlRecordMagnitudeFrame: locals lie below it. */
GAME_FIELD_AT(ScaleControlRecordMagnitudeFrame, l02, l02, 0x00);
GAME_FIELD_AT(ScaleControlRecordMagnitudeFrame, f0A, f0A, 0x0C);

/* The stack frame update_control_record_readouts works in
 * (input/control_readouts.c): arguments above the frame base, locals below
 * it. */
typedef struct GAME_PACKED UpdateControlRecordReadoutsFrame {
    uint8_t l11; /* +00 */
    uint32_t l10; /* +01 */
    uint16_t l0C; /* +05 */
    uint16_t l0A; /* +07 */
    uint16_t l08; /* +09 */
    uint16_t l06; /* +0B */
    uint16_t l04; /* +0D */
    uint16_t l02; /* +0F */
} UpdateControlRecordReadoutsFrame;
GAME_RECORD_SIZE(UpdateControlRecordReadoutsFrame, 0x11);
/* The base address points 0x11 bytes into UpdateControlRecordReadoutsFrame: locals lie below it. */
GAME_FIELD_AT(UpdateControlRecordReadoutsFrame, l11, l11, 0x00);
GAME_FIELD_AT(UpdateControlRecordReadoutsFrame, l10, l10, 0x01);
GAME_FIELD_AT(UpdateControlRecordReadoutsFrame, l0C, l0C, 0x05);
GAME_FIELD_AT(UpdateControlRecordReadoutsFrame, l0A, l0A, 0x07);
GAME_FIELD_AT(UpdateControlRecordReadoutsFrame, l08, l08, 0x09);
GAME_FIELD_AT(UpdateControlRecordReadoutsFrame, l06, l06, 0x0B);
GAME_FIELD_AT(UpdateControlRecordReadoutsFrame, l04, l04, 0x0D);
GAME_FIELD_AT(UpdateControlRecordReadoutsFrame, l02, l02, 0x0F);

/* The stack frame advance_sampled_callback works in
 * (input/input_device_callbacks.c): arguments above the frame base, locals
 * below it. */
typedef struct GAME_PACKED AdvanceSampledCallbackFrame {
    uint16_t l0C; /* +00 */
    uint16_t l0A; /* +02 */
    uint16_t l08; /* +04 */
    uint16_t l06; /* +06 */
} AdvanceSampledCallbackFrame;
GAME_RECORD_SIZE(AdvanceSampledCallbackFrame, 0x08);
/* The base address points 0xC bytes into AdvanceSampledCallbackFrame: locals lie below it. */
GAME_FIELD_AT(AdvanceSampledCallbackFrame, l0C, l0C, 0x00);
GAME_FIELD_AT(AdvanceSampledCallbackFrame, l0A, l0A, 0x02);
GAME_FIELD_AT(AdvanceSampledCallbackFrame, l08, l08, 0x04);
GAME_FIELD_AT(AdvanceSampledCallbackFrame, l06, l06, 0x06);

/* The stack frame advance_viewport_palette works in
 * (input/input_device_callbacks.c): arguments above the frame base, locals
 * below it. */
typedef struct GAME_PACKED AdvanceViewportPaletteFrame {
    uint32_t l14; /* +00 */
    uint32_t l10; /* +04 */
    uint8_t unknown_08[10];
    uint16_t l02; /* +12 */
} AdvanceViewportPaletteFrame;
GAME_RECORD_SIZE(AdvanceViewportPaletteFrame, 0x14);
/* The base address points 0x14 bytes into AdvanceViewportPaletteFrame: locals lie below it. */
GAME_FIELD_AT(AdvanceViewportPaletteFrame, l14, l14, 0x00);
GAME_FIELD_AT(AdvanceViewportPaletteFrame, l10, l10, 0x04);
GAME_FIELD_AT(AdvanceViewportPaletteFrame, l02, l02, 0x12);

/* The stack frame prepare_input_device_port works in
 * (input/input_device_callbacks.c): arguments above the frame base, locals
 * below it. */
typedef struct GAME_PACKED PrepareInputDevicePortFrame {
    uint8_t unknown_00[8];
    uint32_t f08; /* +08 */
} PrepareInputDevicePortFrame;
GAME_RECORD_SIZE(PrepareInputDevicePortFrame, 0x0C);
GAME_FIELD_AT(PrepareInputDevicePortFrame, f08, f08, 0x08);

/* The stack frame set_input_device_bounds works in
 * (input/input_device_callbacks.c): arguments above the frame base, locals
 * below it. */
typedef struct GAME_PACKED SetInputDeviceBoundsFrame {
    uint8_t unknown_00[10];
    uint16_t f0A; /* +0A */
    uint8_t unknown_0C[2];
    uint16_t f0E; /* +0E */
    uint8_t unknown_10[2];
    uint16_t f12; /* +12 */
    uint8_t unknown_14[2];
    uint16_t f16; /* +16 */
} SetInputDeviceBoundsFrame;
GAME_RECORD_SIZE(SetInputDeviceBoundsFrame, 0x18);
GAME_FIELD_AT(SetInputDeviceBoundsFrame, f0A, f0A, 0x0A);
GAME_FIELD_AT(SetInputDeviceBoundsFrame, f0E, f0E, 0x0E);
GAME_FIELD_AT(SetInputDeviceBoundsFrame, f12, f12, 0x12);
GAME_FIELD_AT(SetInputDeviceBoundsFrame, f16, f16, 0x16);

/* The stack frame load_setup_text_resources works in
 * (input/input_display_setup.c): arguments above the frame base, locals
 * below it. */
typedef struct GAME_PACKED LoadSetupTextResourcesFrame {
    uint16_t l02; /* +00 */
} LoadSetupTextResourcesFrame;
GAME_RECORD_SIZE(LoadSetupTextResourcesFrame, 0x02);
/* The base address points 0x2 bytes into LoadSetupTextResourcesFrame: locals lie below it. */
GAME_FIELD_AT(LoadSetupTextResourcesFrame, l02, l02, 0x00);

#endif
