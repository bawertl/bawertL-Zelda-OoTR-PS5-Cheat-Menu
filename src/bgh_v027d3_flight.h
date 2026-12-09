/* SPDX-License-Identifier: GPL-3.0-only */
/* Adapted from Longshot Oberon v3.0.0 host/hos_main.c flight, GPL-3.0.
 * Uses game's validated controller-position call, not raw collision flags.
 * Wall crossing is experimental; native collision behavior not yet tested. */
static uint64_t bgh28_fly_actor;
static int bgh29_fly_last_mode;
static int64_t bgh28_fly_last;
static float bgh28_fly_target[3];
static float bgh28_float(uint64_t addr){uint32_t bits=bgh_rd32(addr);float f;memcpy(&f,&bits,4);return f;}
static void bgh28_fly_reset(void){bgh28_fly_actor=0;bgh28_fly_last=0;bgh29_fly_last_mode=0;}
static void bgh28_fly_step(Ctx *c,uint64_t a,int64_t now){
    const int mode=BGH_GET(bgh28_fly);
    if(mode!=bgh29_fly_last_mode){bgh28_fly_reset();bgh29_fly_last_mode=mode;}
    uint64_t ctl=bgh_controller(a);
    if(!ctl||!hos_mem_region(a+796,12)||c->x[31]<32){bgh28_fly_reset();return;}
    A64Fn change=a64_lookup(0x806d2530ULL);const uint64_t sp=(c->x[31]-16)&~15ULL;
    if(!change||!hos_mem_region(sp,16)){bgh28_fly_reset();return;}
    float pos[3];memcpy(pos,GP(a+796),sizeof pos);
    float dist=0;for(int i=0;i<3;i++){if(!isfinite(pos[i])){bgh28_fly_reset();return;}float d=pos[i]-bgh28_fly_target[i];if(mode!=2||i!=1)dist+=d*d;}
    const int64_t elapsed=now-bgh28_fly_last;
    if(a!=bgh28_fly_actor||elapsed<=0||elapsed>250000000LL||dist>4.f){memcpy(bgh28_fly_target,pos,sizeof pos);bgh28_fly_actor=a;bgh28_fly_last=now;return;}
    bgh28_fly_last=now;float dt=fminf((float)elapsed*1e-9f,0.05f);
    uint64_t axes=BGH_GET(bgh28_fly_axes);int64_t t=BGH_GET(bgh28_fly_input_ns);if(!t||now<t||now-t>250000000LL)axes=0;
    float right=(int16_t)axes/32767.f,forward=(int16_t)(axes>>16)/32767.f,up=(int16_t)(axes>>32);
    if(fabsf(right)<0.12f)right=0;if(fabsf(forward)<0.12f)forward=0;
    if(mode==2){up=0;bgh28_fly_target[1]=pos[1];if(right==0&&forward==0){memcpy(bgh28_fly_target,pos,sizeof pos);return;}}
    uint64_t mgr=bgh_rd64(bgh_rd64(0x84ca6bc0ULL));uint64_t cams=mgr&&bgh_rd32(mgr+32)?bgh_rd64(mgr+40):0;
    uint64_t cam=bgh_rd64(cams),view=bgh_rd64(cam?cam+120:0);
    float rx=1.f,rz=0.f;
    if(view&&bgh_rd64(view)==0x84c18a88ULL){float vx=bgh28_float(view+8),vz=bgh28_float(view+16),len=hypotf(vx,vz);if(isfinite(len)&&len>0.01f){rx=vx/len;rz=vz/len;}}
    float v[3]={rx*right+rz*forward,up,rz*right-rx*forward};float speed=4.f/fmaxf(1.f,sqrtf(v[0]*v[0]+v[1]*v[1]+v[2]*v[2]));
    for(int i=0;i<3;i++)bgh28_fly_target[i]+=v[i]*speed*dt;
    const Ctx saved=*c;for(int i=0;i<3;i++){uint32_t bits;memcpy(&bits,&bgh28_fly_target[i],4);recomp_store32_sp(c,sp+4*i,bits);}recomp_store32_sp(c,sp+12,0);
    c->x[31]=sp;c->x[0]=ctl;c->x[1]=sp;change(c);*c=saved;
}
