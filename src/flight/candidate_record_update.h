#ifndef FA18_GAME_CANDIDATE_RECORD_UPDATE_H
#define FA18_GAME_CANDIDATE_RECORD_UPDATE_H

#include "flight/candidate_level_walk.h"
#include "flight/candidate_record_scan.h"

typedef enum CandidateUpdatePath {
    CANDIDATE_UPDATE_EARLY,
    CANDIDATE_UPDATE_SIDE,
    CANDIDATE_UPDATE_FACE,
    CANDIDATE_UPDATE_TERMINAL,
    CANDIDATE_UPDATE_LEVEL
} CandidateUpdatePath;

typedef struct CandidateUpdateWork {
    CandidateScanWork scan;
    CandidateProbe probe;
    CandidateLevelWork level;
    CandidateUpdatePath path;
    int result;
    int pass;
    int had_probe;
    const void *final_geometry_a4;
    /* C27142/C27504 leave the last candidate/selected reference in A3.
     * The following record's sight tail consumes it. Early paths retain
     * the caller's incoming reference. */
    ControlRecord *reference_record;
} CandidateUpdateWork;

/* Complete memory-side path of $C26EBE; caller-visible register glue is
 * separate. The result is the source's D0 value: 0, $10, $20 or $40. */
int update_candidate_record(CandidateUpdateWork *work,
                            int32_t relative_x, int32_t relative_y,
                            int32_t relative_z);

#endif
