/* SPDX-License-Identifier: GPL-3.0-only
 * Host-only simulation; fake headers are not the PS5 ABI and are never used
 * in the payload build. Tests control flow and bounds, not PS5 compatibility.
 */
#ifdef TEST_EMBEDDED
#define BGH_EMBEDDED_PROBE 1
#define mkstemp fake_mkstemp
#else
#define main probe_main
#endif
#define clock_gettime fake_clock
#define nanosleep fake_nanosleep
#include "../main.c"
#undef main
#undef mkstemp
#undef clock_gettime
#undef nanosleep
#include <assert.h>
static unsigned ticks, notices, map_calls, path_calls;
static int scenario, map_failure, source_fd=-1;
static unsigned guest_copy_calls,guest_copy_mode;
#ifdef TEST_EMBEDDED
#include "refill_fixture.h"
static struct fixture refill_fixture;
static int mock_write_errno;
static unsigned mock_write_calls, post_error_reads;
#endif
int mdbg_copyout(pid_t pid,intptr_t addr,void *buf,size_t len){
    assert(pid==1234);
#ifdef TEST_EMBEDDED
    if(guest_copy_mode==4){guest_copy_calls++;if(mock_write_calls)post_error_reads++;return read_mem(&refill_fixture,(uint64_t)addr,buf,len);}
    if(guest_copy_mode==3){assert((uint64_t)addr==BGH_HOST_BASE+BGH_MAIN&&len==8);guest_copy_calls++;memset(buf,0,len);return 0;}
#endif
    assert((uint64_t)addr==BGH_HOST_BASE+BGH_GAMEDATA_SLOT&&len==8);
    guest_copy_calls++;
    if(guest_copy_mode==1)return -1;
    if(guest_copy_mode==2&&guest_copy_calls==2)scenario=1;
    memset(buf,0,len);return 0;
}
int mdbg_copyin(pid_t pid,const void *buf,intptr_t addr,size_t len){
#ifdef TEST_EMBEDDED
    if(guest_copy_mode==4){assert(pid==1234);mock_write_calls++;int rc=write_mem(&refill_fixture,(uint64_t)addr,buf,len);if(mock_write_errno){errno=mock_write_errno;return -1;}return rc;}
#endif
    (void)pid;(void)buf;(void)addr;(void)len;assert(!"unexpected write");return -1;
}
#ifdef TEST_EMBEDDED
static int watch_dst=-1, hide_target=0;
#endif
int fake_clock(clockid_t id,struct timespec *t){(void)id;t->tv_sec=ticks/20;t->tv_nsec=(ticks%20)*50000000L;return 0;}
static void send_event(unsigned mode){
    struct sockaddr_in d={0};d.sin_family=AF_INET;d.sin_addr.s_addr=htonl(INADDR_LOOPBACK);d.sin_port=htons(BGH_BRIDGE_PORT);
    unsigned char event[BGH_EVENT_SIZE];bgh_event_encode(event,mode==1?0:(uint64_t)ticks*50);
    if(mode==2)event[0]^=1;
    assert(sendto(source_fd,event,sizeof event,0,(struct sockaddr *)&d,sizeof d)==sizeof event);
}
int fake_nanosleep(const struct timespec *a,struct timespec *b){(void)a;(void)b;ticks++;if(ticks==80)send_event(1);if(ticks==81)send_event(2);if(ticks==82&&scenario!=2)send_event(0);if(ticks==120&&scenario!=2)send_event(0);return 0;}
int sceKernelGetAppInfo(pid_t pid,app_info_t *info){if(pid==1234||pid==1235){memcpy(info->title_id,"93339",6);info->app_id=42;}return 0;}
int sceKernelSendNotificationRequest(int a,void *b,size_t c,int d){(void)a;(void)b;(void)c;(void)d;notices++;return 0;}
int sysctl(const int *m,unsigned int len,void *out,size_t *n,const void *in,size_t il){
    (void)len;(void)in;(void)il;
    if(m[2]==KERN_PROC_PATHNAME){assert(m[3]==1234||m[3]==1235);path_calls++;errno=ENOENT;return -1;}
    if(m[2]==KERN_PROC_VMMAP){
        assert(m[3]==1234);
        struct kinfo_vmentry v[20]={0};
        for(unsigned j=0;j<20;j++)v[j]=(struct kinfo_vmentry){.kve_structsize=sizeof v[j],.kve_start=0x1000+j*0x10000,.kve_end=0x1000+j*0x10000+(j+1)*0x100,.kve_protection=3};
        v[19].kve_start=BGH_HOST_BASE;v[19].kve_end=BGH_GUEST_DATA+8;
#ifdef TEST_EMBEDDED
        if(guest_copy_mode==4){v[18].kve_start=maps[0].start;v[18].kve_end=maps[0].end;v[18].kve_protection=1;v[19].kve_start=maps[1].start;v[19].kve_end=maps[1].end;v[19].kve_protection=3;v[19].kve_type=4;}
#endif
        if(!out){*n=sizeof v;return 0;}
        map_calls++;assert(*n>=sizeof v+sizeof v/2);
        if(map_failure==1&&map_calls==1){errno=ENOMEM;return -1;}
        if(map_failure==2){errno=ENOMEM;return -1;}
        if(map_failure==3){v[1].kve_structsize=0;}
        memcpy(out,v,sizeof v);*n=sizeof v;return 0;
    }
    struct kinfo_proc records[3]={0};size_t count=ticks<20?1:3;
#ifdef TEST_EMBEDDED
    if(hide_target)count=1;
#endif
    records[0].ki_structsize=sizeof records[0];records[0].ki_pid=123;strcpy(records[0].ki_comm,"eboot.bin");
    records[1]=records[0];records[1].ki_pid=1234;records[1].ki_start.tv_sec=1;records[2]=records[1];if(scenario==1)records[2].ki_pid=1235;
    size_t bytes=count*sizeof records[0];if(!out){*n=bytes;return 0;}assert(*n>=bytes);memcpy(out,records,bytes);*n=bytes;return 0;
}
#ifdef TEST_EMBEDDED
/* Never create a host /data file. Use the actual integrated API, with the
 * same fake clock/process fixtures as the standalone diagnostic tests. */
