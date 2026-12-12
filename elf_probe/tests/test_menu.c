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
    TAP(BGH_CROSS, BGH_REQUEST);
    assert(s.player_toggles[0u] == 1u && bgh_active_cheat_count(&s) == 1u);

    TAP(BGH_DOWN, BGH_MOVE);
    TAP(BGH_CROSS, BGH_REQUEST);
    assert(s.player_toggles[1u] == 1u && bgh_active_cheat_count(&s) == 2u);

    TAP(BGH_DOWN, BGH_MOVE);
    TAP(BGH_CROSS, BGH_PREVIEW);
    assert(s.player_toggles[2u] == 1u && bgh_active_cheat_count(&s) == 3u);

    puts("Menu state V0.4.8 tests passed: Health/Magic request dispatch + Player probe toggles + live counter");
    return 0;
}
