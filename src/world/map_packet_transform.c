#include "math/integer.h"
#include "world/map_packet_transform.h"

static int16_t add_word(int16_t left, int16_t right) {
    return (int16_t)((uint16_t)left + (uint16_t)right);
}

static int32_t add_long(int32_t left, int32_t right) {
    return (int32_t)((uint32_t)left + (uint32_t)right);
}

static int32_t asr_long_8(int32_t value) {
    return native_asr32(value,8);
}

static int16_t asl_word(int16_t value, unsigned count) {
    count &= 63u;
    if (!count) return value;
    if (count >= 16u) return 0;
    return (int16_t)((uint16_t)value << count);
}

static int16_t project_component(int16_t first, int16_t second,
                                 int16_t first_coefficient,
                                 int16_t second_coefficient,
                                 int16_t base, uint16_t shift,
                                 uint32_t *register_value) {
    const int32_t sum = add_long((int32_t)first * first_coefficient,
                                 (int32_t)second * second_coefficient);
    uint32_t value = (uint32_t)asr_long_8(sum);
    const int16_t projected = asl_word(add_word((int16_t)value, base), shift);
    if (register_value)
        *register_value = (value & 0xffff0000u) | (uint16_t)projected;
    return projected;
}

#if defined(FA18_AMIGA) && defined(__GNUC__) && defined(__m68k__)
static int ranges_overlap(const void *a,size_t an,const void *b,size_t bn) {
    const uintptr_t x=(uintptr_t)a,y=(uintptr_t)b;
    return an && bn && (x>=y?x-y<bn:y-x<an);
}

static uint32_t transform_pairs_amiga(const FA18MapPacketTransform *transform,
    const FA18MapPacketPair *pairs,FA18MapPacketProjectionRecord *output,unsigned count) {
    _Static_assert(offsetof(FA18MapPacketTransform,output_base)==4 &&
                   offsetof(FA18MapPacketTransform,matrix)==12,"Map transform layout");
    const unsigned shift=transform->detail_shift;
    unsigned remaining=count-1;
    int32_t first,second,sum,term,last_y;
    /* C2AF92: two native signed-word products, wrapped long addition, Q8
     * shift, then word additions/shifts. The Y register retains its high
     * word from the arithmetic shift, just as the original move.w does. */
#define PACKET_ROW(mx,mz,b) \
    "move.w %[first],%[sum]\n\tmuls.w " mx "(%[transform]),%[sum]\n\t" \
    "move.w %[second],%[term]\n\tmuls.w " mz "(%[transform]),%[term]\n\t" \
    "add.l %[term],%[sum]\n\tasr.l #8,%[sum]\n\t" \
    "add.w " b "(%[transform]),%[sum]\n\tlsl.w %[shift],%[sum]\n\t"
    __asm__ volatile(
        "1: move.w (%[pairs])+,%[first]\n\tmove.w (%[pairs])+,%[second]\n\t"
        "add.w 0(%[transform]),%[first]\n\tadd.w 2(%[transform]),%[second]\n\t"
        PACKET_ROW("12","16","4")
        "move.w %[sum],(%[out])+\n\t"
        PACKET_ROW("18","22","6")
        "move.l %[sum],%[last_y]\n\tmove.w %[sum],(%[out])+\n\t"
        PACKET_ROW("24","28","8")
        "move.w %[sum],(%[out])+\n\tdbra %[remaining],1b"
        : [pairs] "+&a"(pairs),[out] "+&a"(output),[remaining] "+&d"(remaining),
          [first] "=&d"(first),[second] "=&d"(second),[sum] "=&d"(sum),[term] "=&d"(term),[last_y] "=&d"(last_y)
        : [transform] "a"(transform),[shift] "d"(shift) : "cc","memory");
#undef PACKET_ROW
    return (uint32_t)last_y;
}
#if defined(FA18_AMIGA_RTG060)
int fa18_transform_map_packet_stream(const FA18MapPacketTransform *transform,
    const uint8_t *stream,FA18MapPacketProjectionRecord *output,unsigned count) {
    if(!transform || !stream || !output || !count || count>0x12 ||
       ranges_overlap(stream,count*4u,output,count*6u) ||
       ranges_overlap(output,count*6u,transform,sizeof *transform))return 0;
    const unsigned shift=transform->detail_shift;
    unsigned remaining=count-1;
    const uint16_t seed_x=(uint16_t)(transform->packed_seed>>16),seed_z=(uint16_t)transform->packed_seed;
    int32_t first,second,sum,term;
    /* The original pair list is already native-endian. Keep its two seed
     * words live and publish the three wrapped output components directly
     * to the clip workspace, with no intermediate decoded pair array. */
#define STREAM_ROW(mx,mz,b,SCALE) \
    "move.w %[first],%[sum]\n\tmuls.w " mx "(%[transform]),%[sum]\n\t" \
    "move.w %[second],%[term]\n\tmuls.w " mz "(%[transform]),%[term]\n\t" \
    "add.l %[term],%[sum]\n\tasr.l #8,%[sum]\n\t" \
    "add.w " b "(%[transform]),%[sum]\n\t" SCALE "move.w %[sum],(%[out])+\n\t"
#define STREAM_TRANSFORM(SCALE,SHIFT_INPUT) \
    __asm__ volatile( \
        "1: move.w (%[stream])+,%[first]\n\tmove.w (%[stream])+,%[second]\n\t" \
        "add.w %[seed_x],%[first]\n\tadd.w %[seed_z],%[second]\n\t" \
        STREAM_ROW("12","16","4",SCALE) STREAM_ROW("18","22","6",SCALE) \
        STREAM_ROW("24","28","8",SCALE) "dbra %[remaining],1b" \
        : [stream] "+&a"(stream),[out] "+&a"(output),[remaining] "+&d"(remaining), \
          [first] "=&d"(first),[second] "=&d"(second),[sum] "=&d"(sum),[term] "=&d"(term) \
        : [transform] "a"(transform),[seed_x] "d"(seed_x),[seed_z] "d"(seed_z) SHIFT_INPUT \
        : "cc","memory")
#define SHIFT_INPUT , [shift] "d"(shift)
    if(shift)STREAM_TRANSFORM("lsl.w %[shift],%[sum]\n\t",SHIFT_INPUT);
    else STREAM_TRANSFORM("",);
#undef SHIFT_INPUT
#undef STREAM_TRANSFORM
#undef STREAM_ROW
    return 1;
}
#endif
#endif

