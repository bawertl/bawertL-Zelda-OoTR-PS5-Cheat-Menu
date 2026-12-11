/* SPDX-License-Identifier: GPL-3.0-only
 * Targeted read-only diagnostic, not an active cheat backend.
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
    snprintf(req.message,sizeof req.message,"bawertL Zelda ELF Probe V0.2.0\n%s",message);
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
        p->combos++;report("MENU OPEN EVENT t=%us RIGHT+R3; UI widgets created/shown by companion; visual confirmation required; no cheats active\n",elapsed);if(p->combos==1)toast("ELF menu opened (UI diagnostic). RIGHT + R3. No cheats active.");
    }
}
/* Only this bounded diagnostic uses SDK copyout. No writes or fallback to
 * guessed kernel offsets, privilege changes of our own, or remote calls. */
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
    report("GAME_READ END t=%us pid=%d result=%s age_status=%s loading_status=%s event_status=%s age_child_candidate=%d loading_candidate=%d event_active_candidate=%d layout_consistent=%d calls=%u bytes=%u sdk_rc=%d disabled=%d guest_build=UNVERIFIED cheats=LOCKED\n",elapsed,(int)pid,bgh_read_name(sample.result),bgh_read_name(sample.age_result),bgh_read_name(sample.loading_result),bgh_read_name(sample.event_result),sample.age,sample.loading,sample.event_active,sample.coherent,ctx.calls,ctx.bytes,ctx.backend_rc,game_read_disabled);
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
    report("GAME_READ SUMMARY samples=%u cap=%u disabled=%d guest_build=UNVERIFIED cheats=LOCKED\n",game_samples,BGH_GAME_SAMPLE_CAP,game_read_disabled);
    report("TIMING snapshot_samples=%u total_ms=%" PRIu64 " max_ms=%" PRIu64 " mean_ms=%.2f; excludes VM and pad calls\n",s->timed_scans,s->scan_ms_total,s->scan_ms_max,s->timed_scans?(double)s->scan_ms_total/s->timed_scans:0.0);
    report("SUMMARY unique_observations=%u last_candidates=%u bridge_packets=%u bridge_errors=%u bridge_rejected=%u combos=%u\n",s->ever_unique,s->candidate_count,s->pad.packets,s->pad.errors,s->pad.rejected,s->pad.combos);
    report("END observation t=%us scans=%u errors=%u last_strong=%u last_weak=%u; %s; no target modified or activated; overlay remains resident\n",elapsed,s->scans,s->errors,s->strong,s->weak,s->have?"metadata and bounded read candidates only":"no successful snapshot");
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
                if(!s->announced){s->announced=1;toast("Zelda process detected. Diagnostic only; no cheats active.");}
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
    report("Diagnostic only: process/VM metadata and bounded read-only guest data candidates; no game writes, commands, save or eboot modification. Existing overlay system UI hooks unchanged.\n");
    probe_image();
}
#ifndef BGH_EMBEDDED_PROBE
static void close_probe_log(void){if(logfile){fclose(logfile);logfile=NULL;}}
#endif
#ifdef BGH_EMBEDDED_PROBE
/* Independent, bounded lifecycle monitor. No VM scans or notifications here.
 * Separate port from diagnostic events; runs even after observe_finish(). */
static struct probe_observer embedded;
static struct observed *watch_list;
static struct observed watch_target;
static uint64_t watch_last,watch_session;
static int watch_started,watch_fd=-1;
static unsigned watch_errors,watch_socket_errors;
/* The bound source socket is also the process-lifetime singleton lease.
 * No SO_REUSEADDR/SO_REUSEPORT: a concurrent second controller must stop
 * BEFORE upstream logging, injection or sender setup. The OS releases it on exit.
 * This is not a guard against unrelated overlays or a previously orphaned hook. */
int bgh_probe_claim(void){
    if(watch_fd>=0)return 1;
    int fd=socket(AF_INET,SOCK_DGRAM,0);
    if(fd<0){report("BGH020 START REFUSED: socket errno=%d\n",errno);return 0;}
    struct sockaddr_in a={0};a.sin_family=AF_INET;a.sin_port=htons(BGH_STATUS_SOURCE_PORT);a.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
    if(bind(fd,(const struct sockaddr *)&a,sizeof a)!=0){
        int e=errno;close(fd);report("BGH020 START REFUSED: watchdog source port %u unavailable errno=%d\n",BGH_STATUS_SOURCE_PORT,e);return 0;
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
    else if(!watch_session||!same_identity(&watch_target,target)){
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
    report("BGH020 singleton source port %u claimed before upstream worker\n",BGH_STATUS_SOURCE_PORT);
    report("WATCH persistent target gate 1 Hz; process metadata only, not foreground or guest build proof; verbose diagnostic ends after 120s\n");
    (void)observe_init(&embedded);
}
void bgh_probe_tick(void){
    if(!worker_started)return;
    watch_tick();
    if(!embedded.finished)observe_step(&embedded);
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
