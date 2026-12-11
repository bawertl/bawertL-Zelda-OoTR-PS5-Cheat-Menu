/* SPDX-License-Identifier: GPL-3.0-only
 * bawertL V0.1.5. Pure UI diagnostic state, independent of game memory.
 * Button masks checked against DualSense Overlay v1.0.1 pad_assets_640.c.
 */
#ifndef BGH_MENU_STATE_H
#define BGH_MENU_STATE_H
#include "pad_bridge.h"
#define BGH_R3 0x4u
#define BGH_UP 0x10u
#define BGH_RIGHT 0x20u
#define BGH_DOWN 0x40u
#define BGH_LEFT 0x80u
#define BGH_CIRCLE 0x2000u
#define BGH_CROSS 0x4000u
#define BGH_MENU_ROWS 3u
#define BGH_MENU_COLS 2u
#define BGH_MENU_ITEMS (BGH_MENU_ROWS * BGH_MENU_COLS)
enum bgh_menu_action { BGH_NONE, BGH_OPEN, BGH_CLOSE, BGH_MOVE, BGH_CONFIRM, BGH_BACK };
struct bgh_menu_state {
    struct bgh_chord chord;
    unsigned visible, detail, selected, wait_release;
    uint32_t previous;
};
static inline void bgh_menu_reset(struct bgh_menu_state *s){
    memset(s,0,sizeof *s);
}
static inline enum bgh_menu_action bgh_menu_step(struct bgh_menu_state *s,int connected,uint32_t buttons){
    if(!connected){unsigned was=s->visible;bgh_menu_reset(s);return was?BGH_CLOSE:BGH_NONE;}
    uint32_t edges=buttons & ~s->previous;
    s->previous=buttons;
    if(bgh_chord_step(&s->chord,1,buttons)){
        s->visible=!s->visible;s->detail=0;s->wait_release=1;
        if(s->visible)s->selected=0;
        return s->visible?BGH_OPEN:BGH_CLOSE;
    }
    if(s->wait_release){if(!(buttons&BGH_MENU_CHORD))s->wait_release=0;return BGH_NONE;}
    if(!s->visible||(buttons&BGH_R3))return BGH_NONE;
    if(edges&BGH_CIRCLE){if(s->detail){s->detail=0;return BGH_BACK;}s->visible=0;return BGH_CLOSE;}
    if(s->detail)return BGH_NONE;
    if(edges&BGH_CROSS){s->detail=1;return BGH_CONFIRM;}
    unsigned old=s->selected;
    uint32_t nav=edges&(BGH_UP|BGH_DOWN|BGH_LEFT|BGH_RIGHT);
    if(nav==BGH_UP && old>=BGH_MENU_COLS)s->selected-=BGH_MENU_COLS;
    if(nav==BGH_DOWN && old+BGH_MENU_COLS<BGH_MENU_ITEMS)s->selected+=BGH_MENU_COLS;
    if(nav==BGH_LEFT && old%BGH_MENU_COLS!=0)s->selected--;
    if(nav==BGH_RIGHT && old%BGH_MENU_COLS==0)s->selected++;
    return old!=s->selected?BGH_MOVE:BGH_NONE;
}
#endif
