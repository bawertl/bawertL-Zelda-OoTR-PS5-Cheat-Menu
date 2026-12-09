/* SPDX-License-Identifier: GPL-3.0-only */
/* Guest Npad bits, as defined in Oberon v3.0.0 host/nn_hid.c. */
extern volatile uint64_t hos_oc_note_bits;
extern volatile int hos_oc_wait,hos_oc_last_kind;
extern volatile unsigned hos_oc_beat;
static int bgh28_input_lock;
static int bgh28_song_id=-1,bgh28_song_stage,bgh28_song_note,bgh28_song_emitted;
static int64_t bgh28_song_since,bgh28_song_deadline,bgh28_song_phase;
static unsigned bgh28_song_beat;
static uint32_t bgh29_play_custom;
static int bgh29_song_count(void){return bgh28_song_id==6?8:6;}
static const unsigned char bgh28_songs[6][3]={{3,4,2},{4,3,2},{1,2,3},{2,1,4},{2,0,1},{0,1,4}};
static const uint64_t bgh28_notes[5]={1ULL<<6,1ULL<<7,1ULL<<0,1ULL<<3,1ULL<<2};
static void bgh28_song_finish(int status){
    bgh28_song_id=-1;bgh28_song_stage=0;bgh28_song_note=0;bgh28_song_emitted=0;
    BGH_SET(bgh23_status,status);
}
/* Input macros do not set quest flags or change inventory. Normal layout only.
 * Start in live gameplay; wait for native note-ready flag; never drive a lesson.
 * Physical input, another menu, timeouts, stale note beat cancel. */
static uint64_t bgh28_song_input(uint64_t buttons,int blocked,int64_t now,int live){
    int req=__atomic_exchange_n(&bgh28_song_request,0,__ATOMIC_ACQ_REL);
    if(req){bgh29_play_custom=BGH_GET(bgh29_custom);bgh28_song_id=req-1;bgh28_song_stage=0;bgh28_song_note=0;bgh28_song_emitted=0;bgh28_song_deadline=now+3500000000LL;}
    if(bgh28_song_id<0)return buttons;
    if(bgh28_song_id>=7||(bgh28_song_id==6&&!(bgh29_play_custom&(1u<<24)))||now>=bgh28_song_deadline){bgh28_song_finish(-10);return buttons;}
    if(bgh_menu_block()){
        if(bgh28_song_stage)bgh28_song_finish(-10);
        return buttons;
    }
    if(bgh28_song_stage==0){
        if(blocked||!live||hos_oc_wait!=0){bgh28_song_finish(-10);return buttons;}
        if(buttons)return buttons; /* wait for confirm to be released */
        bgh28_song_stage=1;bgh28_song_since=now;bgh28_song_phase=now;
    }
    if(buttons||hos_oc_note_bits){bgh28_song_finish(-10);return buttons;}
    if(bgh28_song_stage==1){
        if(hos_oc_wait==1&&hos_oc_last_kind!=2){
            bgh28_song_stage=4;bgh28_song_phase=now;bgh28_song_since=now;bgh28_song_beat=hos_oc_beat;bgh28_song_deadline=now+3500000000LL;
        }else if(hos_oc_wait!=0||blocked){bgh28_song_finish(-10);return buttons;}
        else return live&&now-bgh28_song_phase<140000000LL?1ULL<<12:0;
    }
    if(bgh28_song_stage>=2){
        if(hos_oc_wait!=1||hos_oc_last_kind==2){
            bgh28_song_finish(bgh28_song_note==bgh29_song_count()-1&&bgh28_song_emitted?15:-10);return buttons;
        }
        if(hos_oc_beat!=bgh28_song_beat){bgh28_song_beat=hos_oc_beat;bgh28_song_since=now;}
        if(now-bgh28_song_since>500000000LL){bgh28_song_finish(-10);return buttons;}
        /* Native note context must stay ready for 500 ms before the first press.
         * Start each note's hold clock only when it is actually emitted. */
        if(bgh28_song_stage==4){if(now-bgh28_song_phase<500000000LL)return 0;bgh28_song_stage=2;bgh28_song_emitted=0;}
        if(bgh28_song_stage==2){
            if(!bgh28_song_emitted)bgh28_song_phase=now;
            if(bgh28_song_emitted&&now-bgh28_song_phase>=160000000LL){bgh28_song_stage=3;bgh28_song_phase=now;return 0;}
            unsigned note=bgh28_song_id==6?(bgh29_play_custom>>(3*bgh28_song_note))&7u:bgh28_songs[bgh28_song_id][bgh28_song_note%3];
            if(note>=5){bgh28_song_finish(-10);return 0;}
            bgh28_song_emitted=1;hos_oc_note_bits=1ULL<<note;
            return bgh28_notes[note];
        }
        if(now-bgh28_song_phase>=120000000LL){
            if(++bgh28_song_note==bgh29_song_count()){bgh28_song_finish(15);return 0;}
            bgh28_song_stage=2;bgh28_song_phase=now;bgh28_song_emitted=0;
        }
    }
    return 0;
}
uint64_t bgh_zelda_input(uint64_t buttons,int blocked,int32_t stick[4]){
    if(__atomic_exchange_n(&bgh28_input_lock,1,__ATOMIC_ACQUIRE))return buttons;
    const int64_t now=hos_now_ns(),t=BGH_GET(bgh_play_ns);
    const int live=bgh_ready_build()&&t&&now>=t&&now-t<250000000LL&&!hos_oot_menu_open()&&!bgh_events();
    const int song=BGH_GET(bgh28_song_request)||bgh28_song_id>=0;
    if(song){buttons=bgh28_song_input(buttons,blocked,now,live);}
    else buttons=bgh28_legacy_input(buttons,blocked);
    uint64_t axes=0;
    const int mode=BGH_GET(bgh28_fly);
    if(mode&&live&&!blocked&&!bgh_menu_block()&&!song){
        const int v=mode==1?((int)((buttons>>9)&1)-(int)((buttons>>8)&1)):0;
        axes=(uint16_t)stick[0]|((uint64_t)(uint16_t)stick[1]<<16)|((uint64_t)(uint16_t)v<<32);
        stick[0]=stick[1]=0;if(mode==1)buttons&=~((1ULL<<8)|(1ULL<<9));
    }
    BGH_SET(bgh28_fly_axes,axes);BGH_SET(bgh28_fly_input_ns,axes?now:0);
    __atomic_store_n(&bgh28_input_lock,0,__ATOMIC_RELEASE);return buttons;
}
