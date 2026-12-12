/* SPDX-License-Identifier: GPL-3.0-only */
#include "../menu_state.h"
#include <assert.h>
#include <stdio.h>
int main(void){
    struct bgh_chord s={0};
    assert(!bgh_chord_step(&s,1,BGH_MENU_CHORD));assert(!bgh_chord_step(&s,1,0));
    assert(!bgh_chord_step(&s,1,6)); /* old L3+R3 must not toggle */
    assert(!bgh_chord_step(&s,1,BGH_R3));assert(bgh_chord_step(&s,1,BGH_MENU_CHORD));
    assert(!bgh_chord_step(&s,1,BGH_MENU_CHORD));assert(!bgh_chord_step(&s,1,BGH_RIGHT));assert(!bgh_chord_step(&s,1,BGH_MENU_CHORD));
    assert(!bgh_chord_step(&s,1,0));assert(bgh_chord_step(&s,1,BGH_MENU_CHORD|0x1000));
    assert(!bgh_chord_step(&s,1,0));assert(!bgh_chord_step(&s,0,0));assert(!bgh_chord_step(&s,1,BGH_MENU_CHORD));
    unsigned char b[17]={0};bgh_event_encode(b,UINT64_C(10000));
    assert(bgh_event_valid(b,16,10001,10000));assert(!bgh_event_valid(b,15,10001,0));
    assert(!bgh_event_valid(b,17,10001,0));assert(!bgh_event_valid(b,16,9999,0));
    assert(!bgh_event_valid(b,16,11501,0));assert(!bgh_event_valid(b,16,10001,10001));
    memcpy(b,"BGH014C1",8);assert(!bgh_event_valid(b,16,10001,0));
    memcpy(b,"BGH015C1",8);assert(!bgh_event_valid(b,16,10001,0));
    unsigned char status[BGH_STATUS_SIZE];struct bgh_status st={0};
    assert(!bgh_status_live(&st,10000));bgh_status_encode(status,10000,42);
    assert(bgh_status_accept(&st,status,sizeof status,10000));assert(bgh_status_live(&st,13000)==42);
    assert(!bgh_status_live(&st,13001));assert(!bgh_status_accept(&st,status,sizeof status,10001));
    bgh_status_encode(status,10001,0);assert(bgh_status_accept(&st,status,sizeof status,10001));assert(!bgh_status_live(&st,10001));
    bgh_status_encode(status,10002,43);assert(!bgh_status_accept(&st,status,sizeof status,10001));
    assert(!bgh_status_accept(&st,status,sizeof status-1,10002));assert(bgh_status_accept(&st,status,sizeof status,10002));assert(bgh_status_live(&st,10002)==43);
    puts("RIGHT+R3 chord, old-chord isolation, release, disconnect, packet shape, timestamp and rejection tests passed");return 0;
}
