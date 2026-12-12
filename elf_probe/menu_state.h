/* SPDX-License-Identifier: GPL-3.0-only
 * V0.4.9 song selection UI; existing V0.4.8 functionality retained.
 * V0.4.8: Category 1 (Player) live AN/AUS & ON/OFF green toggle badges,
 * re-enabled Health/Magic request dispatch, and extended Player probe diagnostics
 * for movement, fall damage, diving, jump, speed and flight/noclip.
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
#define BGH_HOME_ITEMS 16u
#define BGH_PLAYER_ROWS 8u

enum bgh_menu_action {
    BGH_NONE = 0,
    BGH_OPEN,
    BGH_CLOSE,
    BGH_MOVE,
    BGH_CONFIRM,
    BGH_BACK,
    BGH_PREVIEW,
    BGH_UNAVAILABLE,
    BGH_REQUEST,
    BGH_SONG_SELECTED /* UI event only; selected is the song tile ID. */
};

enum bgh_home_kind {
    BGH_KIND_LANG_DE = 0,
    BGH_KIND_LANG_EN = 1,
    BGH_KIND_CATEGORY = 2,
    BGH_KIND_UNAVAILABLE = 3,
    BGH_KIND_AGE_DIRECT = 4,
    BGH_KIND_EASY_DIRECT = 5,
    BGH_KIND_SONG = 6
};

struct bgh_home_rect {
    float x, y, w, h;
    unsigned kind;
    unsigned category;
};

static const struct bgh_home_rect bgh_home_rects[BGH_HOME_ITEMS] = {
    /* 0: DE */               { 834.0f,  37.0f, 105.0f, 31.0f, BGH_KIND_LANG_DE, 0u },
    /* 1: EN */               { 947.0f,  37.0f, 105.0f, 31.0f, BGH_KIND_LANG_EN, 0u },
    /* 2: Spieler */          {  28.0f, 100.0f, 504.0f, 80.0f, BGH_KIND_CATEGORY, 0u },
    /* 3: Ausruestung/Kampf */{ 548.0f, 100.0f, 504.0f, 80.0f, BGH_KIND_CATEGORY, 1u },
    /* 4: Zeitsteuerung */    {  28.0f, 191.0f, 504.0f, 80.0f, BGH_KIND_CATEGORY, 2u },
    /* 5: Alterswechsel */      { 548.0f, 191.0f, 504.0f, 80.0f, BGH_KIND_AGE_DIRECT, 3u },
    /* 6: Easy Mode */        {  28.0f, 282.0f, 504.0f, 80.0f, BGH_KIND_EASY_DIRECT, 4u },
    /* 7: Teleportation */    { 548.0f, 282.0f, 504.0f, 80.0f, BGH_KIND_CATEGORY, 5u },
    /* 8: Zeldas Wiegenlied */{  28.0f, 416.0f, 330.0f, 80.0f, BGH_KIND_SONG, 6u },
    /* 9: Vogelscheuchenlied*/{ 374.0f, 416.0f, 330.0f, 80.0f, BGH_KIND_SONG, 6u },
    /* 10: Salias Lied */     { 720.0f, 416.0f, 330.0f, 80.0f, BGH_KIND_SONG, 6u },
    /* 11: Hymne der Sonne */ {  28.0f, 506.0f, 330.0f, 80.0f, BGH_KIND_SONG, 6u },
    /* 12: Hymne der Zeit */  { 374.0f, 506.0f, 330.0f, 80.0f, BGH_KIND_SONG, 6u },
    /* 13: Hymne des Sturms */{ 720.0f, 506.0f, 330.0f, 80.0f, BGH_KIND_SONG, 6u },
    /* 14: Shop */            {  36.0f, 596.0f,  64.0f, 68.0f, BGH_KIND_CATEGORY, 7u },
    /* 15: Epona */           { 976.0f, 596.0f,  64.0f, 68.0f, BGH_KIND_SONG, 6u }
};

