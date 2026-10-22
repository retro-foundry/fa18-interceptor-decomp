#include "game/fault.h"

#include "game/globals.h"
#include "game/memory.h"
#include "game/game_vars.h"
#include <stdio.h>
#include <stdlib.h>
#include "game/game_image.h"

void fault_hook(void) {
}

void fatal_error(uint16_t code) {
    native_game_image.page.c4.vars.error_code = code;
    fprintf(stderr, "native source fatal error: %04X\n", code);
    abort();
}
