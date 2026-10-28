#ifndef FA18_RECORD_STEERING_H
#define FA18_RECORD_STEERING_H
#include "game/records.h"
#include "game/memory.h"
typedef struct {
 uint32_t controls,selection,turn;
 ControlRecord *record;
} RecordSteeringState;
RecordSteeringState select_record_turn(RecordSteeringState);
RecordSteeringState select_record_roll(RecordSteeringState);
RecordSteeringState select_record_neutral(RecordSteeringState);
RecordSteeringState select_record_pitch(RecordSteeringState);
RecordSteeringState select_record_pitch_preserving_controls(RecordSteeringState);
RecordSteeringState select_record_pitch_branch(RecordSteeringState);
#endif
