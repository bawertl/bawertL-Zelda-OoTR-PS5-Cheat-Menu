/* SPDX-License-Identifier: GPL-3.0-only
 * Targeted read-only diagnostic, not a cheat or injector.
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
/* Process metadata only. Every PID/start-time pair is a single observation,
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
static int snapshot(struct observed *list,size_t *count){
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
            if(o.pid!=getpid()&&target_candidate(o.title,o.cmd,o.app_rc,o.app_id)){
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
/* Read-only native pad input. No injection or controller ownership changes.
 * Public ABI layout corroborated by PS5 native gamepad research and octet.
 * An oversized aligned buffer is used; only buttons and connected are read.
 */
int32_t sceUserServiceInitialize(void *params);
int32_t sceUserServiceGetForegroundUser(int32_t *user);
int32_t sceUserServiceGetInitialUser(int32_t *user);
int32_t scePadInit(void);
int32_t scePadGetHandle(int32_t user,int32_t type,int32_t index);
int32_t scePadOpen(int32_t user,int32_t type,int32_t index,const void *params);
int32_t scePadClose(int32_t handle);
int32_t scePadReadState(int32_t handle,void *data);
int sceKernelSendNotificationRequest(int,void *,size_t,int);
struct pad_buffer { uint32_t buttons; unsigned char before_connected[72]; unsigned char connected; unsigned char rest[179]; };
_Static_assert(offsetof(struct pad_buffer,connected)==76,"pad connected offset");
_Static_assert(sizeof(struct pad_buffer)==256,"pad buffer capacity");
struct pad_probe {
    int initialized,owned,notified;
    int32_t handle;
    unsigned reads,errors,disconnected,combos;
    unsigned retry_at,consecutive_errors,open_attempts;
    struct combo_state combo;
};
static void toast(const char *message){
    struct {char reserved[45];char message[3075];} req={0};
    snprintf(req.message,sizeof req.message,"bawertL Zelda ELF Probe V0.1.3\n%s",message);
    int rc=sceKernelSendNotificationRequest(0,&req,sizeof req,0);
    report("NOTIFY rc=0x%x message=%s\n",(unsigned)rc,message);
}
static void pad_release(struct pad_probe *p){
    if(p->handle>=0&&p->owned){int rc=scePadClose(p->handle);report("PAD close own handle rc=0x%x\n",(unsigned)rc);}
    p->handle=-1;p->owned=0;p->consecutive_errors=0;p->combo.released=0;
}
static void pad_open(struct pad_probe *p,unsigned elapsed){
    if(p->handle>=0||elapsed<p->retry_at||p->open_attempts>=3)return;
    p->retry_at=elapsed+15;p->open_attempts++;
    if(!p->initialized){
        int ur=sceUserServiceInitialize(NULL),pr=scePadInit();
        report("PAD init user_rc=0x%x pad_rc=0x%x\n",(unsigned)ur,(unsigned)pr);
        p->initialized=1;
    }
    int32_t fg=-1,initial=-1;
    int fr=sceUserServiceGetForegroundUser(&fg),ir=sceUserServiceGetInitialUser(&initial);
    report("PAD users attempt=%u fg_rc=0x%x fg_user=0x%08x init_rc=0x%x init_user=0x%08x\n",p->open_attempts,(unsigned)fr,(unsigned)fg,(unsigned)ir,(unsigned)initial);
    int32_t user=user_usable(fr,fg)?fg:user_usable(ir,initial)?initial:-1;
    if(user==-1){report("PAD user unavailable; no handle attempt\n");return;}
    report("PAD selected source=%s user=0x%08x; nonzero ID is not proof of permission\n",user_usable(fr,fg)?"foreground":"initial",(unsigned)user);
    int32_t h=scePadGetHandle(user,0,0);
    report("PAD get handle rc=0x%x\n",(unsigned)h);
    if(h<0){h=scePadOpen(user,0,0,NULL);report("PAD open rc=0x%x\n",(unsigned)h);if(h>=0)p->owned=1;}
    if(h>=0)p->handle=h;
}
static void pad_tick(struct pad_probe *p,unsigned elapsed){
    if(p->handle<0)return;
    _Alignas(16) struct pad_buffer data={0};
    int32_t rc=scePadReadState(p->handle,&data);
    if(rc!=0){
        p->errors++;p->consecutive_errors++;combo_update(&p->combo,0,0);
        if(p->consecutive_errors==1)report("PAD read failed t=%us rc=0x%x\n",elapsed,(unsigned)rc);
        if(p->consecutive_errors>=5){pad_release(p);p->retry_at=elapsed+5;}
        return;
    }
    p->consecutive_errors=0;
    if(!data.connected){p->disconnected++;combo_update(&p->combo,0,0);return;}
    if(p->reads++==0)report("PAD first connected read t=%us\n",elapsed);
    if(combo_update(&p->combo,1,data.buttons)){
        p->combos++;
        report("COMBO DETECTED t=%us RIGHT+R3; controller test only, no cheat/menu activation\n",elapsed);
        toast("RIGHT + R3 detected. Controller test only.");
    }
}
/* VM mapping metadata only. Never read or modify bytes in the target process.
 * A matching virtual address range is a clue, not validation of a guest image.
 */
