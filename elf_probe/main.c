/* SPDX-License-Identifier: GPL-3.0-only
 * Targeted diagnostic and three fixed, experimental refill operations.
 * PS5 process enumeration/API declaration adapted from ps5-payload-dev/sdk
 * v0.42 samples/ps/main.c, Copyright (C) 2023 John Törnblom, GPL-3.0-or-later.
 */
#include <sys/types.h>
#include <sys/proc.h>
#include <sys/user.h>
#include <sys/sysctl.h>
#include <sys/stat.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <inttypes.h>
#include <stdarg.h>
#include <unistd.h>
#include <time.h>
#include <stddef.h>
#include "probe_core.h"
#include "game_read_probe.h"
#ifdef BGH_EMBEDDED_PROBE
#include "game_write_probe.h"
#endif
#include <ps5/mdbg.h>
#include "pad_bridge.h"
#include "probe_worker.h"
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <fcntl.h>

typedef struct app_info {
    uint32_t app_id;
    uint64_t unknown1;
    uint32_t app_type;
    char title_id[10];
    char unknown2[0x3c];
} app_info_t;
int sceKernelGetAppInfo(pid_t pid, app_info_t *info);
static FILE *logfile;
static void report(const char *fmt,...) {
    va_list ap, cp;
    va_start(ap,fmt); va_copy(cp,ap);
    vprintf(fmt,ap); fflush(stdout);
    if(logfile) { vfprintf(logfile,fmt,cp); fflush(logfile); }
    va_end(cp); va_end(ap);
}
/* Process enumeration. Every PID/start-time pair is a single observation,
 * irrespective of how many names or criteria match. No target is activated. */
#define MAX_PROCS 4096u
#define PATH_CAP 1024u
#define WINDOW_SECONDS 120u
struct observed {
    pid_t pid, ppid;
    int64_t start_sec, start_usec;
    uint32_t app_id, app_type;
    int app_rc, path_errno;
    unsigned flags;
    char title[11], cmd[sizeof(((struct kinfo_proc *)0)->ki_comm)+1], path[PATH_CAP];
};
static int same_identity(const struct observed *a,const struct observed *b){
    return a->pid==b->pid && a->start_sec==b->start_sec && a->start_usec==b->start_usec;
}
static const struct observed *lookup(const struct observed *list,size_t n,const struct observed *item){
    for(size_t i=0;i<n;i++)if(same_identity(&list[i],item))return &list[i];
    return NULL;
}
/* Escape control characters to keep each record on one log line. */
static void clean_text(char *s){for(;*s;s++)if((unsigned char)*s<32 || (unsigned char)*s==127)*s='?';}
static void process_path(struct observed *o){
    int mib[4]={CTL_KERN,KERN_PROC,KERN_PROC_PATHNAME,o->pid};
    size_t n=sizeof o->path;
    if(sysctl(mib,4,o->path,&n,NULL,0)!=0){o->path_errno=errno;o->path[0]=0;return;}
    if(n==0||n>sizeof o->path||!memchr(o->path,0,n)){o->path_errno=EINVAL;o->path[0]=0;return;}
}
static int snapshot(struct observed *list,size_t *count,int verbose){
    int mib[4]={CTL_KERN,KERN_PROC,KERN_PROC_PROC,0};
    *count=0;
    for(int attempt=0;attempt<3;attempt++){
        size_t n=0;
        if(sysctl(mib,4,NULL,&n,NULL,0)!=0){report("process size query failed errno=%d\n",errno);return -1;}
        if(!n||n>64u*1024u*1024u){report("process size invalid\n");return -1;}
        unsigned char *buf=malloc(n);if(!buf)return -1;
        size_t used=n;
        if(sysctl(mib,4,buf,&used,NULL,0)!=0){int e=errno;free(buf);if(e==ENOMEM)continue;report("process query failed errno=%d\n",e);return -1;}
        if(used>n){free(buf);return -1;}
        size_t pos=0;
        while(pos<used){
            struct kinfo_proc ki;
            if(used-pos<sizeof ki){free(buf);return -1;}
            memcpy(&ki,buf+pos,sizeof ki);
            if(!record_ok(used-pos,(size_t)ki.ki_structsize,sizeof ki)){free(buf);return -1;}
            pos+=(size_t)ki.ki_structsize;
            if(ki.ki_pid<=0)continue;
            struct observed o={0};
            o.pid=ki.ki_pid;o.ppid=ki.ki_ppid;o.start_sec=ki.ki_start.tv_sec;o.start_usec=ki.ki_start.tv_usec;
            memcpy(o.cmd,ki.ki_comm,sizeof ki.ki_comm);
            if(lookup(list,*count,&o))continue;
            if(*count>=MAX_PROCS){free(buf);report("process count limit exceeded\n");return -1;}
            app_info_t info;memset(&info,0,sizeof info);
            o.app_rc=sceKernelGetAppInfo(o.pid,&info);
            if(o.app_rc==0){o.app_id=info.app_id;o.app_type=info.app_type;memcpy(o.title,info.title_id,sizeof info.title_id);}
            /* The previous path API returned ENOENT for every process.
             * Keep the optional check for exact metadata candidates only. */
            o.path_errno=-1; /* not queried */
            if(verbose&&o.pid!=getpid()&&target_candidate(o.title,o.cmd,o.app_rc,o.app_id)){
                o.path_errno=0;process_path(&o);
            }
            o.flags=o.pid==getpid()?0:match_flags(o.title,o.cmd,o.path);
            clean_text(o.title);clean_text(o.cmd);clean_text(o.path);
            list[(*count)++]=o;
        }
        free(buf);return 0;
    }
    report("Process list changed repeatedly\n");return -1;
}
static int changed(const struct observed *a,const struct observed *b){
    return a->ppid!=b->ppid||a->app_id!=b->app_id||a->app_type!=b->app_type||a->app_rc!=b->app_rc||a->path_errno!=b->path_errno||a->flags!=b->flags||strcmp(a->title,b->title)||strcmp(a->cmd,b->cmd)||strcmp(a->path,b->path);
}
static void log_proc(const char *event,unsigned elapsed,const struct observed *o){
    report("%s t=%us pid=%d ppid=%d start=%" PRId64 ".%06" PRId64 " cmd=\"%s\" title=\"%s\" app=%" PRIu32 " type=%" PRIu32 " app_rc=%d path=\"%s\" path_errno=%d flags=0x%x%s\n",event,elapsed,(int)o->pid,(int)o->ppid,o->start_sec,o->start_usec,o->cmd,o->title,o->app_id,o->app_type,o->app_rc,o->path,o->path_errno,o->flags,o->pid==getpid()?" SELF":strong_match(o->flags)?" STRONG_CLUE":"");
}
/* Local diagnostic bridge. Never opens a native pad handle in the external ELF. */
int sceKernelSendNotificationRequest(int,void *,size_t,int);
static int mono_ms(uint64_t *ms);
struct pad_probe { int fd; unsigned packets, rejected, errors, combos; uint64_t since; };
static void toast(const char *message){
    struct {char reserved[45];char message[3075];} req={0};
    snprintf(req.message,sizeof req.message,"bawertL Zelda ELF Probe V0.2.3\n%s",message);
    int rc=sceKernelSendNotificationRequest(0,&req,sizeof req,0);
    report("NOTIFY rc=0x%x message=%s\n",(unsigned)rc,message);
}
static void pad_release(struct pad_probe *p){
    if(p->fd>=0)close(p->fd);
    p->fd=-1;
}
static void pad_open(struct pad_probe *p,unsigned elapsed){
    if(p->fd>=0)return;
    uint64_t now;
    if(mono_ms(&now)!=0){p->errors++;return;}
    int fd=socket(AF_INET,SOCK_DGRAM,0);
    if(fd<0){p->errors++;report("BRIDGE socket failed errno=%d\n",errno);return;}
    int flags=fcntl(fd,F_GETFL,0);
    if(flags<0||fcntl(fd,F_SETFL,flags|O_NONBLOCK)<0){p->errors++;close(fd);return;}
    struct sockaddr_in addr={0};
    addr.sin_family=AF_INET;addr.sin_port=htons(BGH_BRIDGE_PORT);addr.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
    if(bind(fd,(const struct sockaddr *)&addr,sizeof addr)!=0){p->errors++;report("BRIDGE bind failed errno=%d\n",errno);close(fd);return;}
    p->fd=fd;p->since=now;
    report("BRIDGE ready t=%us; local only; release RIGHT and R3, then press both\n",elapsed);
}
static void pad_tick(struct pad_probe *p,unsigned elapsed){
    if(p->fd<0)return;
    for(unsigned i=0;i<16;i++){
        unsigned char buf[BGH_EVENT_SIZE+1];struct sockaddr_in source={0};socklen_t nsrc=sizeof source;
        ssize_t n=recvfrom(p->fd,buf,sizeof buf,0,(struct sockaddr *)&source,&nsrc);
        if(n<0){if(errno!=EAGAIN&&errno!=EWOULDBLOCK&&errno!=EINTR)p->errors++;break;}
        p->packets++;
        uint64_t now=0;
        if(nsrc<sizeof source||source.sin_family!=AF_INET||source.sin_addr.s_addr!=htonl(INADDR_LOOPBACK)||source.sin_port!=htons(BGH_OVERLAY_PORT)||mono_ms(&now)!=0||!bgh_event_valid(buf,(size_t)n,now,p->since)){
            p->rejected++;continue;
        }
        p->combos++;report("MENU OPEN EVENT t=%us RIGHT+R3; UI widgets created/shown by companion; visual confirmation required; activation is separate\n",elapsed);if(p->combos==1)toast("ELF menu opened. TEST rows are experimental; see notifications.");
    }
}
/* Shared bounded copyout; no fallback to guessed kernel offsets,
 * manual privilege changes or remote native calls. */
