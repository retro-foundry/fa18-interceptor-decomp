#ifndef FA18_GAME_SHAPES_H
#define FA18_GAME_SHAPES_H

/* Small records reached through pointers in the game data. */

#include "game/record.h"

GAME_PACK_BEGIN
typedef struct GAME_PACKED LineSegment {
    int16_t x0; /* +00 */
    int16_t y0; /* +02 */
    int16_t x1; /* +04 */
    int16_t y1; /* +06 */
} LineSegment;
GAME_RECORD_SIZE(LineSegment, 0x08);
GAME_FIELD_AT(LineSegment, x0, x0, 0x00);
GAME_FIELD_AT(LineSegment, y0, y0, 0x02);
GAME_FIELD_AT(LineSegment, x1, x1, 0x04);
GAME_FIELD_AT(LineSegment, y1, y1, 0x06);

/* A 16-byte entry of the region shape table (the polygons a region is made of): the selector of its model descriptor, then its position
 * in cells, the index of its adjustment pair and its offsets; a cell of -1 ends the table and any other negative cell skips the entry. */
typedef struct GAME_PACKED RegionShapeEntry {
    int16_t descriptor_selector; /* +00: offset into the model descriptors */
    int16_t cell_x; /* +02 */
    int16_t cell_z; /* +04 */
    int16_t adjustment; /* +06: index (times 4) into grid_adjust_words */
    int16_t offset_x; /* +08 */
    int16_t offset_z; /* +0A */
    uint8_t unused_0C[4]; /* zero in all four entries; nothing reads it */
} RegionShapeEntry;
GAME_RECORD_SIZE(RegionShapeEntry, 0x10);
GAME_FIELD_AT(RegionShapeEntry, descriptor_selector, descriptor_selector, 0x00);
GAME_FIELD_AT(RegionShapeEntry, cell_x, cell_x, 0x02);
GAME_FIELD_AT(RegionShapeEntry, cell_z, cell_z, 0x04);
GAME_FIELD_AT(RegionShapeEntry, adjustment, adjustment, 0x06);
GAME_FIELD_AT(RegionShapeEntry, offset_x, offset_x, 0x08);
GAME_FIELD_AT(RegionShapeEntry, offset_z, offset_z, 0x0A);

/* A 16-byte entry of the list buffer: the view-space x and depth of a point (y is unused), and the tag word that
 * names the record it belongs to (a zero entry ends the list). */
typedef struct GAME_PACKED ListPoint {
    uint32_t x; /* +00 */
    uint32_t y; /* +04 */
    uint32_t z; /* +08 */
    uint16_t tag; /* +0C */
} ListPoint;
GAME_RECORD_SIZE(ListPoint, 0x0E);
GAME_FIELD_AT(ListPoint, x, x, 0x00);
GAME_FIELD_AT(ListPoint, y, y, 0x04);
GAME_FIELD_AT(ListPoint, z, z, 0x08);
GAME_FIELD_AT(ListPoint, tag, tag, 0x0C);

typedef struct GAME_PACKED MarkOffset {
    uint8_t dx; /* +00 */
    uint8_t dy; /* +01 */
} MarkOffset;
GAME_RECORD_SIZE(MarkOffset, 0x02);
GAME_FIELD_AT(MarkOffset, dx, dx, 0x00);
GAME_FIELD_AT(MarkOffset, dy, dy, 0x01);

/* A group of the sort list: the address of its entries (the high word negative ends the list) and their count. */
typedef struct GAME_PACKED GroupSlot {
    uint32_t entries; /* +00 */
    uint16_t count; /* +04 */
} GroupSlot;
GAME_RECORD_SIZE(GroupSlot, 0x06);
GAME_FIELD_AT(GroupSlot, entries, entries, 0x00);
GAME_FIELD_AT(GroupSlot, count, count, 0x04);

/* One entry of the scene dispatch table: the offset of a scene block (from the table start) and the word that goes to scene_dispatch_admitted. */
typedef struct GAME_PACKED SceneModeEntry {
    int16_t block_offset; /* +00 */
    int16_t admitted; /* +02 */
} SceneModeEntry;
GAME_RECORD_SIZE(SceneModeEntry, 0x04);
GAME_FIELD_AT(SceneModeEntry, block_offset, block_offset, 0x00);
GAME_FIELD_AT(SceneModeEntry, admitted, admitted, 0x02);

/* Exec's struct Interrupt: a list node followed by its data and code (here the vertical-blank server). */
typedef struct GAME_PACKED ExecInterrupt {
    uint32_t succ; /* +00 */
    uint32_t pred; /* +04 */
    uint8_t type; /* +08: 2 */
    int8_t priority; /* +09 */
    uint32_t name; /* +0A: address of the name string */
    uint32_t data; /* +0E */
    uint32_t code; /* +12: the server routine */
} ExecInterrupt;
GAME_RECORD_SIZE(ExecInterrupt, 0x16);
GAME_FIELD_AT(ExecInterrupt, type, type, 0x08);
GAME_FIELD_AT(ExecInterrupt, name, name, 0x0A);
GAME_FIELD_AT(ExecInterrupt, code, code, 0x12);

/* A scene descriptor: the position of the scene (x, y, z) and then a table of attribute bytes (the low nibble is the detail shift). */
typedef struct GAME_PACKED SceneDescriptor {
    int16_t x; /* +00 */
    int16_t y; /* +02 */
    int16_t z; /* +04 */
    uint8_t attributes[1]; /* +06: indexed by the entry's offset */
} SceneDescriptor;
GAME_RECORD_SIZE(SceneDescriptor, 0x07);
GAME_FIELD_AT(SceneDescriptor, x, x, 0x00);
GAME_FIELD_AT(SceneDescriptor, y, y, 0x02);
GAME_FIELD_AT(SceneDescriptor, z, z, 0x04);
GAME_FIELD_AT(SceneDescriptor, attributes, attributes, 0x06);


/* One step of the cockpit slide animation (slide_table, 8 bytes each): the pointer to the byte that bounds it and the pointer to its row offsets. */
typedef struct GAME_PACKED SlideEntry {
    uint32_t limit; /* +00: the address of the byte that bounds the step */
    GamePointer rows; /* +04 */
} SlideEntry;
GAME_RECORD_SIZE(SlideEntry, 0x08);
GAME_FIELD_AT(SlideEntry, limit, limit, 0x00);
GAME_FIELD_AT(SlideEntry, rows, rows, 0x04);

/* An Amiga struct BitMap, as C0E57E/C0E59E build it for the cockpit's two ILBM pictures (the instrument panel and its frame):
 * the row size and the row count, a flag byte, the plane count (five here), a pad word and the plane pointers. C16982 uses
 * the first four planes for the cockpit and the fifth is retained in the immutable asset bank. */
typedef struct GAME_PACKED ImageObject {
    uint16_t bytes_per_row; /* +00 */
    uint16_t rows;          /* +02 */
    uint8_t flags;          /* +04 */
    uint8_t depth;          /* +05: the number of planes */
    uint16_t pad;           /* +06 */
    GamePointer plane[8];   /* +08 */
} ImageObject;
GAME_RECORD_SIZE(ImageObject, 0x28);
GAME_FIELD_AT(ImageObject, bytes_per_row, bytes_per_row, 0x00);
GAME_FIELD_AT(ImageObject, rows, rows, 0x02);
GAME_FIELD_AT(ImageObject, flags, flags, 0x04);
GAME_FIELD_AT(ImageObject, depth, depth, 0x05);
GAME_FIELD_AT(ImageObject, plane, plane, 0x08);

GAME_PACK_END
#endif
