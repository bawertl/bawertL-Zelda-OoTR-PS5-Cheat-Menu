/* SPDX-License-Identifier: GPL-3.0-only
 * V0.2.7 Etappe 1: direct One-Push on single-row tiles (Age, Easy Mode),
 * Easy Mode sub-menu switch sync, and local switch preview.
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
enum bgh_menu_action { BGH_NONE, BGH_OPEN, BGH_CLOSE, BGH_MOVE, BGH_CONFIRM, BGH_BACK, BGH_PREVIEW, BGH_REQUEST };
struct bgh_menu_state {
    struct bgh_chord chord;
    unsigned visible, detail, selected, wait_release, row, blocked;
    uint32_t previous;
    uint8_t switches[BGH_MENU_ITEMS][32]; // local selection, never a backend acknowledgement
};
static inline void bgh_menu_reset(struct bgh_menu_state *s){memset(s,0,sizeof *s);}
static inline unsigned bgh_menu_page(const struct bgh_menu_state *s){
    return bgh_page_starts[s->selected]+s->row/BGH_ROWS_PER_PAGE;
}
static inline int bgh_is_one_push_tile(unsigned selected){
    return selected < BGH_MENU_ITEMS && bgh_row_counts[selected] == 1u && bgh_action_id(selected, 0u) != 0u;
}
static inline void bgh_sync_easy_submenus(struct bgh_menu_state *s, unsigned on){
    uint8_t val = on ? 1u : 0u;
    if (BGH_MENU_ITEMS > 0u) {
        for (unsigned r = 0u; r < bgh_row_counts[0u] && r < 3u; r++) {
            s->switches[0u][r] = val;
        }
    }
    if (BGH_MENU_ITEMS > 1u) {
        for (unsigned r = 0u; r < bgh_row_counts[1u] && r <= 3u; r++) {
            s->switches[1u][r] = val;
        }
    }
}
static inline enum bgh_menu_action bgh_menu_step(struct bgh_menu_state *s,int connected,uint32_t buttons){
    if(!connected){unsigned was=s->visible;bgh_menu_reset(s);return was?BGH_CLOSE:BGH_NONE;}
    uint32_t edges=buttons & ~s->previous;s->previous=buttons;
    if(bgh_chord_step(&s->chord,1,buttons)){
        s->visible=!s->visible;s->detail=0;s->wait_release=1;s->row=s->blocked=0;
        if(s->visible)s->selected=0;
        return s->visible?BGH_OPEN:BGH_CLOSE;
    }
    if(s->wait_release){if(!(buttons&BGH_MENU_CHORD))s->wait_release=0;return BGH_NONE;}
    if(!s->visible||(buttons&BGH_R3))return BGH_NONE;
    if(edges&BGH_CIRCLE){if(s->detail){s->detail=0;s->row=s->blocked=0;return BGH_BACK;}s->visible=0;return BGH_CLOSE;}
    uint32_t nav=edges&(BGH_UP|BGH_DOWN|BGH_LEFT|BGH_RIGHT);
    if(s->detail){
        if(edges&BGH_CROSS){
            unsigned act = bgh_action_id(s->selected,s->row);
            s->switches[s->selected][s->row]^=1u;
            if(act == BGH_EASY) bgh_sync_easy_submenus(s, s->switches[s->selected][s->row]);
            if(act){s->blocked=0;return BGH_REQUEST;}
            s->blocked=1;return BGH_PREVIEW;
        }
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
        if(bgh_is_one_push_tile(s->selected)){
            unsigned act = bgh_action_id(s->selected,0u);
            s->detail=0;s->row=0;
            s->switches[s->selected][0]^=1u;
            if(act == BGH_EASY) bgh_sync_easy_submenus(s, s->switches[s->selected][0]);
            if(act){s->blocked=0;return BGH_REQUEST;}
            s->blocked=1;return BGH_PREVIEW;
        }
        s->detail=1;s->row=s->blocked=0;return BGH_CONFIRM;
    }
    unsigned old=s->selected;
    if(nav==BGH_UP && old>=BGH_MENU_COLS)s->selected-=BGH_MENU_COLS;
    if(nav==BGH_DOWN && old+BGH_MENU_COLS<BGH_MENU_ITEMS)s->selected+=BGH_MENU_COLS;
    if(nav==BGH_LEFT && old%BGH_MENU_COLS!=0)s->selected--;
    if(nav==BGH_RIGHT && old%BGH_MENU_COLS==0)s->selected++;
    return old!=s->selected?BGH_MOVE:BGH_NONE;
}
#endif
