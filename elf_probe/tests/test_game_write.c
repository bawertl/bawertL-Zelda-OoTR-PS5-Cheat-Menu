/* SPDX-License-Identifier: GPL-3.0-only
 * Synthetic fixtures only. No real PS5 or game. */
#include "../game_write_probe.h"
#include <assert.h>
#include <stdio.h>
#include "refill_fixture.h"
int main(void){
    struct fixture f;struct bgh_refill_plan a,b;int rc=0,attempted=0;
    for(unsigned id=1;id<=3;id++){
        init(&f);struct bgh_read_context c=ctx(&f);const char *why=bgh_resolve_refill(&c,id,&a);if(why)fprintf(stderr,"id=%u %s\n",id,why);assert(!why);
        assert(!bgh_resolve_refill(&c,id,&b)&&bgh_same_plan(&a,&b));assert(f.writes==0);
        assert(!bgh_commit_refill(&c,&a,write_mem,&rc,&attempted)&&rc==0&&attempted&&f.writes==1);
        c=ctx(&f);assert(!bgh_resolve_refill(&c,id,&b)&&b.current==b.capacity);
        printf("Refill id=%u before=%u after=%u\n",id,a.current,b.current);
    }
    init(&f);f.wrong_profile=1;struct bgh_read_context c=ctx(&f);assert(!strcmp(bgh_resolve_refill(&c,BGH_MAGIC,&a),"mod0_profile_mismatch")&&!f.writes);
    init(&f);set(&f,PLAYER+0x1bb0,123,4);c=ctx(&f);assert(!strcmp(bgh_resolve_refill(&c,BGH_MAGIC,&a),"magic_meter_layout"));
    init(&f);set(&f,MOVE+24,COMP,8);c=ctx(&f);assert(!strcmp(bgh_resolve_refill(&c,BGH_MAGIC,&a),"player_identity"));assert(!strcmp(a.diag.paths[0].stage,"movement_owner"));
    init(&f);set(&f,CUR+8,0,4);c=ctx(&f);assert(!strcmp(bgh_resolve_refill(&c,BGH_HEALTH,&a),"health_bounds_or_dead"));
    init(&f);set(&f,IH+2*40+32,4,4);c=ctx(&f);assert(!strcmp(bgh_resolve_refill(&c,BGH_BOMBS,&a),"field_copy_mismatch"));assert(!strcmp(a.field_reason,"copy_mismatch"));
    init(&f);set(&f,BH+24+22,1,1);c=ctx(&f);assert(!strcmp(bgh_resolve_refill(&c,BGH_HEALTH,&a),"loading_or_event"));
    init(&f);maps[1].prot=7;c=ctx(&f);assert(!strcmp(bgh_resolve_refill(&c,BGH_HEALTH,&a),"value_or_write_mapping_rejected"));maps[1].prot=3;
    for(int mode=1;mode<=3;mode++){
        init(&f);f.mode=mode;c=ctx(&f);assert(!bgh_resolve_refill(&c,BGH_BOMBS,&a));assert(bgh_commit_refill(&c,&a,write_mem,&rc,&attempted));assert(f.writes==1);
    }
    init(&f);c=ctx(&f);assert(!bgh_resolve_refill(&c,BGH_MAGIC,&a));set(&f,PLAYER+0x1bbc,99,4);assert(!strcmp(bgh_commit_refill(&c,&a,write_mem,&rc,&attempted),"current_changed_before_write")&&!attempted&&!f.writes);
    init(&f);c=ctx(&f);assert(!bgh_resolve_refill(&c,BGH_MAGIC,&a));c.max_calls=c.calls+2;assert(!strcmp(bgh_commit_refill(&c,&a,write_mem,&rc,&attempted),"commit_budget")&&!attempted&&!f.writes);
    /* Independent paths and genuinely distinct entity / wrapper / health objects. */
    init(&f);f.globals[0]=0;f.globals[2]=HOLDER;set(&f,HOLDER+members[2],ACT,8);c=ctx(&f);
    assert(!bgh_resolve_refill(&c,BGH_HEALTH,&a)&&a.actor==ACT&&a.wrapper==WRAP&&a.component==HP);
    assert(!strcmp(a.diag.paths[2].stage,"verified_entity"));
    init(&f);set(&f,HOLDER+members[0],WRAP,8);c=ctx(&f);
    assert(!bgh_resolve_refill(&c,BGH_MAGIC,&a)&&a.actor==ACT&&a.wrapper==WRAP&&!strcmp(a.diag.paths[0].stage,"verified_wrapper"));
    f.globals[1]=HOLDER;set(&f,HOLDER+members[1],ACT,8);c=ctx(&f);
    assert(!bgh_resolve_refill(&c,BGH_MAGIC,&a)&&!strcmp(a.diag.paths[1].stage,"same_player"));
    init(&f);f.globals[0]=0;f.equip_enabled=1;set(&f,HOLDER+16,EQUIPOWNER,8);set(&f,EQUIPOWNER,BGH_MAIN+0x4bdfe68,8);set(&f,EQUIPOWNER+0x470,EQUIP,8);set(&f,EQUIP,BGH_MAIN+0x4b49698,8);set(&f,EQUIP+0x18,ACT,8);c=ctx(&f);
    assert(!bgh_resolve_refill(&c,BGH_MAGIC,&a)&&!strcmp(a.diag.paths[5].stage,"verified_entity"));
    set(&f,EQUIP,0x1234,8);c=ctx(&f);assert(!strcmp(bgh_resolve_refill(&c,BGH_MAGIC,&a),"player_identity")&&!strcmp(a.diag.paths[5].stage,"equip_component_vt"));
    init(&f);f.globals[1]=HOLDER;set(&f,HOLDER+members[1],ACT2,8);set(&f,ACT2,BGH_PLAYER_VT,8);set(&f,ACT2+0x270,COMP2,8);set(&f,COMP2+0x320,MOVE2,8);set(&f,MOVE2+24,ACT2,8);set(&f,MOVE2-0x1d50,BGH_WRAPPER_VT,8);set(&f,MOVE2-0x1d50+16,RES2,8);memcpy(f.mem+RES2-H+88,"Player",7);c=ctx(&f);
    assert(!strcmp(bgh_resolve_refill(&c,BGH_MAGIC,&a),"player_identity")&&!strcmp(a.diag.stage,"conflicting_players")&&!f.writes);
    init(&f);memcpy(f.mem+RES-H+88,"Enemy!",7);c=ctx(&f);assert(!strcmp(bgh_resolve_refill(&c,BGH_MAGIC,&a),"player_identity")&&!strcmp(a.diag.paths[0].stage,"resource_name"));
    init(&f);set(&f,ACT,BGH_MAGIC_VT,8);c=ctx(&f);assert(!strcmp(bgh_resolve_refill(&c,BGH_MAGIC,&a),"player_identity")&&!strcmp(a.diag.paths[0].read_status,"vt_mismatch"));
    init(&f);set(&f,HP+24,WRAP,8);c=ctx(&f);assert(!strcmp(bgh_resolve_refill(&c,BGH_HEALTH,&a),"health_owner"));
    init(&f);set(&f,PLAYER+0x1b90,1,4);c=ctx(&f);assert(!strcmp(bgh_resolve_refill(&c,BGH_MAGIC,&a),"magic_busy")&&!f.writes);
    init(&f);c=ctx(&f);uint64_t addr=0;uint32_t val=0;assert(!strcmp(bgh_int_field(&c,G,0xdeadbeef,&addr,&val),"not_found"));
    init(&f);set(&f,IH+2*40,0,8);c=ctx(&f);assert(!strcmp(bgh_resolve_refill(&c,BGH_BOMBS,&a),"bomb_fields")&&!strcmp(a.field_reason,"vtable_mismatch"));
    init(&f);set(&f,G+0xc8+36,64,4);for(unsigned i=0;i<64;i++){set(&f,IT+i*8,1,4);set(&f,IT+i*8+4,0,4);}c=ctx(&f);assert(!strcmp(bgh_int_field(&c,G,BGH_BOMBS_KEY,&addr,&val),"probe_limit"));
    init(&f);c=ctx(&f);c.max_calls=60;assert(bgh_resolve_refill(&c,BGH_MAGIC,&a)&&!f.writes);
    /* Missing BSS mappings do not turn an otherwise valid path into a false identity. */
    init(&f);maps[0].end=BGH_HOST_BASE+BGH_MAIN+0x4e50000;c=ctx(&f);
    assert(!bgh_resolve_refill(&c,BGH_MAGIC,&a));
    assert(!strcmp(a.diag.paths[1].stage,"global")&&!strcmp(a.diag.paths[1].read_status,"unmapped_or_out_of_range"));
    maps[0].end=BGH_HOST_BASE+BGH_MAIN+0x5000000;
    init(&f);set(&f,HOLDER+members[0],0,8);c=ctx(&f);assert(!strcmp(bgh_resolve_refill(&c,BGH_MAGIC,&a),"player_identity")&&!strcmp(a.diag.stage,"no_verified_candidate")&&!f.writes);
    unsigned char packet[BGH_ACTION_SIZE];uint64_t last=0;
    bgh_action_encode(packet,2000,1000,BGH_MAGIC);assert(bgh_action_accept(packet,sizeof packet,2001,1000,&last)==BGH_MAGIC);assert(!bgh_action_accept(packet,sizeof packet,2001,1000,&last));
    bgh_action_encode(packet,2002,1000,9);assert(!bgh_action_accept(packet,sizeof packet,2002,1000,&last));
    bgh_action_encode(packet,2002,1000,BGH_MAGIC);assert(!bgh_action_accept(packet,sizeof packet,2002,999,&last));assert(!bgh_action_accept(packet,sizeof packet,4000,1000,&last));packet[31]=1;assert(!bgh_action_accept(packet,sizeof packet,2002,1000,&last));
    init(&f);maps[1].prot=1;c=ctx(&f);
    assert(!bgh_resolve_magic_readonly(&c,&a)&&a.current==100&&a.capacity==240&&f.writes==0);
    maps[1].prot=3;
    puts("Refill resolver: separate roles, fallback paths, conflicting players, precise field errors, busy magic, bounds, permissions and readback/packet fixtures passed");return 0;
}
