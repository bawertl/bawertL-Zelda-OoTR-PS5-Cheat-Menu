/* SPDX-License-Identifier: GPL-3.0-only */
/* Game-thread only; no raw inventory writes. Independent, opt-in tests. */
static int bgh23_targets[2], bgh23_have[2], bgh23_failures[2];
static uint64_t bgh23_owner;
static int64_t bgh23_next, bgh23_warp_until;
static void bgh23_invalidate(void) {
    bgh23_owner=0;
    for(int i=0;i<2;i++){bgh23_targets[i]=0;bgh23_have[i]=0;bgh23_failures[i]=0;}
    if(__atomic_exchange_n(&bgh23_tp_request,0,__ATOMIC_ACQ_REL))BGH_SET(bgh23_status,-1);
    BGH_SET(bgh23_wallet,0);
}
static int bgh23_step(Ctx *c,uint64_t actor,int64_t now) {
    int dest=__atomic_exchange_n(&bgh23_tp_request,0,__ATOMIC_ACQ_REL);
    if(dest) {
        if(now<bgh23_warp_until || !hos_oot_is_player(c,actor)) {BGH_SET(bgh23_status,-1);return 1;}
        int ok=bgh23_teleport(c,actor,(unsigned)(dest-1));
        BGH_SET(bgh23_status,ok?2:-1);
        bgh23_warp_until=now+8000000000LL;
        bgh23_invalidate();
        hos_log("BGH V0.2.3: travel %d request %s",dest,ok?"accepted (arrival not verified)":"refused");
        return 1;
    }
    if(now<bgh23_warp_until)return 0;
    if(!BGH_GET(bgh23_bombs)&&!BGH_GET(bgh23_arrows)&&!BGH_GET(bgh23_wallet)) {bgh23_invalidate();return 0;}
    if(bgh23_owner!=actor){bgh23_owner=actor;for(int i=0;i<2;i++){bgh23_targets[i]=0;bgh23_have[i]=0;bgh23_failures[i]=0;}}
    if(now<bgh23_next)return 0;
    bgh23_next=now+500000000LL;
    if(__atomic_exchange_n(&bgh23_wallet,0,__ATOMIC_ACQ_REL)) {
        int have=bgh23_pouch_count(c,"Item_Wallet_Large");
        int result=have==0?bgh23_pouch_change(c,"Item_Wallet_Large",1):-1;
        BGH_SET(bgh23_status,have>0?4:(result>=0?3:-2));
        hos_log("BGH V0.2.3: pouch wallet had %d, event status %d; capacity not verified",have,result);
        return 0;
    }
    int child=0;
    if(!bgh23_gamedata_bool(c,0xcea220d3u,&child))return 0;
    static const char *const names[]={"Item_Bomb","Item_Arrow_Normal"};
    int *flags[]={&bgh23_bombs,&bgh23_arrows};
    static unsigned turn;
    for(unsigned k=0;k<2;k++) {
        unsigned i=(turn+k)%2;
        if(!BGH_GET(*flags[i]) || (i==1 && child)){bgh23_targets[i]=0;bgh23_have[i]=0;bgh23_failures[i]=0;continue;}
        int count=bgh23_pouch_count(c,names[i]);
        if(count<0||count>999){BGH_SET(*flags[i],0);bgh23_targets[i]=0;bgh23_have[i]=0;continue;}
        if(!bgh23_have[i] && count>0){bgh23_have[i]=1;bgh23_targets[i]=count;}
        if(count>bgh23_targets[i])bgh23_targets[i]=count;
        if(!bgh23_have[i] || count>=bgh23_targets[i]){bgh23_failures[i]=0;continue;}
        /* Restore at most ten consumed units via the game's own event method. */
        int delta=bgh23_targets[i]-count;if(delta>10)delta=10;
        int status=bgh23_pouch_change(c,names[i],delta);
        int after=status>=0?bgh23_pouch_count(c,names[i]):-1;
        hos_log("BGH V0.2.3: pouch %s count %d -> %d status %d",names[i],count,after,status);
        if(after>count)bgh23_failures[i]=0;
        else if(++bgh23_failures[i]>=2){BGH_SET(*flags[i],0);bgh23_have[i]=0;bgh23_targets[i]=0;}
        turn=i^1u;
        break;
    }
    return 0;
}