static int game_read_disabled;
static unsigned game_samples;
#define BGH_GAME_SAMPLE_CAP 4u
static int game_copyout(void *opaque,uint64_t host,void *out,size_t size){
    const pid_t pid=*(const pid_t *)opaque;
    if(pid<=0||pid==getpid()||game_read_disabled)return -1;
    int rc=mdbg_copyout(pid,(intptr_t)host,out,size);
    if(rc!=0)game_read_disabled=1;
    return rc;
}
static int confirm_target(const struct observed *expected,struct observed *list){
    size_t n=0;unsigned matches=0;int same=0;
    if(snapshot(list,&n,0)!=0)return 0;
    for(size_t i=0;i<n;i++)if(list[i].pid!=getpid()&&target_candidate(list[i].title,list[i].cmd,list[i].app_rc,list[i].app_id)){
        matches++;same=same_identity(expected,&list[i])&&expected->app_id==list[i].app_id;
    }
    return matches==1&&same;
}
static void probe_game(const struct observed *target,const struct vm_region *maps,size_t count,unsigned elapsed){
    if(!target||game_read_disabled||game_samples>=BGH_GAME_SAMPLE_CAP)return;
    struct observed *check=calloc(MAX_PROCS,sizeof *check);
    if(!check){report("GAME_READ skipped allocation failed\n");return;}
    if(!confirm_target(target,check)){report("GAME_READ skipped target changed before sample\n");free(check);return;}
    game_samples++;
    pid_t pid=target->pid;
    struct bgh_read_context ctx={.maps=maps,.map_count=count,.copyout=game_copyout,.opaque=&pid};
    report("GAME_READ BEGIN t=%us pid=%d expected_build=%s identity=UNVERIFIED read_only=1\n",elapsed,(int)pid,BGH_EXPECTED_BUILD);
    struct bgh_game_sample sample=bgh_read_game(&ctx);
    int same=confirm_target(target,check);free(check);
    if(!same){report("GAME_READ discarded target changed during sample calls=%u bytes=%u\n",ctx.calls,ctx.bytes);return;}
    report("GAME_READ END t=%us pid=%d result=%s age_status=%s loading_status=%s event_status=%s age_child_candidate=%d loading_candidate=%d event_active_candidate=%d layout_consistent=%d calls=%u bytes=%u sdk_rc=%d disabled=%d guest_build=UNVERIFIED refill_gate=SEPARATE\n",elapsed,(int)pid,bgh_read_name(sample.result),bgh_read_name(sample.age_result),bgh_read_name(sample.loading_result),bgh_read_name(sample.event_result),sample.age,sample.loading,sample.event_active,sample.coherent,ctx.calls,ctx.bytes,ctx.backend_rc,game_read_disabled);
}
/* VM mapping metadata first; optional candidate data sampling only on a
 * complete parsed map and a uniquely identified target. */
