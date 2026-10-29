/* Validation-only keyboard pilot; never linked into the playable runner. */
#ifndef FA18_MISSION_PILOT_H
#define FA18_MISSION_PILOT_H
#include "game/frontend.h"
#include <stdio.h>

typedef struct {
    unsigned gun_only;
    int avoid_cruise_region; /* Test route: leave final-patrol admission for fighters. */
    unsigned salvo; /* Diagnostic input: permit two concurrent player missiles. */
    double home[3], forward[3], previous_x, previous_y;
    double feedback_scale;
    unsigned feedback_tick;
    int timed_feedback; /* Diagnostic only: derivative gains use elapsed PAL time. */
    int mission_check_route; /* Higher return clearance, then a powered wire approach. */
    unsigned patrol_waypoint;
    int early_wire_descent;
    unsigned scene, phase, target, started, objective, target_press, completions, grade;
    unsigned mode, trace;
    int force_return, formation_started, formation_done;
    int complete_flight, combat_started, return_started;
    int gun_aiming; /* Keep world-turn and local sight feedback histories distinct. */
    int tour_flight, new_final_flight;
    int campaign_flight;
    int patrol_flight; /* Validation approach only: observe aircraft, do not fire. */
    int manage_gear;
    int wait_for_approach_height; /* Validation input: finish descent before final. */
    int approach_at_standoff_height; /* Use the requested approach point's height. */
    int carrier_wire_return; /* Validation destination from live arrestor geometry. */
    int touchdown_approach; /* Optional input: settle at observed takeoff height before final. */
    int touchdown_descent_started;
    unsigned gear_key_tick;
    unsigned ground_attack_target;
    double ground_attack_yaw;
    int ground_breakaway;
    int escort_flight, final_flight, final_sequence, rescue_flight, cruise_flight;
    unsigned rescue_drop_tick;
    double rescue_drop_yaw;
    unsigned final_breakaway_tick, final_shot_tick;
    double final_breakaway_yaw;
    unsigned return_input_phase;
    unsigned missile_target, missile_tick, weapon_press;
    unsigned defense_tick;
    int defense_key;
    int rudder, pitch, roll, throttle, fire, hook;
    FILE *keys;
} MissionPilot;
void mission_pilot_event(MissionPilot *pilot,NativeFrontend *game,int code,int down);
void mission_pilot_tick(MissionPilot *pilot,NativeFrontend *game);
#endif