int fake_mkstemp(char *path){(void)path;errno=EACCES;return -1;}
static int observe(void){
    worker_started=0;
    if(watch_fd>=0)close(watch_fd);
    watch_fd=-1;free(watch_list);watch_list=NULL;watch_started=0;watch_session=0;watch_last=0;hide_target=0;
    bgh_probe_tick(); /* before start: no-op */
    assert(ticks==0);
    /* Occupied watchdog port: refuse before startup, no observer or log. */
    int blocker=socket(AF_INET,SOCK_DGRAM,0);assert(blocker>=0);
    struct sockaddr_in guard={0};guard.sin_family=AF_INET;guard.sin_port=htons(BGH_STATUS_SOURCE_PORT);guard.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
    assert(bind(blocker,(struct sockaddr*)&guard,sizeof guard)==0);
    assert(!bgh_probe_claim());bgh_probe_start();assert(!worker_started&&watch_fd<0&&logfile==NULL);
    close(blocker);
    assert(bgh_probe_claim());int claimed=watch_fd;assert(bgh_probe_claim()&&watch_fd==claimed);
    bgh_probe_start();assert(watch_fd==claimed);
    blocker=socket(AF_INET,SOCK_DGRAM,0);assert(blocker>=0);assert(bind(blocker,(struct sockaddr*)&guard,sizeof guard)<0&&errno==EADDRINUSE);close(blocker);
    struct observed *initial=embedded.prev;
    bgh_probe_start(); /* idempotent */
    assert(embedded.prev==initial);
    while(!embedded.finished){
        unsigned before=ticks;
        bgh_probe_tick();
        assert(ticks==before); /* tick never sleeps or loops the owner */
        if(!embedded.finished)fake_nanosleep(NULL,NULL);
    }
    assert(embedded.pad.fd==-1&&embedded.prev==NULL&&embedded.curr==NULL&&logfile==NULL);
    assert(watch_fd==claimed);
    blocker=socket(AF_INET,SOCK_DGRAM,0);assert(blocker>=0);assert(bind(blocker,(struct sockaddr*)&guard,sizeof guard)<0&&errno==EADDRINUSE);close(blocker);
    unsigned scans=embedded.scans;
    bgh_probe_tick();bgh_probe_start();assert(embedded.scans==scans&&embedded.finished);
    if(scenario==0){
        assert(watch_session!=0);uint64_t old=watch_session;
        watch_dst=socket(AF_INET,SOCK_DGRAM,0);assert(watch_dst>=0);struct sockaddr_in a={0};a.sin_family=AF_INET;a.sin_port=htons(BGH_STATUS_PORT);a.sin_addr.s_addr=htonl(INADDR_LOOPBACK);assert(bind(watch_dst,(struct sockaddr*)&a,sizeof a)==0);
        ticks+=20;hide_target=1;bgh_probe_tick();assert(watch_session==0&&embedded.scans==scans);
        unsigned char packet[BGH_STATUS_SIZE];struct bgh_status status={0};assert(recv(watch_dst,packet,sizeof packet,MSG_DONTWAIT)==sizeof packet);assert(bgh_status_accept(&status,packet,sizeof packet,(uint64_t)ticks*50));assert(!bgh_status_live(&status,(uint64_t)ticks*50));
        ticks+=20;hide_target=0;bgh_probe_tick();assert(watch_session!=0&&watch_session!=old&&embedded.scans==scans);assert(recv(watch_dst,packet,sizeof packet,MSG_DONTWAIT)==sizeof packet);assert(bgh_status_accept(&status,packet,sizeof packet,(uint64_t)ticks*50));assert(bgh_status_live(&status,(uint64_t)ticks*50)==watch_session);
        close(watch_dst);ticks-=40;
    }
    return embedded.result;
}
#endif
static void reset(void){ticks=notices=map_calls=path_calls=guest_copy_calls=0;game_read_disabled=0;game_samples=0;guest_copy_mode=0;}
int main(void){
    source_fd=socket(AF_INET,SOCK_DGRAM,0);assert(source_fd>=0);
    struct sockaddr_in source={0};source.sin_family=AF_INET;source.sin_addr.s_addr=htonl(INADDR_LOOPBACK);source.sin_port=htons(BGH_OVERLAY_PORT);
    assert(bind(source_fd,(struct sockaddr *)&source,sizeof source)==0);
    map_failure=1;
    assert(observe()==0);assert(ticks==2400);assert(notices==2);assert(map_calls==5);assert(path_calls>0);assert(guest_copy_calls==8);
    scenario=1;reset();map_failure=0;assert(observe()==0);assert(notices==0&&map_calls==0&&guest_copy_calls==0);
    scenario=2;reset();assert(observe()==0);assert(notices==1&&map_calls==4&&guest_copy_calls==8);
    reset();map_failure=2;probe_maps(1234,0,NULL);assert(map_calls==3);
    reset();map_failure=3;probe_maps(1234,0,NULL);assert(map_calls==1);
    /* The cooperative owner may have irregular iterations, including a long
     * pause. It must not catch up with a burst of scans or restart the observer. */
    reset();scenario=0;map_failure=0;
    struct probe_observer delayed;
    assert(observe_init(&delayed)==0);
    observe_step(&delayed);assert(delayed.scans==1);
    ticks=10;observe_step(&delayed);assert(delayed.scans==1);
    ticks=200;observe_step(&delayed);assert(delayed.scans==2);
    observe_step(&delayed);assert(delayed.scans==2);
    ticks=2400;observe_step(&delayed);assert(delayed.finished&&delayed.scans==2&&delayed.pad.fd==-1);
    observe_step(&delayed);assert(delayed.scans==2);
    /* The real observer revalidates the target around a read, refuses
     * ambiguous targets and stops all SDK reads after a backend error. */
    reset();ticks=40;scenario=1;
    const struct observed expected={.pid=1234,.start_sec=1,.app_id=42};
    const struct vm_region map={.start=BGH_HOST_BASE,.end=BGH_GUEST_DATA+8,.prot=3};
    probe_game(&expected,&map,1,2);assert(guest_copy_calls==0&&game_samples==0);
    scenario=0;guest_copy_mode=1;
    probe_game(&expected,&map,1,2);assert(guest_copy_calls==1&&game_read_disabled&&game_samples==1);
    probe_game(&expected,&map,1,2);assert(guest_copy_calls==1);
    reset();ticks=40;scenario=0;guest_copy_mode=2;
    probe_game(&expected,&map,1,2);assert(guest_copy_calls==2&&scenario==1&&game_samples==1);
    probe_game(&expected,&map,1,2);assert(guest_copy_calls==2);
    reset();ticks=40;scenario=0;
    for(unsigned i=0;i<BGH_GAME_SAMPLE_CAP+2;i++)probe_game(&expected,&map,1,2);
    assert(game_samples==BGH_GAME_SAMPLE_CAP&&guest_copy_calls==BGH_GAME_SAMPLE_CAP*2);
#ifdef TEST_EMBEDDED
    /* Real post-observation request path. Synthetic main header mismatches:
     * request is delivered but does not permit any write. Test toggle, expiry,
     * target-session change, and rejection of an unexpected source endpoint. */
    reset();scenario=0;map_failure=0;write_disabled=0;clear_actions();
    ticks=4000;watch_started=0;watch_session=0;action_session=0;
    watch_tick();assert(watch_session);action_tick();
    struct sockaddr_in d={0};d.sin_family=AF_INET;d.sin_addr.s_addr=htonl(INADDR_LOOPBACK);d.sin_port=htons(BGH_STATUS_SOURCE_PORT);
    unsigned char command[BGH_ACTION_SIZE];uint64_t ms=(uint64_t)ticks*50;
    bgh_action_encode(command,ms,watch_session,BGH_MAGIC);
    int badsrc=socket(AF_INET,SOCK_DGRAM,0);assert(badsrc>=0);assert(sendto(badsrc,command,sizeof command,0,(struct sockaddr*)&d,sizeof d)==sizeof command);close(badsrc);
    action_tick();assert(!active_until[BGH_MAGIC]&&!guest_copy_calls);
    guest_copy_mode=3;assert(sendto(source_fd,command,sizeof command,0,(struct sockaddr*)&d,sizeof d)==sizeof command);
    action_tick();assert(!active_until[BGH_MAGIC]&&guest_copy_calls==2&&!write_disabled);
    ticks++;ms=(uint64_t)ticks*50;bgh_action_encode(command,ms,watch_session,BGH_HEALTH);
    assert(sendto(source_fd,command,sizeof command,0,(struct sockaddr*)&d,sizeof d)==sizeof command);action_tick();assert(active_until[BGH_HEALTH]);
    ticks++;ms=(uint64_t)ticks*50;bgh_action_encode(command,ms,watch_session,BGH_HEALTH);
    assert(sendto(source_fd,command,sizeof command,0,(struct sockaddr*)&d,sizeof d)==sizeof command);action_tick();assert(!active_until[BGH_HEALTH]);
    active_until[BGH_BOMBS]=ms;refill_last=0;action_tick();assert(!active_until[BGH_BOMBS]);
    active_until[BGH_MAGIC]=ms+10000;hide_target=1;ticks+=20;watch_tick();action_tick();assert(!watch_session&&!active_until[BGH_MAGIC]);hide_target=0;
    puts("Post-observation local request, rejected endpoint/profile, user OFF, expiry and target-session cancellation passed");
    /* Real embedded request -> resolver -> commit -> SDK wrapper -> readback.
     * The SDK itself is mocked; no real target is accessed on the host. */
    ticks+=20;watch_tick();action_tick();assert(watch_session);
    guest_copy_mode=4;init(&refill_fixture);mock_write_calls=post_error_reads=0;mock_write_errno=0;write_disabled=game_read_disabled=0;
    pid_t test_pid=1234;unsigned char test_buf[8]={0};
    assert(game_copyin(&test_pid,BGH_HOST_BASE+CUR+8,test_buf,2)==-1&&!write_diag.sdk_called&&!strcmp(write_diag.guard,"invalid_width"));
    game_read_disabled=1;assert(game_copyin(&test_pid,BGH_HOST_BASE+CUR+8,test_buf,4)==-1&&!write_diag.sdk_called&&!strcmp(write_diag.guard,"read_disabled"));game_read_disabled=0;
    assert(!mock_write_calls);
    struct bgh_read_context fixture_context=ctx(&refill_fixture);struct bgh_refill_plan fixture_plan;
    assert(!bgh_resolve_refill(&fixture_context,BGH_MAGIC,&fixture_plan));
    for(int mode=0;mode<5;mode++){
        init(&refill_fixture);clear_actions();write_disabled=game_read_disabled=0;mock_write_calls=post_error_reads=0;
        /* success, EPERM, EFAULT, SDK success/no copy, SDK success/partial copy */
        refill_fixture.mode=mode==0?0:mode<=2?1:mode==3?2:3;
        mock_write_errno=mode==1?EPERM:mode==2?EFAULT:0;
        unsigned id=mode<3?BGH_MAGIC:BGH_BOMBS;
        ticks+=20;ms=(uint64_t)ticks*50;bgh_action_encode(command,ms,watch_session,id);
        assert(sendto(source_fd,command,sizeof command,0,(struct sockaddr*)&d,sizeof d)==sizeof command);action_tick();
        assert(mock_write_calls==1&&write_diag.sdk_called==1&&!strcmp(write_diag.guard,"none")&&write_diag.saved_errno==mock_write_errno);
        assert(post_error_reads==2); /* double readback or one bounded post-error double read */
        if(mode==0){assert(!write_disabled&&active_until[id]&&bgh_read_le(refill_fixture.mem+PLAYER-H+0x1bbc,4)==240);}
        else{assert(write_disabled&&!active_until[id]);if(mode<=2)assert(write_diag.sdk_rc==-1&&bgh_read_le(refill_fixture.mem+PLAYER-H+0x1bbc,4)==100);else assert(write_diag.sdk_rc==0);}
        ticks++;ms=(uint64_t)ticks*50;bgh_action_encode(command,ms,watch_session,mode==0?id:BGH_HEALTH);
        assert(sendto(source_fd,command,sizeof command,0,(struct sockaddr*)&d,sizeof d)==sizeof command);action_tick();assert(!active_until[id]&&!active_until[BGH_HEALTH]&&mock_write_calls==1);
    }
    puts("Embedded write path: guard, success/OFF, EPERM, EFAULT, no-copy, partial-copy, global stop passed");
#endif
    close(source_fd);
    puts("Mock scenarios passed: unique target, valid local event, ambiguity, VM retry/malformed record"
#ifdef TEST_EMBEDDED
    ", post-observation request, rejection, OFF, expiry, target cancellation"
#endif
    );return 0;
}