static void probe_maps(pid_t pid,unsigned elapsed,const struct observed *target){
    int mib[4]={CTL_KERN,KERN_PROC,KERN_PROC_VMMAP,pid};
    report("VM BEGIN t=%us pid=%d expected_base=0x%" PRIx64 " guest_image=0x%" PRIx64 " guest_data=0x%" PRIx64 "\n",elapsed,(int)pid,BGH_HOST_BASE,BGH_GUEST_IMAGE,BGH_GUEST_DATA);
    unsigned char *buf=NULL;size_t used=0;
    for(unsigned attempt=1;attempt<=3;attempt++){
        size_t n=0;
        if(sysctl(mib,4,NULL,&n,NULL,0)!=0){int e=errno;report("VM size query failed attempt=%u errno=%d\n",attempt,e);if(e==ENOMEM)continue;return;}
        size_t cap=vm_capacity(n);
        if(!cap){report("VM size unavailable or exceeds cap: %zu\n",n);return;}
        buf=malloc(cap);if(!buf){report("VM allocation failed\n");return;}
        used=cap;
        if(sysctl(mib,4,buf,&used,NULL,0)==0){
            if(used>cap){free(buf);report("VM response invalid\n");return;}
            report("VM buffer attempt=%u requested=%zu capacity=%zu used=%zu\n",attempt,n,cap,used);break;
        }
        int e=errno;free(buf);buf=NULL;
        report("VM query failed attempt=%u errno=%d requested=%zu capacity=%zu\n",attempt,e,n,cap);
        if(e!=ENOMEM)return;
    }
    if(!buf){report("VM query exhausted retries\n");return;}
    struct vm_region top[BGH_VM_TOP];size_t ntop=0;
    struct vm_region *read_maps=NULL;size_t read_count=0;int read_overflow=0;
    if(target&&!game_read_disabled&&game_samples<BGH_GAME_SAMPLE_CAP)read_maps=calloc(BGH_READ_MAP_CAP,sizeof *read_maps);
    size_t pos=0,count=0,clues=0;unsigned image=0,data=0,base=0;int valid=1;
    while(pos<used){
        struct kinfo_vmentry k={0};
        const size_t min_size=offsetof(struct kinfo_vmentry,kve_protection)+sizeof k.kve_protection;
        if(used-pos<sizeof k.kve_structsize){valid=0;break;}
        memcpy(&k.kve_structsize,buf+pos,sizeof k.kve_structsize);
        if(k.kve_structsize<=0||!record_ok(used-pos,(size_t)k.kve_structsize,min_size)){valid=0;break;}
        size_t len=(size_t)k.kve_structsize;
        memcpy(&k,buf+pos,len<sizeof k?len:sizeof k);pos+=len;count++;
        if(k.kve_end<=k.kve_start){valid=0;break;}
        if(read_maps&&(k.kve_protection&1u)&&k.kve_end>BGH_HOST_BASE&&k.kve_start<BGH_HOST_BASE+BGH_GUEST_LIMIT){
            if(read_count<BGH_READ_MAP_CAP)read_maps[read_count++]=(struct vm_region){.start=k.kve_start,.end=k.kve_end,.prot=(unsigned)k.kve_protection,.type=k.kve_type};
            else read_overflow=1;
        }
        vm_top_insert(top,&ntop,(struct vm_region){.start=k.kve_start,.end=k.kve_end,.prot=(unsigned)k.kve_protection,.type=k.kve_type});
        int b=range_contains(k.kve_start,k.kve_end,BGH_HOST_BASE);
        int i=range_contains(k.kve_start,k.kve_end,BGH_GUEST_IMAGE);
        int d=range_contains(k.kve_start,k.kve_end,BGH_GUEST_DATA);
        base+=(unsigned)b;image+=(unsigned)i;data+=(unsigned)d;
        if(b||i||d){clues++;report("VM CLUE start=0x%" PRIx64 " end=0x%" PRIx64 " prot=0x%x base=%d image=%d data=%d\n",(uint64_t)k.kve_start,(uint64_t)k.kve_end,(unsigned)k.kve_protection,b,i,d);}
    }
    for(size_t j=0;j<ntop;j++){
        const struct vm_region *r=&top[j];uint64_t bytes=r->end-r->start;
        report("VM TOP rank=%zu start=0x%" PRIx64 " end=0x%" PRIx64 " bytes=%" PRIu64 " MiB=%.2f prot=0x%x type=%d %s\n",j+1,r->start,r->end,bytes,(double)bytes/1048576.0,r->prot,r->type,valid?"parsed":"partial");
    }
    report("VM END records=%zu valid=%d clue_records=%zu base=%u image=%u data=%u; mapping only, guest build unverified\n",count,valid,clues,base,image,data);
    free(buf);
    if(target&&!game_read_disabled&&game_samples<BGH_GAME_SAMPLE_CAP){
        if(valid&&image&&data&&read_maps&&!read_overflow)probe_game(target,read_maps,read_count,elapsed);
        else report("GAME_READ skipped incomplete map or missing expected regions\n");
    }
    free(read_maps);
}

static int mono_ms(uint64_t *ms){
    struct timespec t;if(clock_gettime(CLOCK_MONOTONIC,&t)!=0)return -1;
    *ms=(uint64_t)t.tv_sec*1000u+(uint64_t)t.tv_nsec/1000000u;return 0;
}
/* Cooperative observation. All functions are called sequentially by the
 * existing overlay controller's main loop. No second thread/process or
 * additional system hook; the diagnostic expires, not the resident overlay.
 */
