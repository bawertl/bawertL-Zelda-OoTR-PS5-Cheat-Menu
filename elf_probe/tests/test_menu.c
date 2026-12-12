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
    assert(bgh_active_cheat_count(&s) == 0u && BGH_TOTAL_CHEATS == 79u);

    /* All 16 elements x 4 directions = 64 transitions */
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

    /* DE (0) and EN (1) switch full language directly without opening submenu */
    bgh_menu_reset(&s); s.visible = 1u; s.selected = 1u;
    TAP(BGH_CROSS, BGH_PREVIEW); assert(s.lang == 1u && !s.detail && !s.blocked);
    s.selected = 0u;
    TAP(BGH_CROSS, BGH_PREVIEW); assert(s.lang == 0u && !s.detail && !s.blocked);

    /* Easy Mode (6) toggles green active state directly on home without submenu */
    s.selected = 6u;
    TAP(BGH_CROSS, BGH_PREVIEW);
    assert(s.easy_active == 1u && !s.detail && !s.blocked && bgh_active_cheat_count(&s) == 1u);
    TAP(BGH_CROSS, BGH_PREVIEW);
    assert(s.easy_active == 0u && !s.detail && !s.blocked && bgh_active_cheat_count(&s) == 0u);

    /* Switch Age (5) toggles Child <-> Adult directly on home without submenu */
    s.selected = 5u;
    TAP(BGH_CROSS, BGH_PREVIEW);
    assert(s.age_adult == 1u && !s.detail && !s.blocked);
    TAP(BGH_CROSS, BGH_PREVIEW);
    assert(s.age_adult == 0u && !s.detail && !s.blocked);

    /* Shop (14) opens submenu and navigates pages */
    s.selected = 14u;
    TAP(BGH_CROSS, BGH_CONFIRM); assert(s.detail && s.row == 0u && bgh_menu_page(&s) == 10u);
    TAP(BGH_CIRCLE, BGH_BACK); assert(!s.detail && s.visible && s.selected == 14u);

    puts("Menu state V0.4.5 tests passed: 16 items, 64 transitions, DE/EN, direct Easy Mode, direct Switch Age, active/total counter");
    return 0;
}
