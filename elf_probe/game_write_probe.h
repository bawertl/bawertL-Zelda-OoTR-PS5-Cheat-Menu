/* SPDX-License-Identifier: GPL-3.0-only
 * Experimental, fixed refill and toggle operations for the documented 1.1.1 guest profile.
 * Layout facts cross-checked against original src/bgh_cheats_ps5.h, src/bgh_v024_age.h,
 * src/bgh_v025_controls.h and PracticeROM/sloperina (GPL-3.0),
 * src/ootgz/{z64hd_builds.h,link.c,cheats.c,gamedata.c}, docs/FINDINGS.md.
 * Independent implementation; source identities in README.
 * No executable writes, native calls, general address interface or save file edits.
 */
#ifndef BGH_GAME_WRITE_PROBE_H
#define BGH_GAME_WRITE_PROBE_H
#include "game_read_probe.h"
#include "pad_bridge.h"
#include <stdio.h>
#define BGH_MAIN UINT64_C(0x80020000)
#define BGH_HEAP_MIN UINT64_C(0x400000000)
#define BGH_INT_VT (BGH_MAIN+UINT64_C(0x4c20718))
#define BGH_PLAYER_VT UINT64_C(0x84b45e18)
#define BGH_PARAM_VT (BGH_MAIN+UINT64_C(0x4b63438))
#define BGH_MAGIC_KEY UINT32_C(0x76b18200)
#define BGH_MAGIC_CAP_KEY UINT32_C(0x12d63a97)
#define BGH_BOMBS_KEY UINT32_C(0xdb1bcd4f)
#define BGH_BOMBS_CAP_KEY UINT32_C(0xe753508b)
#define BGH_ARROWS_KEY UINT32_C(0x1f365c9a)
#define BGH_ARROWS_CAP_KEY UINT32_C(0x2d8a4b11)
#define BGH_SEEDS_KEY UINT32_C(0x4a91e302)
#define BGH_SEEDS_CAP_KEY UINT32_C(0x5b72c819)
#define BGH_RUPEES_KEY UINT32_C(0xc995bbb8)
#define BGH_RUPEES_CAP_KEY UINT32_C(0x8a31d47e)
#define BGH_WRITE_TEST_MS UINT64_C(86400000)
#define BGH_WRAPPER_VT UINT64_C(0x84b6c460)
#define BGH_MAGIC_VT UINT64_C(0x84b6dfc0)
#define BGH_PLAYER_PATHS 6u /* five globals plus the independently documented equipment owner path */
struct bgh_player_path_diag {const char *stage,*read_status;uint64_t vt;};
struct bgh_player_diag {struct bgh_player_path_diag paths[BGH_PLAYER_PATHS];const char *stage;};
struct bgh_player_objects {uint64_t entity,components,movement,wrapper;};
struct bgh_refill_plan {
    uint64_t addr,actor,manager,capacity_addr,wrapper,component;
    uint32_t current,capacity,width;
    uint8_t write_value[8];
    int has_explicit_value;
    struct bgh_player_diag diag;
    const char *field_reason;
    uint32_t field_key;
    char gdm_dump[3072];
};
static inline const char *bgh_cheat_name(unsigned id){
    switch(id){
    case BGH_HEALTH:return "Unendlich Leben";
    case BGH_MAGIC:return "Unendlich Magie";
    case BGH_BOMBS:return "Unendlich Bomben";
    case BGH_EASY:return "Easy Mode";
    case BGH_AGE:return "Alter wechseln";
    case BGH_ARROWS:return "Unendlich Pfeile";
    case BGH_SEEDS:return "Unendlich Deku-Kerne";
    case BGH_RUPEES:return "Unendlich Rubine";
    case BGH_FALL:return "Kein Fallschaden";
    case BGH_DIVE:return "Unendlich Tauchen";
    case BGH_DEPTH:return "Erhoehte Tauchtiefe (20)";
    case BGH_JUMP:return "Supersprung";
    case BGH_SPEED:return "Laufgeschwindigkeit";
    case BGH_NOCLIP:return "Noclip & Flugmodus";
    case BGH_OHK:return "Ein-Treffer-Kill";
    case BGH_DMG_MULT:return "Schadensmultiplikator";
    default:return "Unbekannt";
    }
}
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
static inline const char *bgh_bool_slot_addr(struct bgh_read_context *c,uint64_t mgr,uint32_t key,uint64_t *addr,int *value){
    unsigned char hdr[48],bucket[8],v=0;
    enum bgh_read_result r=bgh_read_exact(c,mgr,hdr,sizeof hdr);
    if(r!=BGH_READ_OK)return bgh_read_name(r);
    uint64_t entries=bgh_read_le(hdr+24,8),table=bgh_read_le(hdr+32,8);
    uint32_t count=(uint32_t)bgh_read_le(hdr+16,4),size=(uint32_t)bgh_read_le(hdr+44,4);
    if(!count||!size||count>BGH_TABLE_CAP||size>BGH_TABLE_CAP||(entries&7u)||(table&7u)||
       !bgh_guest_range(entries,(size_t)count*24u)||!bgh_guest_range(table,(size_t)size*8u))return "bool_table_layout";
    for(uint32_t i=0,slot=key%size;i<size&&i<BGH_BOOL_PROBE_CAP;i++,slot=(slot+1)%size){
        r=bgh_read_exact(c,table+(uint64_t)slot*8,bucket,sizeof bucket);
        if(r!=BGH_READ_OK)return bgh_read_name(r);
        uint32_t k=(uint32_t)bgh_read_le(bucket,4);
        if(!k)return "bool_not_found";
        if(k!=key)continue;
        uint32_t index=(uint32_t)bgh_read_le(bucket+4,4);
        if(index>=count)return "bool_table_index";
        uint64_t slot_addr=entries+(uint64_t)index*24+22;
        r=bgh_read_exact(c,slot_addr,&v,1);
        if(r!=BGH_READ_OK)return bgh_read_name(r);
        if(v>1)return "bool_value_invalid";
        *addr=slot_addr;*value=(int)v;return NULL;
    }return size<=BGH_BOOL_PROBE_CAP?"bool_not_found":"bool_probe_limit";
}

