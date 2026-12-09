/* SPDX-License-Identifier: GPL-3.0-only */
/* Native pouch only. One request at a time; delayed observation, no retries. */
#define BGH30_NATIVE(de,en,key,kind,icon,tint) {key,kind},
static const struct {const char *key;int kind;} bgh30_goods[]={BGH30_ITEMS(BGH30_NATIVE)};
#undef BGH30_NATIVE
static int bgh30_request,bgh30_choice,bgh30_amount=5;
static int bgh30_before=-1,bgh30_wanted;
static uint64_t bgh30_actor;
static int64_t bgh30_deadline;
int bgh30_shop_choice(void){return BGH_GET(bgh30_choice);}
int bgh30_shop_amount(void){return BGH_GET(bgh30_amount);}
static void bgh30_finish(int result){bgh30_actor=0;bgh30_before=-1;BGH_SET(bgh23_status,result);BGH_SET(bgh30_request,0);}
static void bgh30_cancel(void){if(BGH_GET(bgh30_request))bgh30_finish(-12);}
static int bgh23_pouch_count(Ctx *c,const char *name);
static int bgh23_pouch_change(Ctx *c,const char *name,int delta);
static int bgh30_shop_step(Ctx *c,uint64_t actor,int64_t now){
    const int req=BGH_GET(bgh30_request);if(!req)return 0;
    int idx=(req>>8)-1,amount=req&255;
    if(idx<0||idx>=BGH30_COUNT||amount<1||amount>10||!hos_oot_is_player(c,actor)){bgh30_finish(-12);return 0;}
    const char *key=bgh30_goods[idx].key;const int kind=bgh30_goods[idx].kind;
    if(bgh30_actor){
        if(actor!=bgh30_actor||now>bgh30_deadline){bgh30_finish(-13);return 0;}
        int after=bgh23_pouch_count(c,key);
        if(after>=bgh30_wanted)bgh30_finish(17);
        else if(after>bgh30_before){/* allow remaining updates until deadline */}
        return 0;
    }
    int before=bgh23_pouch_count(c,key);
    if(before<0||before>999){bgh30_finish(-12);return 0;}
    if(!kind&&before>0){bgh30_finish(18);return 0;}
    if(!kind)amount=1;
    int result=bgh23_pouch_change(c,key,amount);
    int after=bgh23_pouch_count(c,key);
    hos_log("BGH shop: %s +%d had %d now %d event %d",key,amount,before,after,result);
    if(after>=before+amount){bgh30_finish(17);return 1;}
    if(result<0){bgh30_finish(-12);return 1;}
    bgh30_actor=actor;bgh30_before=before;bgh30_wanted=before+amount;bgh30_deadline=now+2000000000LL;
    return 1;
}
