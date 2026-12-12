/* SPDX-License-Identifier: GPL-3.0-only */
#include "../menu_state.h"
#include <assert.h>
#include <stdio.h>
#define STEP(mask,expected) assert(bgh_menu_step(&s,1,(mask))==(expected))
#define TAP(mask,expected) do{STEP(0,BGH_NONE);STEP(mask,expected);}while(0)
int main(void){
    struct bgh_menu_state s={0};
    STEP(BGH_MENU_CHORD,BGH_NONE);STEP(0,BGH_NONE);STEP(6,BGH_NONE);STEP(0,BGH_NONE);
    STEP(BGH_RIGHT,BGH_NONE);STEP(BGH_MENU_CHORD,BGH_OPEN);assert(s.visible&&!s.detail&&s.focus==0);
    STEP(BGH_MENU_CHORD,BGH_NONE);STEP(BGH_RIGHT,BGH_NONE);STEP(0,BGH_NONE);
    STEP(BGH_RIGHT,BGH_MOVE);assert(s.focus==1);STEP(BGH_RIGHT,BGH_NONE);
    TAP(BGH_RIGHT,BGH_NONE);TAP(BGH_DOWN,BGH_MOVE);assert(s.focus==3);
    TAP(BGH_DOWN,BGH_MOVE);assert(s.focus==5);TAP(BGH_DOWN,BGH_MOVE);assert(s.focus==8);
    TAP(BGH_LEFT,BGH_MOVE);assert(s.focus==7);TAP(BGH_DOWN,BGH_MOVE);assert(s.focus==10);
    TAP(BGH_DOWN,BGH_MOVE);assert(s.focus==12);TAP(BGH_RIGHT,BGH_MOVE);assert(s.focus==13);
    TAP(BGH_DOWN,BGH_MOVE);assert(s.focus==15);TAP(BGH_LEFT,BGH_MOVE);assert(s.focus==14);
    TAP(BGH_DOWN,BGH_MOVE);assert(s.focus==0);
    TAP(BGH_UP|BGH_RIGHT,BGH_NONE);assert(s.focus==0);
    TAP(BGH_CROSS,BGH_CONFIRM);assert(s.detail&&s.visible&&s.row==0);
    STEP(BGH_CROSS,BGH_NONE);TAP(BGH_DOWN,BGH_MOVE);assert(s.row==1);
    TAP(BGH_CROSS,BGH_UNAVAILABLE);assert(s.blocked);STEP(BGH_CROSS,BGH_NONE);
    TAP(BGH_UP,BGH_MOVE);assert(s.row==0&&!s.blocked);TAP(BGH_UP,BGH_NONE);
    TAP(BGH_CIRCLE,BGH_BACK);assert(!s.detail&&s.visible&&s.focus==0);
    STEP(BGH_CIRCLE,BGH_NONE);TAP(BGH_MENU_CHORD,BGH_CLOSE);assert(!s.visible);
    TAP(BGH_MENU_CHORD,BGH_OPEN);TAP(BGH_CIRCLE,BGH_CLOSE);
    TAP(BGH_MENU_CHORD,BGH_OPEN);assert(bgh_menu_step(&s,0,0)==BGH_CLOSE);assert(!s.visible);
    STEP(BGH_MENU_CHORD,BGH_NONE);TAP(BGH_MENU_CHORD,BGH_OPEN);
    bgh_menu_reset(&s);assert(!s.visible&&!s.detail&&!s.chord.armed);STEP(BGH_MENU_CHORD,BGH_NONE);
    const uint32_t directions[]={BGH_UP,BGH_DOWN,BGH_LEFT,BGH_RIGHT};
    unsigned submenus=0,direct=0,rows=0;
    for(unsigned f=0;f<BGH_FOCUS_ITEMS;f++){
        const struct bgh_focus_box *box=&bgh_focus_boxes[f];
        assert(box->x+box->w<=1080&&box->y+box->h<=680&&box->slot>=1&&box->slot<=4);
        for(unsigned j=0;j<f;j++){
            const struct bgh_focus_box *b=&bgh_focus_boxes[j];
            assert(box->x>=b->x+b->w||b->x>=box->x+box->w||box->y>=b->y+b->h||b->y>=box->y+box->h);
        }
        unsigned reachable=1u<<f;
        for(unsigned pass=0;pass<BGH_FOCUS_ITEMS;pass++)for(unsigned i=0;i<BGH_FOCUS_ITEMS;i++)if(reachable&(1u<<i))for(unsigned d=0;d<4;d++){
            assert(bgh_focus_nav[i][d]<BGH_FOCUS_ITEMS);reachable|=1u<<bgh_focus_nav[i][d];
        }
        assert(reachable==(1u<<BGH_FOCUS_ITEMS)-1u);
        for(unsigned d=0;d<4;d++){
            bgh_menu_reset(&s);s.visible=1;s.focus=f;unsigned dest=bgh_focus_nav[f][d];
            STEP(directions[d],dest==f?BGH_NONE:BGH_MOVE);assert(s.focus==dest);
            STEP(directions[d],BGH_NONE);
        }
        bgh_menu_reset(&s);s.visible=1;s.focus=f;
        if(box->category<0){direct++;STEP(BGH_CROSS,BGH_UNAVAILABLE);assert(!s.detail&&s.focus==f&&s.blocked);continue;}
        submenus++;unsigned c=(unsigned)box->category;
        STEP(BGH_CROSS,BGH_CONFIRM);assert(s.selected==c&&bgh_menu_page(&s)==bgh_page_starts[c]);
        for(unsigned r=0;r<bgh_row_counts[c];r++){
            rows++;assert(s.row==r&&bgh_menu_page(&s)<BGH_DETAIL_PAGES);
            TAP(BGH_CROSS,BGH_UNAVAILABLE);assert(s.blocked);
            TAP(BGH_DOWN,r+1<bgh_row_counts[c]?BGH_MOVE:BGH_NONE);
        }
        unsigned last=s.row;TAP(BGH_RIGHT,BGH_NONE);assert(s.row==last);
        while(s.row>=BGH_ROWS_PER_PAGE){unsigned old=s.row;TAP(BGH_LEFT,BGH_MOVE);assert(s.row==old-BGH_ROWS_PER_PAGE);}
        TAP(BGH_LEFT,BGH_NONE);TAP(BGH_CIRCLE,BGH_BACK);assert(!s.detail&&!s.blocked&&s.focus==f);
    }
    assert(submenus==4&&direct==12&&rows==51);
    puts("UI navigation: 16 focus targets, 64 directional transitions, four submenus, 51 rows, 12 blocked direct actions; no game requests.");return 0;
}
