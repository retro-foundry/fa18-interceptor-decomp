/* Compile the actual private record owner in its ordinary and RTG modes.
 * The fixture supplies source bytes, not another transform implementation. */
#include "render/model.c"

int native_record_test_vertices(gaddr bound,gaddr frame) {
    return record_vertices(bound,frame);
}
#if defined(FA18_AMIGA_RTG040) && defined(__GNUC__)
unsigned native_record_test_cached_records(void) {
    unsigned count=0;
    for(unsigned i=0;i<RECORD_TRANSFORM_RECORDS;++i)count+=record_transforms[i].valid!=0;
    return count;
}
int native_record_test_poison(unsigned record) {
    if(record>=RECORD_TRANSFORM_RECORDS || !record_transforms[record].valid)return 0;
    record_transforms[record].shown[0]^=1u;
    return 1;
}
#endif
