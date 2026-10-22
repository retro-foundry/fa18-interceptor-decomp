#ifndef FA18_NATIVE_SETUP_H
#define FA18_NATIVE_SETUP_H
#include "game/stage_routines.h"
#include "game/frontend.h"
#include "game/memory.h"
/* Source stage callbacks after the Free Flight code acknowledgement. */
enum NativeSetupStageResult { NATIVE_SETUP_UNHANDLED, NATIVE_SETUP_COMPLETE,
    NATIVE_SETUP_INPUT_PRESERVED };
int native_setup_stage(NativeFrontend *game,enum StageRoutine routine);
#endif
