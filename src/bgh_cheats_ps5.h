/* SPDX-License-Identifier: GPL-3.0-only
 * BGH Zelda experimental PS5 port, v0.2.1.
 * Rupee call ABI and jump displacement technique adapted from
 * MelianLuthien/Wayfarer (GPL-3.0): src/cheats.h and src/cheats3.h.
 * Guest addresses are for OoT 1.1.1, checked against the supplied linker map.
 * No host addresses or binary patches are hardcoded.
 */
#if defined(__PROSPERO__)
static int bgh_jump_on, bgh_rupee_on, bgh_combo_seen;
static int bgh_menu_open, bgh_menu_release, bgh_menu_selected;
static int bgh_jump_mult=3, bgh_god_on, bgh_magic_on, bgh_fall_on;
static int bgh_dive_on, bgh_depth_on;
static uint64_t bgh_live_actor;
#define BGH_GET(v) __atomic_load_n(&(v),__ATOMIC_RELAXED)
#define BGH_SET(v,n) __atomic_store_n(&(v),(n),__ATOMIC_RELAXED)
int bgh_menu_visible(void) { return BGH_GET(bgh_menu_open); }
int bgh_menu_block(void) { return BGH_GET(bgh_menu_open) || BGH_GET(bgh_menu_release); }
int bgh_god_enabled(void) { return BGH_GET(bgh_god_on); }
int bgh_menu_value(int i) {
    switch(i) {
    case 0:return BGH_GET(bgh_rupee_on); case 1:return BGH_GET(bgh_jump_on)?BGH_GET(bgh_jump_mult):0;
    case 2:return BGH_GET(bgh_god_on); case 3:return BGH_GET(bgh_magic_on); case 4:return BGH_GET(bgh_fall_on);
    case 5:return BGH_GET(bgh_dive_on); case 6:return BGH_GET(bgh_depth_on);
    default:return 0;
    }
}
int bgh_menu_selection(void) { return BGH_GET(bgh_menu_selected); }
void bgh_menu_tick(unsigned keys, int normal);

