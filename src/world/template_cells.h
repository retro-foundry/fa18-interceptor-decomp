#ifndef FA18_WORLD_TEMPLATE_CELLS_H
#define FA18_WORLD_TEMPLATE_CELLS_H
#include <stdint.h>

/* One entry of a cell's template stream: the level in the low nibble of `header` ($FF ends the stream),
 * `flags` (bit 7: the position comes from a template pair and x, z are unused) and the cell-relative position. */
typedef struct TemplateEntry {
    uint8_t header;
    uint8_t flags;
    uint16_t x;
    uint16_t z;
} TemplateEntry;

/* The templates of one terrain cell column: the sorted cell keys (one more than `count`: the search also
 * probes a final element, as the original's did) and, for each key, its template stream.
 * count < 0 marks a column with no templates. */
typedef struct TemplateCellSet {
    int16_t count;
    const int16_t *keys;
    const TemplateEntry *const *streams;
} TemplateCellSet;

/* The three template directories (x, y and z), indexed by row. */
extern const TemplateCellSet *const template_directory[3][128];

#endif
