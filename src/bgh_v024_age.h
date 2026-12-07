/* SPDX-License-Identifier: GPL-3.0-only
 * Age change adapted from Longshot Oberon v3.0.0 host/hos_main.c,
 * oot_toggle_age, oot_gamedata_set_bool and oot_gamedata_string.
 * PS5 adaptation: existing BGH player-thread gates and checked teleport,
 * validated memory, compare-before-write, rollback on refused request.
 * A sent request is not proof of arrival or persistence. */
#define BGH24_AGE_KEY 0xcea220d3u /* Sequence_IsChildhood */
static int bgh24_current_map(Ctx *c, char *buf, size_t cap) {
    if(cap<2)return 0;
    buf[0]=0;
    const uint64_t mgr=bgh23_singleton(c,BGH23_OOT_GAMEDATA_SLOT);
    A64Fn get=a64_lookup(0x80cd0ea0ULL);
    if(!mgr||!hos_mem_region(mgr,8)||!get||c->x[31]<0x40)return 0;
    const uint64_t out=(c->x[31]-0x40)&~0xfULL;
    if(!hos_mem_region(out,0x40))return 0;
    const Ctx saved=*c;
    recomp_store64_sp(c,out,0);
    c->x[31]=out;c->x[0]=mgr;c->x[1]=out;c->x[2]=0x1d6189dau;
    get(c);
    const int found=(int)(c->x[0]&1);
    const uint64_t text=recomp_load64(c,out);
    *c=saved;
    if(!found||!text)return 0;
    for(size_t i=0;i<cap;i++){
        if(!hos_mem_region(text+i,1))return 0;
        buf[i]=(char)recomp_load8(c,text+i);
        if(!buf[i])return i!=0;
    }
    buf[cap-1]=0;return 0;
}
/* The original upstream bool setter uses GameDataMgr's hash/index table.
 * Resolve the exact age entry, never scan or modify unrelated values. */
static uint64_t bgh24_age_slot(Ctx *c) {
    const uint64_t mgr=bgh23_singleton(c,BGH23_OOT_GAMEDATA_SLOT);
    if(!mgr||!hos_mem_region(mgr,48))return 0;
    const uint64_t table=bgh_rd64(mgr+32), entries=bgh_rd64(mgr+24);
    const uint32_t size=bgh_rd32(mgr+44), count=bgh_rd32(mgr+16);
    if(!table||!entries||!size||size>1048576u||!count||count>1048576u)return 0;
    for(uint32_t probe=0,slot=BGH24_AGE_KEY%size;probe<size;probe++,slot=(slot+1)%size){
        const uint64_t p=table+(uint64_t)slot*8;
        if(!hos_mem_region(p,8))return 0;
        const uint32_t key=bgh_rd32(p);
        if(!key)return 0;
        if(key!=BGH24_AGE_KEY)continue;
        const uint32_t index=bgh_rd32(p+4);
        if(index>=count)return 0;
        const uint64_t addr=entries+(uint64_t)index*24+22;
        return hos_mem_region(addr,1)?addr:0;
    }
    return 0;
}
static unsigned bgh24_target(const char *current,int child) {
    /* Preserve the original upstream map selection; otherwise the Market. */
    for(unsigned i=0;i<sizeof bgh23_destinations/sizeof bgh23_destinations[0];i++){
        const Bgh23Destination *d=&bgh23_destinations[i];
        const char *other=child?d->adult_banc:d->child_banc;
        if(other&&((d->child_banc&&!strcmp(d->child_banc,current))||
                   (d->adult_banc&&!strcmp(d->adult_banc,current))))return i;
    }
    return 3;
}
/* 1 map request accepted, 0 refused/no change, -1 rollback not verified. */
static int bgh24_toggle_age(Ctx *c,uint64_t actor) {
    int child=0,loading=1,after=0;
    char current[80];
    if(!hos_oot_is_player(c,actor)||bgh_events()||hos_oot_menu_open()||
       !bgh23_gamedata_bool(c,0xef2b60c2u,&loading)||loading||
       !bgh23_gamedata_bool(c,BGH24_AGE_KEY,&child)||!bgh24_current_map(c,current,sizeof current))return 0;
    const unsigned target=bgh24_target(current,child);
    const uint64_t addr=bgh24_age_slot(c);
    if(!addr||recomp_load8(c,addr)!=(unsigned)child)return 0;
    recomp_store8(c,addr,!child);
    if(bgh23_gamedata_bool(c,BGH24_AGE_KEY,&after)&&after==!child&&bgh23_teleport(c,actor,target)){
        hos_log("BGH V0.2.4: age %s -> %s, map request accepted",child?"child":"adult",child?"adult":"child");
        return 1;
    }
    /* A failed request must not leave the live age flag flipped. */
    const uint64_t rollback=bgh24_age_slot(c);
    if(rollback==addr&&hos_mem_region(addr,1)){
        recomp_store8(c,addr,child);
        if(bgh23_gamedata_bool(c,BGH24_AGE_KEY,&after)&&after==child){
            hos_log("BGH V0.2.4: age request refused; original age restored");return 0;
        }
    }
    hos_log("BGH V0.2.4: age rollback not verified; reload previous save");return -1;
}
#undef BGH24_AGE_KEY
