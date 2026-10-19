#ifndef FA18_GAME_RECORD_MATRIX_UPDATE_H
#define FA18_GAME_RECORD_MATRIX_UPDATE_H
#include "game/records.h"

#include "game/memory.h"
#include "math/matrix.h"

/* $C2D408-$C2D492: class-$30 route through $C2D954. Returns 1 when the
 * tracking call ran, 0 when the existing angle words went straight through. */
int update_record_class30_matrix(ControlRecord *record);

/* $C2D496-$C2D99A. `d` starts as the caller's data registers and retains
 * the pre-transform arithmetic for register glue. The optional side hook
 * observes the direct C child before/after execution for temporary register
 * compatibility; the observer never owns or substitutes the game call. */
typedef struct RecordMatrixRun {
    uint32_t d[8];
    MatrixTransformAngleState transform;
    uint32_t last_term;
    int16_t transformed_angles[3];
    uint16_t angles[3];
    int orientation_written;
    int used_matrix_side;
    int used_depth;
} RecordMatrixRun;
enum RecordMatrixSidePhase { RECORD_MATRIX_SIDE_BEFORE, RECORD_MATRIX_SIDE_AFTER };
typedef void (*RecordMatrixSideHook)(void *context, enum RecordMatrixSidePhase phase,
                                    uint32_t d[8]);
void update_record_nonclass_matrix(ControlRecord *record, RecordMatrixRun *run, RecordMatrixSideHook side_hook, void *context);
#ifndef FA18_AMIGA
typedef void (*NativeMatrixObserver)(void *context,gaddr record,const RecordMatrixRun *run,int completed);
void native_matrix_observer(NativeMatrixObserver observer,void *context);
#endif

/* Whole C2D408 call carried as C arguments/results. The working words are
 * temporary caller compatibility, not a CPU/register-file reference. */
typedef struct {
    ControlRecord *record;
    uint32_t working[8];
} RecordMatrixInput;
typedef struct {
    RecordMatrixRun run;
    int class30, tracked, snap;
    int32_t old_azimuth, x, y, z;
} RecordMatrixResult;
void update_record_matrix(const RecordMatrixInput *input, RecordMatrixResult *result,
                          RecordMatrixSideHook side_hook, void *context);

/* $C2D704-$C2D99A: the continuation after the record matrix transform.
 * Angles are D4-D6 on entry. Returns 1 when it reaches the orientation
 * writer, 0 when the source returns early after changing a velocity word. */
int finish_record_matrix_angles(ControlRecord *record, uint16_t angles[3]);

#endif