static void probe_maps(pid_t pid,unsigned elapsed){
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
}

static int mono_ms(uint64_t *ms){
    struct timespec t;if(clock_gettime(CLOCK_MONOTONIC,&t)!=0)return -1;
    *ms=(uint64_t)t.tv_sec*1000u+(uint64_t)t.tv_nsec/1000000u;return 0;
}
static int observe(void){
    struct observed *prev=calloc(MAX_PROCS,sizeof *prev),*curr=calloc(MAX_PROCS,sizeof *curr);
    if(!prev||!curr){free(prev);free(curr);report("allocation failed\n");return 2;}
    struct timespec begin,now;
    if(clock_gettime(CLOCK_MONOTONIC,&begin)!=0){free(prev);free(curr);report("clock unavailable\n");return 2;}
    size_t pn=0;unsigned scans=0,errors=0,last_beat=0,elapsed=0;
    unsigned strong=0,weak=0;int have=0;
    struct pad_probe pad={.handle=-1};
    struct observed selected={0};int selected_valid=0,announced=0;
    unsigned map_attempts=0,next_map=0,last_candidates=0,ever_unique=0;
    unsigned candidate_count=0;
    uint64_t scan_ms_total=0,scan_ms_max=0;unsigned timed_scans=0;
    static const unsigned map_offsets[]={0,15,45,90};
    unsigned target_since=0;
    report("Flags: TITLE(full or numeric)=0x1 EXACT_PATH=0x2 FOLDER=0x4 NAME=0x8 EBOOT=0x10. Strong clues are not verified identity.\n");
    report("BEGIN observation: up to 120 seconds; start Zelda now; no activation\n");
    report("PATH policy: candidates only; path_errno=-1 means not queried\n");
    for(unsigned attempt=0;attempt<=WINDOW_SECONDS;attempt++){
        if(clock_gettime(CLOCK_MONOTONIC,&now)!=0){errors++;break;}
        int64_t sec=(int64_t)now.tv_sec-(int64_t)begin.tv_sec;
        if(now.tv_nsec<begin.tv_nsec)sec--;
        elapsed=sec<0?0u:(unsigned)sec;
        if(elapsed>WINDOW_SECONDS)break;
        size_t cn=0;
        uint64_t scan_start=0,scan_end=0;int ts=mono_ms(&scan_start);
        int snap_rc=snapshot(curr,&cn);int te=mono_ms(&scan_end);
        int timing_ok=ts==0&&te==0&&scan_end>=scan_start;
        if(timing_ok){uint64_t dt=scan_end-scan_start;scan_ms_total+=dt;timed_scans++;if(dt>scan_ms_max)scan_ms_max=dt;}
        if(snap_rc==0){
            unsigned app_ok=0,path_ok=0;strong=0;weak=0;candidate_count=0;
            const struct observed *candidate=NULL;
            for(size_t i=0;i<cn;i++){
                const struct observed *o=&curr[i],*old=lookup(prev,pn,o);
                if(o->app_rc==0)app_ok++;
                if(o->pid!=getpid()&&target_candidate(o->title,o->cmd,o->app_rc,o->app_id)){candidate=o;candidate_count++;}
                if(o->path[0]&&o->path_errno==0)path_ok++;
                if(strong_match(o->flags))strong++;else if(o->flags)weak++;
                if(!old)log_proc(have?"NEW":"BASE",elapsed,o);
                else if(changed(old,o))log_proc("CHANGE",elapsed,o);
            }
            for(size_t i=0;i<pn;i++)if(!lookup(curr,cn,&prev[i]))log_proc("GONE",elapsed,&prev[i]);
            if(!have||elapsed>=last_beat+10||elapsed>=WINDOW_SECONDS){
                report("SCAN t=%us processes=%zu app_ok=%u path_ok=%u strong=%u weak=%u snapshot_ms=%" PRIu64 " timing_valid=%d\n",elapsed,cn,app_ok,path_ok,strong,weak,timing_ok?scan_end-scan_start:0,timing_ok);last_beat=elapsed;
            }
            if(candidate_count!=last_candidates){report("CANDIDATES t=%us count=%u\n",elapsed,candidate_count);last_candidates=candidate_count;}
            if(candidate_count==1){
                if(!selected_valid||!same_identity(&selected,candidate)){
                    pad_release(&pad);selected=*candidate;selected_valid=1;map_attempts=0;next_map=elapsed;target_since=elapsed;pad.open_attempts=0;pad.retry_at=elapsed;
                    ever_unique++;
                    report("TARGET UNIQUE t=%us pid=%d title=%s cmd=%s; metadata only\n",elapsed,(int)selected.pid,selected.title,selected.cmd);
                    if(!announced){announced=1;toast("Zelda process detected. Diagnostic only; no cheats active.");}
                }
                if(map_attempts<sizeof map_offsets/sizeof map_offsets[0]&&elapsed>=next_map){
                    probe_maps(selected.pid,elapsed);map_attempts++;
                    if(map_attempts<sizeof map_offsets/sizeof map_offsets[0])next_map=target_since+map_offsets[map_attempts];
                }
                pad_open(&pad,elapsed);
            }else if(selected_valid){selected_valid=0;pad_release(&pad);report("TARGET LOST OR AMBIGUOUS t=%us; pad paused\n",elapsed);}
            struct observed *tmp=prev;prev=curr;curr=tmp;pn=cn;have=1;scans++;
        }else{errors++;selected_valid=0;pad_release(&pad);report("SCAN t=%us failed; retaining prior snapshot, pad paused\n",elapsed);}
        if(elapsed>=WINDOW_SECONDS||attempt==WINDOW_SECONDS)break;
        /* Poll at about 20 Hz between process scans, bounded by the observation window. */
        for(unsigned j=0;j<20;j++){
            if(clock_gettime(CLOCK_MONOTONIC,&now)!=0)break;
            int64_t tick=(int64_t)now.tv_sec-(int64_t)begin.tv_sec-(now.tv_nsec<begin.tv_nsec);
            if(tick>=(int64_t)WINDOW_SECONDS)break;
            if(selected_valid)pad_tick(&pad,tick<0?0u:(unsigned)tick);
            struct timespec delay={0,50000000};nanosleep(&delay,NULL);
        }
    }
    pad_release(&pad);
    report("TIMING snapshot_samples=%u total_ms=%" PRIu64 " max_ms=%" PRIu64 " mean_ms=%.2f; excludes VM and pad calls\n",timed_scans,scan_ms_total,scan_ms_max,timed_scans?(double)scan_ms_total/timed_scans:0.0);
    report("SUMMARY unique_observations=%u last_candidates=%u pad_reads=%u pad_errors=%u pad_disconnected=%u combos=%u\n",ever_unique,candidate_count,pad.reads,pad.errors,pad.disconnected,pad.combos);
    report("END observation t=%us scans=%u errors=%u last_strong=%u last_weak=%u; %s; no target modified or activated\n",elapsed,scans,errors,strong,weak,have?"metadata only":"no successful snapshot");
    free(prev);free(curr);return have?0:2;
}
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
int main(void){
    char path[]="/data/bawertL_Zelda_ELF_Probe_XXXXXX";
    int fd=mkstemp(path);
    if(fd>=0){logfile=fdopen(fd,"w");if(!logfile)close(fd);}
    report("bawertL Zelda ELF Probe v%s\n",BGH_PROBE_VERSION);
    if(logfile)report("log=%s\n",path);else report("log unavailable; stdout only\n");
    report("Diagnostic only: process and VM metadata, read-only controller test, notifications; no game memory contents access, injection, cheats, save or eboot writes.\n");
    probe_image();
    int result=observe();
    if(logfile)fclose(logfile);
    return result;
}
