/* Actual C1E4xx sorting, including the byte-copy path for 2-mod-4 lists.
 * Known complete records detect a shifted copy independently of rendering. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "game/game_image.h"
#include "game/stages.h"
#include "world/placement_records.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    static uint8_t original[22*24],expected[22*24];
    unsigned cases=0;
    for(unsigned alignment=0;alignment<4;alignment+=2) {
        for(unsigned count=2;count<=22;++count) {
            uint8_t *list=(uint8_t *)native_game_image.primary_list+alignment;
            unsigned order[22];
            for(unsigned i=0;i<count;++i) {
                PlacementEntry *record=(PlacementEntry *)(list+i*24);
                for(unsigned k=0;k<24;++k)list[i*24+k]=(uint8_t)(17*i+3*k+1);
                record->head=(uint16_t)(i<<8); /* zero shift, cached positive distance */
                record->descriptor=placement_model_address(&native_game_image.model_descriptors[16+i]);
                record->distance=(int16_t)(1+(7*i)%23);
                native_game_image.depth_values[i]=(uint16_t)i;order[i]=i;
            }
            memcpy(original,list,count*24);
            /* Independent stable far-to-near ordering of the known keys. */
            for(unsigned i=1;i<count;++i) {
                unsigned j=i,value=order[i];
                while(j && (1+(7*order[j-1])%23)<(1+(7*value)%23)) {order[j]=order[j-1];--j;}
                order[j]=value;
            }
            for(unsigned i=0;i<count;++i)memcpy(expected+i*24,original+order[i]*24,24);
            /* Group slots are the original pointer/word six-byte rows. */
            *(GameLong *)native_game_image.group_list=(uint32_t)(uintptr_t)list;
            *(GameWord *)((uint8_t *)native_game_image.group_list+4)=(int16_t)count;
            native_game_image.sort_lists_on=1;native_game_image.sort_list_count=1;native_game_image.sort_list_next=1;
            DisplaySortResult result={0};sort_display_list_retained(1,&result);
            if(memcmp(list,expected,count*24)) {
                printf("Sort mismatch: alignment=%u count=%u\n",alignment,count);return 20;
            }
            ++cases;
        }
    }
    printf("Placement sorting: %u complete-record cases across both word alignments passed\n",cases);
    return 0;
}
