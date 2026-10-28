#ifndef FA18_GAME_FACES_H
#define FA18_GAME_FACES_H

/* Faces: polygons whose vertices are offsets into the transformed vertex
 * table (WORKSPACES, x, y, z words), copied into CLIP_INPUT unshifted and
 * drawn through clip_and_draw_polygon. A face with every z negative is
 * behind the eye and skipped. Each advances `*face` past its record and
 * returns what the clipper did (1 when drawn). */

#include "game/memory.h"
#include "game/record.h"

/* Two points (x, y, z words) and, further on, the halfway and quarter-way points between them. */
GAME_PACK_BEGIN
typedef struct GAME_PACKED {
    int16_t from[3];       /* +00 */
    int16_t to[3];         /* +06 */
    int16_t between[3][3]; /* +0C: vertices 2 to 4 of the same bank (split_edge does not touch them) */
    int16_t halfway[3];    /* +1E */
    int16_t quarter[3];    /* +24 */
} EdgePoints;
GAME_RECORD_SIZE(EdgePoints, 0x2A);

/* Word count, `count` vertex offsets, word colour ($C09952). At least
 * three offsets are read. */
int draw_indexed_face(StreamPtr *face);

/* Word count, one offset to `count` consecutive vertices, drawn in colour 7
 * with a colour-3 line on planes 0-1 ($C099F6). It copies one vertex past
 * the count, whose z also counts toward "behind". */
int draw_outlined_face(StreamPtr *face);

/* Word count, then the first `count` vertices of the table (at least four),
 * then a word colour ($C099AA). */
int draw_coloured_face(StreamPtr *face);

/* split_edge on the chosen record's points (CHOSEN_RECORD past its $A4
 * table), then on the workspace points the next stream offset names
 * ($C21C2E). */
void split_record_and_stream_edges(StreamPtr *stream);

/* From the edge's two points, the midpoint to
 * +$1E and the quarter point to +$24 ($C21C4C). */
void split_edge(EdgePoints *edge);

GAME_PACK_END
#endif
