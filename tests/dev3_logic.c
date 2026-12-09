/* Synthetic C host tests, not a PS5 runtime test. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#define BGH_GET(v) __atomic_load_n(&(v),__ATOMIC_RELAXED)
#define BGH_SET(v,n) __atomic_store_n(&(v),(n),__ATOMIC_RELAXED)
static int bgh23_status,bgh28_song_request,bgh28_fly,menu_block;
static uint64_t bgh28_fly_axes;static int64_t bgh28_fly_input_ns,bgh_play_ns=1000000000,clock_ns=1000000000;
volatile uint64_t hos_oc_note_bits;volatile int hos_oc_wait,hos_oc_last_kind;volatile unsigned hos_oc_beat;
static int bgh_menu_block(void){return menu_block;}
static int64_t hos_now_ns(void){return clock_ns;}
static int bgh_ready_build(void){return 1;}static int hos_oot_menu_open(void){return 0;}static int bgh_events(void){return 0;}
static uint64_t bgh28_legacy_input(uint64_t x,int blocked){(void)blocked;return x;}
#include "../src/bgh_v027d3_custom.h"
#include "../src/bgh_v027d3_input.h"
#include "../src/bgh_v027d3_navigation.h"
static uint64_t call(uint64_t buttons,int blocked,int64_t t,int live){hos_oc_note_bits=0;hos_oc_beat++;return bgh28_song_input(buttons,blocked,t,live);}
int main(void){
    unsigned seen=1u<<20;for(int p=0;p<32;p++)for(int id=0;id<32;id++)if(seen&(1u<<id))for(unsigned e=4;e<=32;e*=2){int next=bgh28_navigate(0,id,e);assert(next>=0&&next<32);seen|=1u<<next;}
    for(int k=0;k<6;k++)assert(seen&(1u<<bgh28_home[k]));for(int k=22;k<=27;k++)assert(seen&(1u<<k));assert(seen&(1u<<17));assert(seen&(1u<<18));assert(seen&(1u<<31));
    for(int page=3;page<=4;page++){const int*ids=page==3?bgh28_player:bgh28_equipment;int id=ids[0];for(int k=1;k<(page==3?9:8);k++){id=bgh28_navigate(page,id,8);assert(id==ids[k]);}assert(bgh28_navigate(page,id,8)==ids[0]);}
    assert(!bgh29_parse_custom("LRAY",4));assert(!bgh29_parse_custom("LRAYXLR?",8));assert(!bgh29_parse_custom("LRAYXLRAY",9));
    bgh29_custom=bgh29_parse_custom("L R A Y X L R A",15);assert(bgh29_custom);
    for(int song=0;song<7;song++){
        int64_t t=1000000000LL;hos_oc_wait=0;hos_oc_last_kind=0;menu_block=1;bgh28_song_request=song+1;
        assert(call(1,1,t,1)==1&&bgh28_song_stage==0);menu_block=0;t+=10000000;
        assert(call(0,0,t,1)==(1ULL<<12));t+=200000000;assert(call(0,0,t,1)==0);
        hos_oc_wait=1;hos_oc_last_kind=0;t+=10000000;
        assert(call(0,1,t,0)==0);t+=250000000;assert(call(0,1,t,0)==0);t+=249000000;assert(call(0,1,t,0)==0);t+=1000000;
        for(int i=0;i<(song==6?8:6);i++){
            unsigned expected=song==6?(bgh29_custom>>(i*3))&7u:bgh28_songs[song][i%3];uint64_t note=call(0,1,t,0);assert(note==bgh28_notes[expected]);assert(hos_oc_note_bits==(1ULL<<expected));
            t+=160000000;assert(call(0,1,t,0)==0);t+=120000000;assert(call(0,1,t,0)==0);t+=1000000;
        }
        assert(bgh28_song_id==-1&&bgh23_status==15);
    }
    hos_oc_wait=0;bgh28_song_request=1;assert(call(0,0,1000000000,1)==(1ULL<<12));assert(call(1,0,1010000000,1)==1&&bgh23_status==-10);
    bgh28_song_request=1;assert(call(0,0,1000000000,1)==(1ULL<<12));hos_oc_wait=1;hos_oc_last_kind=2;assert(call(0,1,1200000000,1)==0&&bgh23_status==-10);
    hos_oc_wait=0;hos_oc_last_kind=0;bgh28_song_request=1;assert(call(0,0,1000000000,1)==(1ULL<<12));assert(call(0,0,5000000000,1)==0&&bgh23_status==-10);
    int32_t stick[4]={10000,-20000,321,123};bgh28_fly=1;assert(bgh_zelda_input((1ULL<<9)|1,0,stick)==1);assert(!stick[0]&&!stick[1]&&stick[2]==321&&stick[3]==123);assert((int16_t)bgh28_fly_axes==10000&&(int16_t)(bgh28_fly_axes>>16)==-20000&&(int16_t)(bgh28_fly_axes>>32)==1);
    stick[0]=10000;assert(bgh_zelda_input(1ULL<<8,1,stick)==(1ULL<<8)&&stick[0]==10000&&bgh28_fly_axes==0);
    bgh28_fly=2;stick[0]=10000;stick[1]=1000;assert(bgh_zelda_input(1ULL<<9,0,stick)==(1ULL<<9));assert((int16_t)(bgh28_fly_axes>>32)==0&&!stick[0]&&!stick[1]);
    puts("PASS: all home/category IDs reachable, six fixed and one custom song sequence, ready delay, release/lesson/timeout cancellation, flight axes and blocked input");
}
