#ifndef FA18_GAME_GAME_IMAGE_H
#define FA18_GAME_GAME_IMAGE_H

/* The 512 KB source image ($C00000-$C7FFFF) as one object in BSS, laid out by
 * 64 KB page. Each page that has a game_vars.h struct is a union of it with the
 * raw bytes, so `native_game_image.page.c4.vars.view_mode` names the same bytes
 * as GAME_REF(Vars_C4, Vars_C4_base)->view_mode. The object's address is fixed
 * at link time, which lets GAME_REF fold constant addresses to absolute ones. */

#include "game/game_vars.h"
#include "game/globals.h"
#include "game/records.h"

union GameImage {
    uint8_t bytes[0x80000];
    struct {
        union { Vars_C0 vars; uint8_t raw[0x10000]; } c0;
        union { Vars_C1 vars; uint8_t raw[0x10000]; } c1;
        union { Vars_C2 vars; uint8_t raw[0x10000]; } c2;
        union { Vars_C3 vars; uint8_t raw[0x10000]; } c3;
        union { Vars_C4 vars; uint8_t raw[0x10000]; } c4;
        union { Vars_C5 vars; uint8_t raw[0x10000]; } c5;
        uint8_t c6[0x10000];
        uint8_t c7[0x10000];
    } page;
    /* The sixteen control records, 0x200 bytes each, from CONTROL_RECORDS to
     * WORKSPACE_RECORDS. They lie inside the C4 page, over its unnamed bytes. */
    struct {
        uint8_t before[CONTROL_RECORDS - 0xC00000u];
        ControlRecord control[16];
    } records;
};
GAME_STATIC_CHECK(GameImage_size_check, sizeof(union GameImage) == 0x80000);
GAME_STATIC_CHECK(GameImage_records_check,
    offsetof(union GameImage, records.control) + sizeof(ControlRecord[16]) == WORKSPACE_RECORDS - 0xC00000u);
GAME_STATIC_CHECK(GameImage_c0_check, offsetof(union GameImage, page.c0) == Vars_C0_base - 0xC00000u);
GAME_STATIC_CHECK(GameImage_c1_check, offsetof(union GameImage, page.c1) == Vars_C1_base - 0xC00000u);
GAME_STATIC_CHECK(GameImage_c2_check, offsetof(union GameImage, page.c2) == Vars_C2_base - 0xC00000u);
GAME_STATIC_CHECK(GameImage_c3_check, offsetof(union GameImage, page.c3) == Vars_C3_base - 0xC00000u);
GAME_STATIC_CHECK(GameImage_c4_check, offsetof(union GameImage, page.c4) == Vars_C4_base - 0xC00000u);
GAME_STATIC_CHECK(GameImage_c5_check, offsetof(union GameImage, page.c5) == Vars_C5_base - 0xC00000u);

/* A control record by its game address (CONTROL_RECORDS + n * 0x200), and back.
 * Game address 0 and a null pointer stand for each other: work structs start
 * zeroed, and a null handle must not turn into a bogus address. */
static inline ControlRecord *game_control_record(gaddr handle) {
    return handle ? (ControlRecord *)((uint8_t *)native_game_image.records.control + (handle - CONTROL_RECORDS))
                  : (ControlRecord *)0;
}
static inline gaddr game_control_addr(const ControlRecord *record) {
    return record ? (gaddr)((const uint8_t *)record - (const uint8_t *)native_game_image.records.control) + CONTROL_RECORDS
                  : 0;
}
#define CONTROL_RECORD(handle) game_control_record(GAME_ARG(handle))
#define CONTROL_ADDR(record) game_control_addr(record)

#endif
