#ifndef FA18_CARRIER_SUB_H
#define FA18_CARRIER_SUB_H
#include "game/records.h"

/* Deliberate enhanced-mode rules, separate from C266AE/C26EBE and the
 * aircraft quota used by C0A39E. Copied with the frontend's render snapshots. */
typedef struct {
    uint16_t hits,age,sinking,sunk; /* age: source steps with eight fraction bits */
    int32_t position[3];
    uint16_t heading;
} NativeCarrierSub;
enum { NATIVE_CARRIER_SUB_SLOT=15 };
struct NativeFrontend;
NativeCarrierSub *native_carrier_sub_bind(NativeCarrierSub *state);
void native_carrier_sub_reset(void);
int native_carrier_sub_removed(const ControlRecord *record);
int native_carrier_sub_hit(ControlRecord *target,const ControlRecord *attacker,unsigned damage);
void native_carrier_sub_step(void);
void native_carrier_sub_draw(const struct NativeFrontend *game);
#endif
