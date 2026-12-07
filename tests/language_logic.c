/* Native host test of the actual language storage and navigation helpers. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#define BGH26_LANG_FILE "bgh_language.txt"
#define BGH_GET(v) __atomic_load_n(&(v),__ATOMIC_RELAXED)
#define BGH_SET(v,n) __atomic_store_n(&(v),(n),__ATOMIC_RELAXED)
static int bgh_rupee_on,bgh_magic_on,bgh_fall_on,bgh_dive_on,bgh_depth_on,bgh23_bombs,bgh23_arrows,bgh25_seeds,bgh23_wallet,bgh25_tokens,bgh23_status,bgh25_easy_enabled;
#include "../src/bgh_v025_controls.h"
#include "../src/bgh_v026_language.h"
static void reload(void){bgh26_loaded=0;bgh26_de=0;bgh26_save_failed=0;bgh26_load();}
int main(void){
 remove(BGH26_LANG_FILE);remove(BGH26_LANG_FILE ".tmp");
 reload();assert(!bgh26_language());
 bgh26_select(1);assert(bgh26_language()&&!bgh26_language_error());reload();assert(bgh26_language());
 bgh26_select(0);assert(!bgh26_language()&&!bgh26_language_error());reload();assert(!bgh26_language());
 FILE *f=fopen(BGH26_LANG_FILE,"wb");assert(f);fputs("bad\n",f);fclose(f);reload();assert(!bgh26_language());
 assert(mkdir(BGH26_LANG_FILE ".tmp",0700)==0);bgh26_select(1);assert(bgh26_language()&&bgh26_language_error());assert(rmdir(BGH26_LANG_FILE ".tmp")==0);reload();assert(!bgh26_language());
 assert(bgh26_navigate(2,4)==17&&bgh26_navigate(7,4)==18);assert(bgh26_navigate(17,32)==18&&bgh26_navigate(18,16)==17);assert(bgh26_navigate(17,8)==2&&bgh26_navigate(18,8)==7);
 unsigned seen=1u<<2;for(int pass=0;pass<19;pass++)for(int id=0;id<19;id++)if(seen&(1u<<id))for(unsigned e=4;e<=32;e*=2){int next=bgh26_navigate(id,e);assert(next>=0&&next<19);seen|=1u<<next;}assert(seen==0x7ffffu);
 remove(BGH26_LANG_FILE);puts("PASS: EN default, DE and EN persist across simulated reload, invalid file fallback, save error, all 19 selections reachable");
}