struct probe_observer {
    struct observed *prev,*curr;
    uint64_t start_ms,last_scan_ms;
    size_t pn;
    unsigned scans,errors,last_beat,strong,weak;
    int have,finished,result,started;
    struct pad_probe pad;
    struct observed selected;
    int selected_valid,announced;
    unsigned map_attempts,next_map,last_candidates,ever_unique,candidate_count;
    uint64_t scan_ms_total,scan_ms_max;
    unsigned timed_scans,target_since;
};
static int observe_init(struct probe_observer *s){
    memset(s,0,sizeof *s);s->pad.fd=-1;
    s->prev=calloc(MAX_PROCS,sizeof *s->prev);s->curr=calloc(MAX_PROCS,sizeof *s->curr);
    if(!s->prev||!s->curr){free(s->prev);free(s->curr);s->prev=s->curr=NULL;report("allocation failed\n");s->finished=1;s->result=2;return 2;}
    if(mono_ms(&s->start_ms)!=0){free(s->prev);free(s->curr);s->prev=s->curr=NULL;report("clock unavailable\n");s->finished=1;s->result=2;return 2;}
    s->last_scan_ms=s->start_ms;
    report("Flags: TITLE(full or numeric)=0x1 EXACT_PATH=0x2 FOLDER=0x4 NAME=0x8 EBOOT=0x10. Strong clues are not verified identity.\n");
    report("BEGIN observation: up to 120 seconds; start Zelda now; cooperative diagnostic only\n");
    report("PATH policy: candidates only; path_errno=-1 means not queried\n");
    return 0;
}
static void observe_finish(struct probe_observer *s,unsigned elapsed){
    if(s->finished)return;
    pad_release(&s->pad);
    report("GAME_READ SUMMARY samples=%u cap=%u disabled=%d guest_build=UNVERIFIED refill_gate=SEPARATE\n",game_samples,BGH_GAME_SAMPLE_CAP,game_read_disabled);
    report("TIMING snapshot_samples=%u total_ms=%" PRIu64 " max_ms=%" PRIu64 " mean_ms=%.2f; excludes VM and pad calls\n",s->timed_scans,s->scan_ms_total,s->scan_ms_max,s->timed_scans?(double)s->scan_ms_total/s->timed_scans:0.0);
    report("SUMMARY unique_observations=%u last_candidates=%u bridge_packets=%u bridge_errors=%u bridge_rejected=%u combos=%u\n",s->ever_unique,s->candidate_count,s->pad.packets,s->pad.errors,s->pad.rejected,s->pad.combos);
    report("END observation t=%us scans=%u errors=%u last_strong=%u last_weak=%u; %s; observer itself does not write; overlay remains resident\n",elapsed,s->scans,s->errors,s->strong,s->weak,s->have?"metadata and bounded read candidates only":"no successful snapshot");
    free(s->prev);free(s->curr);s->prev=s->curr=NULL;s->result=s->have?0:2;s->finished=1;
}
static void observe_scan(struct probe_observer *s,unsigned elapsed){
    static const unsigned map_offsets[]={0,15,45,90};
    size_t cn=0;
    uint64_t scan_start=0,scan_end=0;int ts=mono_ms(&scan_start);
    int snap_rc=snapshot(s->curr,&cn,1);int te=mono_ms(&scan_end);
    int timing_ok=ts==0&&te==0&&scan_end>=scan_start;
    if(timing_ok){uint64_t dt=scan_end-scan_start;s->scan_ms_total+=dt;s->timed_scans++;if(dt>s->scan_ms_max)s->scan_ms_max=dt;}
    if(snap_rc==0){
        unsigned app_ok=0,path_ok=0;s->strong=0;s->weak=0;s->candidate_count=0;
        const struct observed *candidate=NULL;
        for(size_t i=0;i<cn;i++){
            const struct observed *o=&s->curr[i],*old=lookup(s->prev,s->pn,o);
            if(o->app_rc==0)app_ok++;
            if(o->pid!=getpid()&&target_candidate(o->title,o->cmd,o->app_rc,o->app_id)){candidate=o;s->candidate_count++;}
            if(o->path[0]&&o->path_errno==0)path_ok++;
            if(strong_match(o->flags))s->strong++;else if(o->flags)s->weak++;
            if(!old)log_proc(s->have?"NEW":"BASE",elapsed,o);
            else if(changed(old,o))log_proc("CHANGE",elapsed,o);
        }
        for(size_t i=0;i<s->pn;i++)if(!lookup(s->curr,cn,&s->prev[i]))log_proc("GONE",elapsed,&s->prev[i]);
        if(!s->have||elapsed>=s->last_beat+10||elapsed>=WINDOW_SECONDS){
            report("SCAN t=%us processes=%zu app_ok=%u path_ok=%u strong=%u weak=%u snapshot_ms=%" PRIu64 " timing_valid=%d\n",elapsed,cn,app_ok,path_ok,s->strong,s->weak,timing_ok?scan_end-scan_start:0,timing_ok);s->last_beat=elapsed;
        }
        if(s->candidate_count!=s->last_candidates){report("CANDIDATES t=%us count=%u\n",elapsed,s->candidate_count);s->last_candidates=s->candidate_count;}
        if(s->candidate_count==1){
            if(!s->selected_valid||!same_identity(&s->selected,candidate)){
                pad_release(&s->pad);s->selected=*candidate;s->selected_valid=1;s->map_attempts=0;s->next_map=elapsed;s->target_since=elapsed;
                s->ever_unique++;
                report("TARGET UNIQUE t=%us pid=%d title=%s cmd=%s; metadata only\n",elapsed,(int)s->selected.pid,s->selected.title,s->selected.cmd);
                if(!s->announced){s->announced=1;toast("Zelda process detected. Refill tests are off until requested.");}
            }
            if(s->map_attempts<sizeof map_offsets/sizeof map_offsets[0]&&elapsed>=s->next_map){
                probe_maps(s->selected.pid,elapsed,&s->selected);s->map_attempts++;
                if(s->map_attempts<sizeof map_offsets/sizeof map_offsets[0])s->next_map=s->target_since+map_offsets[s->map_attempts];
            }
            pad_open(&s->pad,elapsed);
        }else if(s->selected_valid){s->selected_valid=0;pad_release(&s->pad);report("TARGET LOST OR AMBIGUOUS t=%us; pad paused\n",elapsed);}
        struct observed *tmp=s->prev;s->prev=s->curr;s->curr=tmp;s->pn=cn;s->have=1;s->scans++;
    }else{s->errors++;s->selected_valid=0;pad_release(&s->pad);report("SCAN t=%us failed; retaining prior snapshot, pad paused\n",elapsed);}
}
static void observe_step(struct probe_observer *s){
    if(s->finished)return;
    uint64_t now;
    if(mono_ms(&now)!=0||now<s->start_ms||now<s->last_scan_ms){s->errors++;observe_finish(s,0);return;}
    uint64_t elapsed_ms=now-s->start_ms;
    unsigned elapsed=elapsed_ms/1000u>=WINDOW_SECONDS?WINDOW_SECONDS:(unsigned)(elapsed_ms/1000u);
    if(elapsed_ms>=WINDOW_SECONDS*UINT64_C(1000)){observe_finish(s,elapsed);return;}
    if(!s->started||now-s->last_scan_ms>=1000u){
        s->started=1;s->last_scan_ms=now;observe_scan(s,elapsed);
    }
    if(s->selected_valid)pad_tick(&s->pad,elapsed);
}
#ifndef BGH_EMBEDDED_PROBE
/* Standalone host/diagnostic harness uses the exact same cooperative step. */
static int observe(void){
    struct probe_observer s;
    if(observe_init(&s)!=0)return s.result;
    while(!s.finished){
        observe_step(&s);
        if(!s.finished){struct timespec delay={0,50000000};nanosleep(&delay,NULL);}
    }
    return s.result;
}
#endif
static void probe_image(void){
    const char *path=BGH_PATH;
    struct stat s;
    if(stat(path,&s)!=0){report("eboot stat failed: errno=%d\n",errno);return;}
    if(!S_ISREG(s.st_mode)){report("eboot is not a regular file\n");return;}
    FILE *f=fopen(path,"rb");
    if(!f){report("eboot read open failed: errno=%d\n",errno);return;}
    unsigned char h[64];size_t n=fread(h,1,sizeof h,f);
    if(ferror(f)){report("eboot header read failed\n");fclose(f);return;}
    fclose(f);
    report("eboot path=%s\nsize=%" PRIdMAX " bytes; header=%s\n",path,(intmax_t)s.st_size,image_kind(h,n));
    report("File inspection does not establish running image identity or guest build ID.\n");
}
static void open_probe_log(void){
    char path[]="/data/bawertL_Zelda_ELF_Probe_XXXXXX";
    int fd=mkstemp(path);
    if(fd>=0){logfile=fdopen(fd,"w");if(!logfile)close(fd);}
    report("bawertL Zelda ELF Probe v%s\n",BGH_PROBE_VERSION);
    if(logfile)report("log=%s\n",path);else report("log unavailable; stdout only\n");
    report("Experimental: bounded read candidates and explicit fixed refill requests; no code or save file writes. Existing overlay system UI hooks unchanged.\n");
    probe_image();
}
#ifndef BGH_EMBEDDED_PROBE
static void close_probe_log(void){if(logfile){fclose(logfile);logfile=NULL;}}
#endif
#ifdef BGH_EMBEDDED_PROBE
/* Independent, bounded lifecycle monitor. Refill operations run separately.
 * Separate port from diagnostic events; runs even after observe_finish(). */
static struct probe_observer embedded;
static struct observed *watch_list;
static struct observed watch_target;
static uint64_t watch_last,watch_session;
static int watch_started,watch_fd=-1;
static unsigned watch_errors,watch_socket_errors;
static uint64_t active_until[BGH_ACTION_COUNT+1], action_last, action_session, refill_last;
static unsigned refill_cursor, action_rejected;
static int active_first[BGH_ACTION_COUNT+1],write_disabled;
static void clear_actions(void){memset(active_until,0,sizeof active_until);memset(active_first,0,sizeof active_first);action_last=0;refill_last=0;refill_cursor=0;}
/* Snapshot immediately before resolving a requested refill, not a stale VM map
 * from startup. Reject a malformed/incomplete response rather than extrapolate. */
