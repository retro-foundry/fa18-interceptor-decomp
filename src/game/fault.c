#include "game/fault.h"

#include "game/globals.h"
#include "game/memory.h"
#include "game/game_vars.h"
#ifdef FA18_NATIVE
#include <stdio.h>
#include <stdlib.h>
#endif

void fault_hook(void) {
}

void fatal_error(uint16_t code) {
#ifdef FA18_NATIVE
    GAME_VAR_SET(Vars_C4, error_code, code);
    fprintf(stderr, "native source fatal error: %04X\n", code);
    abort();
#else
    for (;;) {
        GAME_VAR_SET(Vars_C4, error_code, code);
        fault_hook();
    }
#endif
}
