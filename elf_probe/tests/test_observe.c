/* SPDX-License-Identifier: GPL-3.0-only
 * Host-only simulation; fake headers are not the PS5 ABI and are never used
 * in the payload build. Tests control flow and bounds, not PS5 compatibility.
 */
#define main probe_main
#define clock_gettime fake_clock
#define nanosleep fake_nanosleep
#include "../main.c"
#undef main
#undef clock_gettime
#undef nanosleep
#include <assert.h>
static unsigned ticks, notices, map_calls, pad_calls, opens, closes, path_calls, user_calls;
static int scenario, map_failure;
int fake_clock(clockid_t id,struct timespec *t){(void)id;t->tv_sec=ticks/20;t->tv_nsec=(ticks%20)*50000000L;return 0;}
int fake_nanosleep(const struct timespec *a,struct timespec *b){(void)a;(void)b;ticks++;return 0;}
int sceKernelGetAppInfo(pid_t pid,app_info_t *info){if(pid==1234||pid==1235){memcpy(info->title_id,"93339",6);info->app_id=42;}return 0;}
int sceUserServiceInitialize(void *p){(void)p;return 0;}
int32_t sceUserServiceGetForegroundUser(int32_t *p){user_calls++;*p=scenario==2?-1:1;return 0;}
int32_t sceUserServiceGetInitialUser(int32_t *p){*p=2;return 0;}
int32_t scePadInit(void){return 0;}
int32_t scePadGetHandle(int32_t u,int32_t t,int32_t i){(void)t;(void)i;assert(u==(scenario==2?2:1));return -1;}
int32_t scePadOpen(int32_t u,int32_t t,int32_t i,const void *p){(void)u;(void)t;(void)i;(void)p;opens++;return scenario==2?-1:12;}
int32_t scePadClose(int32_t h){assert(h==12);closes++;return 0;}
int32_t scePadReadState(int32_t h,void *d){assert(h==12);struct pad_buffer *p=d;pad_calls++;p->connected=1;p->buttons=(ticks>=80&&ticks<=140)?0x24:0;return 0;}
int sceKernelSendNotificationRequest(int a,void *b,size_t c,int d){(void)a;(void)b;(void)c;(void)d;notices++;return 0;}
int sysctl(const int *m,unsigned int len,void *out,size_t *n,const void *in,size_t il){
    (void)len;(void)in;(void)il;
    if(m[2]==KERN_PROC_PATHNAME){assert(m[3]==1234||m[3]==1235);path_calls++;errno=ENOENT;return -1;}
    if(m[2]==KERN_PROC_VMMAP){
        assert(m[3]==1234);
        struct kinfo_vmentry v[20]={0};
        for(unsigned j=0;j<20;j++)v[j]=(struct kinfo_vmentry){.kve_structsize=sizeof v[j],.kve_start=0x1000+j*0x10000,.kve_end=0x1000+j*0x10000+(j+1)*0x100,.kve_protection=3};
        v[19].kve_start=BGH_HOST_BASE;v[19].kve_end=BGH_GUEST_DATA+1;
        if(!out){*n=sizeof v;return 0;}
        map_calls++;assert(*n>=sizeof v+sizeof v/2);
        if(map_failure==1&&map_calls==1){errno=ENOMEM;return -1;}
        if(map_failure==2){errno=ENOMEM;return -1;}
        if(map_failure==3){v[1].kve_structsize=0;}
        memcpy(out,v,sizeof v);*n=sizeof v;return 0;
    }
    struct kinfo_proc records[3]={0};size_t count=ticks<20?1:3;
    records[0].ki_structsize=sizeof records[0];records[0].ki_pid=123;strcpy(records[0].ki_comm,"eboot.bin");
    records[1]=records[0];records[1].ki_pid=1234;records[1].ki_start.tv_sec=1;records[2]=records[1];if(scenario==1)records[2].ki_pid=1235;
    size_t bytes=count*sizeof records[0];if(!out){*n=bytes;return 0;}assert(*n>=bytes);memcpy(out,records,bytes);*n=bytes;return 0;
}
static void reset(void){ticks=notices=map_calls=pad_calls=opens=closes=path_calls=user_calls=0;}
int main(void){
    map_failure=1;
    assert(observe()==0);assert(ticks==2400);assert(notices==2);assert(map_calls==5);assert(pad_calls>0);assert(opens==1);assert(closes==1);assert(path_calls>0);
    scenario=1;reset();map_failure=0;assert(observe()==0);assert(notices==0&&map_calls==0&&pad_calls==0&&opens==0);
    scenario=2;reset();assert(observe()==0);assert(notices==1&&map_calls==4&&pad_calls==0&&opens==3&&closes==0&&user_calls==3);
    reset();map_failure=2;probe_maps(1234,0);assert(map_calls==3);
    reset();map_failure=3;probe_maps(1234,0);assert(map_calls==1);
    puts("Mock scenarios passed: unique target/ENOMEM recovery, ambiguity, denied pad/fallback, retry exhaustion, malformed VM record");return 0;
}
