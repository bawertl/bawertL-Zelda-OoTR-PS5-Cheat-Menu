/* SPDX-License-Identifier: GPL-3.0-only
 * Synthetic, local fixtures. No console/game access. */
#include "../game_read_probe.h"
#include <assert.h>
#include <stdio.h>
#define HOLDER UINT64_C(0x90000000)
#define MANAGER UINT64_C(0x90000100)
#define TABLE UINT64_C(0x90001000)
#define ENTRIES UINT64_C(0x90002000)
#define EVENT_HOLDER UINT64_C(0x90003000)
#define EVENT_MANAGER UINT64_C(0x90003100)
#define TABLE_SIZE 32u
struct fixture {
    unsigned char mem[0x4000];
    unsigned calls,mode;
    int child,loading;
};
static void put(unsigned char *p,uint64_t v,size_t n){for(size_t i=0;i<n;i++)p[i]=(unsigned char)(v>>(i*8));}
static void init(struct fixture *f){
    memset(f,0,sizeof *f);f->child=1;
    put(f->mem,MANAGER,8);put(f->mem+0x100+16,2,4);put(f->mem+0x100+24,ENTRIES,8);
    put(f->mem+0x100+32,TABLE,8);put(f->mem+0x100+44,TABLE_SIZE,4);
    unsigned a=BGH_AGE_KEY%TABLE_SIZE,b=BGH_LOADING_KEY%TABLE_SIZE;assert(a!=b);
    put(f->mem+0x1000+a*8,BGH_AGE_KEY,4);put(f->mem+0x1000+a*8+4,0,4);
    put(f->mem+0x1000+b*8,BGH_LOADING_KEY,4);put(f->mem+0x1000+b*8+4,1,4);
    f->mem[0x2000+22]=1;f->mem[0x2000+24+22]=0;
    put(f->mem+0x3000,EVENT_MANAGER,8);
}
static int copy(void *opaque,uint64_t addr,void *buf,size_t n){
    struct fixture *f=opaque;f->calls++;assert(addr>=BGH_HOST_BASE);
    uint64_t a=addr-BGH_HOST_BASE;
    if(f->mode==1)return -17;
    if(f->mode==2)return 0; /* no data copied despite success */
    unsigned char raw[8];const unsigned char *src=NULL;
    if(a==BGH_GAMEDATA_SLOT||a==BGH_EVENT_SLOT){assert(n==8);put(raw,a==BGH_GAMEDATA_SLOT?HOLDER:EVENT_HOLDER,8);src=raw;}
    else{assert(a>=HOLDER&&a-HOLDER+n<=sizeof f->mem);src=f->mem+(a-HOLDER);}
    memcpy(buf,src,f->mode==3?n-1:n); /* short copy despite success */
    if(f->mode==4&&f->calls==2)((unsigned char*)buf)[0]^=1;
    if(f->mode==5&&a==BGH_GAMEDATA_SLOT&&f->calls>10)put(buf,HOLDER+8,8);
    return 0;
}
static const struct vm_region maps[]={
    {.start=BGH_HOST_BASE+BGH_EVENT_SLOT,.end=BGH_HOST_BASE+BGH_GAMEDATA_SLOT+8,.prot=3},
    {.start=BGH_HOST_BASE+HOLDER,.end=BGH_HOST_BASE+HOLDER+0x4000,.prot=1}};
static struct bgh_read_context context(struct fixture *f){return (struct bgh_read_context){.maps=maps,.map_count=2,.copyout=copy,.opaque=f};}
int main(void){
    struct fixture f;init(&f);struct bgh_read_context c=context(&f);
    struct bgh_game_sample s=bgh_read_game(&c);
    assert(s.result==BGH_READ_OK&&s.coherent&&s.age==1&&s.loading==0&&s.event_result==BGH_READ_OK&&s.event_active==0);
    assert(c.calls==f.calls&&c.calls<=BGH_READ_CAP&&c.bytes<=BGH_READ_BYTES_CAP);
    init(&f);f.mem[0x2000+22]=0;f.mem[0x2000+24+22]=1;put(f.mem+0x3100+104,0x1000,8);c=context(&f);s=bgh_read_game(&c);
    assert(s.coherent&&s.age==0&&s.loading==1&&s.event_active==1);
    for(unsigned mode=1;mode<=5;mode++){
        init(&f);f.mode=mode;c=context(&f);s=bgh_read_game(&c);
        assert(!s.coherent&&s.age==-1&&s.loading==-1);
        if(mode==1){assert(c.calls==1&&c.backend_rc==-17);uint64_t v=0;assert(bgh_read_u64(&c,BGH_GAMEDATA_SLOT,&v)==BGH_READ_BACKEND&&c.calls==1);}
        if(mode>=2&&mode<=4)assert(s.result==BGH_READ_UNSTABLE);
    }
    init(&f);put(f.mem+0x100+44,BGH_TABLE_CAP+1,4);c=context(&f);s=bgh_read_game(&c);assert(s.result==BGH_READ_LAYOUT&&!s.coherent);
    init(&f);f.mem[0x2000+22]=2;c=context(&f);s=bgh_read_game(&c);assert(s.result==BGH_READ_LAYOUT&&!s.coherent);
    init(&f);put(f.mem+0x1000+(BGH_AGE_KEY%TABLE_SIZE)*8+4,2,4);c=context(&f);s=bgh_read_game(&c);assert(s.result==BGH_READ_LAYOUT&&!s.coherent);
    init(&f);put(f.mem,UINT64_MAX,8);c=context(&f);s=bgh_read_game(&c);assert(s.result==BGH_READ_LAYOUT&&c.calls==4);
    init(&f);c=context(&f);c.map_count=0;s=bgh_read_game(&c);assert(s.result==BGH_READ_RANGE&&c.calls==0);
    init(&f);struct vm_region restricted=maps[0];restricted.prot=2;c=context(&f);c.maps=&restricted;c.map_count=1;s=bgh_read_game(&c);assert(s.result==BGH_READ_RANGE&&c.calls==0);
    restricted=maps[0];restricted.end=BGH_HOST_BASE+BGH_GAMEDATA_SLOT+7;c=context(&f);c.maps=&restricted;c.map_count=1;s=bgh_read_game(&c);assert(s.result==BGH_READ_RANGE&&c.calls==0);
    c=context(&f);uint64_t v=99;assert(bgh_read_u64(&c,BGH_GUEST_LIMIT-4,&v)==BGH_READ_RANGE&&v==99);c.calls=BGH_READ_CAP-1;assert(bgh_read_u64(&c,BGH_GAMEDATA_SLOT,&v)==BGH_READ_BUDGET&&v==99);
    init(&f);for(unsigned i=0;i<TABLE_SIZE;i++){put(f.mem+0x1000+i*8,0x1234,4);put(f.mem+0x1000+i*8+4,0,4);}c=context(&f);s=bgh_read_game(&c);assert(s.result==BGH_READ_LIMIT&&!s.coherent&&c.calls<=BGH_READ_CAP);
    puts("Read-only candidate tests: mapping, bounds, partial/no-copy, unstable identity, named bools, malformed layout, lookup budget and backend failure passed");return 0;
}
