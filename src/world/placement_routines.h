#ifndef FA18_PLACEMENT_ROUTINES_H
#define FA18_PLACEMENT_ROUTINES_H

/* The descriptor routine a placement names (the long at its +0). The values are the original code addresses, which
 * the placement tables hold; each is named for the model it draws. */
enum PlacementRoutine {
    PLACEMENT_GROUND_HIGH = 0xC096BC,
    PLACEMENT_GROUND_LOW = 0xC096CA,
    PLACEMENT_MODEL_BELOW_CEILING = 0xC1ED3C,
    PLACEMENT_MODEL_NEAR = 0xC1ED48,
    PLACEMENT_AIRCRAFT_MODEL = 0xC1ED4C,
    PLACEMENT_MODEL = 0xC1EE14,
    PLACEMENT_RECORD_MODEL = 0xC22AC0,
    PLACEMENT_RECORD_LIFETIME_MODEL = 0xC22B1A,
    PLACEMENT_RECORD_STREAM_MODEL = 0xC22BBA,
};
#endif