static struct vm_region *action_maps(pid_t pid,size_t *count){
    *count=0;int mib[4]={CTL_KERN,KERN_PROC,KERN_PROC_VMMAP,pid};
    for(unsigned attempt=0;attempt<3;attempt++){
        size_t n=0;if(sysctl(mib,4,NULL,&n,NULL,0)!=0){if(errno==ENOMEM)continue;return NULL;}
        size_t cap=vm_capacity(n);if(!cap)return NULL;
        unsigned char *buf=malloc(cap);if(!buf)return NULL;size_t used=cap;
        if(sysctl(mib,4,buf,&used,NULL,0)!=0){int e=errno;free(buf);if(e==ENOMEM)continue;return NULL;}
        if(!used||used>cap){free(buf);return NULL;}
        struct vm_region *maps=calloc(BGH_READ_MAP_CAP,sizeof *maps);if(!maps){free(buf);return NULL;}
        size_t pos=0;int valid=1;
        while(pos<used){
            struct kinfo_vmentry k={0};const size_t min=offsetof(struct kinfo_vmentry,kve_protection)+sizeof k.kve_protection;
            if(used-pos<sizeof k.kve_structsize){valid=0;break;}
            memcpy(&k.kve_structsize,buf+pos,sizeof k.kve_structsize);
            if(k.kve_structsize<=0||!record_ok(used-pos,(size_t)k.kve_structsize,min)){valid=0;break;}
            size_t len=(size_t)k.kve_structsize;memcpy(&k,buf+pos,len<sizeof k?len:sizeof k);pos+=len;
            if(k.kve_end<=k.kve_start){valid=0;break;}
            if((k.kve_protection&1u)&&k.kve_end>BGH_HOST_BASE&&k.kve_start<BGH_HOST_BASE+BGH_GUEST_LIMIT){
                if(*count>=BGH_READ_MAP_CAP){valid=0;break;}
                maps[(*count)++]=(struct vm_region){.start=k.kve_start,.end=k.kve_end,.prot=(unsigned)k.kve_protection,.type=k.kve_type};
            }
        }
        free(buf);if(valid&&*count)return maps;free(maps);*count=0;return NULL;
    }return NULL;
}
/* ps5debug-NG CMD_PROC_WRITE client over 127.0.0.1:744.
 * Handles 12-byte header + 16-byte body, two bit-swapped status words
 * (0x80000000 = CMD_SUCCESS on the wire), and 1-second socket timeouts. */
#ifndef TEST_EMBEDDED
#define PS5DBG_PORT         744u
#define PS5DBG_MAGIC        0xFFAABBCCu
#define PS5DBG_PROC_WRITE   0xBDAA0003u
#define PS5DBG_WIRE_OK      0x80000000u

struct __attribute__((packed)) ps5dbg_write_packet {
    uint32_t magic;
    uint32_t cmd;
    uint32_t datalen;
    uint32_t pid;
    uint64_t address;
    uint32_t length;
};

static int sock_send_all(int fd,const void *buf,size_t len){
    const uint8_t *p=(const uint8_t *)buf;
    size_t sent=0;
    while(sent<len){
        ssize_t n=send(fd,p+sent,len-sent,0);
        if(n<0){if(errno==EINTR)continue;return -1;}
        if(n==0)return -1;
        sent+=(size_t)n;
    }
    return 0;
}

static int sock_recv_all(int fd,void *buf,size_t len){
    uint8_t *p=(uint8_t *)buf;
    size_t got=0;
    while(got<len){
        ssize_t n=recv(fd,p+got,len-got,0);
        if(n<0){if(errno==EINTR)continue;return -1;}
        if(n==0)return -1;
        got+=(size_t)n;
    }
    return 0;
}

static int ps5dbg_write_mem(pid_t pid,uint64_t addr,const void *data,size_t size,int *out_errno,uint32_t *out_status){
    if(out_errno)*out_errno=0;
    if(out_status)*out_status=0;
    int fd=socket(AF_INET,SOCK_STREAM,0);
    if(fd<0){if(out_errno)*out_errno=errno;return -1;}

    struct timeval tv;
    tv.tv_sec=1;
    tv.tv_usec=0;
    (void)setsockopt(fd,SOL_SOCKET,SO_RCVTIMEO,&tv,sizeof tv);
    (void)setsockopt(fd,SOL_SOCKET,SO_SNDTIMEO,&tv,sizeof tv);

    struct sockaddr_in sin;
    memset(&sin,0,sizeof sin);
    sin.sin_family=AF_INET;
    sin.sin_port=htons(PS5DBG_PORT);
    sin.sin_addr.s_addr=htonl(INADDR_LOOPBACK);

    if(connect(fd,(const struct sockaddr *)&sin,sizeof sin)!=0){
        if(out_errno)*out_errno=errno;
        close(fd);
        return -1;
    }

    struct ps5dbg_write_packet pkt;
    pkt.magic=PS5DBG_MAGIC;
    pkt.cmd=PS5DBG_PROC_WRITE;
    pkt.datalen=16u;
    pkt.pid=(uint32_t)pid;
    pkt.address=addr;
    pkt.length=(uint32_t)size;

    uint32_t ack1=0,ack2=0;
    if(sock_send_all(fd,&pkt,sizeof pkt)!=0||sock_recv_all(fd,&ack1,sizeof ack1)!=0){
        if(out_errno)*out_errno=errno?errno:EIO;
        close(fd);
        return -1;
    }
    if(out_status)*out_status=ack1;
    if(ack1!=PS5DBG_WIRE_OK){
        if(out_errno)*out_errno=EPROTO;
        close(fd);
        return -1;
    }

    if(sock_send_all(fd,data,size)!=0||sock_recv_all(fd,&ack2,sizeof ack2)!=0){
        if(out_errno)*out_errno=errno?errno:EIO;
        close(fd);
        return -1;
    }
    if(out_status)*out_status=ack2;
    close(fd);

    if(ack2!=PS5DBG_WIRE_OK){
        if(out_errno)*out_errno=EIO;
        return -1;
    }
    return 0;
}
#endif

/* Capture the public SDK result immediately. errno is advisory: SDK v0.43
 * does not promise to preserve the originating failure across cleanup. */
