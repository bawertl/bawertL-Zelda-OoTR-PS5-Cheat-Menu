/* SPDX-License-Identifier: GPL-3.0-only */
#include "../menu_state.h"
#include <assert.h>
#include <stdio.h>
#define STEP(mask,expected) assert(bgh_menu_step(&s,1,(mask))==(expected))
int main(void){
    struct bgh_menu_state s={0};
    STEP(BGH_MENU_CHORD,BGH_NONE);STEP(0,BGH_NONE);STEP(6,BGH_NONE);STEP(0,BGH_NONE);
    STEP(BGH_RIGHT,BGH_NONE);STEP(BGH_MENU_CHORD,BGH_OPEN);assert(s.visible&&!s.detail&&s.selected==0);
    STEP(BGH_MENU_CHORD,BGH_NONE);STEP(BGH_RIGHT,BGH_NONE);STEP(0,BGH_NONE);
    STEP(BGH_RIGHT,BGH_MOVE);assert(s.selected==1);STEP(BGH_RIGHT,BGH_NONE);STEP(0,BGH_NONE);
    STEP(BGH_RIGHT,BGH_NONE);STEP(0,BGH_NONE);STEP(BGH_DOWN,BGH_MOVE);assert(s.selected==3);STEP(0,BGH_NONE);
    STEP(BGH_DOWN,BGH_MOVE);assert(s.selected==5);STEP(0,BGH_NONE);STEP(BGH_DOWN,BGH_NONE);STEP(0,BGH_NONE);
    STEP(BGH_LEFT,BGH_MOVE);assert(s.selected==4);STEP(0,BGH_NONE);STEP(BGH_UP,BGH_MOVE);assert(s.selected==2);
    STEP(0,BGH_NONE);STEP(BGH_UP,BGH_MOVE);assert(s.selected==0);STEP(0,BGH_NONE);STEP(BGH_UP,BGH_NONE);
    STEP(0,BGH_NONE);STEP(BGH_UP|BGH_RIGHT,BGH_NONE);assert(s.selected==0);STEP(0,BGH_NONE);
    STEP(BGH_CROSS,BGH_CONFIRM);assert(s.detail&&s.visible);STEP(BGH_CROSS,BGH_NONE);STEP(0,BGH_NONE);
    STEP(BGH_DOWN,BGH_NONE);assert(s.selected==0);STEP(0,BGH_NONE);STEP(BGH_CIRCLE,BGH_BACK);assert(!s.detail&&s.visible);
    STEP(BGH_CIRCLE,BGH_NONE);STEP(0,BGH_NONE);STEP(BGH_MENU_CHORD,BGH_CLOSE);assert(!s.visible);
    STEP(0,BGH_NONE);STEP(BGH_MENU_CHORD,BGH_OPEN);STEP(0,BGH_NONE);STEP(BGH_CIRCLE,BGH_CLOSE);
    STEP(0,BGH_NONE);STEP(BGH_MENU_CHORD,BGH_OPEN);assert(bgh_menu_step(&s,0,0)==BGH_CLOSE);assert(!s.visible);
    STEP(BGH_MENU_CHORD,BGH_NONE);STEP(0,BGH_NONE);STEP(BGH_MENU_CHORD,BGH_OPEN);
    bgh_menu_reset(&s);assert(!s.visible&&!s.detail&&!s.chord.armed);STEP(BGH_MENU_CHORD,BGH_NONE);
    puts("Menu state tests passed: separate chord, all four directions, bounds, X, Circle, repeat, invalid input and reset");return 0;
}
