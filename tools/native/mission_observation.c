#include "mission_observation.h"
#include "game/game_image.h"
#include "diagnostics/lockstep_dump.h"
#include <assert.h>
#include <string.h>
#include <stdlib.h>
static uint8_t image[0x80000],buffers[0x80000];
void pilot_observe(const NativeFrontend *game) {
    if(!native_lockstep_copy_dump(image,0,sizeof image)) abort();
    memcpy(buffers,game->storage.buffers,sizeof buffers);
    const unsigned offset=(unsigned)((const uint8_t *)native_game_image.player_log-game->storage.buffers);
    if(offset>sizeof buffers-sizeof(PlayerLog)) abort();
    native_player_log_swap(buffers+offset);
}
uint8_t pilot_read_u8(OriginalAddress address) {
    if(address<sizeof buffers) return buffers[address];
    if(address<0xc00000u || address>=0xc80000u) abort();
    return image[address-0xc00000u];
}
uint16_t pilot_read_u16(OriginalAddress address) {return (uint16_t)((uint16_t)pilot_read_u8(address)<<8|pilot_read_u8(address+1));}
uint32_t pilot_read_u32(OriginalAddress address) {return (uint32_t)pilot_read_u16(address)<<16|pilot_read_u16(address+2);}
