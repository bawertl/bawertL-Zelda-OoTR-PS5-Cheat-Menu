/* SPDX-License-Identifier: GPL-3.0-only
 * Experimental, fixed refill operations for the documented 1.1.1 guest profile.
 * Layout facts cross-checked against original src/bgh_cheats_ps5.h and
 * PracticeROM/sloperina (GPL-3.0), src/ootgz/{z64hd_builds.h,link.c,cheats.c,gamedata.c},
 * docs/FINDINGS.md. Independent implementation; source identities in README.
 * No executable writes, native calls, general address interface or save file edits.
 */
#ifndef BGH_GAME_WRITE_PROBE_H
#define BGH_GAME_WRITE_PROBE_H
#include "game_read_probe.h"
#include "pad_bridge.h"
#define BGH_MAIN UINT64_C(0x80020000)
#define BGH_HEAP_MIN UINT64_C(0x400000000)
#define BGH_INT_VT (BGH_MAIN+UINT64_C(0x4c20718))
#define BGH_PLAYER_VT UINT64_C(0x84b45e18)
#define BGH_PARAM_VT (BGH_MAIN+UINT64_C(0x4b63438))
#define BGH_MAGIC_KEY UINT32_C(0x76b18200)
#define BGH_MAGIC_CAP_KEY UINT32_C(0x12d63a97)
#define BGH_BOMBS_KEY UINT32_C(0xdb1bcd4f)
#define BGH_BOMBS_CAP_KEY UINT32_C(0xe753508b)
#define BGH_WRITE_TEST_MS 120000u
#define BGH_WRAPPER_VT UINT64_C(0x84b6c460)
#define BGH_MAGIC_VT UINT64_C(0x84b6dfc0)
#define BGH_PLAYER_PATHS 6u /* five globals plus the independently documented equipment owner path */
struct bgh_player_path_diag {const char *stage,*read_status;uint64_t vt;};
struct bgh_player_diag {struct bgh_player_path_diag paths[BGH_PLAYER_PATHS];const char *stage;};
struct bgh_player_objects {uint64_t entity,components,movement,wrapper;};
struct bgh_refill_plan {uint64_t addr,actor,manager,capacity_addr,wrapper,component;uint32_t current,capacity,width;struct bgh_player_diag diag;const char *field_reason;uint32_t field_key;};
static inline const char *bgh_cheat_name(unsigned id){return id==BGH_HEALTH?"Health":id==BGH_MAGIC?"Magic":id==BGH_BOMBS?"Bombs":"Unknown";}
static inline int bgh_heap_pointer(uint64_t a){return !(a&7u)&&a>=BGH_HEAP_MIN&&bgh_guest_range(a,8);}
static inline int bgh_ptr(struct bgh_read_context *c,uint64_t a,uint64_t *p){return bgh_read_u64(c,a,p)==BGH_READ_OK&&bgh_heap_pointer(*p);}
static inline int bgh_guest_ptr(struct bgh_read_context *c,uint64_t a,uint64_t *p){return bgh_read_u64(c,a,p)==BGH_READ_OK&&!(*p&7u)&&bgh_guest_range(*p,8);}
static inline int bgh_vt(struct bgh_read_context *c,uint64_t a,uint64_t vt){uint64_t v=0;return bgh_read_u64(c,a,&v)==BGH_READ_OK&&v==vt;}
static inline int bgh_write_mapped(struct bgh_read_context *c,uint64_t a,size_t n){
    if(!bgh_guest_range(a,n)||a<BGH_HEAP_MIN||!c->maps||c->map_count>BGH_READ_MAP_CAP)return 0;
    uint64_t h=BGH_HOST_BASE+a;
    for(size_t i=0;i<c->map_count;i++){const struct vm_region *m=&c->maps[i];if((m->prot&7u)==3u&&m->start<=h&&h<m->end&&n<=m->end-h)return 1;}return 0;
}
static inline const char *bgh_profile(struct bgh_read_context *c){
    const unsigned char expected[]={0x4d,0x4f,0x44,0x30,0x54,0x67,0x03,0x01,0x24,0xfb,0x0f,0x01,0x6c,0x34,0x25,0x01};
    unsigned char b[16];
    enum bgh_read_result r=bgh_read_exact(c,BGH_MAIN,b,8);
    if(r!=BGH_READ_OK)return bgh_read_name(r);
    if(bgh_read_le(b,4)!=1||bgh_read_le(b+4,4)!=0x03c4705c)return "main_header_mismatch";
    r=bgh_read_exact(c,BGH_MAIN+0x03c4705c,b,sizeof b);
    if(r!=BGH_READ_OK)return bgh_read_name(r);
    if(memcmp(b,expected,sizeof b))return "mod0_profile_mismatch";
    return NULL;
}
/* The game uses a hash -> index table, not a guessed absolute value address. */
static inline const char *bgh_int_field(struct bgh_read_context *c,uint64_t mgr,uint32_t key,uint64_t *addr,uint32_t *value){
    unsigned char h[40],b[8],obj[40];
    enum bgh_read_result r=bgh_read_exact(c,mgr+0xc8,h,sizeof h);
    if(r!=BGH_READ_OK)return bgh_read_name(r);
    uint32_t count=(uint32_t)bgh_read_le(h+8,4),cap=(uint32_t)bgh_read_le(h+36,4);
    uint64_t entries=bgh_read_le(h+16,8),table=bgh_read_le(h+24,8);
    if(!count||count>65536||cap<count||cap>BGH_TABLE_CAP||!bgh_heap_pointer(entries)||!bgh_heap_pointer(table)||!bgh_guest_range(entries,(size_t)count*40)||!bgh_guest_range(table,(size_t)cap*8))return "table_layout";
    for(uint32_t n=0,s=key%cap;n<cap&&n<32;n++,s=(s+1)%cap){
        r=bgh_read_exact(c,table+(uint64_t)s*8,b,8);if(r!=BGH_READ_OK)return bgh_read_name(r);
        uint32_t k=(uint32_t)bgh_read_le(b,4),ix=(uint32_t)bgh_read_le(b+4,4);
        if(!k)return "not_found";
        if(k!=key)continue;
        if(ix>=count)return "table_index";
        uint64_t a=entries+(uint64_t)ix*40;
        r=bgh_read_exact(c,a,obj,sizeof obj);if(r!=BGH_READ_OK)return bgh_read_name(r);
        if(bgh_read_le(obj,8)!=BGH_INT_VT)return "vtable_mismatch";
        if(bgh_read_le(obj+28,4)!=bgh_read_le(obj+32,4))return "copy_mismatch";
        *addr=a+28;*value=(uint32_t)bgh_read_le(obj+28,4);return NULL;
    }return cap<=32?"not_found":"probe_limit";
}
static inline int bgh_plan_field(struct bgh_read_context *c,struct bgh_refill_plan *p,uint32_t key,uint64_t *addr,uint32_t *value){
    p->field_key=key;p->field_reason=bgh_int_field(c,p->manager,key,addr,value);return !p->field_reason;
}
/* Distinct object roles from the integrated original. The sloperina direct
 * globals are entity paths, not GOT slots (link.c). Accept a wrapper-shaped
 * result only after the bidirectional original proof. No heap scan. */