static const unsigned char bgh_home_nav[BGH_HOME_ITEMS][4] = {
    /* 0: DE */                {  0u,  3u,  0u,  1u },
    /* 1: EN */                {  1u,  3u,  0u,  1u },
    /* 2: Spieler */           {  0u,  4u,  2u,  3u },
    /* 3: Ausruestung/Kampf */ {  1u,  5u,  2u,  3u },
    /* 4: Zeitsteuerung */     {  2u,  6u,  4u,  5u },
    /* 5: Alterswechsel */       {  3u,  7u,  4u,  5u },
    /* 6: Easy Mode */         {  4u,  8u,  6u,  7u },
    /* 7: Teleportation */     {  5u, 10u,  6u,  7u },
    /* 8: Zeldas Wiegenlied */ {  6u, 11u,  8u,  9u },
    /* 9: Vogelscheuchenlied */{  6u, 12u,  8u, 10u },
    /* 10: Salias Lied */      {  7u, 13u,  9u, 10u },
    /* 11: Hymne der Sonne */  {  8u, 14u, 11u, 12u },
    /* 12: Hymne der Zeit */   {  9u, 14u, 11u, 13u },
    /* 13: Hymne des Sturms */ { 10u, 15u, 12u, 13u },
    /* 14: Shop */             { 11u, 14u, 14u, 15u },
    /* 15: Epona */            { 13u, 15u, 14u, 15u }
};

struct bgh_menu_state {
    struct bgh_chord chord;
    unsigned visible, detail, selected, wait_release, row, blocked, lang;
    unsigned easy_active, age_adult;
    unsigned player_toggles[BGH_PLAYER_ROWS];
    uint32_t previous;
};

static inline void bgh_menu_reset(struct bgh_menu_state *s) {
    unsigned saved_lang = s->lang;
    unsigned saved_easy = s->easy_active;
    unsigned saved_age = s->age_adult;
    unsigned saved_player[BGH_PLAYER_ROWS];
    for (unsigned i = 0u; i < BGH_PLAYER_ROWS; ++i) saved_player[i] = s->player_toggles[i];
    memset(s, 0, sizeof *s);
    s->lang = saved_lang;
    s->easy_active = saved_easy;
    s->age_adult = saved_age;
    for (unsigned i = 0u; i < BGH_PLAYER_ROWS; ++i) s->player_toggles[i] = saved_player[i];
}

static inline unsigned bgh_active_cheat_count(const struct bgh_menu_state *s) {
    unsigned n = s->easy_active ? 1u : 0u;
    for (unsigned i = 0u; i < BGH_PLAYER_ROWS; ++i) {
        if (s->player_toggles[i]) ++n;
    }
    return n;
}

static inline unsigned bgh_home_next(unsigned current, uint32_t nav) {
    if (current >= BGH_HOME_ITEMS) return 2u;
    if (nav == BGH_UP) return bgh_home_nav[current][0];
    if (nav == BGH_DOWN) return bgh_home_nav[current][1];
    if (nav == BGH_LEFT) return bgh_home_nav[current][2];
    if (nav == BGH_RIGHT) return bgh_home_nav[current][3];
    return current;
}

static inline unsigned bgh_menu_page(const struct bgh_menu_state *s) {
    unsigned cat = bgh_home_rects[s->selected].category;
    if (cat >= BGH_MENU_ITEMS) return BGH_DETAIL_PAGES;
    return bgh_page_starts[cat] + s->row / BGH_ROWS_PER_PAGE;
}

