/* SPDX-License-Identifier: GPL-3.0-only
 * Original V0.2.0 bounded READ-ONLY candidate sampler; reused in V0.2.3.
 * This header provides only reads. Separate refill code has additional gates. Layout from src/bgh_v024_age.h, bgh_cheats_ps5.h and
 * Longshot v3.0.0 host/hos_main.c (blob 40ff36199d377560e4aa9b3c2fd936387001d3fb).
 * All values are candidates until the running guest build is independently
 * verified. No sample, even a plausible result, authorizes a cheat.
 */
#ifndef BGH_GAME_READ_PROBE_H
#define BGH_GAME_READ_PROBE_H
#include "probe_core.h"
#define BGH_GUEST_LIMIT UINT64_C(0x1000000000) /* host/hos.h, PS5 */
#define BGH_EXPECTED_BUILD "E0F3CCFAF50065AE4EA01EB5AEB13B1A45DA3348"
#define BGH_GAMEDATA_SLOT UINT64_C(0x84c9e180)
#define BGH_EVENT_SLOT UINT64_C(0x84c9e090)
#define BGH_AGE_KEY UINT32_C(0xcea220d3)
#define BGH_LOADING_KEY UINT32_C(0xef2b60c2)
#define BGH_READ_CAP 96u /* SDK calls per sample, including repeated reads */
#define BGH_READ_BYTES_CAP 2048u
#define BGH_BOOL_PROBE_CAP 16u
#define BGH_READ_MAP_CAP 65536u
#define BGH_TABLE_CAP 1048576u

enum bgh_read_result { BGH_READ_OK, BGH_READ_RANGE, BGH_READ_BUDGET,
    BGH_READ_BACKEND, BGH_READ_UNSTABLE, BGH_READ_EMPTY, BGH_READ_LAYOUT,
    BGH_READ_NOT_FOUND, BGH_READ_LIMIT };
struct bgh_read_context {
    const struct vm_region *maps;
    size_t map_count;
    int (*copyout)(void *,uint64_t,void *,size_t);
    void *opaque;
    unsigned calls,bytes;
    unsigned max_calls,max_bytes; /* zero retains original diagnostic limits */
    int backend_rc;
};
struct bgh_game_sample {
    enum bgh_read_result result,age_result,loading_result,event_result;
    int age,loading,event_active;
    int coherent;
};
static inline const char *bgh_read_name(enum bgh_read_result r) {
    switch(r){
    case BGH_READ_OK:return "ok";case BGH_READ_RANGE:return "unmapped_or_out_of_range";
    case BGH_READ_BUDGET:return "budget";case BGH_READ_BACKEND:return "backend_error";
    case BGH_READ_UNSTABLE:return "unstable_or_partial";case BGH_READ_EMPTY:return "not_initialized";
    case BGH_READ_LAYOUT:return "layout_rejected";case BGH_READ_NOT_FOUND:return "key_not_found";
    case BGH_READ_LIMIT:return "lookup_limit";
    }return "unknown";
}
static inline uint64_t bgh_read_le(const unsigned char *p,size_t n){
    uint64_t v=0;for(size_t i=0;i<n;i++)v|=(uint64_t)p[i]<<(8u*i);return v;
}
static inline int bgh_guest_range(uint64_t a,size_t n){
    return a!=0 && n!=0 && a<BGH_GUEST_LIMIT && n<=BGH_GUEST_LIMIT-a;
}
static inline int bgh_read_mapped(const struct bgh_read_context *c,uint64_t a,size_t n){
    if(!bgh_guest_range(a,n)||!c->maps||c->map_count>BGH_READ_MAP_CAP)return 0;
    uint64_t host=BGH_HOST_BASE+a;
    for(size_t i=0;i<c->map_count;i++){
        const struct vm_region *m=&c->maps[i];
        if((m->prot&1u)&&m->start<=host&&host<m->end&&n<=m->end-host)return 1;
    }return 0;
}
/* SDK v0.43 returns a status, not a byte count. Differently initialized
 * buffers and two equal results reject ordinary partial/no-copy cases and
 * changing values. This is a conservative consistency check, not atomicity.
 */
