/* Native host stubs; no game ABI or PS5 execution. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define BGH_GET(v) __atomic_load_n(&(v),__ATOMIC_RELAXED)
#define BGH_SET(v,n) __atomic_store_n(&(v),(n),__ATOMIC_RELAXED)
static int bgh_rupee_on,bgh_magic_on,bgh_fall_on,bgh_dive_on,bgh_depth_on,bgh23_bombs,bgh23_arrows,bgh25_seeds,bgh23_wallet,bgh25_tokens,bgh23_status,bgh25_easy_enabled;
static int bgh_god_on=1,bgh_jump_on=1,bgh23_ohk=1,bgh23_damage_mult=7;
#include "../src/bgh_v025_controls.h"
typedef struct {int unused;} Ctx;
static int counts[5],fail,changes,delta_last,child=1,weapon=1;
static int bgh23_pouch_count(Ctx*c,const char* name){(void)c;if(!strcmp(name,"Item_Token_Gold"))return counts[0];if(!strcmp(name,"Item_DekuSeed"))return counts[1];if(!strcmp(name,"Item_Bomb"))return counts[2];if(!strcmp(name,"Item_Arrow_Normal"))return counts[3];if(!strcmp(name,"Item_Wallet_Large"))return counts[4];if(!strcmp(name,"Weapon_Range_SlingShot"))return weapon;return -1;}
static int bgh23_pouch_change(Ctx*c,const char*name,int delta){(void)c;changes++;delta_last=delta;if(fail)return -1;const char*names[]={"Item_Token_Gold","Item_DekuSeed","Item_Bomb","Item_Arrow_Normal","Item_Wallet_Large"};for(int i=0;i<5;i++)if(!strcmp(name,names[i])){counts[i]+=delta;return 0;}return -1;}
static void hos_log(const char *fmt,...){(void)fmt;}
static int bgh23_gamedata_bool(Ctx*c,unsigned key,int *v){(void)c;(void)key;*v=child;return 1;}
static int hos_oot_is_player(Ctx*c,uint64_t a){(void)c;return a!=0;}
static int bgh24_toggle_age(Ctx*c,uint64_t a){(void)c;(void)a;return 1;}
static int bgh23_teleport(Ctx*c,uint64_t a,unsigned d){(void)c;(void)a;(void)d;return 1;}
static int bgh24_age_request,bgh23_tp_request;
/* This include is produced from the actual patched runtime by test_easy_logic.py. */
#include "runtime_step.h"
int main(void){Ctx c={0};
 for(int id=0;id<17;id++)for(unsigned e=4;e<=32;e*=2){int next=bgh25_navigate(id,e);assert(next>=0&&next<17);}
 unsigned visited=1u<<2;for(int pass=0;pass<17;pass++)for(int id=0;id<17;id++)if(visited&(1u<<id))for(unsigned e=4;e<=32;e*=2)visited|=1u<<bgh25_navigate(id,e);assert(visited==0x1ffffu);
 assert(bgh25_navigate(1,8)==16&&bgh25_navigate(13,8)==10&&bgh25_navigate(16,32)==11&&bgh25_navigate(11,32)==10);
 assert(!bgh25_easy_on());bgh25_easy_toggle();assert(bgh25_easy_on()&&bgh23_wallet&&bgh25_tokens);assert(bgh_god_on&&bgh_jump_on&&bgh23_ohk&&bgh23_damage_mult==7);
 counts[0]=23;counts[1]=5;counts[2]=6;counts[3]=8;
 bgh23_step(&c,1,1000000000LL);assert(counts[4]==1&&bgh25_tokens);
 bgh23_step(&c,1,1500000000LL);assert(counts[0]==100&&delta_last==77&&!bgh25_tokens);
 bgh23_step(&c,1,2000000000LL);counts[1]=0;bgh23_step(&c,1,2500000000LL);assert(counts[1]==5);
 bgh25_easy_toggle();assert(!bgh25_easy_on()&&!bgh_rupee_on&&!bgh_magic_on&&!bgh25_seeds&&counts[0]==100&&counts[4]==1);assert(bgh_god_on&&bgh_jump_on&&bgh23_ohk&&bgh23_damage_mult==7);
 int n=changes;bgh25_fill_tokens(&c);assert(changes==n&&bgh23_status==12);counts[0]=-1;bgh25_fill_tokens(&c);assert(changes==n&&bgh23_status==-8);counts[0]=30;fail=1;bgh25_fill_tokens(&c);assert(counts[0]==30&&bgh23_status==-8);fail=0;
 bgh23_invalidate();bgh25_seeds=1;counts[1]=0;weapon=0;bgh23_step(&c,1,3000000000LL);assert(counts[1]==0);weapon=1;bgh23_step(&c,1,3500000000LL);assert(counts[1]==10);
 child=0;counts[1]=0;bgh23_step(&c,1,4000000000LL);assert(counts[1]==0);
 puts("PASS: navigation reachability; Easy Mode exact group; wallet/token one-shots; ammo refill and age guard; no rollback of permanent items");
}
