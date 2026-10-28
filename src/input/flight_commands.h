#ifndef FA18_FLIGHT_COMMANDS_H
#define FA18_FLIGHT_COMMANDS_H
#include "input/command_selection.h"
#include "input/flight_command_types.h"

/* Shared flight actions reached by C1AC28 and C1AD74. These are internal
 * action bodies, not extra original functions or complete dispatch owners. */
typedef struct {
    /* `event` and `carried` are the values the sound children read: the request's event as the swap and sound-word
     * steps leave it, and the carried word as a deployed countermeasure replaces it. */
    FlightCommandResult (*consume)(void *context, enum FlightCommandChild child, uint32_t event, int16_t carried);
    void *context;
} FlightCommandHooks;
int is_flight_command(enum CommandAction action);
uint32_t execute_flight_command(const CommandRequest *request,
                               int16_t carried_event_word,
                               const FlightCommandHooks *hooks);
typedef struct { uint32_t event; FlightActionOutput output; int16_t carried; int carried_set; } FlightCommandExecution;
FlightCommandExecution execute_flight_command_result(const CommandRequest *request,
    int16_t carried_event_word,const FlightCommandHooks *hooks);
#endif
