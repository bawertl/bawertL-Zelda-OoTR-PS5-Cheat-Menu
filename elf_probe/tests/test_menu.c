/* SPDX-License-Identifier: GPL-3.0-only */
#include "../menu_state.h"
#include <assert.h>
#include <stdio.h>

#define STEP(mask, expected) assert(bgh_menu_step(&s, 1, (mask)) == (expected))
#define TAP(mask, expected) do { STEP(0, BGH_NONE); STEP(mask, expected); } while (0)

/* Song tests exercise only the local menu state and button edges. */
static void test_songs(void) {
    static const unsigned ids[] = {8u, 9u, 10u, 11u, 12u, 13u, 15u};
    static const uint32_t routes[][5] = {
        {BGH_DOWN, BGH_DOWN, BGH_DOWN, 0, 0},
        {BGH_DOWN, BGH_DOWN, BGH_DOWN, BGH_RIGHT, 0},
        {BGH_DOWN, BGH_DOWN, BGH_DOWN, BGH_RIGHT, BGH_RIGHT},
        {BGH_DOWN, BGH_DOWN, BGH_DOWN, BGH_DOWN, 0},
        {BGH_DOWN, BGH_DOWN, BGH_DOWN, BGH_DOWN, BGH_RIGHT},
        {BGH_RIGHT, BGH_DOWN, BGH_DOWN, BGH_DOWN, BGH_DOWN},
        {BGH_RIGHT, BGH_DOWN, BGH_DOWN, BGH_DOWN, BGH_DOWN}
    };
    for (unsigned i = 0; i < sizeof ids / sizeof ids[0]; ++i) {
        struct bgh_menu_state s = {0};
        STEP(BGH_MENU_CHORD, BGH_NONE);
        STEP(0, BGH_NONE);
        TAP(BGH_MENU_CHORD, BGH_OPEN);
        for (unsigned j = 0; j < 5u && routes[i][j]; ++j) {
            TAP(routes[i][j], BGH_MOVE);
        }
        if (i == 6u) { TAP(BGH_DOWN, BGH_MOVE); }
        assert(s.selected == ids[i] && s.visible && !s.detail);
        assert(bgh_home_rects[s.selected].kind == BGH_KIND_SONG);
        TAP(BGH_CROSS, BGH_SONG_SELECTED);
        assert(!s.visible && !s.detail && !s.blocked && s.selected == ids[i]);
        assert(bgh_active_cheat_count(&s) == 0u);
        STEP(BGH_CROSS, BGH_NONE); /* held X: no second event */
        STEP(0, BGH_NONE);
        STEP(BGH_CROSS, BGH_NONE); /* hidden menu: no second event */
        TAP(BGH_MENU_CHORD, BGH_OPEN);
        assert(s.visible && s.selected == 2u);
        TAP(BGH_CIRCLE, BGH_CLOSE);
    }
    puts("Song UI: all 7 tile IDs, close, held X, hidden X, reopen and cancel passed");
}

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

    test_songs();
    puts("Menu state V0.4.9 tests passed: Health/Magic request dispatch + Player probe toggles + live counter");
    return 0;
}