static int bgh_input_lock, bgh_update_lock;
static int64_t bgh_play_ns;
static uint64_t bgh_prev_actor, bgh_prev_ctl;
static int64_t bgh_prev_ns, bgh_rupee_ns;
static float bgh_prev_pos[3];
static int bgh_ready_build(void) {
    /* Build ID is an ASCII hex string (host/hos.h). */
    const char *want = "e0f3ccfaf50065ae4ea01eb5aeb13b1a45da3348";
    for (unsigned i=0; want[i]; ++i) {
        char ch = hos_main_build_id[i];
        if (ch >= 'A' && ch <= 'F') ch = (char)(ch + 'a' - 'A');
        if (ch != want[i]) return 0;
    }
    return hos_main_build_id[40] == '\0';
}
static uint64_t bgh_rd64(uint64_t a) {
    return a && hos_mem_region(a,8) ? G64(a) : 0;
}
static uint32_t bgh_rd32(uint64_t a) {
    return a && hos_mem_region(a,4) ? G32(a) : 0;
}
static int bgh_events(void) {
    const uint64_t em = bgh_rd64(bgh_rd64(0x84c9e090ULL));
    return !em || !hos_mem_region(em+104,8) || bgh_rd64(em+104) != 0;
}
extern int hos_oot_menu_open(void);
/* Renderer supplies physical buttons: L3,R3,up,down,left,right,cross,circle. */
void bgh_menu_tick(unsigned keys, int normal) {
    static unsigned old;
    const unsigned edge=keys & ~old;
    const int chord=(keys&3)==3 && (old&3)!=3;
    old=keys;
    if (!keys) BGH_SET(bgh_menu_release,0);
    if (normal) { if (BGH_GET(bgh_menu_open)) BGH_SET(bgh_menu_release,1); BGH_SET(bgh_menu_open,0); return; }
    if (chord) {
        if (BGH_GET(bgh_menu_open)) { BGH_SET(bgh_menu_open,0); BGH_SET(bgh_menu_release,1); }
        else if (bgh_ready_build() && BGH_GET(bgh_play_ns) && hos_now_ns()-BGH_GET(bgh_play_ns)<500000000LL) {
            BGH_SET(bgh_menu_open,1); hos_log("bawertL Zelda OoTR Cheat Menu V0.2.2");
        }
        return;
    }
    if (!BGH_GET(bgh_menu_open)) return;
    if (edge&128) { BGH_SET(bgh_menu_open,0); BGH_SET(bgh_menu_release,1); return; }
    int i=BGH_GET(bgh_menu_selected);
    if (edge&4) i=(i+6)%7;
    if (edge&8) i=(i+1)%7;
    BGH_SET(bgh_menu_selected,i);
    if (!(edge&(16|32|64))) return;
    if (i==1) {
        int v=bgh_menu_value(i);
        if (edge&64) v=v?0:BGH_GET(bgh_jump_mult);
        else { v+=edge&32?1:-1; if(v<0)v=0; if(v>5)v=5; }
        if (v) BGH_SET(bgh_jump_mult,v);
        BGH_SET(bgh_jump_on,v!=0);
    } else {
        int *flags[]={&bgh_rupee_on,0,&bgh_god_on,&bgh_magic_on,&bgh_fall_on,&bgh_dive_on,&bgh_depth_on};
        int *f=flags[i]; if(f) __atomic_store_n(f,!__atomic_load_n(f,__ATOMIC_RELAXED),__ATOMIC_RELAXED);
    }
}
/* Called on the connected controller's read, before gameplay button processing. */
uint64_t bgh_zelda_input(uint64_t buttons, int blocked) {
    const uint64_t rs=1ULL<<5, up=1ULL<<13, down=1ULL<<15;
    const int chord = (buttons & rs) && ((buttons & (up|down)) == up || (buttons & (up|down)) == down);
    if (!bgh_ready_build()) return buttons;
    if (__atomic_exchange_n(&bgh_input_lock,1,__ATOMIC_ACQUIRE)) return buttons;
    const int64_t t=__atomic_load_n(&bgh_play_ns,__ATOMIC_RELAXED), now=hos_now_ns();
    const int valid = chord && !bgh_menu_block() && !blocked && t && now>=t && now-t<250000000LL && !hos_oot_menu_open() && !bgh_events();
    if (chord && !bgh_combo_seen && valid) {
        int *flag=(buttons & up) ? &bgh_rupee_on : &bgh_jump_on;
        const int next=!__atomic_load_n(flag,__ATOMIC_RELAXED);
        __atomic_store_n(flag,next,__ATOMIC_RELAXED);
        hos_log("BGH cheats: %s %s", (buttons & up)?"rupees":"super jump",next?"ON":"OFF");
    }
    bgh_combo_seen=chord;
    __atomic_store_n(&bgh_input_lock,0,__ATOMIC_RELEASE);
    return chord && valid ? buttons & ~(rs|up|down) : buttons;
}
static int bgh_loading(Ctx *c, uint64_t gd) {
    A64Fn fn=a64_lookup(0x8022fd90ULL);
    if (!gd || !fn || c->x[31]<64) return 1;
    const uint64_t sp=(c->x[31]-64)&~15ULL;
    if (!hos_mem_region(sp,64)) return 1;
    const Ctx saved=*c;
    recomp_store64_sp(c,sp,1);
    c->x[31]=sp; c->x[0]=gd; c->x[1]=sp; c->x[2]=0xef2b60c2U;
    fn(c);
    const int loading= !(c->x[0]&1) || recomp_load8(c,sp)!=0;
    *c=saved;
    return loading;
}
static void bgh_refill(Ctx *c, uint64_t gd) {
    const uint64_t pm=bgh_rd64(0x84e98e28ULL);
    A64Fn cap=a64_lookup(0x80a876a0ULL), cur=a64_lookup(0x80a87c30ULL), set=a64_lookup(0x809d39e0ULL);
    if (!pm || !hos_mem_region(pm+0x3bc0,8) || !cap || !cur || !set) return;
    const Ctx saved=*c;
    c->x[0]=pm; cap(c); const int32_t max=(int32_t)c->x[0]; *c=saved;
    c->x[0]=pm; c->x[1]=0; cur(c); const int32_t value=(int32_t)c->x[0]; *c=saved;
    if (max<1 || max>9999 || value<0 || value>=max) return;
    c->x[0]=gd; c->x[1]=(uint32_t)max; c->x[2]=pm+0x3bc0; c->x[3]=0xc995bbb8U;
    set(c); *c=saved;
    hos_log("BGH cheats: wallet refill %d -> %d",value,max);
}
static uint64_t bgh_controller(uint64_t actor) {
    static const unsigned offsets[]={80,32,16,8};
    uint64_t p=bgh_rd64(actor+0x270);
    for (unsigned i=0;i<4 && p;i++) p=bgh_rd64(p+offsets[i]);
    const uint64_t vt=bgh_rd64(p);
    return vt==0x84c54f10ULL && bgh_rd64(vt+0xe8)==0x806d2530ULL ? p:0;
}
static int bgh_state(uint64_t a) {
    uint64_t p=bgh_rd64(a+0x270);
    if (p) p=bgh_rd64(p+0x188);
    if (p) p=bgh_rd64(p+0x1c0);
    if (!p) return 0;
    uint32_t id=bgh_rd32(p+0x28);
    if (id==0x11a) id=bgh_rd32(p+0x4c);
    return (int)id;
}
static void bgh_move(Ctx *c, uint64_t a, int64_t now) {
    uint64_t ctl=bgh_controller(a);
    float pos[3];
    if (!ctl || !hos_mem_region(a+796,12)) { bgh_prev_actor=0;  return; }
    memcpy(pos,GP(a+796),sizeof(pos));
    if (!isfinite(pos[0]) || !isfinite(pos[1]) || !isfinite(pos[2])) { bgh_prev_actor=0;  return; }
    const int same=bgh_prev_actor==a && bgh_prev_ctl==ctl && now>bgh_prev_ns && now-bgh_prev_ns<150000000LL;
    int change_pos=0;
    if (same) {
        const float dx=pos[0]-bgh_prev_pos[0], dy=pos[1]-bgh_prev_pos[1], dz=pos[2]-bgh_prev_pos[2];
        const int state=bgh_state(a);
        if (dx*dx+dy*dy+dz*dz<1.0f) {
            if (state==13 && BGH_GET(bgh_jump_on) && dy>0.005f) { pos[1]=bgh_prev_pos[1]+BGH_GET(bgh_jump_mult)*dy; change_pos=1; }
        }
    }
    if(change_pos && c->x[31]>=32) {
        const uint64_t sp=(c->x[31]-16)&~15ULL;
        A64Fn change=a64_lookup(0x806d2530ULL);
        if(change && hos_mem_region(sp,16)) {
            const Ctx saved=*c;
            for(unsigned i=0;i<3;i++){uint32_t bits; memcpy(&bits,&pos[i],4); recomp_store32_sp(c,sp+4*i,bits);}
            recomp_store32_sp(c,sp+12,0);
            c->x[31]=sp; c->x[0]=ctl; c->x[1]=sp; change(c); *c=saved;
        }
    }
    bgh_prev_actor=a; bgh_prev_ctl=ctl; bgh_prev_ns=now;
    memcpy(bgh_prev_pos,pos,sizeof(pos));
}
/* Only the verified fall request, on the identified player. */
int bgh_skip_fall(Ctx *c) {
    const uint64_t a=BGH_GET(bgh_live_actor), state=c->x[0], req=c->x[2];
    return BGH_GET(bgh_fall_on) && a && state && req &&
        c->x[30]==0x804a2a58ULL && bgh_rd64(state+8)==a && bgh_rd32(req+0x14)==4;
}
void bgh_heal(Ctx *c) {
    if(!BGH_GET(bgh_god_on))return;
    uint64_t h=c->x[0], a=BGH_GET(bgh_live_actor);
    if(!h || !a || bgh_rd64(h+24)!=a)return;
    uint64_t lp=bgh_rd64(h+0x1c10), mp=bgh_rd64(h+0x1c18);
    uint32_t cur=bgh_rd32(lp+8), max=bgh_rd32(mp+8);
    if(lp && mp && cur && max<=0x50 && cur<max && hos_mem_region(lp+8,4)) recomp_store32(c,lp+8,max);
}
static int bgh_data_get(Ctx *c,uint64_t gd,uint64_t ctx,uint32_t hash,int *out) {
    A64Fn fn=a64_lookup(0x8019b3b0ULL);
    if(!fn || c->x[31]<64)return 0;
    uint64_t sp=(c->x[31]-64)&~15ULL;
    if(!hos_mem_region(sp,64))return 0;
    const Ctx saved=*c;
    recomp_store64_sp(c,sp,0); c->x[31]=sp; c->x[0]=gd; c->x[1]=sp; c->x[2]=ctx; c->x[3]=hash; fn(c);
    int ok=(c->x[0]&1)!=0; *out=(int32_t)recomp_load32(c,sp); *c=saved; return ok;
}
static void bgh_magic(Ctx *c,uint64_t gd,uint64_t a) {
    const uint64_t pm=bgh_rd64(0x84e98e28ULL);
    A64Fn set=a64_lookup(0x809d39e0ULL), comp=a64_lookup(0x80964e50ULL), fill=a64_lookup(0x82ea0f80ULL);
    int max=0,cur=0;
    if(!pm || !hos_mem_region(pm+0x3bc0,8) || !set || !comp || !fill ||
       !bgh_data_get(c,gd,pm+0x3bc0,0x39e8a20dU,&max) || !bgh_data_get(c,gd,pm+0x3bc0,0xcbca2f4dU,&cur) || max<1 || max>0x1e0 || cur<0 || cur>max)return;
    const Ctx saved=*c;
    c->x[0]=a; comp(c); uint64_t m=c->x[0]; *c=saved;
    if(!m || bgh_rd64(m)!=0x84b6dfc0ULL || bgh_rd64(m+24)!=a || !hos_mem_region(m+0x1b90,48))return;
    int shown=(int32_t)bgh_rd32(m+0x1bbc), busy=(int32_t)bgh_rd32(m+0x1b90);
    if(shown>=0 && shown<max && busy<=0){c->x[0]=m; fill(c); *c=saved;}
    if(cur<max){c->x[0]=gd;c->x[1]=(uint32_t)max;c->x[2]=pm+0x3bc0;c->x[3]=0xcbca2f4dU;set(c);*c=saved;}
}
/* Experimental: only the identified player in a supported, active gameplay session.
 * These gates do not change positions, collision or persistent inventory. */