struct bgh_write_diag {const char *guard;int sdk_called,sdk_rc,saved_errno;};
static struct bgh_write_diag write_diag;
static int game_copyin(void *opaque,uint64_t addr,const void *data,size_t size){
    write_diag=(struct bgh_write_diag){.guard="none"};
    pid_t pid=opaque?*(const pid_t*)opaque:0;
    if(write_disabled)write_diag.guard="write_disabled";
    else if(game_read_disabled)write_diag.guard="read_disabled";
    else if(pid<=0||pid==getpid())write_diag.guard="invalid_pid";
    else if(size!=4&&size!=8)write_diag.guard="invalid_width";
    else if(!data)write_diag.guard="null_buffer";
    if(strcmp(write_diag.guard,"none"))return -1;
    write_diag.sdk_called=1;
#ifdef TEST_EMBEDDED
    errno=0;
    int rc=mdbg_copyin(pid,data,(intptr_t)addr,size);
    int saved=errno;
    write_diag.sdk_rc=rc;write_diag.saved_errno=saved;
    return rc;
#else
    int backend_errno=0;
    uint32_t wire_status=0;
    int rc=ps5dbg_write_mem(pid,addr,data,size,&backend_errno,&wire_status);
    write_diag.sdk_rc=rc;
    write_diag.saved_errno=backend_errno;
    if(rc!=0)report("PS5DBG WRITE FAIL pid=%d addr=0x%" PRIx64 " size=%zu wire=0x%08x errno=%d\n",(int)pid,addr,size,wire_status,backend_errno);
    return rc;
#endif
}
static void refill_region(unsigned id,const struct bgh_read_context *c,const struct bgh_refill_plan *p){
    uint64_t host=BGH_HOST_BASE+p->addr;
    for(size_t i=0;i<c->map_count;i++){
        const struct vm_region *m=&c->maps[i];
        if((m->prot&7u)==3u&&m->start<=host&&host<m->end&&p->width<=m->end-host){
            report("REFILL REGION id=%u guest=0x%" PRIx64 " host=0x%" PRIx64 " len=%u region=0x%" PRIx64 "-0x%" PRIx64 " prot=0x%x type=%d snapshot=prewrite\n",id,p->addr,host,p->width,m->start,m->end,m->prot,m->type);return;
        }
    }
    report("REFILL REGION id=%u not_found\n",id);
}
/* Observe a failed SDK call once, never retry it. New target check and VM
 * snapshot before reading; report values only if the target is still the same.
 * A matching value does not exclude a race or a transient/partial write. */
static int refill_post_error(unsigned id,struct bgh_read_context *c,const struct bgh_refill_plan *p,const struct observed *expected){
    int same=confirm_target(expected,watch_list);
    const char *status="target_changed";unsigned char raw[8]={0};
    size_t count=0;struct vm_region *fresh=NULL;
    if(same){
        if(game_read_disabled)status="read_disabled";
        else if(!(fresh=action_maps(expected->pid,&count)))status="vm_snapshot_failed";
        else{
            const struct vm_region *old=c->maps;size_t old_count=c->map_count;
            c->maps=fresh;c->map_count=count;
            status=bgh_read_name(bgh_read_exact(c,p->addr,raw,p->width));
            c->maps=old;c->map_count=old_count;
        }
        same=confirm_target(expected,watch_list);
    }
    free(fresh);
    if(same&&!strcmp(status,"ok"))report("REFILL POST_ERROR id=%u post_read=ok post_val=%u post_copy=%u target_same=1; not atomic\n",id,(unsigned)bgh_read_le(raw,4),(unsigned)(p->width==8?bgh_read_le(raw+4,4):bgh_read_le(raw,4)));
    else report("REFILL POST_ERROR id=%u post_read=%s target_same=%d\n",id,same?status:"target_changed",same);
    return same;
}
static void action_notice(unsigned id,const char *status){char msg[160];snprintf(msg,sizeof msg,"%s: %s",bgh_cheat_name(id),status);toast(msg);}
static void refill_details(unsigned id,const struct bgh_refill_plan *p){
    if(p->diag.stage){
        report("REFILL PLAYER id=%u result=%s paths:",id,p->diag.stage);
        for(unsigned i=0;i<BGH_PLAYER_PATHS;i++)report(" %u:%s/%s/vt=%" PRIx64,i,p->diag.paths[i].stage,p->diag.paths[i].read_status,p->diag.paths[i].vt);
        report("\n");
    }
    if(p->field_reason)report("REFILL FIELD id=%u key=%08x reason=%s\n",id,(unsigned)p->field_key,p->field_reason);
}
static void refill_tick(uint64_t now){
    if(!watch_session||!watch_list)return;
    if(write_disabled||game_read_disabled){
        int had=0;for(unsigned i=1;i<=BGH_ACTION_COUNT;i++)if(active_until[i])had=1;
        if(had){clear_actions();report("REFILL ALL OFF: SDK read/write disabled\n");toast("All refill tests OFF: SDK backend disabled");}
        return;
    }
    if(refill_last&&now>=refill_last&&now-refill_last<1000u)return;
    for(unsigned i=1;i<=BGH_ACTION_COUNT;i++)if(active_until[i]&&now>=active_until[i]){active_until[i]=0;active_first[i]=0;report("REFILL EXPIRED id=%u\n",i);action_notice(i,"test expired (OFF)");}
    unsigned id=0;
    for(unsigned n=0;n<BGH_ACTION_COUNT;n++){refill_cursor=refill_cursor%BGH_ACTION_COUNT+1;if(active_until[refill_cursor]){id=refill_cursor;break;}}
    if(!id)return;
    refill_last=now;int first=active_first[id];active_first[id]=0;
    const struct observed expected=watch_target;pid_t pid=expected.pid;
    const char *why=NULL;struct vm_region *maps=NULL;size_t count=0;
    struct bgh_read_context c={.copyout=game_copyout,.opaque=&pid,.max_calls=512,.max_bytes=16384};
    struct bgh_refill_plan a={0},b={0};const struct bgh_refill_plan *detail=&a;int rc=0,attempted=0;
    if(first)report("REFILL BEGIN id=%u name=%s pid=%d session=%" PRIu64 " expected_profile=%s\n",id,bgh_cheat_name(id),(int)pid,watch_session,BGH_EXPECTED_BUILD);
    if(!confirm_target(&expected,watch_list)){why="target_changed_before";goto finish;}
    maps=action_maps(pid,&count);if(!maps){why="vm_snapshot_failed";goto finish;}
    c.maps=maps;c.map_count=count;
    why=bgh_resolve_refill(&c,id,&a);if(why)goto finish;
    if(first)refill_details(id,&a);
    if(a.current==a.capacity){if(first){report("REFILL READY id=%u current=%u capacity=%u already_full=1 no_write=1 profile=structural\n",id,a.current,a.capacity);action_notice(id,"test ON (120 s); already full, consume to test");}goto finish;}
    detail=&b;why=bgh_resolve_refill(&c,id,&b);if(why)goto finish;
    if(!bgh_same_plan(&a,&b)){why="state_changed_before_write";goto finish;}
    if(!confirm_target(&expected,watch_list)){why="target_changed_before_write";goto finish;}
    report("REFILL PREWRITE id=%u before=%u capacity=%u width=%u profile=structural full_build_id=UNVERIFIED\n",id,a.current,a.capacity,a.width);
    refill_region(id,&c,&a);
    write_diag=(struct bgh_write_diag){.guard="not_reached"};
    why=bgh_commit_refill(&c,&a,game_copyin,&rc,&attempted);
    if(attempted){
        report("REFILL WRITE_CALL id=%u guard_reason=%s sdk_called=%d sdk_rc=%d saved_errno=%d errno_advisory=1\n",id,write_diag.guard,write_diag.sdk_called,write_diag.sdk_rc,write_diag.saved_errno);
        if(!write_diag.sdk_called)why="write_guard_rejected";
        int same=(write_diag.sdk_called&&write_diag.sdk_rc)?refill_post_error(id,&c,&a,&expected):confirm_target(&expected,watch_list);
        if(!same)why="target_changed_after_write";
    }
    if(!why){report("REFILL READBACK OK id=%u before=%u after=%u sdk_rc=%d calls=%u bytes=%u; in_game_effect_unverified\n",id,a.current,a.capacity,rc,c.calls,c.bytes);if(first)action_notice(id,"test ON; refill readback OK; check game");}
finish:
    free(maps);
    if(why&&!attempted&&!game_read_disabled&&(!strcmp(why,"state_changed_before_write")||!strcmp(why,"current_changed_before_write")||!strcmp(why,"field_copy_mismatch")||!strcmp(why,"magic_busy"))){
        report("REFILL DEFER id=%u reason=%s no_write=1\n",id,why);
        if(first||detail->field_reason)refill_details(id,detail);
        if(first)action_notice(id,"test ON; value changing, retrying while active");
        return;
    }
    if(why){
        refill_details(id,detail);
        report("REFILL STOP id=%u reason=%s attempted=%d sdk_write_rc=%d sdk_read_rc=%d calls=%u bytes=%u\n",id,why,attempted,rc,c.backend_rc,c.calls,c.bytes);
        if(attempted||game_read_disabled){write_disabled=1;clear_actions();report("REFILL ALL OFF: backend/write uncertainty; restart payload to retry\n");}
        else{active_until[id]=0;active_first[id]=0;}
        char msg[110];snprintf(msg,sizeof msg,"OFF: %s (see probe log)",why);action_notice(id,msg);
    }
}
static void action_tick(void){
    uint64_t now=0;if(watch_fd<0||mono_ms(&now)!=0)return;
    if(action_session!=watch_session){clear_actions();action_session=watch_session;report("REFILL session reset; all tests OFF\n");}
    for(unsigned n=0;n<8;n++){
        unsigned char b[BGH_ACTION_SIZE+1];struct sockaddr_in source={0};socklen_t sn=sizeof source;
        ssize_t got=recvfrom(watch_fd,b,sizeof b,MSG_DONTWAIT,(struct sockaddr*)&source,&sn);
        if(got<0)break;
        unsigned id=0;
        if(sn>=sizeof source&&source.sin_family==AF_INET&&source.sin_addr.s_addr==htonl(INADDR_LOOPBACK)&&source.sin_port==htons(BGH_OVERLAY_PORT))id=bgh_action_accept(b,(size_t)got,now,watch_session,&action_last);
        if(!id){if(++action_rejected<=10)report("REFILL REQUEST rejected invalid/stale/local endpoint\n");continue;}
        if(active_until[id]&&now<active_until[id]){active_until[id]=0;active_first[id]=0;report("REFILL OFF id=%u user\n",id);action_notice(id,"OFF");continue;}
        if(write_disabled||game_read_disabled){report("REFILL REQUEST refused backend disabled id=%u\n",id);action_notice(id,"OFF: backend disabled; see log");continue;}
        active_until[id]=now+BGH_WRITE_TEST_MS;active_first[id]=1;report("REFILL REQUEST id=%u accepted; test armed, not executed\n",id);
    }
    refill_tick(now);
}
/* The bound source socket is also the process-lifetime singleton lease.
 * No SO_REUSEADDR/SO_REUSEPORT: a concurrent second controller must stop
 * BEFORE upstream logging, injection or sender setup. The OS releases it on exit.
 * This is not a guard against unrelated overlays or a previously orphaned hook. */
