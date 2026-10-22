#ifndef FA18_FLIGHT_AUTOPILOT_TARGETS_H
#define FA18_FLIGHT_AUTOPILOT_TARGETS_H
#include <stdint.h>

/* The autopilot's maneuver handlers by action number: the addresses of original code the dispatch table at $C2BAF8
 * holds. The code switches on the action number; these identify the table's entries (and stay original addresses
 * when the image is relocated). */
static const uint32_t autopilot_action_targets[40] = {
    0xc2c48a,
    0xc2c18e,
    0xc2c204,
    0xc2c208,
    0xc2c20c,
    0xc2c310,
    0xc2c1e6,
    0xc2c48a,
    0xc2c216,
    0xc2c28c,
    0xc2bd5a,
    0xc2bd72,
    0xc2bd88,
    0xc2bdd8,
    0xc2bdf0,
    0xc2be06,
    0xc2be50,
    0xc2be74,
    0xc2be8a,
    0xc2bedc,
    0xc2beee,
    0xc2bf04,
    0xc2bf42,
    0xc2bf5a,
    0xc2bf70,
    0xc2bfca,
    0xc2bfe2,
    0xc2bff8,
    0xc2c03e,
    0xc2c050,
    0xc2c066,
    0xc2c0d0,
    0xc2c0e2,
    0xc2c0f8,
    0xc2bcc8,
    0xc2bcf8,
    0xc2bd0c,
    0xc2bd4a,
    0xc2c16c,
    0xc2c178,
};
#endif