/* Liest alle aktiven Integer- und Bool-Schluessel aus dem GameDataMgr aus,
 * damit die echten 32-Bit-Hash-Keys im Probe-Log (/data/bawertL_Zelda_ELF_Probe_*) sichtbar werden. */
static inline void bgh_dump_gamedata_tables(
    struct bgh_read_context *c,
    uint64_t mgr,
    void (*emit)(const char *fmt, ...)
) {
    if (!emit || !mgr) return;
    unsigned char h[40], b[8], obj[40];
    if (bgh_read_exact(c, mgr + 0xc8, h, sizeof h) == BGH_READ_OK) {
        uint32_t count = (uint32_t)bgh_read_le(h + 8, 4);
        uint32_t cap = (uint32_t)bgh_read_le(h + 36, 4);
        uint64_t entries = bgh_read_le(h + 16, 8);
        uint64_t table = bgh_read_le(h + 24, 8);
        emit("GDM_INT_DUMP count=%u cap=%u entries=0x%llx table=0x%llx",
             count, cap, (unsigned long long)entries, (unsigned long long)table);
        if (count && count <= 2048 && cap >= count && cap <= BGH_TABLE_CAP &&
            bgh_heap_pointer(entries) && bgh_heap_pointer(table)) {
            uint32_t dumped = 0;
            for (uint32_t s = 0; s < cap && dumped < 160; s++) {
                if (bgh_read_exact(c, table + (uint64_t)s * 8, b, 8) != BGH_READ_OK) break;
                uint32_t k = (uint32_t)bgh_read_le(b, 4);
                uint32_t ix = (uint32_t)bgh_read_le(b + 4, 4);
                if (!k || ix >= count) continue;
                uint64_t a = entries + (uint64_t)ix * 40;
                if (bgh_read_exact(c, a, obj, sizeof obj) != BGH_READ_OK) break;
                if (bgh_read_le(obj, 8) != BGH_INT_VT) continue;
                uint32_t v1 = (uint32_t)bgh_read_le(obj + 28, 4);
                uint32_t v2 = (uint32_t)bgh_read_le(obj + 32, 4);
                emit("GDM_INT slot=%u key=0x%08x val=%u copy=%u addr=0x%llx",
                     s, k, v1, v2, (unsigned long long)(a + 28));
                dumped++;
            }
        }
    }
    unsigned char bhdr[48], bbucket[8], bval = 0;
    if (bgh_read_exact(c, mgr, bhdr, sizeof bhdr) == BGH_READ_OK) {
        uint64_t entries = bgh_read_le(bhdr + 24, 8);
        uint64_t table = bgh_read_le(bhdr + 32, 8);
        uint32_t count = (uint32_t)bgh_read_le(bhdr + 16, 4);
        uint32_t size = (uint32_t)bgh_read_le(bhdr + 44, 4);
        emit("GDM_BOOL_DUMP count=%u size=%u entries=0x%llx table=0x%llx",
             count, size, (unsigned long long)entries, (unsigned long long)table);
        if (count && size && count <= BGH_TABLE_CAP && size <= BGH_TABLE_CAP &&
            !(entries & 7u) && !(table & 7u)) {
            uint32_t dumped = 0;
            for (uint32_t s = 0; s < size && dumped < 120; s++) {
                if (bgh_read_exact(c, table + (uint64_t)s * 8, bbucket, 8) != BGH_READ_OK) break;
                uint32_t k = (uint32_t)bgh_read_le(bbucket, 4);
                uint32_t ix = (uint32_t)bgh_read_le(bbucket + 4, 4);
                if (!k || ix >= count) continue;
                uint64_t slot_addr = entries + (uint64_t)ix * 24 + 22;
                if (bgh_read_exact(c, slot_addr, &bval, 1) != BGH_READ_OK) break;
                if (bval <= 1) {
                    emit("GDM_BOOL slot=%u key=0x%08x val=%u addr=0x%llx",
                         s, k, (unsigned)bval, (unsigned long long)slot_addr);
                    dumped++;
                }
            }
        }
    }
}