static inline enum bgh_read_result bgh_read_exact(struct bgh_read_context *c,uint64_t a,void *out,size_t n){
    unsigned char first[48],second[48];
    if(c->backend_rc)return BGH_READ_BACKEND;
    if(!n||n>sizeof first||!bgh_read_mapped(c,a,n))return BGH_READ_RANGE;
    unsigned cc=c->max_calls?c->max_calls:BGH_READ_CAP,bc=c->max_bytes?c->max_bytes:BGH_READ_BYTES_CAP;
    if(!c->copyout||cc<2u||bc<2u*n||c->calls>cc-2u||c->bytes>bc-2u*n)return BGH_READ_BUDGET;
    memset(first,0xa5,n);memset(second,0x5a,n);
    c->calls++;c->bytes+=(unsigned)n;
    c->backend_rc=c->copyout(c->opaque,BGH_HOST_BASE+a,first,n);
    if(c->backend_rc)return BGH_READ_BACKEND;
    c->calls++;c->bytes+=(unsigned)n;
    c->backend_rc=c->copyout(c->opaque,BGH_HOST_BASE+a,second,n);
    if(c->backend_rc)return BGH_READ_BACKEND;
    if(memcmp(first,second,n))return BGH_READ_UNSTABLE;
    memcpy(out,first,n);return BGH_READ_OK;
}
static inline enum bgh_read_result bgh_read_u64(struct bgh_read_context *c,uint64_t a,uint64_t *v){
    unsigned char raw[8];enum bgh_read_result r=bgh_read_exact(c,a,raw,sizeof raw);
    if(r==BGH_READ_OK)*v=bgh_read_le(raw,sizeof raw);
    return r;
}
static inline enum bgh_read_result bgh_read_singleton(struct bgh_read_context *c,uint64_t slot,uint64_t *holder,uint64_t *obj){
    enum bgh_read_result r=bgh_read_u64(c,slot,holder);
    if(r!=BGH_READ_OK)return r;
    if(!*holder)return BGH_READ_EMPTY;
    if((*holder&7u)||!bgh_guest_range(*holder,8))return BGH_READ_LAYOUT;
    r=bgh_read_u64(c,*holder,obj);
    if(r!=BGH_READ_OK)return r;
    if(!*obj)return BGH_READ_EMPTY;
    return ((*obj&7u)||!bgh_guest_range(*obj,48))?BGH_READ_LAYOUT:BGH_READ_OK;
}
/* Read only the two source-derived named bools. Never enumerate the table. */
static inline enum bgh_read_result bgh_read_named_bool(struct bgh_read_context *c,const unsigned char hdr[48],uint32_t key,int *value){
    uint64_t entries=bgh_read_le(hdr+24,8),table=bgh_read_le(hdr+32,8);
    uint32_t count=(uint32_t)bgh_read_le(hdr+16,4),size=(uint32_t)bgh_read_le(hdr+44,4);
    if(!count||!size||count>BGH_TABLE_CAP||size>BGH_TABLE_CAP||(entries&7u)||(table&7u)||
       !bgh_guest_range(entries,(size_t)count*24u)||!bgh_guest_range(table,(size_t)size*8u))return BGH_READ_LAYOUT;
    for(uint32_t i=0,slot=key%size;i<size&&i<BGH_BOOL_PROBE_CAP;i++,slot=(slot+1)%size){
        unsigned char bucket[8],v=0;enum bgh_read_result r=bgh_read_exact(c,table+(uint64_t)slot*8,bucket,sizeof bucket);
        if(r!=BGH_READ_OK)return r;
        uint32_t k=(uint32_t)bgh_read_le(bucket,4);
        if(!k)return BGH_READ_NOT_FOUND;
        if(k!=key)continue;
        uint32_t index=(uint32_t)bgh_read_le(bucket+4,4);
        if(index>=count)return BGH_READ_LAYOUT;
        r=bgh_read_exact(c,entries+(uint64_t)index*24+22,&v,1);
        if(r!=BGH_READ_OK)return r;
        if(v>1)return BGH_READ_LAYOUT;
        *value=(int)v;return BGH_READ_OK;
    }return size<=BGH_BOOL_PROBE_CAP?BGH_READ_NOT_FOUND:BGH_READ_LIMIT;
}
static inline struct bgh_game_sample bgh_read_game(struct bgh_read_context *c){
    struct bgh_game_sample s={.result=BGH_READ_EMPTY,.age_result=BGH_READ_EMPTY,.loading_result=BGH_READ_EMPTY,.event_result=BGH_READ_EMPTY,.age=-1,.loading=-1,.event_active=-1};
    uint64_t holder=0,mgr=0,h2=0,m2=0;unsigned char hdr[48],after[48];
    s.result=bgh_read_singleton(c,BGH_GAMEDATA_SLOT,&holder,&mgr);
    if(s.result!=BGH_READ_OK)return s;
    s.result=bgh_read_exact(c,mgr,hdr,sizeof hdr);
    if(s.result!=BGH_READ_OK)return s;
    s.age_result=bgh_read_named_bool(c,hdr,BGH_AGE_KEY,&s.age);
    s.loading_result=bgh_read_named_bool(c,hdr,BGH_LOADING_KEY,&s.loading);
    if(s.age_result!=BGH_READ_OK||s.loading_result!=BGH_READ_OK){
        s.result=s.age_result!=BGH_READ_OK?s.age_result:s.loading_result;
        s.age=s.loading=-1;return s;
    }
    /* Recheck the relevant manager layout and singleton identity after the
     * lookups. The game is not paused; this cannot prove a coherent snapshot. */
    s.result=bgh_read_singleton(c,BGH_GAMEDATA_SLOT,&h2,&m2);
    if(s.result==BGH_READ_OK&&(h2!=holder||m2!=mgr))s.result=BGH_READ_UNSTABLE;
    if(s.result==BGH_READ_OK)s.result=bgh_read_exact(c,mgr,after,sizeof after);
    if(s.result==BGH_READ_OK&&memcmp(hdr+16,after+16,32))s.result=BGH_READ_UNSTABLE;
    if(s.result!=BGH_READ_OK){s.age=s.loading=-1;return s;}
    s.coherent=1;
    /* Optional event-state clue from the existing bgh_events() implementation.
     * Only report a boolean; never publish the raw pointer. */
    uint64_t evholder=0,evmgr=0,event=0;
    s.event_result=bgh_read_singleton(c,BGH_EVENT_SLOT,&evholder,&evmgr);
    if(s.event_result==BGH_READ_OK)s.event_result=bgh_read_u64(c,evmgr+104,&event);
    if(s.event_result==BGH_READ_OK)s.event_active=event!=0;
    return s;
}
#endif
