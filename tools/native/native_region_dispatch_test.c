/* C28996 reads the two coarse cells; C28B34 tests HEAD bit 6 before copying
 * a descriptor. These controlled child contracts do not seed a mission. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "flight/flight_dynamics.h"
#include "game/game_image.h"
#include "flight/record_layouts.h"
#include "flight/candidate_level_walk.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct { unsigned entered, active; } Visits;
static DynamicsState visit(void *context,enum DynamicsChild child,DynamicsState w) {
    Visits *v=context;
    if(child==DY_REGION_ENTER) ++v->entered;
    else { assert(child==DY_REGION_ACTIVE);++v->active; }
    return w;
}
static void coarse_cells(void) {
    /* Empty region [-20,20] x [200,210]; the fractional X word is not Z. */
    int16_t area[]={-20,20,200,210,0};
    native_game_image.zone_areas[0]=(uint8_t *)area;
    native_game_image.zone_areas[1]=(uint8_t *)(uintptr_t)0xffffffffu;
    native_game_image.schedule_blocked=0;
    ControlRecord *player=&native_game_image.control[0];
    player->cell_x=5;player->cell_z=205;
    const int16_t fractions[]={-3000,0,200,205,210,3000};
    for(unsigned i=0;i<sizeof fractions/sizeof fractions[0];++i) {
        Visits v={0};const DynamicsHooks h={.context=&v,.consume_values=visit};
        player->x_fraction=fractions[i];native_game_image.command_status_byte_03=0;
        update_scene_regions((DynamicsState){0},&h);
        assert(v.entered==1 && v.active==0);
        assert(native_game_image.command_status_byte_03==1);
        update_scene_regions((DynamicsState){0},&h);
        assert(v.entered==1 && v.active==1);
        player->cell_z=211;
        update_scene_regions((DynamicsState){0},&h);
        assert(v.entered==1 && v.active==1);
        assert(native_game_image.command_status_byte_03==0);
        player->cell_z=205;
    }
}
static void active_slots(void) {
    ControlRecord model={0};model.head=0x8000;
    native_game_image.model_descriptors[0]=(ModelDescriptor){.data=(uint8_t *)&model};
    const ModelDescriptor source=native_game_image.model_descriptors[0];
    const uint16_t states[]={0,0x80,0x4000,0xffff};
    for(unsigned occupied=0;occupied<2;++occupied) for(unsigned i=0;i<4;++i) {
        const uint16_t entry[]={0,0x12,12,0,0};
        ControlRecord *record=&native_game_image.control[12];
        record->head=occupied?0x40:0;record->f02w=states[i];
        ModelDescriptor *scratch=&native_game_image.model_descriptors[28];
        memset(scratch,0,sizeof *scratch);
        const ModelDescriptor before=*scratch;
        /* An exhausted quota stops after the eligibility/descriptor phase. */
        native_game_image.scene_dispatch_admitted=0;
        native_game_image.scene_dispatch_created=0;
        dispatch_region_records((DynamicsState){.geometry=(uint8_t *)entry},NULL);
        assert(memcmp(scratch,occupied?&before:&source,sizeof *scratch)==0);
        assert(record->head==(occupied?0x40:0) && record->f02w==states[i]);
    }
}
static void collision_descriptors(void) {
    ControlRecord model={0};model.head=0x8000;
    ModelDescriptor *descriptor=&native_game_image.model_descriptors[20];
    *descriptor=(ModelDescriptor){.data=(uint8_t *)&model};
    PlacementEntry placement={.head=0x410};
    native_game_image.last_placement=(uint8_t *)&placement;
    native_game_image.emitted_count=1;
    native_game_image.pair_override_01=0;native_game_image.post_input_event=0;
    native_game_image.gauge_shown_02=16;
    ControlRecord *record=&native_game_image.control[4];
    memset(record,0,sizeof *record);
    record->head=0x40;record->cell_x=2;record->cell_z=3;record->x_fraction=100;
    for(unsigned flags=0;flags<4;++flags) {
        native_game_image.slot_table[0]=(RecordSlot){.cell_x=2,.cell_z=3};
        placement.descriptor=placement_model_address(descriptor)|(uint32_t)flags<<30;
        const DynamicsState result=collide_scene_motion((DynamicsState){0},0,NULL);
        assert(result.primary==0 && native_game_image.script_record_02==4);
    }
}
static DynamicsState component_hit(void *context,enum DynamicsChild child,DynamicsState w) {
    unsigned *calls=context;
    assert(child==DY_COMPONENT_COLLISION);++*calls;w.rate_z=1;return w;
}
static void model_headers(void) {
    static const int16_t headers[][3]={{(int16_t)0x8001,0,0},{0x4000,0x1000,16},{0,0x4000,16}};
    PlacementEntry entry={.head=0x410,.descriptor=placement_model_address(&native_game_image.model_descriptors[20])};
    native_game_image.last_placement=(uint8_t *)&entry;
    ControlRecord *record=&native_game_image.control[4];record->x_fraction=0;
    for(unsigned i=0;i<3;++i) {
        uint8_t model[64]={0};memcpy(model,headers[i],sizeof headers[i]);
        model[7+(i?16:1)]=0x10;
        native_game_image.model_descriptors[20]=(ModelDescriptor){.data=model};
        native_game_image.slot_table[0]=(RecordSlot){.cell_x=2,.cell_z=3};
        unsigned calls=0;const DynamicsHooks h={.context=&calls,.consume_values=component_hit};
        const DynamicsState result=collide_scene_motion((DynamicsState){0},0,&h);
        assert(result.primary==1 && calls==1);
    }
}
static void level_descriptors(void) {
    uint8_t *model=native_game_image.workspace_bytes;
    memset(model,0,16);
    *(GameWord *)model=(int16_t)0x8000;
    model[7]=0x10;
    native_game_image.model_descriptors[20]=(ModelDescriptor){.data=model};
    PlacementEntry entries[2]={0};
    int16_t normals[16]={0},bounds[16]={0};
    normals[7]=1;normals[11]=-1;
    for(unsigned flags=0;flags<4;++flags) {
        ControlRecord selected={0};
        selected.position[0]=100;selected.position[1]=200;selected.position[2]=300;
        selected.velocity[0]=8;selected.velocity[1]=16;selected.velocity[2]=24;
        entries[1].descriptor=placement_model_address(&native_game_image.model_descriptors[20])|(uint32_t)flags<<30;
        CandidateLevelWork work={.selected=&selected,.level_cursor=(uint8_t *)entries,
            .volume_stream=(uint8_t *)normals,.bounds_stream=(uint8_t *)bounds,.x=1};
        assert(walk_candidate_level_planes(&work)==0x20);
        assert(selected.position[0]==87 && selected.position[1]==174 && selected.position[2]==261);
    }
}
static void packet_cells(void) {
    uint8_t *volume=native_game_image.workspace_bytes;
    memset(volume,0,64);
    *(GameWord *)(volume+24)=1;*(GameWord *)(volume+32)=-1;
    native_game_image.descriptor_pointers[0]=volume;
    DescriptorPacket *packet=&native_game_image.descriptor_packets[0];
    memset(packet,0,sizeof *packet);
    packet->extra=0x0203;packet->header=10;
    packet->box_x[0]=-100;packet->box_x[1]=100;
    packet->box_z[0]=-100;packet->box_z[1]=100;
    const VolumeBounds bounds={10,-100,100,-100,100};
    memcpy(packet->groups,&bounds,sizeof bounds);
    *(GameLong *)(packet->groups+10)=0xffffffffu;
    PlacementEntry entries[2]={0};
    native_game_image.last_placement=(uint8_t *)&entries[1];
    native_game_image.emitted_count=1;native_game_image.script_record=0;
    ControlRecord *selected=&native_game_image.control[0];
    memset(selected,0,sizeof *selected);
    selected->cell_x=2;selected->cell_z=3;
    selected->x_fraction=10;selected->z_fraction=20;
    CandidateLevelWork work={0};select_candidate_level(&work);
    assert(work.route==CANDIDATE_LEVEL_STOP_ZERO);
    assert(work.volume_stream==volume+10 && work.bounds_stream==packet->groups);
    assert(work.z_adjustment==(int32_t)((native_address((uint32_t)(uintptr_t)volume)>>16)>>2));
    native_game_image.slot_table[0]=(RecordSlot){.x=10*256,.z=20*256,.cell_x=2,.cell_z=3};
    const DynamicsState result=collide_scene_motion((DynamicsState){0},0,NULL);
    assert(result.primary==1);
}
static void motion_flags(void) {
    static const struct {uint16_t flags;int sign;int32_t x,y,z;} cases[]={
        {0x0001,1,4096,7936,12288},{0x1001,1,4032,7936,12096},
        {0x2001,1,3072,6144,9216},{0x3001,1,4032,7936,12096},
        {0x0011,1,4096,7936,12288},{0x0021,1,4096,7936,12288},
        {0x1001,-1,-4032,-8448,-12096},{0x2001,-1,-3072,-6144,-9216}
    };
    PlacementEntry entry={.head=0x40};
    native_game_image.last_placement=(uint8_t *)&entry;
    for(unsigned i=0;i<sizeof cases/sizeof cases[0];++i) {
        RecordSlot *slot=&native_game_image.slot_table[0];
        *slot=(RecordSlot){.velocity={4096*cases[i].sign,8192*cases[i].sign,12288*cases[i].sign},
            .started=1,.flags=cases[i].flags};
        const DynamicsState result=collide_scene_motion((DynamicsState){0},0,NULL);
        assert(result.primary==0);
        assert(slot->velocity[0]==cases[i].x && slot->velocity[1]==cases[i].y && slot->velocity[2]==cases[i].z);
        assert(slot->x==cases[i].x && slot->y==cases[i].y && slot->z==cases[i].z);
    }
}
int main(void) {
    coarse_cells();active_slots();collision_descriptors();model_headers();level_descriptors();packet_cells();motion_flags();
    puts("Region/collision: six cell transitions, eight active/state cases, eight packed descriptor paths, three model headers, packet bounds and eight damping vectors pass");
    return 0;
}
