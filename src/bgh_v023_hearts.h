/* SPDX-License-Identifier: GPL-3.0-only */
/* Called only on the already validated, active player update, with the menu
 * closed. The Actor wrapper and its entity are different objects. No damage
 * event or cached observation is required. Only native GameData writes. */
static void bgh23_max_hearts(Ctx *c,uint64_t actor,int64_t now) {
    (void)now;
    const uint64_t player=BGH_GET(bgh_live_actor);
    const uint64_t components=player?bgh_rd64(player+624):0;
    const uint64_t movement=components?bgh_rd64(components+800):0;
    const uint64_t gd=bgh_rd64(bgh_rd64(0x84c9e180ULL)), pm=bgh_rd64(0x84e98e28ULL);
    A64Fn set=a64_lookup(0x809d39e0ULL);
    int max=0,life=0,after=0;
    if(!player||!actor||movement<0x1d50||movement-0x1d50!=actor||
       bgh_rd64(movement+24)!=player||!hos_oot_is_player(c,actor)||
       !gd||!pm||!set||!hos_mem_region(pm+0x3bc0,16)||
       !bgh_data_get(c,gd,pm+0x3bc0,0xaf7068e9U,&max)||
       !bgh_data_get(c,gd,pm+0x3bc0,0x0355c603U,&life)||
       max<12||max>80||max%4||life<=0||life>max) {
        BGH_SET(bgh23_status,-3);hos_log("BGH V0.2.3 hearts fix: refused (max %d life %d)",max,life);return;
    }
    const Ctx saved=*c;
    if(max!=80) {
        c->x[0]=gd;c->x[1]=80;c->x[2]=pm+0x3bc0;c->x[3]=0xaf7068e9U;set(c);*c=saved;
    }
    if(!bgh_data_get(c,gd,pm+0x3bc0,0xaf7068e9U,&after)||after!=80) {
        BGH_SET(bgh23_status,-4);hos_log("BGH V0.2.3 hearts fix: MaxLife %d -> %d, not confirmed",max,after);return;
    }
    if(life!=80) {
        c->x[0]=gd;c->x[1]=80;c->x[2]=pm+0x3bc0;c->x[3]=0x0355c603U;set(c);*c=saved;
    }
    after=0;
    if(!bgh_data_get(c,gd,pm+0x3bc0,0x0355c603U,&after)||after!=80) {
        BGH_SET(bgh23_status,-5);hos_log("BGH V0.2.3 hearts fix: MaxLife 80, Life %d (not confirmed)",after);return;
    }
    BGH_SET(bgh23_status,max==80&&life==80?6:5);
    hos_log("BGH V0.2.3 hearts fix: GameData MaxLife %d -> 80, Life %d -> 80; HUD not verified",max,life);
}