static inline enum bgh_menu_action bgh_menu_step(struct bgh_menu_state *s, int connected, uint32_t buttons) {
    if (!connected) { unsigned was = s->visible; bgh_menu_reset(s); return was ? BGH_CLOSE : BGH_NONE; }
    uint32_t edges = buttons & ~s->previous;
    s->previous = buttons;
    if (bgh_chord_step(&s->chord, 1, buttons)) {
        s->visible = !s->visible;
        s->detail = 0;
        s->wait_release = 1;
        s->row = s->blocked = 0;
        if (s->visible) s->selected = 2u;
        return s->visible ? BGH_OPEN : BGH_CLOSE;
    }
    if (s->wait_release) { if (!(buttons & BGH_MENU_CHORD)) s->wait_release = 0; return BGH_NONE; }
    if (!s->visible || (buttons & BGH_R3)) return BGH_NONE;
    if (edges & BGH_CIRCLE) {
        if (s->detail) { s->detail = 0; s->row = s->blocked = 0; return BGH_BACK; }
        s->visible = 0;
        return BGH_CLOSE;
    }
    uint32_t nav = edges & (BGH_UP | BGH_DOWN | BGH_LEFT | BGH_RIGHT);
    if (s->detail) {
        unsigned cat = bgh_home_rects[s->selected].category;
        if (edges & BGH_CROSS) {
            if (cat == 0u && s->row < BGH_PLAYER_ROWS) {
                s->player_toggles[s->row] = !s->player_toggles[s->row];
                s->blocked = 0;
                if (s->player_toggles[s->row] && bgh_action_id(cat, s->row) != 0u) {
                    return BGH_REQUEST;
                }
                return BGH_PREVIEW;
            }
            if (cat < BGH_MENU_ITEMS && bgh_action_id(cat, s->row)) { s->blocked = 0; return BGH_REQUEST; }
            s->blocked = 1;
            return BGH_UNAVAILABLE;
        }
        if (cat >= BGH_MENU_ITEMS) return BGH_NONE;
        const unsigned old = s->row, count = bgh_row_counts[cat];
        if (nav == BGH_UP && old > 0) s->row--;
        if (nav == BGH_DOWN && old + 1 < count) s->row++;
        if (nav == BGH_LEFT && old >= BGH_ROWS_PER_PAGE) s->row -= BGH_ROWS_PER_PAGE;
        if (nav == BGH_RIGHT && old / BGH_ROWS_PER_PAGE < (count - 1) / BGH_ROWS_PER_PAGE) {
            unsigned next = old + BGH_ROWS_PER_PAGE;
            s->row = next < count ? next : count - 1;
        }
        if (old != s->row) { s->blocked = 0; return BGH_MOVE; }
        return BGH_NONE;
    }
    if (edges & BGH_CROSS) {
        if (s->selected >= BGH_HOME_ITEMS) return BGH_NONE;
        unsigned kind = bgh_home_rects[s->selected].kind;
        if (kind == BGH_KIND_LANG_DE) { s->lang = 0u; s->blocked = 0; return BGH_PREVIEW; }
        if (kind == BGH_KIND_LANG_EN) { s->lang = 1u; s->blocked = 0; return BGH_PREVIEW; }
        if (kind == BGH_KIND_EASY_DIRECT) { s->easy_active = !s->easy_active; s->blocked = 0; return BGH_PREVIEW; }
        if (kind == BGH_KIND_AGE_DIRECT) { s->age_adult = !s->age_adult; s->blocked = 0; return BGH_PREVIEW; }
        if (kind == BGH_KIND_SONG) {
            s->visible = 0u;
            s->detail = 0u;
            s->row = s->blocked = 0u;
            /* Preserve selected for the existing action log. No game input. */
            return BGH_SONG_SELECTED;
        }
        if (kind == BGH_KIND_CATEGORY) {
            unsigned cat = bgh_home_rects[s->selected].category;
            if (cat < BGH_MENU_ITEMS && bgh_row_counts[cat] > 0) {
                s->detail = 1;
                s->row = s->blocked = 0;
                return BGH_CONFIRM;
            }
        }
        s->blocked = 1;
        return BGH_UNAVAILABLE;
    }
    unsigned old = s->selected;
    unsigned next = bgh_home_next(old, nav);
    if (next != old) { s->selected = next; s->blocked = 0; return BGH_MOVE; }
    return BGH_NONE;
}
#endif
