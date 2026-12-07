/* Native host stub: checks the PS5 adaptation's control flow, not game ABI. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stddef.h>
#include <stdarg.h>
typedef struct { uint64_t x[32]; } Ctx;
typedef void (*A64Fn)(Ctx*);
#define BGH23_OOT_GAMEDATA_SLOT 0x84c9e180ULL
#define AGE 0xcea220d3u
static unsigned char mem[16384];
static int event,loading,menu,player=1,accept=1,have_age=1,have_map=1,corrupt_rollback;
static unsigned requests,last_target;
static uint64_t mgr=0x100,table=0x200,entries=0x400,age=0x400+22,map=0x500;
static int hos_mem_region(uint64_t a,size_t n){return a>0&&a<sizeof mem&&n<=sizeof mem-a;}
static uint64_t bgh_rd64(uint64_t a){uint64_t x=0;if(hos_mem_region(a,8))memcpy(&x,mem+a,8);return x;}
static uint32_t bgh_rd32(uint64_t a){uint32_t x=0;if(hos_mem_region(a,4))memcpy(&x,mem+a,4);return x;}
static void put32(uint64_t a,uint32_t x){assert(hos_mem_region(a,4));memcpy(mem+a,&x,4);}
static void put64(uint64_t a,uint64_t x){assert(hos_mem_region(a,8));memcpy(mem+a,&x,8);}
static uint64_t bgh23_singleton(Ctx*c,uint64_t s){(void)c;(void)s;return mgr;}
static void get_map(Ctx*c){put64(c->x[1],map);c->x[0]=have_map;}
static A64Fn a64_lookup(uint64_t a){return a==0x80cd0ea0ULL?get_map:NULL;}
static void recomp_store64_sp(Ctx*c,uint64_t a,uint64_t x){(void)c;put64(a,x);}
static uint64_t recomp_load64(Ctx*c,uint64_t a){(void)c;return bgh_rd64(a);}
static unsigned recomp_load8(Ctx*c,uint64_t a){(void)c;assert(hos_mem_region(a,1));return mem[a];}
static void recomp_store8(Ctx*c,uint64_t a,unsigned x){(void)c;assert(hos_mem_region(a,1));mem[a]=x;}
static int bgh23_gamedata_bool(Ctx*c,uint32_t key,int*out){(void)c;if(key==AGE){*out=mem[age];return have_age;}*out=loading;return 1;}
static int hos_oot_is_player(Ctx*c,uint64_t a){(void)c;(void)a;return player;}
static int bgh_events(void){return event;}
static int hos_oot_menu_open(void){return menu;}
static void hos_log(const char *fmt,...){(void)fmt;}
typedef struct {const char*child_banc,*adult_banc;} Bgh23Destination;
static const Bgh23Destination bgh23_destinations[]={{"Kokiri","KokiriAdult"},{"Field","Field"},{"OnlyChild",NULL},{"Market","MarketAdult"}};
static int bgh23_teleport(Ctx*c,uint64_t a,unsigned dest){(void)c;(void)a;requests++;last_target=dest;if(corrupt_rollback)put32(mgr+44,0);return accept;}
#include "../src/bgh_v024_age.h"
static void reset(Ctx*c){memset(mem,0,sizeof mem);memset(c,0,sizeof *c);c->x[31]=0x1000;event=loading=menu=corrupt_rollback=0;player=accept=have_age=have_map=1;requests=0;put32(mgr+44,8);put64(mgr+32,table);put64(mgr+24,entries);put32(mgr+16,1);put32(table+(AGE%8)*8,AGE);mem[age]=1;strcpy((char*)mem+map,"Field");}
int main(void){Ctx c;reset(&c);Ctx initial=c;assert(bgh24_toggle_age(&c,1)==1&&mem[age]==0&&requests==1&&last_target==1);assert(!memcmp(&c,&initial,sizeof c));assert(bgh24_toggle_age(&c,1)==1&&mem[age]==1&&requests==2);reset(&c);strcpy((char*)mem+map,"OnlyChild");assert(bgh24_toggle_age(&c,1)==1&&last_target==3);reset(&c);accept=0;assert(bgh24_toggle_age(&c,1)==0&&mem[age]==1&&requests==1);reset(&c);accept=0;corrupt_rollback=1;assert(bgh24_toggle_age(&c,1)==-1);reset(&c);event=1;assert(!bgh24_toggle_age(&c,1)&&mem[age]==1&&!requests);reset(&c);loading=1;assert(!bgh24_toggle_age(&c,1)&&!requests);reset(&c);menu=1;assert(!bgh24_toggle_age(&c,1)&&!requests);reset(&c);player=0;assert(!bgh24_toggle_age(&c,1)&&!requests);reset(&c);have_age=0;assert(!bgh24_toggle_age(&c,1)&&!requests);reset(&c);have_map=0;assert(!bgh24_toggle_age(&c,1)&&!requests);reset(&c);put32(table+(AGE%8)*8+4,2);assert(!bgh24_toggle_age(&c,1)&&!requests);puts("PASS: child/adult, map selection, fallback, rollback, unsafe states and invalid entry rejection (host stubs)");}