static inline const char *bgh_player_ptr(struct bgh_read_context *c,uint64_t a,uint64_t *out,int heap){
    enum bgh_read_result r=bgh_read_u64(c,a,out);
    if(r!=BGH_READ_OK)return bgh_read_name(r);
    if(!*out)return "null_ptr";
    if(heap?!bgh_heap_pointer(*out):((*out&7u)||!bgh_guest_range(*out,8)))return "bad_ptr";
    return NULL;
}
static inline const char *bgh_player_type(struct bgh_read_context *c,uint64_t a,uint64_t expected){
    uint64_t vt=0;enum bgh_read_result r=bgh_read_u64(c,a,&vt);
    if(r!=BGH_READ_OK)return bgh_read_name(r);
    return vt==expected?NULL:"vt_mismatch";
}
static inline int bgh_player_step(struct bgh_player_path_diag *d,const char *stage,const char *why){
    if(!why)return 1;
    d->stage=stage;d->read_status=why;return 0;
}
static inline int bgh_player_candidate(struct bgh_read_context *c,uint64_t a,uint64_t vt,struct bgh_player_objects *out,struct bgh_player_path_diag *d){
    struct bgh_player_objects p={0};uint64_t owner=0,res=0;unsigned char name[7];
    if(vt==BGH_PLAYER_VT)p.entity=a;
    else if(vt==BGH_WRAPPER_VT){
        p.wrapper=a;
        if(!bgh_player_step(d,"wrapper_entity",bgh_player_ptr(c,a+0x1d50+24,&p.entity,1))||!bgh_player_step(d,"wrapper_entity_vt",bgh_player_type(c,p.entity,BGH_PLAYER_VT)))return 0;
    }else return bgh_player_step(d,"candidate_vt","vt_mismatch");
    if(!bgh_player_step(d,"components",bgh_player_ptr(c,p.entity+0x270,&p.components,1)))return 0;
    if(!bgh_player_step(d,"movement",bgh_player_ptr(c,p.components+0x320,&p.movement,1)))return 0;
    if(p.movement<BGH_HEAP_MIN+0x1d50)return bgh_player_step(d,"movement","bad_ptr");
    if(!bgh_player_step(d,"movement_owner",bgh_player_ptr(c,p.movement+24,&owner,1)))return 0;
    if(owner!=p.entity)return bgh_player_step(d,"movement_owner","owner_mismatch");
    uint64_t wrapper=p.movement-0x1d50;
    if(p.wrapper&&p.wrapper!=wrapper)return bgh_player_step(d,"wrapper_conflict","owner_mismatch");
    p.wrapper=wrapper;
    if(!bgh_player_step(d,"wrapper_vt",bgh_player_type(c,p.wrapper,BGH_WRAPPER_VT)))return 0;
    if(!bgh_player_step(d,"resource_ptr",bgh_player_ptr(c,p.wrapper+16,&res,0)))return 0;
    enum bgh_read_result r=bgh_read_exact(c,res+88,name,sizeof name);
    if(r!=BGH_READ_OK)return bgh_player_step(d,"resource_name",bgh_read_name(r));
    if(memcmp(name,"Player",7))return bgh_player_step(d,"resource_name","name_mismatch");
    *out=p;return 1;
}
static inline int bgh_same_player(const struct bgh_player_objects *a,const struct bgh_player_objects *b){return a->entity==b->entity&&a->components==b->components&&a->movement==b->movement&&a->wrapper==b->wrapper;}
static inline const char *bgh_player(struct bgh_read_context *c,struct bgh_player_objects *out,struct bgh_player_diag *diag){
    static const uint32_t paths[][2]={{0x4e371d0,0x480},{0x4e94858,0x2e0},{0x4e935b8,0xef8},{0x4e94860,0x328},{0x4e94368,0xd70}};
    struct bgh_player_objects chosen={0};
    memset(diag,0,sizeof *diag);
    for(unsigned i=0;i<BGH_PLAYER_PATHS;i++){diag->paths[i].stage="not_checked";diag->paths[i].read_status="none";}
    for(unsigned i=0;i<BGH_PLAYER_PATHS;i++){
        struct bgh_player_path_diag *d=&diag->paths[i];
        uint64_t holder=0,a=0,owner=0,equip=0;
        if(i<5){
            if(!bgh_player_step(d,"global",bgh_player_ptr(c,BGH_MAIN+paths[i][0],&holder,0)))continue;
            if(!bgh_player_step(d,"global_member",bgh_player_ptr(c,holder+paths[i][1],&a,1)))continue;
        }else{
            /* sloperina link.c: GOT -> holder -> equipment owner -> +0x470
             * component, whose +0x18 is Link. Both types verified first. */
            if(!bgh_player_step(d,"equip_holder",bgh_player_ptr(c,BGH_MAIN+0x4c7e0d0,&holder,0))||
               !bgh_player_step(d,"equip_owner",bgh_player_ptr(c,holder,&owner,1))||
               !bgh_player_step(d,"equip_owner_vt",bgh_player_type(c,owner,BGH_MAIN+0x4bdfe68))||
               !bgh_player_step(d,"equip_component",bgh_player_ptr(c,owner+0x470,&equip,1))||
               !bgh_player_step(d,"equip_component_vt",bgh_player_type(c,equip,BGH_MAIN+0x4b49698))||
               !bgh_player_step(d,"equip_link",bgh_player_ptr(c,equip+0x18,&a,1)))continue;
        }
        enum bgh_read_result r=bgh_read_u64(c,a,&d->vt);
        if(r!=BGH_READ_OK){bgh_player_step(d,"candidate_vt",bgh_read_name(r));continue;}
        /* Same fully checked entity seen twice: no repeat traversal necessary. */
        if(chosen.entity&&((a==chosen.entity&&d->vt==BGH_PLAYER_VT)||(a==chosen.wrapper&&d->vt==BGH_WRAPPER_VT))){d->stage="same_player";d->read_status="ok";continue;}
        struct bgh_player_objects candidate={0};
        if(!bgh_player_candidate(c,a,d->vt,&candidate,d))continue;
        d->stage=d->vt==BGH_WRAPPER_VT?"verified_wrapper":"verified_entity";d->read_status="ok";
        if(chosen.entity&&!bgh_same_player(&chosen,&candidate)){diag->stage="conflicting_players";return diag->stage;}
        chosen=candidate;
    }
    if(c->backend_rc){diag->stage="player_backend_error";return diag->stage;}
    /* A budget exhaustion or changing read must not silently resolve ambiguity. */
    for(unsigned i=0;i<BGH_PLAYER_PATHS;i++)if(!strcmp(diag->paths[i].read_status,"budget")||!strcmp(diag->paths[i].read_status,"unstable_or_partial")){diag->stage="player_read_uncertain";return diag->stage;}
    if(!chosen.entity){diag->stage="no_verified_candidate";return diag->stage;}
    *out=chosen;diag->stage="verified";return NULL;
}
static inline const char *bgh_resolve_refill(struct bgh_read_context *c,unsigned id,struct bgh_refill_plan *p){
    memset(p,0,sizeof *p);const char *why=bgh_profile(c);if(why)return why;
    struct bgh_game_sample state=bgh_read_game(c);
    if(state.result!=BGH_READ_OK||!state.coherent||state.event_result!=BGH_READ_OK)return "game_state_unverified";
    if(state.loading||state.event_active)return "loading_or_event";
    uint64_t holder=0;struct bgh_player_objects player_objects={0};
    if(bgh_read_singleton(c,BGH_GAMEDATA_SLOT,&holder,&p->manager)!=BGH_READ_OK||!bgh_heap_pointer(p->manager)||!bgh_vt(c,p->manager+8,BGH_MAIN+0x4c1f140))return "manager_layout";
    if(bgh_player(c,&player_objects,&p->diag))return "player_identity";
    p->actor=player_objects.entity;p->wrapper=player_objects.wrapper;uint64_t components=player_objects.components;
    if(id==BGH_MAGIC){
        uint64_t data=0,player=0,owner=0;unsigned char b[16];uint32_t saved=0;
        if(!bgh_plan_field(c,p,BGH_MAGIC_CAP_KEY,&p->capacity_addr,&p->capacity)||!bgh_plan_field(c,p,BGH_MAGIC_KEY,&data,&saved))return p->field_reason&&!strcmp(p->field_reason,"copy_mismatch")?"field_copy_mismatch":"magic_fields";
        if(!p->capacity)return "no_magic_meter";
        if((p->capacity!=240&&p->capacity!=480)||saved>p->capacity)return "magic_capacity";
        if(!bgh_ptr(c,components+0x358,&player))return "magic_component";
        if(!bgh_vt(c,player,BGH_MAGIC_VT))return "magic_component_vt";
        if(!bgh_ptr(c,player+24,&owner)||owner!=p->actor)return "magic_owner";
        if(bgh_read_exact(c,player+0x1bb0,b,sizeof b)!=BGH_READ_OK||bgh_read_le(b,4)!=BGH_MAGIC_KEY||bgh_read_le(b+4,4)!=BGH_MAGIC_CAP_KEY)return "magic_meter_layout";
        unsigned char busy[4];
        if(bgh_read_exact(c,player+0x1b90,busy,4)!=BGH_READ_OK)return "magic_busy_read";
        if((int32_t)bgh_read_le(busy,4)>0)return "magic_busy";
        p->component=player;p->current=(uint32_t)bgh_read_le(b+12,4);p->addr=player+0x1bbc;p->width=4;
    }else if(id==BGH_HEALTH){
        uint64_t h=0,owner=0,life=0,maximum=0;unsigned char b[4];
        /* Independent documented direct Life component path; original bgh_heal
         * proves owner/parameter layout. Do not mix it with wrapper/state paths. */
        if(!bgh_ptr(c,components+0x2b8,&h)||!bgh_vt(c,h,BGH_WRAPPER_VT))return "health_component";
        if(!bgh_ptr(c,h+24,&owner)||owner!=p->actor)return "health_owner";
        if(!bgh_ptr(c,h+0x1c10,&life)||!bgh_ptr(c,h+0x1c18,&maximum)||life==maximum)return "health_parameters";
        if(!bgh_vt(c,life,BGH_PARAM_VT)||!bgh_vt(c,maximum,BGH_PARAM_VT))return "health_parameter_vt";
        p->component=h;
        if(bgh_read_exact(c,life+8,b,4)!=BGH_READ_OK)return "health_current";
        p->current=(uint32_t)bgh_read_le(b,4);
        if(bgh_read_exact(c,maximum+8,b,4)!=BGH_READ_OK)return "health_capacity";
        p->capacity=(uint32_t)bgh_read_le(b,4);p->capacity_addr=maximum+8;p->addr=life+8;p->width=4;
        if(p->capacity<4||p->capacity>80||p->capacity%4||!p->current)return "health_bounds_or_dead";
    }else if(id==BGH_BOMBS){
        if(!bgh_plan_field(c,p,BGH_BOMBS_CAP_KEY,&p->capacity_addr,&p->capacity)||!bgh_plan_field(c,p,BGH_BOMBS_KEY,&p->addr,&p->current))return p->field_reason&&!strcmp(p->field_reason,"copy_mismatch")?"field_copy_mismatch":"bomb_fields";
        p->width=8;if(!p->capacity||p->capacity>50)return "bomb_capacity_or_not_owned";
    }else return "unknown_action";
    if(p->current>p->capacity||p->addr==p->capacity_addr||!bgh_write_mapped(c,p->addr,p->width)||(p->addr&3u))return "value_or_write_mapping_rejected";
    return NULL;
}
static inline const char *bgh_resolve_magic_readonly(struct bgh_read_context *c,struct bgh_refill_plan *p){
    memset(p,0,sizeof *p);const char *why=bgh_profile(c);if(why)return why;
    struct bgh_game_sample state=bgh_read_game(c);
    if(state.result!=BGH_READ_OK||!state.coherent||state.event_result!=BGH_READ_OK)return "game_state_unverified";
    if(state.loading||state.event_active)return "loading_or_event";
    uint64_t holder=0;struct bgh_player_objects player_objects={0};
    if(bgh_read_singleton(c,BGH_GAMEDATA_SLOT,&holder,&p->manager)!=BGH_READ_OK||!bgh_heap_pointer(p->manager)||!bgh_vt(c,p->manager+8,BGH_MAIN+0x4c1f140))return "manager_layout";
    if(bgh_player(c,&player_objects,&p->diag))return "player_identity";
    p->actor=player_objects.entity;p->wrapper=player_objects.wrapper;uint64_t components=player_objects.components;
    uint64_t data=0,player=0,owner=0;unsigned char b[16];uint32_t saved=0;
    if(!bgh_plan_field(c,p,BGH_MAGIC_CAP_KEY,&p->capacity_addr,&p->capacity)||!bgh_plan_field(c,p,BGH_MAGIC_KEY,&data,&saved))return p->field_reason&&!strcmp(p->field_reason,"copy_mismatch")?"field_copy_mismatch":"magic_fields";
    if(!p->capacity)return "no_magic_meter";
    if((p->capacity!=240&&p->capacity!=480)||saved>p->capacity)return "magic_capacity";
    if(!bgh_ptr(c,components+0x358,&player))return "magic_component";
    if(!bgh_vt(c,player,BGH_MAGIC_VT))return "magic_component_vt";
    if(!bgh_ptr(c,player+24,&owner)||owner!=p->actor)return "magic_owner";
    if(bgh_read_exact(c,player+0x1bb0,b,sizeof b)!=BGH_READ_OK||bgh_read_le(b,4)!=BGH_MAGIC_KEY||bgh_read_le(b+4,4)!=BGH_MAGIC_CAP_KEY)return "magic_meter_layout";
    unsigned char busy[4];
    if(bgh_read_exact(c,player+0x1b90,busy,4)!=BGH_READ_OK)return "magic_busy_read";
    if((int32_t)bgh_read_le(busy,4)>0)return "magic_busy";
    p->component=player;p->current=(uint32_t)bgh_read_le(b+12,4);p->addr=player+0x1bbc;p->width=4;
    if(p->current>p->capacity||p->addr==p->capacity_addr||(p->addr&3u))return "value_rejected";
    return NULL;
}
struct bgh_ro_telemetry_sample {
    uint64_t entity;
    uint64_t components;
    uint64_t movement;
    uint64_t wrapper;
    uint64_t manager;
    uint32_t move_00;
    uint32_t move_08;
    uint32_t move_10;
    uint32_t move_18;
    uint32_t move_20;
    uint32_t move_28;
    uint32_t wrap_1d50;
    uint32_t wrap_1d54;
    uint32_t wrap_1d58;
    uint32_t wrap_1d5c;
    uint64_t comp_2b8;
    uint64_t comp_358;
    uint32_t mgr_c8_cnt;
    uint32_t mgr_c8_cap;
};

