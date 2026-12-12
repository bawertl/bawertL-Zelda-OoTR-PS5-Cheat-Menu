/* SPDX-License-Identifier: GPL-3.0-only
 * Synthetic fixtures only. No real PS5 or game. */
#include "../game_write_probe.h"
#include <assert.h>
#include <stdio.h>
#define H BGH_HEAP_MIN
#define G (H+0x1000)
#define BH (H+0x3000)
#define BT (H+0x4000)
#define IH (H+0x5000)
#define IT (H+0x6000)
#define ACT (H+0x8000)
#define COMP (H+0xa000)
#define MOVE (H+0xe000)
#define RES (H+0xf000)
#define PLAYER (H+0x10000)
#define HP (H+0x15000)
#define CUR (H+0x18000)
#define MAX (H+0x18100)
#define EVM (H+0x19000)
#define HOLDER (H+0x20000)
#define EQUIPOWNER (H+0x22000)
#define EQUIP (H+0x23000)
#define ACT2 (H+0x28000)
#define COMP2 (H+0x2a000)
#define MOVE2 (H+0x2e000)
#define RES2 (H+0x2f000)
#define WRAP (MOVE-0x1d50)
static const uint32_t globals[]={0x4e371d0,0x4e94858,0x4e935b8,0x4e94860,0x4e94368};
static const uint32_t members[]={0x480,0x2e0,0xef8,0x328,0xd70};
struct fixture {unsigned char mem[0x34000];uint64_t globals[5];unsigned writes;int mode,wrong_profile,equip_enabled;};
static void put(unsigned char *p,uint64_t v,size_t n){for(size_t i=0;i<n;i++)p[i]=(unsigned char)(v>>(i*8));}
static void set(struct fixture *f,uint64_t a,uint64_t v,size_t n){assert(a>=H&&a-H+n<=sizeof f->mem);put(f->mem+a-H,v,n);}
static void insert(struct fixture *f,uint64_t table,uint32_t key,unsigned ix){unsigned s=key%32;while(bgh_read_le(f->mem+table-H+s*8,4))s=(s+1)%32;set(f,table+s*8,key,4);set(f,table+s*8+4,ix,4);}
static void init(struct fixture *f){
    memset(f,0,sizeof *f);
    set(f,HOLDER,G,8);set(f,HOLDER+8,EVM,8);f->globals[0]=HOLDER;set(f,HOLDER+members[0],ACT,8);
    set(f,G+8,BGH_MAIN+0x4c1f140,8);set(f,G+16,2,4);set(f,G+24,BH,8);set(f,G+32,BT,8);set(f,G+44,32,4);
    insert(f,BT,BGH_AGE_KEY,0);insert(f,BT,BGH_LOADING_KEY,1);
    set(f,G+0xc8+8,4,4);set(f,G+0xc8+16,IH,8);set(f,G+0xc8+24,IT,8);set(f,G+0xc8+36,32,4);
    uint32_t keys[]={BGH_MAGIC_KEY,BGH_MAGIC_CAP_KEY,BGH_BOMBS_KEY,BGH_BOMBS_CAP_KEY};uint32_t vals[]={100,240,3,20};
    for(unsigned i=0;i<4;i++){insert(f,IT,keys[i],i);set(f,IH+i*40,BGH_INT_VT,8);set(f,IH+i*40+28,vals[i],4);set(f,IH+i*40+32,vals[i],4);}
    set(f,ACT,BGH_PLAYER_VT,8);set(f,ACT+0x270,COMP,8);set(f,COMP+0x320,MOVE,8);set(f,MOVE+24,ACT,8);set(f,MOVE-0x1d50,0x84b6c460,8);set(f,MOVE-0x1d50+16,RES,8);memcpy(f->mem+RES-H+88,"Player",7);
    set(f,COMP+0x358,PLAYER,8);set(f,PLAYER,0x84b6dfc0,8);set(f,PLAYER+24,ACT,8);set(f,PLAYER+0x1bb0,BGH_MAGIC_KEY,4);set(f,PLAYER+0x1bb4,BGH_MAGIC_CAP_KEY,4);set(f,PLAYER+0x1bbc,100,4);
    set(f,COMP+0x2b8,HP,8);set(f,HP,BGH_WRAPPER_VT,8);set(f,HP+24,ACT,8);set(f,HP+0x1c10,CUR,8);set(f,HP+0x1c18,MAX,8);set(f,CUR,BGH_PARAM_VT,8);set(f,MAX,BGH_PARAM_VT,8);set(f,CUR+8,8,4);set(f,MAX+8,12,4);
}
static int read_mem(void *opaque,uint64_t host,void *buf,size_t n){
    struct fixture *f=opaque;uint64_t a=host-BGH_HOST_BASE;
    if(a>=H&&a-H+n<=sizeof f->mem){memcpy(buf,f->mem+a-H,n);return 0;}
    memset(buf,0,n);
    if(a==BGH_MAIN&&n==8){put(buf,1,4);put((unsigned char*)buf+4,0x3c4705c,4);}
    else if(a==BGH_MAIN+0x3c4705c&&n==16){const unsigned char signature[]={0x4d,0x4f,0x44,0x30,0x54,0x67,0x03,0x01,0x24,0xfb,0x0f,0x01,0x6c,0x34,0x25,0x01};memcpy(buf,signature,16);if(f->wrong_profile)((unsigned char*)buf)[3]=0;}
    else if(a==BGH_GAMEDATA_SLOT)put(buf,HOLDER,n);
    else if(a==BGH_EVENT_SLOT)put(buf,HOLDER+8,n);
    else if(a==BGH_MAIN+0x4c7e0d0&&f->equip_enabled)put(buf,HOLDER+16,n);
    else for(unsigned i=0;i<5;i++)if(a==BGH_MAIN+globals[i])put(buf,f->globals[i],n);
    return 0;
}
static int write_mem(void *opaque,uint64_t host,const void *buf,size_t n){
    struct fixture *f=opaque;uint64_t a=host-BGH_HOST_BASE;f->writes++;
    assert((a==CUR+8&&n==4)||(a==PLAYER+0x1bbc&&n==4)||(a==IH+2*40+28&&n==8));
    if(f->mode==1)return -17;
    if(f->mode==2)return 0;
    if(f->mode==3)memcpy(f->mem+a-H,buf,1);else memcpy(f->mem+a-H,buf,n);
    return 0;
}
static struct vm_region maps[]={{BGH_HOST_BASE+BGH_MAIN,BGH_HOST_BASE+BGH_MAIN+0x5000000,1,0},{BGH_HOST_BASE+H,BGH_HOST_BASE+H+0x34000,3,0}};
static struct bgh_read_context ctx(struct fixture *f){return (struct bgh_read_context){.maps=maps,.map_count=2,.copyout=read_mem,.opaque=f,.max_calls=512,.max_bytes=16384};}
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
    puts("Refill resolver: separate roles, fallback paths, conflicting players, precise field errors, busy magic, bounds, permissions and readback/packet fixtures passed");return 0;
}
