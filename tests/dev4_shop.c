/* Native API mock, not real item grants. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define BGH_GET(v) __atomic_load_n(&(v),__ATOMIC_RELAXED)
#define BGH_SET(v,n) __atomic_store_n(&(v),(n),__ATOMIC_RELAXED)
typedef struct {int dummy;} Ctx;
static int bgh23_status,counts[19],calls,delay,deny,last_amount,last_item;
static int hos_oot_is_player(Ctx*c,uint64_t a){return a==1;}
static void hos_log(const char *fmt,...){(void)fmt;}
#include "../src/bgh_v027d4_catalog.h"
#include "../src/bgh_v027d4_shop.h"
static int item(const char *name){for(int i=0;i<BGH30_COUNT;i++)if(!strcmp(bgh30_goods[i].key,name))return i;return -1;}
static int bgh23_pouch_count(Ctx*c,const char*n){int i=item(n);return i>=0?counts[i]:-1;}
static int bgh23_pouch_change(Ctx*c,const char*n,int amount){++calls;last_item=item(n);last_amount=amount;if(deny)return -1;if(!delay)counts[last_item]+=amount;return 0;}
static void req(int i,int amount){bgh30_request=((i+1)<<8)|amount;}
int main(void){Ctx c={0};assert(sizeof bgh30_goods/sizeof bgh30_goods[0]==BGH30_COUNT);for(int i=0;i<BGH30_COUNT;i++){int n=calls;req(i,5);assert(bgh30_shop_step(&c,1,1));assert(bgh23_status==17&&calls==n+1&&last_item==i&&last_amount==(bgh30_goods[i].kind?5:1));assert(!bgh30_request);}
int n=calls;req(0,1);assert(!bgh30_shop_step(&c,1,2)&&bgh23_status==18&&calls==n);
delay=1;req(7,3);assert(bgh30_shop_step(&c,1,3)&&bgh30_request);n=calls;assert(!bgh30_shop_step(&c,1,4)&&calls==n);counts[7]+=3;assert(!bgh30_shop_step(&c,1,5)&&bgh23_status==17&&!bgh30_request);
req(8,3);assert(bgh30_shop_step(&c,1,6));assert(!bgh30_shop_step(&c,1,2000000007LL)&&bgh23_status==-13&&!bgh30_request);
req(9,3);assert(bgh30_shop_step(&c,1,8));bgh30_cancel();assert(!bgh30_request&&bgh23_status==-12);deny=1;req(10,3);assert(bgh30_shop_step(&c,1,9)&&bgh23_status==-12);req(99,1);assert(!bgh30_shop_step(&c,1,10)&&bgh23_status==-12);req(0,0);assert(!bgh30_shop_step(&c,1,11)&&bgh23_status==-12);puts("PASS: 19 item keys, quantity, no duplicates, deferred verification, denial, timeout, cancellation");}