static inline const char *bgh_read_telemetry_ro(struct bgh_read_context *c,
                                                struct bgh_ro_telemetry_sample *out) {
    if (!c || !out) return "bad_arg";
    memset(out, 0, sizeof *out);

    const char *why = bgh_profile(c);
    if (why) return why;

    struct bgh_game_sample state = bgh_read_game(c);
    if (state.result != BGH_READ_OK || !state.coherent || state.event_result != BGH_READ_OK)
        return "game_state_unverified";
    if (state.loading || state.event_active)
        return "loading_or_event";

    uint64_t holder = 0;
    if (bgh_read_singleton(c, BGH_GAMEDATA_SLOT, &holder, &out->manager) != BGH_READ_OK ||
        !bgh_heap_pointer(out->manager) ||
        !bgh_vt(c, out->manager + 8, BGH_MAIN + 0x4c1f140))
        return "manager_layout";

    unsigned char mh[40];
    if (bgh_read_exact(c, out->manager + 0xc8, mh, sizeof mh) == BGH_READ_OK) {
        out->mgr_c8_cnt = (uint32_t)bgh_read_le(mh + 8, 4);
        out->mgr_c8_cap = (uint32_t)bgh_read_le(mh + 36, 4);
    }

    struct bgh_player_objects po = {0};
    struct bgh_player_diag diag = {0};
    if (bgh_player(c, &po, &diag))
        return "player_identity";

    out->entity = po.entity;
    out->components = po.components;
    out->movement = po.movement;
    out->wrapper = po.wrapper;

    unsigned char mbuf[0x30];
    if (bgh_guest_range(po.movement, sizeof mbuf) &&
        bgh_read_exact(c, po.movement, mbuf, sizeof mbuf) == BGH_READ_OK) {
        out->move_00 = (uint32_t)bgh_read_le(mbuf + 0x00, 4);
        out->move_08 = (uint32_t)bgh_read_le(mbuf + 0x08, 4);
        out->move_10 = (uint32_t)bgh_read_le(mbuf + 0x10, 4);
        out->move_18 = (uint32_t)bgh_read_le(mbuf + 0x18, 4);
        out->move_20 = (uint32_t)bgh_read_le(mbuf + 0x20, 4);
        out->move_28 = (uint32_t)bgh_read_le(mbuf + 0x28, 4);
    }

    if (po.wrapper >= BGH_HEAP_MIN && bgh_guest_range(po.wrapper + 0x1d50, 16u)) {
        unsigned char wbuf[16];
        if (bgh_read_exact(c, po.wrapper + 0x1d50, wbuf, sizeof wbuf) == BGH_READ_OK) {
            out->wrap_1d50 = (uint32_t)bgh_read_le(wbuf + 0x00, 4);
            out->wrap_1d54 = (uint32_t)bgh_read_le(wbuf + 0x04, 4);
            out->wrap_1d58 = (uint32_t)bgh_read_le(wbuf + 0x08, 4);
            out->wrap_1d5c = (uint32_t)bgh_read_le(wbuf + 0x0c, 4);
        }
    }

    (void)bgh_ptr(c, po.components + 0x2b8, &out->comp_2b8);
    (void)bgh_ptr(c, po.components + 0x358, &out->comp_358);
    return NULL;
}
static inline int bgh_same_plan(const struct bgh_refill_plan *a,const struct bgh_refill_plan *b){return a->addr==b->addr&&a->actor==b->actor&&a->manager==b->manager&&a->wrapper==b->wrapper&&a->component==b->component&&a->capacity_addr==b->capacity_addr&&a->capacity==b->capacity&&a->current==b->current&&a->width==b->width;}
/* Read back after SDK success. Stop immediately on SDK failure; never report in-game effect here. */
static inline const char *bgh_commit_refill(struct bgh_read_context *c,const struct bgh_refill_plan *p,int (*copyin)(void*,uint64_t,const void*,size_t),int *rc,int *attempted){
    unsigned char value[8],actual[8];
    *attempted=0;*rc=0;
    if(!copyin||(p->width!=4&&p->width!=8)||!bgh_write_mapped(c,p->addr,p->width)||p->current>=p->capacity||!p->capacity)return "commit_rejected";
    unsigned cc=c->max_calls?c->max_calls:BGH_READ_CAP,bc=c->max_bytes?c->max_bytes:BGH_READ_BYTES_CAP;
    if(cc<4u||bc<4u*p->width||c->calls>cc-4u||c->bytes>bc-4u*p->width)return "commit_budget";
    enum bgh_read_result pre=bgh_read_exact(c,p->addr,actual,p->width);
    if(pre!=BGH_READ_OK||bgh_read_le(actual,4)!=p->current||(p->width==8&&bgh_read_le(actual+4,4)!=p->current))return "current_changed_before_write";
    for(unsigned i=0;i<p->width;i++)value[i]=(unsigned char)(p->capacity>>(8*(i%4)));
    *attempted=1;*rc=copyin(c->opaque,BGH_HOST_BASE+p->addr,value,p->width);
    if(*rc)return "sdk_write_error";
    enum bgh_read_result r=bgh_read_exact(c,p->addr,actual,p->width);
    if(r!=BGH_READ_OK||memcmp(actual,value,p->width))return "readback_unconfirmed";
    return NULL;
}
#endif