int fa18_transform_map_packet_pairs(const FA18MapPacketTransform *transform,
                                    const FA18MapPacketPair *pairs,
                                    size_t pair_count, int16_t count,
                                    FA18MapPacketProjectionRecord *output,
                                    size_t output_count,
                                    uint16_t *transformed_count,
                                    FA18MapPacketTransformRegisters *registers) {
    if (!transform || !transformed_count ||
        (count > 0 && (!pairs || !output)))
        return -1;
    *transformed_count = 0;
    if (registers) registers->last_y_register = 0;
    if (count <= 0) return 0;
    const size_t entries = (uint16_t)count;
    if (entries > pair_count || entries > output_count) return -1;

#if defined(FA18_AMIGA) && defined(__GNUC__) && defined(__m68k__)
    const size_t input_bytes=entries*sizeof *pairs,output_bytes=entries*sizeof *output;
    /* The ordinary packet stage supplies independent stack/source/workspace
     * views. Unusual aliasing keeps the exact live scalar stores below. */
    if(!ranges_overlap(output,output_bytes,pairs,input_bytes) &&
       !ranges_overlap(output,output_bytes,transform,sizeof *transform) &&
       (!registers || (!ranges_overlap(registers,sizeof *registers,pairs,input_bytes) &&
        !ranges_overlap(registers,sizeof *registers,transform,sizeof *transform) &&
        !ranges_overlap(registers,sizeof *registers,output,output_bytes)))) {
        const uint32_t last_y=transform_pairs_amiga(transform,pairs,output,(unsigned)entries);
        if(registers) registers->last_y_register=last_y;
        *transformed_count=(uint16_t)entries;
        return 0;
    }
#endif
    const int16_t seed_high = (int16_t)(transform->packed_seed >> 16);
    const int16_t seed_low = (int16_t)transform->packed_seed;
    for (size_t index = 0; index != entries; ++index) {
        const int16_t first = add_word(seed_high, pairs[index].value[0]);
        const int16_t second = add_word(seed_low, pairs[index].value[1]);
        output[index].value[0] = project_component(first, second,
                                                   transform->matrix.value[0],
                                                   transform->matrix.value[2],
                                                   transform->output_base[0],
                                                   transform->detail_shift, 0);
        output[index].value[1] = project_component(first, second,
                                                   transform->matrix.value[3],
                                                   transform->matrix.value[5],
                                                   transform->output_base[1],
                                                   transform->detail_shift,
                                                   registers ? &registers->last_y_register : 0);
        output[index].value[2] = project_component(first, second,
                                                   transform->matrix.value[6],
                                                   transform->matrix.value[8],
                                                   transform->output_base[2],
                                                   transform->detail_shift, 0);
    }
    *transformed_count = (uint16_t)entries;
    return 0;
}
