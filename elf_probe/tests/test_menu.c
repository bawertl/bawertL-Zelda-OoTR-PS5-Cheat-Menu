/* SPDX-License-Identifier: GPL-3.0-only */
#include "../menu_state.h"
#include <assert.h>
#include <stdio.h>

#define STEP(mask, expected) assert(bgh_menu_step(&s, 1, (mask)) == (expected))
#define TAP(mask, expected) do { STEP(0, BGH_NONE); STEP(mask, expected); } while (0)

int main(void) {
    struct bgh_menu_state s = {0};

    STEP(BGH_MENU_CHORD, BGH_NONE);
    STEP(0, BGH_NONE);
    TAP(BGH_MENU_CHORD, BGH_OPEN);
    assert(s.visible && !s.detail && s.selected == 2u);

    const uint32_t dirs[4] = { BGH_UP, BGH_DOWN, BGH_LEFT, BGH_RIGHT };
    for (unsigned cur = 0u; cur < BGH_HOME_ITEMS; ++cur) {
        for (unsigned d = 0u; d < 4u; ++d) {
            bgh_menu_reset(&s);
            s.visible = 1u;
            s.selected = cur;
            enum bgh_menu_action exp_act = (bgh_home_nav[cur][d] != cur) ? BGH_MOVE : BGH_NONE;
            STEP(0, BGH_NONE);
            STEP(dirs[d], exp_act);
            assert(s.selected == bgh_home_nav[cur][d]);
        }
    }

    for (unsigned target = 0u; target < BGH_HOME_ITEMS; ++target) {
        bgh_menu_reset(&s);
        s.visible = 1u;
        s.selected = 2u;
        if (target == 0u) { TAP(BGH_UP, BGH_MOVE); }
        else if (target == 1u) { TAP(BGH_UP, BGH_MOVE); TAP(BGH_RIGHT, BGH_MOVE); }
        else if (target == 2u) { }
        else if (target == 3u) { TAP(BGH_RIGHT, BGH_MOVE); }
        else if (target == 4u) { TAP(BGH_DOWN, BGH_MOVE); }
        else if (target == 5u) { TAP(BGH_DOWN, BGH_MOVE); TAP(BGH_RIGHT, BGH_MOVE); }
        else if (target == 6u) { TAP(BGH_DOWN, BGH_MOVE); TAP(BGH_DOWN, BGH_MOVE); }
        else if (target == 7u) { TAP(BGH_DOWN, BGH_MOVE); TAP(BGH_DOWN, BGH_MOVE); TAP(BGH_RIGHT, BGH_MOVE); }
        else if (target == 8u) { TAP(BGH_DOWN, BGH_MOVE); TAP(BGH_DOWN, BGH_MOVE); TAP(BGH_DOWN, BGH_MOVE); }
        else if (target == 9u) { TAP(BGH_DOWN, BGH_MOVE); TAP(BGH_DOWN, BGH_MOVE); TAP(BGH_DOWN, BGH_MOVE); TAP(BGH_RIGHT, BGH_MOVE); }
        else if (target == 10u) { TAP(BGH_DOWN, BGH_MOVE); TAP(BGH_DOWN, BGH_MOVE); TAP(BGH_RIGHT, BGH_MOVE); TAP(BGH_DOWN, BGH_MOVE); }
        else if (target == 11u) { TAP(BGH_DOWN, BGH_MOVE); TAP(BGH_DOWN, BGH_MOVE); TAP(BGH_DOWN, BGH_MOVE); TAP(BGH_DOWN, BGH_MOVE); }
        else if (target == 12u) { TAP(BGH_DOWN, BGH_MOVE); TAP(BGH_DOWN, BGH_MOVE); TAP(BGH_DOWN, BGH_MOVE); TAP(BGH_RIGHT, BGH_MOVE); TAP(BGH_DOWN, BGH_MOVE); }
        else if (target == 13u) { TAP(BGH_DOWN, BGH_MOVE); TAP(BGH_DOWN, BGH_MOVE); TAP(BGH_RIGHT, BGH_MOVE); TAP(BGH_DOWN, BGH_MOVE); TAP(BGH_DOWN, BGH_MOVE); }
        else if (target == 14u) { TAP(BGH_DOWN, BGH_MOVE); TAP(BGH_DOWN, BGH_MOVE); TAP(BGH_DOWN, BGH_MOVE); TAP(BGH_DOWN, BGH_MOVE); TAP(BGH_DOWN, BGH_MOVE); }
        else if (target == 15u) { TAP(BGH_DOWN, BGH_MOVE); TAP(BGH_RIGHT, BGH_MOVE); TAP(BGH_DOWN, BGH_MOVE); TAP(BGH_DOWN, BGH_MOVE); TAP(BGH_DOWN, BGH_MOVE); TAP(BGH_DOWN, BGH_MOVE); }
        assert(s.selected == target);
    }

    bgh_menu_reset(&s); s.visible = 1u; s.selected = 1u;
    TAP(BGH_CROSS, BGH_PREVIEW); assert(s.lang == 1u && !s.blocked && !s.detail);
    s.selected = 0u;
    TAP(BGH_CROSS, BGH_PREVIEW); assert(s.lang == 0u && !s.blocked && !s.detail);

    s.selected = 8u;
    TAP(BGH_CROSS, BGH_UNAVAILABLE); assert(s.blocked == 1u && !s.detail);
    s.selected = 15u;
    TAP(BGH_CROSS, BGH_UNAVAILABLE); assert(s.blocked == 1u && !s.detail);

    s.selected = 14u;
    TAP(BGH_CROSS, BGH_CONFIRM); assert(s.detail && s.row == 0u && bgh_menu_page(&s) == 10u);
    for (unsigned i = 0u; i < 8u; ++i) { TAP(BGH_DOWN, BGH_MOVE); }
    assert(s.row == 8u && bgh_menu_page(&s) == 11u);
    for (unsigned i = 0u; i < 8u; ++i) { TAP(BGH_DOWN, BGH_MOVE); }
    assert(s.row == 16u && bgh_menu_page(&s) == 12u);
    TAP(BGH_CIRCLE, BGH_BACK); assert(!s.detail && s.visible && s.selected == 14u);

    assert(bgh_menu_step(&s, 0, 0) == BGH_CLOSE);
    assert(!s.visible && s.selected == 0u);

    puts("Menu state tests passed: 16 home items, 64 directional transitions, DE/EN, Shop/Epona, unavailable guards, X/Circle");
    return 0;
}
