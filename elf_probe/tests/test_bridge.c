/* SPDX-License-Identifier: GPL-3.0-only */
#include "../pad_bridge.h"
#include <assert.h>
#include <stdio.h>
int main(void){
    struct bgh_chord s={0};
    assert(!bgh_chord_step(&s,1,6));assert(!bgh_chord_step(&s,1,0));
    assert(!bgh_chord_step(&s,1,2));assert(bgh_chord_step(&s,1,6));
    assert(!bgh_chord_step(&s,1,6));assert(!bgh_chord_step(&s,1,2));assert(!bgh_chord_step(&s,1,6));
    assert(!bgh_chord_step(&s,1,0));assert(bgh_chord_step(&s,1,0x26));
    assert(!bgh_chord_step(&s,1,0));assert(!bgh_chord_step(&s,0,0));assert(!bgh_chord_step(&s,1,6));
    unsigned char b[17]={0};bgh_event_encode(b,UINT64_C(10000));
    assert(bgh_event_valid(b,16,10001,10000));assert(!bgh_event_valid(b,15,10001,0));
    assert(!bgh_event_valid(b,17,10001,0));assert(!bgh_event_valid(b,16,9999,0));
    assert(!bgh_event_valid(b,16,11501,0));assert(!bgh_event_valid(b,16,10001,10001));
    b[0]^=1;assert(!bgh_event_valid(b,16,10001,0));
    puts("Chord, release, disconnect, packet shape, timestamp and rejection tests passed");return 0;
}