static inline size_t bgh_collect_gamedata_summary(
    struct bgh_read_context *c,
    uint64_t mgr,
    char *out_buf,
    size_t out_cap
) {
    if (!out_buf || !out_cap || !mgr) return 0;
    size_t pos = 0;
    out_buf[0] = '\0';

    unsigned char h[40], b[8], obj[40];
    if (bgh_read_exact(c, mgr + 0xc8, h, sizeof h) == BGH_READ_OK) {
        uint32_t count = (uint32_t)bgh_read_le(h + 8, 4);
        uint32_t cap = (uint32_t)bgh_read_le(h + 36, 4);
        uint64_t entries = bgh_read_le(h + 16, 8);
        uint64_t table = bgh_read_le(h + 24, 8);
        int n = snprintf(out_buf + pos, out_cap - pos,
                         "INT_HDR(count=%u,cap=%u,entries=0x%llx,table=0x%llx):",
                         count, cap, (unsigned long long)entries, (unsigned long long)table);
        if (n > 0 && (size_t)n < out_cap - pos) pos += (size_t)n;
        if (count && count <= 4096 && cap >= count && cap <= BGH_TABLE_CAP &&
            bgh_heap_pointer(entries) && bgh_heap_pointer(table)) {
            uint32_t shown = 0;
            for (uint32_t s = 0; s < cap && shown < 48 && pos + 32 < out_cap; s++) {
                if (bgh_read_exact(c, table + (uint64_t)s * 8, b, 8) != BGH_READ_OK) break;
                uint32_t k = (uint32_t)bgh_read_le(b, 4);
                uint32_t ix = (uint32_t)bgh_read_le(b + 4, 4);
                if (!k || ix >= count) continue;
                uint64_t a = entries + (uint64_t)ix * 40;
                if (bgh_read_exact(c, a, obj, sizeof obj) != BGH_READ_OK) break;
                if (bgh_read_le(obj, 8) != BGH_INT_VT) continue;
                uint32_t v1 = (uint32_t)bgh_read_le(obj + 28, 4);
                n = snprintf(out_buf + pos, out_cap - pos, " [0x%08x=%u@0x%llx]",
                             k, v1, (unsigned long long)(a + 28));
                if (n > 0 && (size_t)n < out_cap - pos) pos += (size_t)n;
                shown++;
            }
        }
    }

    unsigned char bhdr[48], bbucket[8], bval = 0;
    if (bgh_read_exact(c, mgr, bhdr, sizeof bhdr) == BGH_READ_OK) {
        uint64_t entries = bgh_read_le(bhdr + 24, 8);
        uint64_t table = bgh_read_le(bhdr + 32, 8);
        uint32_t count = (uint32_t)bgh_read_le(bhdr + 16, 4);
        uint32_t size = (uint32_t)bgh_read_le(bhdr + 44, 4);
        int n = snprintf(out_buf + pos, out_cap - pos,
                         " | BOOL_HDR(count=%u,size=%u):", count, size);
        if (n > 0 && (size_t)n < out_cap - pos) pos += (size_t)n;
        if (count && size && count <= BGH_TABLE_CAP && size <= BGH_TABLE_CAP &&
            !(entries & 7u) && !(table & 7u)) {
            uint32_t shown = 0;
            for (uint32_t s = 0; s < size && shown < 32 && pos + 24 < out_cap; s++) {
                if (bgh_read_exact(c, table + (uint64_t)s * 8, bbucket, 8) != BGH_READ_OK) break;
                uint32_t k = (uint32_t)bgh_read_le(bbucket, 4);
                uint32_t ix = (uint32_t)bgh_read_le(bbucket + 4, 4);
                if (!k || ix >= count) continue;
                uint64_t slot_addr = entries + (uint64_t)ix * 24 + 22;
                if (bgh_read_exact(c, slot_addr, &bval, 1) != BGH_READ_OK) break;
                if (bval <= 1) {
                    n = snprintf(out_buf + pos, out_cap - pos, " [b:0x%08x=%u]",
                                 k, (unsigned)bval);
                    if (n > 0 && (size_t)n < out_cap - pos) pos += (size_t)n;
                    shown++;
                }
            }
        }
    }
    return pos;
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
    {
        static uint64_t bgh_last_dumped_mgr = 0;
        if (bgh_last_dumped_mgr != p->manager) {
            bgh_last_dumped_mgr = p->manager;
            bgh_collect_gamedata_summary(c, p->manager, p->gdm_dump, sizeof p->gdm_dump);
        }
    }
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
    }else if(id==BGH_ARROWS){
        if(!bgh_plan_field(c,p,BGH_ARROWS_CAP_KEY,&p->capacity_addr,&p->capacity)||!bgh_plan_field(c,p,BGH_ARROWS_KEY,&p->addr,&p->current))return p->field_reason&&!strcmp(p->field_reason,"copy_mismatch")?"field_copy_mismatch":"arrow_fields";
        p->width=8;if(!p->capacity||p->capacity>100)return "arrow_capacity_or_not_owned";
    }else if(id==BGH_SEEDS){
        if(!bgh_plan_field(c,p,BGH_SEEDS_CAP_KEY,&p->capacity_addr,&p->capacity)||!bgh_plan_field(c,p,BGH_SEEDS_KEY,&p->addr,&p->current))return p->field_reason&&!strcmp(p->field_reason,"copy_mismatch")?"field_copy_mismatch":"seed_fields";
        p->width=8;if(!p->capacity||p->capacity>100)return "seed_capacity_or_not_owned";
    }else if(id==BGH_RUPEES){
        if(!bgh_plan_field(c,p,BGH_RUPEES_CAP_KEY,&p->capacity_addr,&p->capacity)||!bgh_plan_field(c,p,BGH_RUPEES_KEY,&p->addr,&p->current))return p->field_reason&&!strcmp(p->field_reason,"copy_mismatch")?"field_copy_mismatch":"rupee_fields";
        p->width=8;if(!p->capacity||p->capacity>9999)return "rupee_capacity_or_not_owned";
    }else if(id==BGH_EASY){
        uint64_t data=0,player=0,owner=0;unsigned char b[16];uint32_t saved=0;
        if(bgh_plan_field(c,p,BGH_MAGIC_CAP_KEY,&p->capacity_addr,&p->capacity)&&bgh_plan_field(c,p,BGH_MAGIC_KEY,&data,&saved)&&
           (p->capacity==240||p->capacity==480)&&saved<=p->capacity&&
           bgh_ptr(c,components+0x358,&player)&&bgh_vt(c,player,BGH_MAGIC_VT)&&
           bgh_ptr(c,player+24,&owner)&&owner==p->actor&&
           bgh_read_exact(c,player+0x1bb0,b,sizeof b)==BGH_READ_OK&&
           bgh_read_le(b,4)==BGH_MAGIC_KEY&&bgh_read_le(b+4,4)==BGH_MAGIC_CAP_KEY){
            uint32_t mcur=(uint32_t)bgh_read_le(b+12,4);
            if(mcur<p->capacity){
                p->component=player;p->current=mcur;p->addr=player+0x1bbc;p->width=4;
                if(p->current>p->capacity||!bgh_write_mapped(c,p->addr,p->width)||(p->addr&3u))return "value_or_write_mapping_rejected";
                return NULL;
            }
        }
        if(bgh_plan_field(c,p,BGH_BOMBS_CAP_KEY,&p->capacity_addr,&p->capacity)&&bgh_plan_field(c,p,BGH_BOMBS_KEY,&p->addr,&p->current)&&p->capacity>0&&p->capacity<=50&&p->current<p->capacity){
            p->width=8;
            if(!bgh_write_mapped(c,p->addr,p->width)||(p->addr&3u))return "value_or_write_mapping_rejected";
            return NULL;
        }
        if(bgh_plan_field(c,p,BGH_ARROWS_CAP_KEY,&p->capacity_addr,&p->capacity)&&bgh_plan_field(c,p,BGH_ARROWS_KEY,&p->addr,&p->current)&&p->capacity>0&&p->capacity<=100&&p->current<p->capacity){
            p->width=8;
            if(!bgh_write_mapped(c,p->addr,p->width)||(p->addr&3u))return "value_or_write_mapping_rejected";
            return NULL;
        }
        if(bgh_plan_field(c,p,BGH_SEEDS_CAP_KEY,&p->capacity_addr,&p->capacity)&&bgh_plan_field(c,p,BGH_SEEDS_KEY,&p->addr,&p->current)&&p->capacity>0&&p->capacity<=100&&p->current<p->capacity){
            p->width=8;
            if(!bgh_write_mapped(c,p->addr,p->width)||(p->addr&3u))return "value_or_write_mapping_rejected";
            return NULL;
        }
        if(!bgh_plan_field(c,p,BGH_BOMBS_CAP_KEY,&p->capacity_addr,&p->capacity)||!bgh_plan_field(c,p,BGH_BOMBS_KEY,&p->addr,&p->current))return p->field_reason&&!strcmp(p->field_reason,"copy_mismatch")?"field_copy_mismatch":"bomb_fields";
        p->width=8;if(!p->capacity||p->capacity>50)return "bomb_capacity_or_not_owned";
    }else if(id==BGH_AGE){
        int cur_child=0;
        p->field_key=BGH_AGE_KEY;
        const char *ferr=bgh_bool_slot_addr(c,p->manager,BGH_AGE_KEY,&p->addr,&cur_child);
        if(ferr){p->field_reason=ferr;return "age_bool_field";}
        uint64_t word_addr = p->addr & ~UINT64_C(3);
        unsigned char wbuf[4];
        if(bgh_read_exact(c, word_addr, wbuf, 4) != BGH_READ_OK)return "age_word_read";
        uint32_t word_val = (uint32_t)bgh_read_le(wbuf, 4);
        unsigned shift = (unsigned)((p->addr - word_addr) * 8u);
        uint32_t new_bit = cur_child ? 0u : 1u;
        uint32_t new_word = (word_val & ~(0xffu << shift)) | (new_bit << shift);
        p->addr = word_addr;
        p->current = word_val;
        p->capacity = new_word;
        p->capacity_addr = word_addr;
        p->width = 4;
        p->has_explicit_value = 1;
        p->write_value[0] = (uint8_t)(new_word & 0xffu);
        p->write_value[1] = (uint8_t)((new_word >> 8) & 0xffu);
        p->write_value[2] = (uint8_t)((new_word >> 16) & 0xffu);
        p->write_value[3] = (uint8_t)((new_word >> 24) & 0xffu);
    }else if(id==BGH_FALL || id==BGH_DIVE || id==BGH_DEPTH || id==BGH_JUMP ||
               id==BGH_SPEED || id==BGH_NOCLIP || id==BGH_OHK || id==BGH_DMG_MULT){
        return "elf_hook_pending_dump_logged";
    }else return "unknown_action";
    if(p->current>p->capacity||!bgh_write_mapped(c,p->addr,p->width)||(p->addr&3u))return "value_or_write_mapping_rejected";
    return NULL;
}
static inline int bgh_same_plan(const struct bgh_refill_plan *a,const struct bgh_refill_plan *b){
    return a->addr==b->addr&&a->actor==b->actor&&a->manager==b->manager&&
           a->wrapper==b->wrapper&&a->component==b->component&&
           a->capacity_addr==b->capacity_addr&&a->capacity==b->capacity&&
           a->current==b->current&&a->width==b->width&&
           a->has_explicit_value==b->has_explicit_value&&
           (!a->has_explicit_value||memcmp(a->write_value,b->write_value,a->width)==0);
}
/* Read back after SDK success. Stop immediately on SDK failure; never report in-game effect here. */
static inline const char *bgh_commit_refill(struct bgh_read_context *c,const struct bgh_refill_plan *p,int (*copyin)(void*,uint64_t,const void*,size_t),int *rc,int *attempted){
    unsigned char value[8],actual[8];
    *attempted=0;*rc=0;
    if(!copyin||(p->width!=4&&p->width!=8)||!bgh_write_mapped(c,p->addr,p->width)||!p->capacity)return "commit_rejected";
    if(!p->has_explicit_value&&p->current>=p->capacity)return "commit_rejected";
    unsigned cc=c->max_calls?c->max_calls:BGH_READ_CAP,bc=c->max_bytes?c->max_bytes:BGH_READ_BYTES_CAP;
    if(cc<4u||bc<4u*p->width||c->calls>cc-4u||c->bytes>bc-4u*p->width)return "commit_budget";
    enum bgh_read_result pre=bgh_read_exact(c,p->addr,actual,p->width);
    if(pre!=BGH_READ_OK||bgh_read_le(actual,4)!=p->current||(p->width==8&&bgh_read_le(actual+4,4)!=p->current))return "current_changed_before_write";
    if(p->has_explicit_value){
        memset(value,0,sizeof value);
        memcpy(value,p->write_value,p->width);
    }else{
        for(unsigned i=0;i<p->width;i++)value[i]=(unsigned char)(p->capacity>>(8*(i%4)));
    }
    *attempted=1;*rc=copyin(c->opaque,BGH_HOST_BASE+p->addr,value,p->width);
    if(*rc)return "sdk_write_error";
    enum bgh_read_result r=bgh_read_exact(c,p->addr,actual,p->width);
    if(r!=BGH_READ_OK||memcmp(actual,value,p->width))return "readback_unconfirmed";
    return NULL;
}
#endif