int bgh_probe_claim(void){
    if(watch_fd>=0)return 1;
    int fd=socket(AF_INET,SOCK_DGRAM,0);
    if(fd<0){report("BGH023 START REFUSED: socket errno=%d\n",errno);return 0;}
    struct sockaddr_in a={0};a.sin_family=AF_INET;a.sin_port=htons(BGH_STATUS_SOURCE_PORT);a.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
    if(bind(fd,(const struct sockaddr *)&a,sizeof a)!=0){
        int e=errno;close(fd);report("BGH023 START REFUSED: watchdog source port %u unavailable errno=%d\n",BGH_STATUS_SOURCE_PORT,e);return 0;
    }
    watch_fd=fd;return 1;
}
static void watch_tick(void){
    uint64_t now;if(mono_ms(&now)!=0)return;
    if(watch_started&&now>=watch_last&&now-watch_last<1000u)return;
    watch_started=1;watch_last=now;
    if(!watch_list)watch_list=calloc(MAX_PROCS,sizeof *watch_list);
    size_t count=0;unsigned matches=0;const struct observed *target=NULL;
    if(watch_list&&snapshot(watch_list,&count,0)==0){
        for(size_t i=0;i<count;i++)if(watch_list[i].pid!=getpid()&&target_candidate(watch_list[i].title,watch_list[i].cmd,watch_list[i].app_rc,watch_list[i].app_id)){matches++;target=&watch_list[i];}
    }else if(++watch_errors<=5)report("WATCH scan failed; inactive\n");
    uint64_t old=watch_session;
    if(matches!=1)watch_session=0;
    else if(!watch_session||!same_identity(&watch_target,target)||watch_target.app_id!=target->app_id){
        watch_target=*target;watch_session=now?now:1;
    }
    if(old!=watch_session)report("WATCH target session=%" PRIu64 " matches=%u pid=%d\n",watch_session,matches,watch_session?(int)watch_target.pid:0);
    if(watch_fd<0)return; // startup claim owns the same socket for the entire worker lifetime
    unsigned char packet[BGH_STATUS_SIZE];bgh_status_encode(packet,now,watch_session);
    struct sockaddr_in dest={0};dest.sin_family=AF_INET;dest.sin_port=htons(BGH_STATUS_PORT);dest.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
    if(sendto(watch_fd,packet,sizeof packet,MSG_DONTWAIT,(const struct sockaddr *)&dest,sizeof dest)!=(ssize_t)sizeof packet&&++watch_socket_errors<=5)report("WATCH send failed errno=%d\n",errno);
}
static int worker_started;
void bgh_probe_start(void){
    if(worker_started||!bgh_probe_claim())return;
    worker_started=1;
    open_probe_log();
    report("SINGLE ELF: observer and overlay controller share existing main loop; no new thread or process\n");
    report("BGH023 singleton source port %u claimed before upstream worker\n",BGH_STATUS_SOURCE_PORT);
    report("WATCH persistent target gate 1 Hz; process metadata only, not foreground or guest build proof; verbose diagnostic ends after 120s\n");
    report("REFILL tests: Health, Magic, Bombs; off by default; 120 s per activation; RO_PROBE 1 Hz active (v0.4.9-ro1)\n");
    (void)observe_init(&embedded);
}

#ifndef TEST_EMBEDDED
/* Dedicated 1 Hz read-only diagnostic sampler for gameplay/state/movement/wrapper
 * fields. Does not touch game_read_disabled, game_samples, or write_disabled. */
struct bgh_ro_probe_state {
    uint64_t session;
    uint64_t last_ms;
    uint64_t seq;
    int has_prev;
    int age;
    int loading;
    int event_active;
    struct bgh_ro_telemetry_sample telem;
    char last_err[64];
};
static struct bgh_ro_probe_state ro_probe;

