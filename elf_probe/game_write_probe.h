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
struct bgh_refill_plan {uint64_t addr,actor,manager,capacity_addr;uint32_t current,capacity,width;};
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
static inline int bgh_int_field(struct bgh_read_context *c,uint64_t mgr,uint32_t key,uint64_t *addr,uint32_t *value){
    unsigned char h[40],b[8],obj[40];
    if(bgh_read_exact(c,mgr+0xc8,h,sizeof h)!=BGH_READ_OK)return 0;
    uint32_t count=(uint32_t)bgh_read_le(h+8,4),cap=(uint32_t)bgh_read_le(h+36,4);
    uint64_t entries=bgh_read_le(h+16,8),table=bgh_read_le(h+24,8);
    if(!count||count>65536||cap<count||cap>BGH_TABLE_CAP||!bgh_heap_pointer(entries)||!bgh_heap_pointer(table)||!bgh_guest_range(entries,(size_t)count*40)||!bgh_guest_range(table,(size_t)cap*8))return 0;
    for(uint32_t n=0,s=key%cap;n<cap&&n<32;n++,s=(s+1)%cap){
        if(bgh_read_exact(c,table+(uint64_t)s*8,b,8)!=BGH_READ_OK)return 0;
        uint32_t k=(uint32_t)bgh_read_le(b,4),ix=(uint32_t)bgh_read_le(b+4,4);
        if(!k)return 0;
        if(k!=key)continue;
        if(ix>=count)return 0;
        uint64_t a=entries+(uint64_t)ix*40;
        if(bgh_read_exact(c,a,obj,sizeof obj)!=BGH_READ_OK||bgh_read_le(obj,8)!=BGH_INT_VT||bgh_read_le(obj+28,4)!=bgh_read_le(obj+32,4))return 0;
        *addr=a+28;*value=(uint32_t)bgh_read_le(obj+28,4);return 1;
    }return 0;
}
/* Resolve candidate via documented singleton paths, then independently verify
 * the existing integrated mod's movement-owner and Player resource checks. */
static inline uint64_t bgh_player(struct bgh_read_context *c,uint64_t *components){
    static const uint32_t paths[][2]={{0x4e371d0,0x480},{0x4e94858,0x2e0},{0x4e935b8,0xef8},{0x4e94860,0x328},{0x4e94368,0xd70}};
    uint64_t chosen=0;
    for(unsigned i=0;i<5;i++){
        uint64_t holder=0,a=0;
        if(!bgh_guest_ptr(c,BGH_MAIN+paths[i][0],&holder)||!bgh_ptr(c,holder+paths[i][1],&a)||!bgh_vt(c,a,BGH_PLAYER_VT))continue;
        if(chosen&&chosen!=a)return 0;
        chosen=a;
    }
    uint64_t movement=0,owner=0,res=0;unsigned char name[7];
    if(!chosen||!bgh_ptr(c,chosen+0x270,components)||!bgh_ptr(c,*components+0x320,&movement)||movement<BGH_HEAP_MIN+0x1d50||!bgh_ptr(c,movement+24,&owner)||owner!=chosen||!bgh_vt(c,movement-0x1d50,0x84b6c460)||!bgh_guest_ptr(c,movement-0x1d50+16,&res)||bgh_read_exact(c,res+88,name,sizeof name)!=BGH_READ_OK||memcmp(name,"Player",7))return 0;
    return chosen;
}
static inline const char *bgh_resolve_refill(struct bgh_read_context *c,unsigned id,struct bgh_refill_plan *p){
    memset(p,0,sizeof *p);const char *why=bgh_profile(c);if(why)return why;
    struct bgh_game_sample state=bgh_read_game(c);
    if(state.result!=BGH_READ_OK||!state.coherent||state.event_result!=BGH_READ_OK)return "game_state_unverified";
    if(state.loading||state.event_active)return "loading_or_event";
    uint64_t holder=0,components=0;
    if(bgh_read_singleton(c,BGH_GAMEDATA_SLOT,&holder,&p->manager)!=BGH_READ_OK||!bgh_heap_pointer(p->manager)||!bgh_vt(c,p->manager+8,BGH_MAIN+0x4c1f140))return "manager_layout";
    p->actor=bgh_player(c,&components);if(!p->actor)return "player_identity";
    if(id==BGH_MAGIC){
        uint64_t data=0,player=0,owner=0;unsigned char b[16];uint32_t saved=0;
        if(!bgh_int_field(c,p->manager,BGH_MAGIC_CAP_KEY,&p->capacity_addr,&p->capacity)||!bgh_int_field(c,p->manager,BGH_MAGIC_KEY,&data,&saved))return "magic_fields";
        if(!p->capacity)return "no_magic_meter";
        if((p->capacity!=240&&p->capacity!=480)||saved>p->capacity)return "magic_capacity";
        if(!bgh_ptr(c,components+0x358,&player)||!bgh_vt(c,player,0x84b6dfc0)||!bgh_ptr(c,player+24,&owner)||owner!=p->actor)return "magic_owner";
        if(bgh_read_exact(c,player+0x1bb0,b,sizeof b)!=BGH_READ_OK||bgh_read_le(b,4)!=BGH_MAGIC_KEY||bgh_read_le(b+4,4)!=BGH_MAGIC_CAP_KEY)return "magic_meter_layout";
        p->current=(uint32_t)bgh_read_le(b+12,4);p->addr=player+0x1bbc;p->width=4;
    }else if(id==BGH_HEALTH){
        uint64_t obj=0,h=0,owner=0,life=0,maximum=0;unsigned char b[4];
        if(!bgh_ptr(c,p->actor+8,&obj)||!bgh_ptr(c,obj+0x6a0,&h)||!bgh_ptr(c,h+24,&owner)||owner!=p->actor||!bgh_ptr(c,h+0x1c10,&life)||!bgh_ptr(c,h+0x1c18,&maximum)||life==maximum||!bgh_vt(c,life,BGH_PARAM_VT)||!bgh_vt(c,maximum,BGH_PARAM_VT))return "health_layout";
        if(bgh_read_exact(c,life+8,b,4)!=BGH_READ_OK)return "health_current";
        p->current=(uint32_t)bgh_read_le(b,4);
        if(bgh_read_exact(c,maximum+8,b,4)!=BGH_READ_OK)return "health_capacity";
        p->capacity=(uint32_t)bgh_read_le(b,4);p->capacity_addr=maximum+8;p->addr=life+8;p->width=4;
        if(p->capacity<4||p->capacity>80||p->capacity%4||!p->current)return "health_bounds_or_dead";
    }else if(id==BGH_BOMBS){
        if(!bgh_int_field(c,p->manager,BGH_BOMBS_CAP_KEY,&p->capacity_addr,&p->capacity)||!bgh_int_field(c,p->manager,BGH_BOMBS_KEY,&p->addr,&p->current))return "bomb_fields";
        p->width=8;if(!p->capacity||p->capacity>50)return "bomb_capacity_or_not_owned";
    }else return "unknown_action";
    if(p->current>p->capacity||p->addr==p->capacity_addr||!bgh_write_mapped(c,p->addr,p->width)||(p->addr&3u))return "value_or_write_mapping_rejected";
    return NULL;
}
static inline int bgh_same_plan(const struct bgh_refill_plan *a,const struct bgh_refill_plan *b){return a->addr==b->addr&&a->actor==b->actor&&a->manager==b->manager&&a->capacity_addr==b->capacity_addr&&a->capacity==b->capacity&&a->current==b->current&&a->width==b->width;}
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
