#include "world/map_packet_static_data.h"
#include "game/storage.h"

static int resolve(const uint8_t *bytes, size_t byte_count, uint32_t base,
                   uint32_t address, const uint8_t **result, size_t *size) {
    /* Selectors and relative packet offsets use original numeric addresses.
     * Native image pointers can overlap that namespace on 32-bit hosts. */
    if (!bytes || !result || !size || address < base) return -1;
    const size_t offset = (size_t)(address - base);
    if (offset >= byte_count) return -1;
    *result = bytes + offset;
    *size = byte_count - offset;
    return 0;
}

int fa18_resolve_map_packet_control_pair(void *context, uint8_t mode,
                                         int8_t pair[2]) {
    FA18MapPacketStaticData *data = context;
    const size_t offset = (size_t)mode * 2u;
    if (!data || !pair || !data->control_bytes || offset + 2u > data->control_size)
        return -1;
    pair[0] = (int8_t)data->control_bytes[offset];
    pair[1] = (int8_t)data->control_bytes[offset + 1u];
    return 0;
}

int fa18_resolve_map_packet_control_stream(void *context, uint32_t address,
                                           const uint8_t **stream, size_t *size) {
    FA18MapPacketStaticData *data = context;
    return !data ? -1 : resolve(data->control_bytes, data->control_size,
                                FA18_MAP_PACKET_CONTROL_RUNTIME_BASE,
                                address, stream, size);
}

int fa18_resolve_map_packet_low_filter_row(void *context, uint32_t address,
                                           int16_t selector, int8_t row[4]) {
    FA18MapPacketStaticData *data = context;
    const uint8_t *source;
    size_t size;
    const int32_t offset = (int32_t)selector * 4;
    if (!data || !row || offset < 0 ||
        resolve(data->control_bytes, data->control_size,
                FA18_MAP_PACKET_CONTROL_RUNTIME_BASE, address,
                &source, &size) != 0 || (size_t)offset > size ||
        size - (size_t)offset < 4u)
        return -1;
    for (unsigned index = 0; index != 4; ++index)
        row[index] = (int8_t)source[(size_t)offset + index];
    return 0;
}

int fa18_resolve_map_packet_static_packet(void *context, uint32_t address,
                                          const uint8_t **packet, size_t *size) {
    FA18MapPacketStaticData *data = context;
    return !data ? -1 : resolve(data->packet_bytes, data->packet_size,
                                FA18_MAP_PACKET_PACKET_RUNTIME_BASE,
                                address, packet, size);
}

int fa18_resolve_map_packet_visibility_limit(void *context,int16_t index,uint16_t *limit) {
    FA18MapPacketStaticData *data=context;
    const uint8_t *source;
    size_t size;
    const int16_t offset=(int16_t)((uint16_t)index*2u);
    const uint32_t address=(uint32_t)(0x00c2adf8u+(uint32_t)(int32_t)offset);
    if(!data || !limit || resolve(data->control_bytes,data->control_size,
            FA18_MAP_PACKET_CONTROL_RUNTIME_BASE,address,&source,&size) || size<2u)
        return -1;
    *limit=fa18_be16(source);
    return 0;
}
