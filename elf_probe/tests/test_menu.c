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

    TAP(BGH_CROSS, BGH_CONFIRM);
    assert(s.detail && s.row == 0u);
    for (unsigned r = 0u; r < BGH_PLAYER_ROWS; ++r) {
        assert(s.row == r);
        TAP(BGH_CROSS, BGH_PREVIEW);
        assert(s.player_toggles[r] == 1u);
        assert(bgh_active_cheat_count(&s) == (r + 1u));
        if (r + 1u < BGH_PLAYER_ROWS) TAP(BGH_DOWN, BGH_MOVE);
    }
    assert(bgh_active_cheat_count(&s) == 8u);

    s.row = 0u;
    TAP(BGH_CROSS, BGH_PREVIEW);
    assert(s.player_toggles[0u] == 0u && bgh_active_cheat_count(&s) == 7u);

    puts("Menu state V0.4.6 tests passed: 8 Player toggles ON/OFF (AN/AUS), active cheat counter 0..8, 16 items");
    return 0;
}