static int ro_probe_copyout(void *opaque, uint64_t host, void *out, size_t size) {
    const pid_t pid = *(const pid_t *)opaque;
    if (pid <= 0 || pid == getpid()) return -1;
    return mdbg_copyout(pid, (intptr_t)host, out, size);
}

static int ro_probe_same(const struct bgh_ro_probe_state *a,
                         int age, int loading, int event_active,
                         const struct bgh_ro_telemetry_sample *t) {
    return a->age == age &&
           a->loading == loading &&
           a->event_active == event_active &&
           a->telem.entity == t->entity &&
           a->telem.components == t->components &&
           a->telem.movement == t->movement &&
           a->telem.wrapper == t->wrapper &&
           a->telem.manager == t->manager &&
           a->telem.move_00 == t->move_00 &&
           a->telem.move_08 == t->move_08 &&
           a->telem.move_10 == t->move_10 &&
           a->telem.move_18 == t->move_18 &&
           a->telem.move_20 == t->move_20 &&
           a->telem.move_28 == t->move_28 &&
           a->telem.wrap_1d50 == t->wrap_1d50 &&
           a->telem.wrap_1d54 == t->wrap_1d54 &&
           a->telem.wrap_1d58 == t->wrap_1d58 &&
           a->telem.wrap_1d5c == t->wrap_1d5c &&
           a->telem.comp_2b8 == t->comp_2b8 &&
           a->telem.comp_358 == t->comp_358 &&
           a->telem.mgr_c8_cnt == t->mgr_c8_cnt &&
           a->telem.mgr_c8_cap == t->mgr_c8_cap;
}

static void ro_probe_tick(uint64_t now) {
    if (!watch_session || !watch_list) {
        ro_probe.session = 0;
        ro_probe.has_prev = 0;
        ro_probe.last_err[0] = 0;
        return;
    }
    if (ro_probe.session != watch_session) {
        uint64_t prev_last = ro_probe.last_ms;
        memset(&ro_probe, 0, sizeof ro_probe);
        ro_probe.session = watch_session;
        ro_probe.last_ms = prev_last;
    }
    if (ro_probe.last_ms && now >= ro_probe.last_ms && now - ro_probe.last_ms < 1000u)
        return;
    ro_probe.last_ms = now;

    const struct observed expected = watch_target;
    if (!confirm_target(&expected, watch_list)) return;

    size_t map_count = 0;
    struct vm_region *maps = action_maps(expected.pid, &map_count);
    if (!maps || !map_count) {
        free(maps);
        return;
    }

    pid_t pid = expected.pid;
    struct bgh_read_context gc = {.maps = maps, .map_count = map_count, .copyout = ro_probe_copyout, .opaque = &pid};
    struct bgh_game_sample gs = bgh_read_game(&gc);

    struct bgh_read_context tc = {.maps = maps, .map_count = map_count, .copyout = ro_probe_copyout, .opaque = &pid, .max_calls = 512, .max_bytes = 16384};
    struct bgh_ro_telemetry_sample cur = {0};
    const char *why = bgh_read_telemetry_ro(&tc, &cur);
    free(maps);

    if (!confirm_target(&expected, watch_list)) return;

    if (why) {
        if (strcmp(ro_probe.last_err, why) != 0) {
            snprintf(ro_probe.last_err, sizeof ro_probe.last_err, "%s", why);
            report("RO_PROBE ERR seq=%" PRIu64 " pid=%d session=%" PRIu64 " why=%s age=%d loading=%d ev=%d\n",
                   ++ro_probe.seq, (int)pid, watch_session, why, gs.age, gs.loading, gs.event_active);
        }
        return;
    }

    ro_probe.last_err[0] = 0;
    if (!ro_probe.has_prev) {
        ro_probe.has_prev = 1;
        ro_probe.age = gs.age;
        ro_probe.loading = gs.loading;
        ro_probe.event_active = gs.event_active;
        ro_probe.telem = cur;
        report("RO_PROBE INIT seq=%" PRIu64 " pid=%d session=%" PRIu64 " age=%d loading=%d ev=%d mgr_cnt=%u/%u move=[%u,%u,%u,%u,%u,%u] wrap=[%u,%u,%u,%u] c2b8=0x%" PRIx64 " c358=0x%" PRIx64 "\n",
               ++ro_probe.seq, (int)pid, watch_session, gs.age, gs.loading, gs.event_active,
               cur.mgr_c8_cnt, cur.mgr_c8_cap,
               cur.move_00, cur.move_08, cur.move_10, cur.move_18, cur.move_20, cur.move_28,
               cur.wrap_1d50, cur.wrap_1d54, cur.wrap_1d58, cur.wrap_1d5c,
               cur.comp_2b8, cur.comp_358);
    } else if (!ro_probe_same(&ro_probe, gs.age, gs.loading, gs.event_active, &cur)) {
        report("RO_PROBE DIFF seq=%" PRIu64 " pid=%d session=%" PRIu64 " age:%d->%d load:%d->%d ev:%d->%d cnt:%u->%u move00:%u->%u move08:%u->%u move10:%u->%u move18:%u->%u move20:%u->%u move28:%u->%u wrap1d50:%u->%u wrap1d54:%u->%u wrap1d58:%u->%u wrap1d5c:%u->%u c2b8:0x%" PRIx64 "->0x%" PRIx64 " c358:0x%" PRIx64 "->0x%" PRIx64 "\n",
               ++ro_probe.seq, (int)pid, watch_session,
               ro_probe.age, gs.age, ro_probe.loading, gs.loading, ro_probe.event_active, gs.event_active,
               ro_probe.telem.mgr_c8_cnt, cur.mgr_c8_cnt,
               ro_probe.telem.move_00, cur.move_00, ro_probe.telem.move_08, cur.move_08,
               ro_probe.telem.move_10, cur.move_10, ro_probe.telem.move_18, cur.move_18,
               ro_probe.telem.move_20, cur.move_20, ro_probe.telem.move_28, cur.move_28,
               ro_probe.telem.wrap_1d50, cur.wrap_1d50, ro_probe.telem.wrap_1d54, cur.wrap_1d54,
               ro_probe.telem.wrap_1d58, cur.wrap_1d58, ro_probe.telem.wrap_1d5c, cur.wrap_1d5c,
               ro_probe.telem.comp_2b8, cur.comp_2b8, ro_probe.telem.comp_358, cur.comp_358);
        ro_probe.age = gs.age;
        ro_probe.loading = gs.loading;
        ro_probe.event_active = gs.event_active;
        ro_probe.telem = cur;
    }
}
#endif

void bgh_probe_tick(void){
    if(!worker_started)return;
    watch_tick();
    if(!embedded.finished)observe_step(&embedded);
    action_tick();
#ifndef TEST_EMBEDDED
    uint64_t ro_now = 0;
    if (mono_ms(&ro_now) == 0) ro_probe_tick(ro_now);
#endif
    /* Keep log open for sparse lifecycle transitions after diagnostic window. */
}
#else
int main(void){
    open_probe_log();
    int result=observe();
    close_probe_log();
    return result;
}
#endif