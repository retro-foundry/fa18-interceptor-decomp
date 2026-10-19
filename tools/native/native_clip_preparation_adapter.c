/* Compile the actual preparation owner with and without its RTG cache.
 * The fixture observes drawing separately from the source geometry writes. */
#include "render/polygon_clip.c"
#include "game/records.h"

#if defined(FA18_NATIVE) && defined(FA18_AMIGA_RTG040) && defined(__GNUC__)
unsigned native_clip_test_cached_entries(void) {
    unsigned count=0;
    for(unsigned i=0;i<CLIP_PREP_ENTRIES;++i)count+=clip_preparations[i].input_count!=0;
    return count;
}
int native_clip_test_poison(uint16_t *carry) {
    const unsigned count=GAME_REF(ClipInput, CLIP_INPUT)->u00.s00.count;
    ClipPreparation *entry=clip_preparation(count,carry);
    if(!entry || !clip_prepared_matches(entry,count,carry) || !(entry->writes&1u))return 0;
    entry->scratch[0]^=1u;
    return 1;
}
#endif
