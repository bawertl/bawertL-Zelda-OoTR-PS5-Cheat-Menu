/* Native host tests with synthetic game objects, not a PS5 runtime test. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define BGH_GET(v) __atomic_load_n(&(v),__ATOMIC_RELAXED)
#define BGH_SET(v,n) __atomic_store_n(&(v),(n),__ATOMIC_RELAXED)
static int bgh_rupee_on,bgh_magic_on,bgh_fall_on,bgh_dive_on,bgh_depth_on,bgh23_bombs,bgh23_arrows,bgh25_seeds,bgh23_wallet,bgh25_tokens,bgh23_status,bgh25_easy_enabled,bgh23_damage_mult=1;
#include "../src/bgh_v027_controls.h"
#include "../src/bgh_v027_navigation.h"
typedef struct { uint64_t x[32]; } Ctx;
typedef void (*A64Fn)(Ctx *);
static int available=1,called;static unsigned seconds;
static uint64_t bgh_rd64(uint64_t a){if(!available)return 0;return a==0x84c9e898ULL?0x1000:a==0x1000?0x2000:a==0x2510?0x3000:0;}
static void stub_time(Ctx*c){assert(c->x[0]==0x2000);seconds=(unsigned)c->x[1];called++;c->x[0]=0;c->x[1]=0;}
static A64Fn a64_lookup(uint64_t a){return available&&a==0x834722d0ULL?stub_time:0;}
#include "../src/bgh_v027_time.h"
int main(void){
    bgh25_easy_toggle();assert(bgh25_easy_on()&&bgh23_damage_mult==2&&bgh23_wallet&&bgh25_tokens);
    bgh25_easy_toggle();assert(!bgh25_easy_on()&&bgh23_damage_mult==1&&!bgh23_wallet&&!bgh25_tokens);
    bgh25_easy_toggle();bgh23_damage_mult=5;assert(!bgh25_easy_on());bgh25_easy_toggle();assert(bgh25_easy_on()&&bgh23_damage_mult==2);bgh25_easy_toggle();
    unsigned seen=1u<<2;for(int pass=0;pass<20;pass++)for(int id=0;id<20;id++)if(seen&(1u<<id))for(unsigned e=4;e<=32;e*=2){int next=bgh27_navigate(id,e);assert(next>=0&&next<20);seen|=1u<<next;}assert(seen==0xfffff);
    assert(bgh27_navigate(11,32)==19&&bgh27_navigate(19,32)==10&&bgh27_navigate(19,16)==11);
    Ctx c={{0}},before;c.x[0]=123;c.x[1]=456;before=c;
    for(int h=0;h<24;h+=6){assert(bgh27_set_time(&c,h));assert(seconds==(unsigned)h*3600&&memcmp(&c,&before,sizeof c)==0);}
    assert(called==4);assert(!bgh27_set_time(&c,24));assert(!bgh27_set_time(&c,-1));available=0;assert(!bgh27_set_time(&c,6));assert(called==4);
    puts("PASS: Easy Mode 2x/1x, 20 selectable IDs reachable, all four time requests, context restoration, invalid/unavailable requests refused");
}
