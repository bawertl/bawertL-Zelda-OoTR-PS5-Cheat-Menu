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
/* Metadata only, not a read or write of target process memory. The SDK's
 * kinfo_vmentry is variable sized (path may be truncated). */
static void probe_maps(pid_t pid, uint32_t expected_app_id) {
    app_info_t info; memset(&info,0,sizeof info);
    if(sceKernelGetAppInfo(pid,&info)!=0 || !target_title(info.title_id) || info.app_id!=expected_app_id){
        report("VM map skipped: target identity changed\n");return;
    }
    int mib[4]={CTL_KERN,KERN_PROC,KERN_PROC_VMMAP,pid};
    size_t n=0;
    if(sysctl(mib,4,NULL,&n,NULL,0)!=0){report("VM map size query refused: errno=%d\n",errno);return;}
    if(n==0||n>32u*1024u*1024u){report("VM map size out of range\n");return;}
    unsigned char *buf=malloc(n);if(!buf){report("VM map allocation failed\n");return;}
    size_t used=n;
    if(sysctl(mib,4,buf,&used,NULL,0)!=0){report("VM map query failed: errno=%d\n",errno);free(buf);return;}
    memset(&info,0,sizeof info);
    if(used>n || sceKernelGetAppInfo(pid,&info)!=0 || !target_title(info.title_id) || info.app_id!=expected_app_id){report("VM map discarded: target identity or length changed\n");free(buf);return;}
    size_t pos=0, count=0;
    const size_t head=offsetof(struct kinfo_vmentry,kve_path);
    while(pos<used){
        if(used-pos<head){report("VM map truncated\n");break;}
        struct kinfo_vmentry vm;memset(&vm,0,sizeof vm);memcpy(&vm,buf+pos,head);
        size_t rec=(size_t)vm.kve_structsize;
        if(!record_ok(used-pos,rec,head)){report("VM map record invalid\n");break;}
        size_t plen=rec-head;if(plen>sizeof vm.kve_path)plen=sizeof vm.kve_path;
        if(plen)memcpy(vm.kve_path,buf+pos+head,plen);
        pos+=rec;count++;
        if(vm.kve_end<=vm.kve_start)continue;
        if(count>4096){report("VM map record output limit reached\n");break;}
        report("MAP %016" PRIx64 "-%016" PRIx64 " prot=%x type=%d fileoff=%" PRIx64 " path=%.*s\n",vm.kve_start,vm.kve_end,(unsigned)vm.kve_protection,vm.kve_type,vm.kve_offset,(int)plen,vm.kve_path);
    }
    report("VM map records observed=%zu; metadata only\n",count);free(buf);
}
static int probe_process(void) {
    int mib[4]={CTL_KERN,KERN_PROC,KERN_PROC_PROC,0};
    for(int attempt=0;attempt<3;attempt++) {
        size_t n=0;
        if(sysctl(mib,4,NULL,&n,NULL,0)!=0) {report("process query size failed: errno=%d\n",errno);return -1;}
        if(n==0 || n>64u*1024u*1024u) {report("unexpected process data size\n");return -1;}
        unsigned char *buf=malloc(n);
        if(!buf){report("allocation failed\n");return -1;}
        size_t used=n;
        if(sysctl(mib,4,buf,&used,NULL,0)!=0){int e=errno;free(buf);if(e==ENOMEM)continue;report("process query failed: errno=%d\n",e);return -1;}
        if(used>n){free(buf);report("invalid process data length\n");return -1;}
        size_t pos=0; int matches=0, queried=0; pid_t target_pid=0; uint32_t target_app=0;
        while(pos<used){
            if(used-pos<sizeof(struct kinfo_proc)){free(buf);report("truncated process record\n");return -1;}
            struct kinfo_proc ki; memcpy(&ki,buf+pos,sizeof ki);
            if(!record_ok(used-pos,(size_t)ki.ki_structsize,sizeof ki)){free(buf);report("invalid process record\n");return -1;}
            pos+=(size_t)ki.ki_structsize;
            if(ki.ki_pid<=0)continue;
            app_info_t info;memset(&info,0,sizeof info);
            if(sceKernelGetAppInfo(ki.ki_pid,&info)!=0)continue;
            queried++;
            if(!target_title(info.title_id))continue;
            matches++;target_pid=ki.ki_pid;target_app=info.app_id;
            report("TARGET title=PPSA93339 pid=%d app_id=%" PRIu32 " type=%" PRIu32 " command=%.*s\n",(int)ki.ki_pid,info.app_id,info.app_type,(int)sizeof ki.ki_comm,ki.ki_comm);
        }
        free(buf);
        report("app-info queries succeeded=%d; target matches=%d\n",queried,matches);
        if(matches==0)report("No matching running title reported; not proof that the game is absent.\n");
        if(matches>1)report("Multiple matches; no process selected.\n");
        if(matches==1)probe_maps(target_pid,target_app);
        return matches;
    }
    report("Process list changed repeatedly; retry later.\n");return -1;
}
static void probe_image(void){
    const char *path="/data/homebrew/PPSA93339/eboot.bin";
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
    report("Diagnostic only: no game memory contents access, injection, cheats, save or eboot writes.\n");
    int matches=probe_process();probe_image();
    report("END: %s\n",matches==1?"one title match, integration not verified":matches<0?"process query failed":"target not uniquely identified");
    if(logfile)fclose(logfile);
    return matches==1?0:1;
}
