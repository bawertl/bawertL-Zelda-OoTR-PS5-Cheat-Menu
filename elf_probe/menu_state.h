/* SPDX-License-Identifier: GPL-3.0-only
 * V0.4.4: UI-only navigation preview; all game actions unavailable.
 */
#ifndef BGH_MENU_STATE_H
#define BGH_MENU_STATE_H
#include "pad_bridge.h"
#include "menu_catalog.h"
#define BGH_R3 0x4u
#define BGH_UP 0x10u
#define BGH_RIGHT 0x20u
#define BGH_DOWN 0x40u
#define BGH_LEFT 0x80u
#define BGH_CIRCLE 0x2000u
#define BGH_CROSS 0x4000u
#define BGH_MENU_COLS 2u
enum bgh_menu_action { BGH_NONE, BGH_OPEN, BGH_CLOSE, BGH_MOVE, BGH_CONFIRM, BGH_BACK, BGH_UNAVAILABLE, BGH_REQUEST };
struct bgh_menu_state {
    struct bgh_chord chord;
    unsigned visible, detail, selected, wait_release, row, blocked, focus;
    uint32_t previous;
};
static inline void bgh_menu_reset(struct bgh_menu_state *s){memset(s,0,sizeof *s);}
static inline unsigned bgh_menu_page(const struct bgh_menu_state *s){
    return bgh_page_starts[s->selected]+s->row/BGH_ROWS_PER_PAGE;
}
static inline enum bgh_menu_action bgh_menu_step(struct bgh_menu_state *s,int connected,uint32_t buttons){
    if(!connected){unsigned was=s->visible;bgh_menu_reset(s);return was?BGH_CLOSE:BGH_NONE;}
    uint32_t edges=buttons & ~s->previous;s->previous=buttons;
    if(bgh_chord_step(&s->chord,1,buttons)){
        s->visible=!s->visible;s->detail=0;s->wait_release=1;s->row=s->blocked=0;
        if(s->visible)s->selected=s->focus=0;
        return s->visible?BGH_OPEN:BGH_CLOSE;
    }
    if(s->wait_release){if(!(buttons&BGH_MENU_CHORD))s->wait_release=0;return BGH_NONE;}
    if(!s->visible||(buttons&BGH_R3))return BGH_NONE;
    if(edges&BGH_CIRCLE){if(s->detail){s->detail=0;s->row=s->blocked=0;return BGH_BACK;}s->visible=0;return BGH_CLOSE;}
    uint32_t nav=edges&(BGH_UP|BGH_DOWN|BGH_LEFT|BGH_RIGHT);
    if(s->detail){
        if(edges&BGH_CROSS){s->blocked=1;return BGH_UNAVAILABLE;}
        const unsigned old=s->row, count=bgh_row_counts[s->selected];
        if(nav==BGH_UP&&old>0)s->row--;
        if(nav==BGH_DOWN&&old+1<count)s->row++;
        if(nav==BGH_LEFT&&old>=BGH_ROWS_PER_PAGE)s->row-=BGH_ROWS_PER_PAGE;
        if(nav==BGH_RIGHT&&old/BGH_ROWS_PER_PAGE<(count-1)/BGH_ROWS_PER_PAGE){
            unsigned next=old+BGH_ROWS_PER_PAGE;s->row=next<count?next:count-1;
        }
        if(old!=s->row){s->blocked=0;return BGH_MOVE;}
        return BGH_NONE;
    }
    if(edges&BGH_CROSS){
        if(s->focus<BGH_FOCUS_ITEMS && bgh_focus_boxes[s->focus].category>=0){
            s->selected=(unsigned)bgh_focus_boxes[s->focus].category;
            s->detail=1;s->row=s->blocked=0;return BGH_CONFIRM;
        }
        s->blocked=1;return BGH_UNAVAILABLE;
    }
    unsigned old=s->focus;
    unsigned dir=4;
    if(nav==BGH_UP)dir=0;
    if(nav==BGH_DOWN)dir=1;
    if(nav==BGH_LEFT)dir=2;
    if(nav==BGH_RIGHT)dir=3;
    if(old<BGH_FOCUS_ITEMS&&dir<4)s->focus=bgh_focus_nav[old][dir];
    if(old!=s->focus){s->blocked=0;return BGH_MOVE;}
    return BGH_NONE;
}
#endif
