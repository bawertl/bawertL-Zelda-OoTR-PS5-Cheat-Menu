/* SPDX-License-Identifier: GPL-3.0-only; shared synthetic test data only. */
#ifndef BGH_REFILL_FIXTURE_H
#define BGH_REFILL_FIXTURE_H
#define H BGH_HEAP_MIN
#define G (H+0x1000)
#define BH (H+0x3000)
#define BT (H+0x4000)
#define IH (H+0x5000)
#define IT (H+0x6000)
#define ACT (H+0x8000)
#define COMP (H+0xa000)
#define MOVE (H+0xe000)
#define RES (H+0xf000)
#define PLAYER (H+0x10000)
#define HP (H+0x15000)
#define CUR (H+0x18000)
#define MAX (H+0x18100)
#define EVM (H+0x19000)
#define HOLDER (H+0x20000)
#define EQUIPOWNER (H+0x22000)
#define EQUIP (H+0x23000)
#define ACT2 (H+0x28000)
#define COMP2 (H+0x2a000)
#define MOVE2 (H+0x2e000)
#define RES2 (H+0x2f000)
#define WRAP (MOVE-0x1d50)
static const uint32_t globals[]={0x4e371d0,0x4e94858,0x4e935b8,0x4e94860,0x4e94368};
static const uint32_t members[]={0x480,0x2e0,0xef8,0x328,0xd70};
struct fixture {unsigned char mem[0x34000];uint64_t globals[5];unsigned writes;int mode,wrong_profile,equip_enabled;};
static void put(unsigned char *p,uint64_t v,size_t n){for(size_t i=0;i<n;i++)p[i]=(unsigned char)(v>>(i*8));}
static void set(struct fixture *f,uint64_t a,uint64_t v,size_t n){assert(a>=H&&a-H+n<=sizeof f->mem);put(f->mem+a-H,v,n);}
static void insert(struct fixture *f,uint64_t table,uint32_t key,unsigned ix){unsigned s=key%32;while(bgh_read_le(f->mem+table-H+s*8,4))s=(s+1)%32;set(f,table+s*8,key,4);set(f,table+s*8+4,ix,4);}
static void init(struct fixture *f){
    memset(f,0,sizeof *f);
    set(f,HOLDER,G,8);set(f,HOLDER+8,EVM,8);f->globals[0]=HOLDER;set(f,HOLDER+members[0],ACT,8);
    set(f,G+8,BGH_MAIN+0x4c1f140,8);set(f,G+16,2,4);set(f,G+24,BH,8);set(f,G+32,BT,8);set(f,G+44,32,4);
    insert(f,BT,BGH_AGE_KEY,0);insert(f,BT,BGH_LOADING_KEY,1);
    set(f,G+0xc8+8,4,4);set(f,G+0xc8+16,IH,8);set(f,G+0xc8+24,IT,8);set(f,G+0xc8+36,32,4);
    uint32_t keys[]={BGH_MAGIC_KEY,BGH_MAGIC_CAP_KEY,BGH_BOMBS_KEY,BGH_BOMBS_CAP_KEY};uint32_t vals[]={100,240,3,20};
    for(unsigned i=0;i<4;i++){insert(f,IT,keys[i],i);set(f,IH+i*40,BGH_INT_VT,8);set(f,IH+i*40+28,vals[i],4);set(f,IH+i*40+32,vals[i],4);}
    set(f,ACT,BGH_PLAYER_VT,8);set(f,ACT+0x270,COMP,8);set(f,COMP+0x320,MOVE,8);set(f,MOVE+24,ACT,8);set(f,MOVE-0x1d50,0x84b6c460,8);set(f,MOVE-0x1d50+16,RES,8);memcpy(f->mem+RES-H+88,"Player",7);
    set(f,COMP+0x358,PLAYER,8);set(f,PLAYER,0x84b6dfc0,8);set(f,PLAYER+24,ACT,8);set(f,PLAYER+0x1bb0,BGH_MAGIC_KEY,4);set(f,PLAYER+0x1bb4,BGH_MAGIC_CAP_KEY,4);set(f,PLAYER+0x1bbc,100,4);
    set(f,COMP+0x2b8,HP,8);set(f,HP,BGH_WRAPPER_VT,8);set(f,HP+24,ACT,8);set(f,HP+0x1c10,CUR,8);set(f,HP+0x1c18,MAX,8);set(f,CUR,BGH_PARAM_VT,8);set(f,MAX,BGH_PARAM_VT,8);set(f,CUR+8,8,4);set(f,MAX+8,12,4);
}
static int read_mem(void *opaque,uint64_t host,void *buf,size_t n){
    struct fixture *f=opaque;uint64_t a=host-BGH_HOST_BASE;
    if(a>=H&&a-H+n<=sizeof f->mem){memcpy(buf,f->mem+a-H,n);return 0;}
    memset(buf,0,n);
    if(a==BGH_MAIN&&n==8){put(buf,1,4);put((unsigned char*)buf+4,0x3c4705c,4);}
    else if(a==BGH_MAIN+0x3c4705c&&n==16){const unsigned char signature[]={0x4d,0x4f,0x44,0x30,0x54,0x67,0x03,0x01,0x24,0xfb,0x0f,0x01,0x6c,0x34,0x25,0x01};memcpy(buf,signature,16);if(f->wrong_profile)((unsigned char*)buf)[3]=0;}
    else if(a==BGH_GAMEDATA_SLOT)put(buf,HOLDER,n);
    else if(a==BGH_EVENT_SLOT)put(buf,HOLDER+8,n);
    else if(a==BGH_MAIN+0x4c7e0d0&&f->equip_enabled)put(buf,HOLDER+16,n);
    else for(unsigned i=0;i<5;i++)if(a==BGH_MAIN+globals[i])put(buf,f->globals[i],n);
    return 0;
}
static int write_mem(void *opaque,uint64_t host,const void *buf,size_t n){
    struct fixture *f=opaque;uint64_t a=host-BGH_HOST_BASE;f->writes++;
    assert((a==CUR+8&&n==4)||(a==PLAYER+0x1bbc&&n==4)||(a==IH+2*40+28&&n==8));
    if(f->mode==1)return -17;
    if(f->mode==2)return 0;
    if(f->mode==3)memcpy(f->mem+a-H,buf,1);else memcpy(f->mem+a-H,buf,n);
    return 0;
}
static struct vm_region maps[]={{BGH_HOST_BASE+BGH_MAIN,BGH_HOST_BASE+BGH_MAIN+0x5000000,1,0},{BGH_HOST_BASE+H,BGH_HOST_BASE+H+0x34000,3,0}};
static struct bgh_read_context ctx(struct fixture *f){return (struct bgh_read_context){.maps=maps,.map_count=2,.copyout=read_mem,.opaque=f,.max_calls=512,.max_bytes=16384};}
#endif