static int bgh_dive_player(uint64_t a) {
    const int64_t t=BGH_GET(bgh_play_ns), now=hos_now_ns();
    return a && a==BGH_GET(bgh_live_actor) && bgh_ready_build() && t && now>=t && now-t<500000000LL;
}
int bgh_dive_limits(uint64_t a, int needed) {
    if (!needed || !BGH_GET(bgh_dive_on) || !bgh_dive_player(a)) return 0;
    static int64_t last; const int64_t now=hos_now_ns();
    if (now-last>1000000000LL || now<last) { last=now; hos_log("BGH diving: timer or count limit bypass"); }
    return 1;
}
void bgh_dive_depth(Ctx *c, uint64_t a) {
    if (!BGH_GET(bgh_depth_on) || !bgh_dive_player(a)) return;
    float original; memcpy(&original,&c->vreg[0][0],4);
    if (isfinite(original) && original>0.f && original<20.f) {
        const uint32_t bits=0x41a00000U; /* 20.0: bounded, not unlimited */
        memset(c->vreg[0],0,sizeof c->vreg[0]); memcpy(&c->vreg[0][0],&bits,4);
        hos_log("BGH diving: depth %.2f -> 20",(double)original);
    }
}
/* The original player-update hook already exists in the supplied generated PS5 game. */
static void bgh_zelda_step(Ctx *c,uint64_t a) {
    if (recomp_load64(c,a)!=0x84b45e18ULL || !bgh_ready_build()) return;
    const uint64_t components=bgh_rd64(a+624), movement=components?bgh_rd64(components+800):0;
    if (movement<HOS_HEAP_BASE+0x1d50 || bgh_rd64(movement+24)!=a) return;
    const uint64_t actor=movement-0x1d50;
    if (bgh_rd64(actor)!=0x84b6c460ULL) return;
    const uint64_t res=bgh_rd64(actor+16);
    if (!res || !hos_mem_region(res+88,7) || memcmp(GP(res+88),"Player",7)) return;
    if (__atomic_exchange_n(&bgh_update_lock,1,__ATOMIC_ACQUIRE)) return;
    const int64_t now=hos_now_ns();
    const uint64_t gd=bgh_rd64(bgh_rd64(0x84c9e180ULL));
    BGH_SET(bgh_live_actor,a);
    const int jump=BGH_GET(bgh_jump_on), rupees=BGH_GET(bgh_rupee_on);
    const int move=jump, magic=BGH_GET(bgh_magic_on);
    if (!gd || bgh_events() || hos_oot_menu_open() || ((move||rupees||magic) && bgh_loading(c,gd))) {
        __atomic_store_n(&bgh_play_ns,0,__ATOMIC_RELAXED); bgh_prev_actor=0; 
    } else {
        __atomic_store_n(&bgh_play_ns,now,__ATOMIC_RELAXED);
        if(!bgh_menu_visible()) {
            if ((rupees||magic) && (now-bgh_rupee_ns>=250000000LL || now<bgh_rupee_ns)) {
                bgh_rupee_ns=now; if(rupees)bgh_refill(c,gd); if(magic)bgh_magic(c,gd,a);
            }
            if(move)bgh_move(c,a,now); else {bgh_prev_actor=0;}
        } else {bgh_prev_actor=0;}
    }
    __atomic_store_n(&bgh_update_lock,0,__ATOMIC_RELEASE);
}
#endif
