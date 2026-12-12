/* SPDX-License-Identifier: GPL-3.0-only */
#include "../menu_state.h"
#include <assert.h>
#include <stdio.h>
#define STEP(mask,expected) assert(bgh_menu_step(&s,1,(mask))==(expected))
#define TAP(mask,expected) do{STEP(0,BGH_NONE);STEP(mask,expected);}while(0)
int main(void){
    struct bgh_menu_state s={0};
    STEP(BGH_MENU_CHORD,BGH_NONE);STEP(0,BGH_NONE);STEP(6,BGH_NONE);STEP(0,BGH_NONE);
    STEP(BGH_RIGHT,BGH_NONE);STEP(BGH_MENU_CHORD,BGH_OPEN);assert(s.visible&&!s.detail&&s.selected==0);
    STEP(BGH_MENU_CHORD,BGH_NONE);STEP(BGH_RIGHT,BGH_NONE);STEP(0,BGH_NONE);
    STEP(BGH_RIGHT,BGH_MOVE);assert(s.selected==1);STEP(BGH_RIGHT,BGH_NONE);
    TAP(BGH_RIGHT,BGH_NONE);TAP(BGH_DOWN,BGH_MOVE);assert(s.selected==3);
    TAP(BGH_DOWN,BGH_MOVE);assert(s.selected==5);TAP(BGH_DOWN,BGH_MOVE);assert(s.selected==7);
    TAP(BGH_DOWN,BGH_NONE);TAP(BGH_LEFT,BGH_MOVE);assert(s.selected==6);
    TAP(BGH_UP,BGH_MOVE);assert(s.selected==4);TAP(BGH_UP,BGH_MOVE);assert(s.selected==2);
    TAP(BGH_UP,BGH_MOVE);assert(s.selected==0);TAP(BGH_UP,BGH_NONE);
    TAP(BGH_UP|BGH_RIGHT,BGH_NONE);assert(s.selected==0);
    TAP(BGH_CROSS,BGH_CONFIRM);assert(s.detail&&s.visible&&s.row==0);
    STEP(BGH_CROSS,BGH_NONE);TAP(BGH_DOWN,BGH_MOVE);assert(s.row==1);
    TAP(BGH_CROSS,BGH_REQUEST);assert(!s.blocked);STEP(BGH_CROSS,BGH_NONE);
    TAP(BGH_UP,BGH_MOVE);assert(s.row==0&&!s.blocked);TAP(BGH_UP,BGH_NONE);
    TAP(BGH_CIRCLE,BGH_BACK);assert(!s.detail&&s.visible);
    STEP(BGH_CIRCLE,BGH_NONE);TAP(BGH_MENU_CHORD,BGH_CLOSE);assert(!s.visible);
    TAP(BGH_MENU_CHORD,BGH_OPEN);TAP(BGH_CIRCLE,BGH_CLOSE);
    TAP(BGH_MENU_CHORD,BGH_OPEN);assert(bgh_menu_step(&s,0,0)==BGH_CLOSE);assert(!s.visible);
    STEP(BGH_MENU_CHORD,BGH_NONE);TAP(BGH_MENU_CHORD,BGH_OPEN);
    bgh_menu_reset(&s);assert(!s.visible&&!s.detail&&!s.chord.armed);STEP(BGH_MENU_CHORD,BGH_NONE);
    // All catalogue rows and page boundaries, with no executable action.
    for(unsigned c=0;c<BGH_MENU_ITEMS;c++){
        bgh_menu_reset(&s);s.visible=1;s.selected=c;
        if(bgh_is_one_push_tile(c)){
            TAP(BGH_CROSS,BGH_REQUEST);assert(!s.detail&&!s.blocked&&s.switches[c][0]==1);
            TAP(BGH_CROSS,BGH_REQUEST);assert(!s.detail&&!s.blocked&&s.switches[c][0]==0);
            continue;
        }
        STEP(BGH_CROSS,BGH_CONFIRM);assert(bgh_menu_page(&s)==bgh_page_starts[c]);
        for(unsigned r=0;r<bgh_row_counts[c];r++){
            assert(s.row==r&&bgh_menu_page(&s)<BGH_DETAIL_PAGES);
            TAP(BGH_CROSS,bgh_action_id(c,r)?BGH_REQUEST:BGH_PREVIEW);assert(s.blocked==!bgh_action_id(c,r));
            assert(s.switches[c][r]==1);
            TAP(BGH_CROSS,bgh_action_id(c,r)?BGH_REQUEST:BGH_PREVIEW);assert(s.switches[c][r]==0);
            TAP(BGH_DOWN,r+1<bgh_row_counts[c]?BGH_MOVE:BGH_NONE);
        }
        unsigned last=s.row;TAP(BGH_RIGHT,BGH_NONE);assert(s.row==last);
        while(s.row>=BGH_ROWS_PER_PAGE){unsigned old=s.row;TAP(BGH_LEFT,BGH_MOVE);assert(s.row==old-BGH_ROWS_PER_PAGE);}
        TAP(BGH_LEFT,BGH_NONE);TAP(BGH_CIRCLE,BGH_BACK);assert(!s.detail&&!s.blocked);
    }
    bgh_menu_reset(&s);s.visible=1;s.selected=5;STEP(BGH_CROSS,BGH_CONFIRM);
    TAP(BGH_RIGHT,BGH_MOVE);assert(s.row==8&&bgh_menu_page(&s)==6);
    TAP(BGH_RIGHT,BGH_MOVE);assert(s.row==16);TAP(BGH_RIGHT,BGH_MOVE);assert(s.row==24);
    TAP(BGH_RIGHT,BGH_NONE);TAP(BGH_LEFT,BGH_MOVE);assert(s.row==16);
    assert(bgh_action_id(3,0)==BGH_AGE);
    assert(bgh_action_id(4,0)==BGH_EASY);
    puts("Menu state tests passed: 8 categories, all catalogue rows, pagination, fixed refill and local preview toggles, repeat, disconnect and reset");return 0;
}
